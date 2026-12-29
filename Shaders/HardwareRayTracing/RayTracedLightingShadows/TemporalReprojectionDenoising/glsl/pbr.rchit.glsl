#version 460
#extension GL_EXT_ray_tracing : require
#extension GL_EXT_nonuniform_qualifier : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

// Primary ray payload
struct PrimaryPayload
{
    vec3 radiance;          // Linear HDR radiance (tone mapping is done in the present pass)
    float hitDistance;      // Distance from the camera to the hit point
    vec3 normal;            // World space normal of the hit point
    uint surfaceType;       // 0 = Background, 1 = Lit surface, 2 = Emissive surface
    vec3 albedo;            // Base color of the hit point
    float ambientOcclusion; // Unoccluded fraction of the hemisphere (1 = nothing blocks the ambient light)
    vec3 previousPosition;  // World position of the hit point in the previous frame (objects may have moved)
};

layout(location = 0) rayPayloadInEXT PrimaryPayload payload;

// Shadow ray payload: Shadow miss shader sets it to false when nothing is hit
layout(location = 1) rayPayloadEXT bool isShadowed;

// Barycentric coordinates of the hit point inside the triangle (weights of the second and third vertices)
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevelAS;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 ambientColor;   // rgb = Constant ambient light (used in the filters), w = Ambient occlusion radius
    uvec4 lightInfo;     // x = Emissive object count, y = Samples per pixel, z = Blue noise texture ID
} scene;

// Scene geometry buffer: Vertex attributes (float) and indices (uint16), read as 32-bit words
layout(std430, set = 0, binding = 3) readonly buffer SceneGeometryBuffer
{
    uint geometryWords[];
};

struct SceneGeometryInfo
{
    uint indexOffset;          // Byte offset of the first index
    uint indexCount;
    uint vertexCount;
    uint attributeCount;
    uint attributeOffsets[8];  // Byte offsets of the vertex attributes (attribute layout order)
};

layout(std430, set = 0, binding = 4) readonly buffer SceneGeometryInfoBuffer
{
    SceneGeometryInfo geometryInfos[];
};

struct SceneMaterial
{
    vec4 albedoColor;
    vec4 emissiveColor;
    float roughness;
    float metallic;
    float uvScale;
    float emissiveStrength;
    int albedoMap;
    int roughnessMap;
    int metallicMap;
    int normalMap;
};

layout(std430, set = 0, binding = 5) readonly buffer SceneMaterialBuffer
{
    SceneMaterial materials[];
};

layout(set = 0, binding = 6) uniform sampler2D uMaterialTextures[];

// Transform of an emissive object
struct EmissiveObject
{
    mat4 modelMatrix;
    mat4 normalMatrix;
    uvec4 objectInfo; // x = Object ID (geometry info and material index)
};

layout(std430, set = 0, binding = 7) readonly buffer FrameDataBuffer
{
    uvec4 frameInfo; // x = Frame number, y = Accumulated frame count in the history (0 = reset)
    EmissiveObject emissiveObjects[];
} frameData;

// Transforms of the objects in the previous frame (indexed by the object ID)
layout(std430, set = 0, binding = 10) readonly buffer ReprojectionDataBuffer
{
    mat4 previousViewProjection;
    vec4 previousCameraPosition;
    mat4 previousModelMatrices[];
} reprojection;

const uint kMaxSamplesPerPixel = 64;

// Surface types written into the G-buffer
const uint kSurfaceTypeLit = 1;
const uint kSurfaceTypeEmissive = 2;

// Shadow rays use the second miss shader and stop just before the sampled light point, so the light object itself
// doesn't block its own light
const uint kShadowMissIndex = 1;
const float kShadowRayEndScale = 0.999;

// Attribute layout of the scene: 0 = POSITION (vec3), 1 = TEXCOORD (vec2), 2 = NORMAL (vec3), 3 = TANGENT (vec4)
const uint kPositionAttributeIndex = 0;
const uint kTexCoordAttributeIndex = 1;
const uint kNormalAttributeIndex = 2;
const uint kTangentAttributeIndex = 3;
const uint kVec2Size = 8;
const uint kVec3Size = 12;
const uint kVec4Size = 16;
const uint kIndexSize = 2;

const float PI = 3.14159265;

uint readIndex(uint byteOffset)
{
    // Two 16-bit indices are packed in one 32-bit word (little endian)
    const uint word = geometryWords[byteOffset >> 2];
    return (byteOffset & 2u) != 0u ? (word >> 16) : (word & 0xFFFFu);
}

vec2 readVec2(uint byteOffset)
{
    const uint wordIndex = byteOffset >> 2;
    return vec2(uintBitsToFloat(geometryWords[wordIndex]), uintBitsToFloat(geometryWords[wordIndex + 1]));
}

vec3 readVec3(uint byteOffset)
{
    const uint wordIndex = byteOffset >> 2;
    return vec3(uintBitsToFloat(geometryWords[wordIndex]),
            uintBitsToFloat(geometryWords[wordIndex + 1]),
            uintBitsToFloat(geometryWords[wordIndex + 2]));
}

vec4 readVec4(uint byteOffset)
{
    const uint wordIndex = byteOffset >> 2;
    return vec4(uintBitsToFloat(geometryWords[wordIndex]),
            uintBitsToFloat(geometryWords[wordIndex + 1]),
            uintBitsToFloat(geometryWords[wordIndex + 2]),
            uintBitsToFloat(geometryWords[wordIndex + 3]));
}

// There are no derivatives in ray tracing shaders, so the textures are sampled from the base mip level
vec4 sampleTexture(int textureIndex, vec2 uv)
{
    return textureLod(uMaterialTextures[nonuniformEXT(textureIndex)], uv, 0.0);
}

// R2 low-discrepancy sequence (Roberts)
vec2 r2Sequence(uint sampleIndex)
{
    const uvec2 alpha = uvec2(3242174889u, 2447445414u); // 2^32 * (0.7548776662466927, 0.5698402909980532)
    const uvec2 value = uvec2(0x80000000u) + alpha * sampleIndex;
    return vec2(value >> 8) * (1.0 / 16777216.0);
}

// Blue noise value of the pixel (texture is tiled on the screen), shifted with the R2 sequence for every sample, so
// the samples of a pixel are well distributed in every frame and the error is spread as high frequency noise
vec2 sampleBlueNoise2D(uvec2 pixel, uint sampleIndex)
{
    const uint textureIndex = scene.lightInfo.z;
    const ivec2 texel = ivec2(pixel % uvec2(textureSize(uMaterialTextures[textureIndex], 0)));
    const vec2 blueNoise = texelFetch(uMaterialTextures[textureIndex], texel, 0).rg;
    return fract(blueNoise + r2Sequence(sampleIndex));
}

// Samples a point on the mesh of an emissive object, a triangle is selected uniformly by its index, then a point is
// selected uniformly on that triangle, returns false for a degenerate triangle, "pdfArea" is the probability density
// of the point with respect to the area: "1 / (triangle count * triangle area)"
bool sampleEmissiveObject(EmissiveObject emissiveObject, vec2 u, out vec3 lightPoint, out vec3 lightNormal,
                          out float pdfArea)
{
    const SceneGeometryInfo geometryInfo = geometryInfos[emissiveObject.objectInfo.x];
    const mat4 modelMatrix = emissiveObject.modelMatrix;
    const uint triangleCount = geometryInfo.indexCount / 3;

    // First random number selects the triangle, its fractional part is reused as a new random number in [0, 1)
    const float scaledU = u.x * float(triangleCount);
    const uint triangleIndex = min(uint(scaledU), triangleCount - 1);
    u.x = clamp(scaledU - float(triangleIndex), 0.0, 1.0);

    const uint firstIndexOffset = geometryInfo.indexOffset + triangleIndex * 3 * kIndexSize;
    const uint i0 = readIndex(firstIndexOffset);
    const uint i1 = readIndex(firstIndexOffset + kIndexSize);
    const uint i2 = readIndex(firstIndexOffset + 2 * kIndexSize);

    // Vertex positions in world space
    const uint positionOffset = geometryInfo.attributeOffsets[kPositionAttributeIndex];
    const vec3 p0 = (modelMatrix * vec4(readVec3(positionOffset + i0 * kVec3Size), 1.0)).xyz;
    const vec3 p1 = (modelMatrix * vec4(readVec3(positionOffset + i1 * kVec3Size), 1.0)).xyz;
    const vec3 p2 = (modelMatrix * vec4(readVec3(positionOffset + i2 * kVec3Size), 1.0)).xyz;

    const vec3 crossEdges = cross(p1 - p0, p2 - p0);
    const float doubleArea = length(crossEdges);
    if (doubleArea < 1e-8) {
        return false;
    }

    // Uniform point on the triangle (square root mapping of the random numbers to barycentric coordinates)
    const float sqrtU = sqrt(u.x);
    const vec3 barycentrics = vec3(1.0 - sqrtU, u.y * sqrtU, (1.0 - u.y) * sqrtU);
    lightPoint = p0 * barycentrics.x + p1 * barycentrics.y + p2 * barycentrics.z;

    // Geometric normal gives the cosine on the light, the vertex normals only decide which side emits (outer side of
    // the mesh), so the result doesn't depend on the winding order of the triangle
    const uint normalOffset = geometryInfo.attributeOffsets[kNormalAttributeIndex];
    const vec3 objectNormal = readVec3(normalOffset + i0 * kVec3Size) * barycentrics.x +
    readVec3(normalOffset + i1 * kVec3Size) * barycentrics.y +
    readVec3(normalOffset + i2 * kVec3Size) * barycentrics.z;
    const vec3 vertexNormal = mat3(emissiveObject.normalMatrix) * objectNormal;
    lightNormal = crossEdges / doubleArea;
    if (dot(lightNormal, vertexNormal) < 0.0) {
        lightNormal = -lightNormal;
    }

    pdfArea = 2.0 / (float(triangleCount) * doubleArea);
    return true;
}

// Moved the ray origin out of the surface along the geometric normal, so the shadow ray doesn't hit the surface it
// starts from (self-intersection), offset is done in integer space of the float, so it scales with the magnitude of
// the position
vec3 offsetRayOrigin(vec3 position, vec3 geometricNormal)
{
    const float kOrigin = 1.0 / 32.0;
    const float kFloatScale = 1.0 / 65536.0;
    const float kIntScale = 256.0;

    const ivec3 intOffset = ivec3(kIntScale * geometricNormal);
    const vec3 intOffsetPosition = vec3(
            intBitsToFloat(floatBitsToInt(position.x) + (position.x < 0.0 ? -intOffset.x : intOffset.x)),
            intBitsToFloat(floatBitsToInt(position.y) + (position.y < 0.0 ? -intOffset.y : intOffset.y)),
            intBitsToFloat(floatBitsToInt(position.z) + (position.z < 0.0 ? -intOffset.z : intOffset.z)));

    // Close to the origin, the integer offset is too small, so a small float offset is used
    return vec3(abs(position.x) < kOrigin ? position.x + kFloatScale * geometricNormal.x : intOffsetPosition.x,
                abs(position.y) < kOrigin ? position.y + kFloatScale * geometricNormal.y : intOffsetPosition.y,
                abs(position.z) < kOrigin ? position.z + kFloatScale * geometricNormal.z : intOffsetPosition.z);
}

// Traces a shadow ray from the surface to the sampled light point, returns true when nothing blocks the light
bool isLightPointVisible(vec3 shadowRayOrigin, vec3 lightPoint)
{
    const vec3 toLight = lightPoint - shadowRayOrigin;
    const float lightDistance = length(toLight);
    const uint shadowRayFlags = gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT | gl_RayFlagsOpaqueEXT;

    isShadowed = true;
    traceRayEXT(topLevelAS, shadowRayFlags, 0xFF, 0, 0, kShadowMissIndex, shadowRayOrigin, 0.0, toLight / lightDistance,
                lightDistance * kShadowRayEndScale, 1);

    return !isShadowed;
}

// Cosine weighted direction around the normal: Uniform point on the unit disk projected up to the hemisphere, so
// "pdf = cos(theta) / PI", the cosine of the ambient occlusion integral cancels out
vec3 sampleCosineHemisphere(vec3 normal, vec2 u)
{
    const float radius = sqrt(u.x);
    const float phi = 2.0 * PI * u.y;
    const vec3 localDirection = vec3(radius * cos(phi), radius * sin(phi), sqrt(max(1.0 - u.x, 0.0)));

    // Orthonormal basis around the normal without branches
    const float signZ = normal.z >= 0.0 ? 1.0 : -1.0;
    const float a = -1.0 / (signZ + normal.z);
    const float b = normal.x * normal.y * a;
    const vec3 tangent = vec3(1.0 + signZ * normal.x * normal.x * a, signZ * b, -signZ * normal.x);
    const vec3 bitangent = vec3(b, signZ + normal.y * normal.y * a, -normal.y);

    return normalize(tangent * localDirection.x + bitangent * localDirection.y + normal * localDirection.z);
}

// Traces an ambient occlusion ray, returns true when nothing is hit closer than the ambient occlusion radius, any hit
// is enough, so the ray is the same kind as a shadow ray (terminate on first hit, no closest hit shader)
bool isDirectionUnoccluded(vec3 rayOrigin, vec3 direction)
{
    const uint aoRayFlags = gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT | gl_RayFlagsOpaqueEXT;

    isShadowed = true;
    traceRayEXT(topLevelAS, aoRayFlags, 0xFF, 0, 0, kShadowMissIndex, rayOrigin, 0.0, direction, scene.ambientColor.w, 1);

    return !isShadowed;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = clamp(dot(N, H), 0.0, 1.0);
    float NdotH2 = NdotH * NdotH;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return a2 / max(denom, 1e-12);
}

float geometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    float denom = NdotV * (1.0 - k) + k;

    return NdotV / denom;
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggxV = geometrySchlickGGX(NdotV, roughness);
    float ggxL = geometrySchlickGGX(NdotL, roughness);

    return ggxV * ggxL;
}

// Cook-Torrance BRDF (diffuse + specular) for one light direction
vec3 cookTorrance(vec3 N, vec3 V, vec3 L, vec3 albedo, float roughness, float metallic)
{
    const vec3 H = normalize(L + V);
    const float NdotL = max(dot(N, L), 0.0);
    const float NdotV = max(dot(N, V), 0.0);

    // Calculate FDG equations
    const vec3 F0 = mix(vec3(0.04), albedo, metallic);
    const vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    const float D = distributionGGX(N, H, roughness);
    const float G = geometrySmith(N, V, L, roughness);

    // Specular calculation
    const vec3 specular = (D * G * F) / max(4.0 * NdotV * NdotL, 0.0001);

    // Energy conservation and diffuse calculation
    const vec3 kD = (1.0 - F) * (1.0 - metallic);
    return kD * albedo / PI + specular;
}

void main()
{
    // Object ID of the hit object (written into the instance custom index by the scene)
    const uint objectId = gl_InstanceCustomIndexEXT;
    const SceneGeometryInfo geometryInfo = geometryInfos[objectId];
    const SceneMaterial material = materials[objectId];

    // Hit point in object space doesn't change when the object moves, so the previous transform of the object gives
    // the position of the same point in the previous frame (same as the current position for the static objects)
    const vec3 objectHitPosition = gl_ObjectRayOriginEXT + gl_ObjectRayDirectionEXT * gl_HitTEXT;
    payload.previousPosition = (reprojection.previousModelMatrices[objectId] * vec4(objectHitPosition, 1.0)).xyz;

    // Emissive objects (area lights) only show their emitted radiance and are not lit (not filtered either)
    const vec3 emitted = material.emissiveColor.rgb * material.emissiveStrength;
    if (any(greaterThan(emitted, vec3(0.0)))) {
        const float emittedPeak = max(max(emitted.r, emitted.g), emitted.b);
        payload.radiance = emitted * (1.0 / emittedPeak);
        payload.hitDistance = gl_HitTEXT;
        payload.normal = -gl_WorldRayDirectionEXT;
        payload.surfaceType = kSurfaceTypeEmissive;
        payload.albedo = vec3(1.0);
        payload.ambientOcclusion = 1.0;
        return;
    }

    // Indices of the hit triangle (gl_PrimitiveID is the triangle index inside the mesh)
    const uint firstIndexOffset = geometryInfo.indexOffset + gl_PrimitiveID * 3 * kIndexSize;
    const uint i0 = readIndex(firstIndexOffset);
    const uint i1 = readIndex(firstIndexOffset + kIndexSize);
    const uint i2 = readIndex(firstIndexOffset + 2 * kIndexSize);
    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    // Geometric normal of the triangle in world space (facing the ray), it is used to offset the shadow ray origin
    const uint positionOffset = geometryInfo.attributeOffsets[kPositionAttributeIndex];
    const vec3 p0 = readVec3(positionOffset + i0 * kVec3Size);
    const vec3 p1 = readVec3(positionOffset + i1 * kVec3Size);
    const vec3 p2 = readVec3(positionOffset + i2 * kVec3Size);
    vec3 geometricNormal = normalize(cross(p1 - p0, p2 - p0) * mat3(gl_WorldToObjectEXT));
    if (dot(geometricNormal, gl_WorldRayDirectionEXT) > 0.0) {
        geometricNormal = -geometricNormal;
    }

    // Interpolate the vertex attributes of the triangle with the barycentric coordinates
    const uint normalOffset = geometryInfo.attributeOffsets[kNormalAttributeIndex];
    const vec3 objectNormal = readVec3(normalOffset + i0 * kVec3Size) * barycentrics.x +
                              readVec3(normalOffset + i1 * kVec3Size) * barycentrics.y +
                              readVec3(normalOffset + i2 * kVec3Size) * barycentrics.z;

    const uint tangentOffset = geometryInfo.attributeOffsets[kTangentAttributeIndex];
    const vec4 t0 = readVec4(tangentOffset + i0 * kVec4Size);
    const vec4 t1 = readVec4(tangentOffset + i1 * kVec4Size);
    const vec4 t2 = readVec4(tangentOffset + i2 * kVec4Size);
    const vec3 objectTangent = t0.xyz * barycentrics.x + t1.xyz * barycentrics.y + t2.xyz * barycentrics.z;
    const float bitangentSign = t0.w; // Handedness is same for all vertices of a triangle

    const uint texCoordOffset = geometryInfo.attributeOffsets[kTexCoordAttributeIndex];
    const vec2 texCoord = readVec2(texCoordOffset + i0 * kVec2Size) * barycentrics.x +
                          readVec2(texCoordOffset + i1 * kVec2Size) * barycentrics.y +
                          readVec2(texCoordOffset + i2 * kVec2Size) * barycentrics.z;
    const vec2 uv = texCoord * material.uvScale;

    // Transform of the instance comes from the TLAS: Normals are transformed with the inverse transpose of the object
    // to world matrix (vector * matrix multiplies with the transpose), tangents with the object to world matrix
    const vec3 vertexNormal = normalize(objectNormal * mat3(gl_WorldToObjectEXT));
    const vec3 V = -normalize(gl_WorldRayDirectionEXT);
    vec3 N = vertexNormal;

    // Normal mapping: Tangent space normal is transformed to world space with the TBN basis, tangent is
    // re-orthogonalized against the interpolated normal (Gram-Schmidt) and bitangent is built from the handedness sign
    const vec3 worldTangent = mat3(gl_ObjectToWorldEXT) * objectTangent;
    const bool hasValidTangent = dot(worldTangent, worldTangent) > 1e-8; // Also false for NaN tangents
    if (material.normalMap >= 0 && hasValidTangent) {
        const vec3 T = normalize(worldTangent - vertexNormal * dot(vertexNormal, worldTangent));
        const vec3 B = cross(vertexNormal, T) * bitangentSign;
        const mat3 TBN = mat3(T, B, vertexNormal);

        const vec3 tangentSpaceNormal = sampleTexture(material.normalMap, uv).rgb * 2.0 - 1.0;
        N = normalize(TBN * tangentSpaceNormal);
    }

    // Face culling is disabled for the instances, so back faces are shaded with the flipped normal
    if (dot(vertexNormal, V) < 0.0) {
        N = -N;
    }

    // Get material values of the object
    vec3 albedo = material.albedoColor.rgb;
    if (material.albedoMap >= 0) {
        albedo *= sampleTexture(material.albedoMap, uv).rgb;
    }

    float roughness = material.roughness;
    float metallic = material.metallic;
    if (material.roughnessMap >= 0) {
        roughness = sampleTexture(material.roughnessMap, uv).r;
    }
    if (material.metallicMap >= 0) {
        metallic = sampleTexture(material.metallicMap, uv).r;
    }
    roughness = clamp(roughness, 0.04, 1.0);

    // Estimate the light of every emissive object with Monte Carlo integration over its surface
    const vec3 hitPosition = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    const vec3 shadowRayOrigin = offsetRayOrigin(hitPosition, geometricNormal);
    const uvec2 pixel = gl_LaunchIDEXT.xy;
    const uint emissiveObjectCount = scene.lightInfo.x;
    const uint samplesPerPixel = scene.lightInfo.y;
    vec3 Lo = vec3(0.0);
    for (uint emissiveIndex = 0; emissiveIndex < emissiveObjectCount; ++emissiveIndex) {
        const EmissiveObject emissiveObject = frameData.emissiveObjects[emissiveIndex];
        const SceneMaterial emissiveMaterial = materials[emissiveObject.objectInfo.x];
        const vec3 emittedRadiance = emissiveMaterial.emissiveColor.rgb * emissiveMaterial.emissiveStrength;

        vec3 lightSum = vec3(0.0);
        for (uint sampleIndex = 0; sampleIndex < samplesPerPixel; ++sampleIndex) {
            // Every frame, light and sample uses a different index of the sequence, so the accumulated frames add new
            // sample points instead of repeating the same ones
            const uint sequenceIndex = frameData.frameInfo.x * samplesPerPixel + sampleIndex;
            const vec2 u = sampleBlueNoise2D(pixel + emissiveIndex * uvec2(73, 37), sequenceIndex);

            vec3 lightPoint;
            vec3 lightNormal;
            float pdfArea;
            if (!sampleEmissiveObject(emissiveObject, u, lightPoint, lightNormal, pdfArea)) {
                continue;
            }

            const vec3 toLight = lightPoint - hitPosition;
            const float distanceSquared = dot(toLight, toLight);
            const vec3 L = toLight * inversesqrt(distanceSquared);

            // Point must be in front of the surface (shading and geometric normal) and its triangle must face the
            // surface, shadow ray is traced only for the samples that can contribute
            const float NdotL = dot(N, L);
            const float cosLight = dot(lightNormal, -L);
            if (NdotL <= 0.0 || cosLight <= 0.0 || dot(geometricNormal, L) <= 0.0) {
                continue;
            }
            if (!isLightPointVisible(shadowRayOrigin, lightPoint)) {
                continue;
            }

            // Area density is converted to solid angle density with "distance^2 / cos(light)"
            const float geometryTerm = NdotL * cosLight / (distanceSquared * pdfArea);
            lightSum += cookTorrance(N, V, L, albedo, roughness, metallic) * emittedRadiance * geometryTerm;
        }
        Lo += lightSum / float(max(samplesPerPixel, 1u));
    }

    // Ambient occlusion: Cosine weighted directions around the normal facing the camera, the fraction of the directions
    // without an occluder closer than the radius, "AO = 1/N * sum(visibility)" (cosine is in the pdf)
    const vec3 facingNormal = dot(vertexNormal, V) < 0.0 ? -vertexNormal : vertexNormal;
    float unoccludedSum = 0.0;
    for (uint sampleIndex = 0; sampleIndex < samplesPerPixel; ++sampleIndex) {
        // Pixel offset gives different random numbers than the light samples
        const uint sequenceIndex = frameData.frameInfo.x * samplesPerPixel + sampleIndex;
        const vec2 u = sampleBlueNoise2D(pixel + uvec2(41, 89), sequenceIndex);
        const vec3 direction = sampleCosineHemisphere(facingNormal, u);

        // Directions below the triangle (possible with an interpolated normal) are counted as occluded
        if (dot(direction, geometricNormal) > 0.0 && isDirectionUnoccluded(shadowRayOrigin, direction)) {
            unoccludedSum += 1.0;
        }
    }

    // Ambient light is not added here: The filters multiply it with the filtered ambient occlusion
    payload.radiance = Lo;
    payload.hitDistance = gl_HitTEXT;
    payload.normal = facingNormal; // Normal facing the camera
    payload.surfaceType = kSurfaceTypeLit;
    payload.albedo = albedo;
    payload.ambientOcclusion = unoccludedSum / float(max(samplesPerPixel, 1u));
}
