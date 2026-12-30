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
    vec3 radiance;      // Linear HDR radiance (tone mapping is done in the present pass)
    float hitDistance;  // Distance from the camera to the hit point
    vec3 normal;        // World space normal of the hit point
    uint surfaceType;   // 0 = Background, 1 = Lit surface, 2 = Emissive surface
    vec3 albedo;        // Base color of the hit point
};

layout(location = 0) rayPayloadInEXT PrimaryPayload payload;

layout(location = 1) rayPayloadEXT bool isShadowed;

// Barycentric coordinates of the hit point inside the triangle (weights of the second and third vertices)
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevelAS;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 ambientColor;   // rgb = Constant ambient light, w = Emissive scale
    uvec4 lightInfo;     // x = Emitter count, y = Samples per pixel, z = Blue noise texture ID
} scene;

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
    float emissiveStrength;   // Emitted radiance = emissiveColor.rgb * emissiveStrength * emissiveMap
    int albedoMap;
    int roughnessMap;
    int metallicMap;
    int metallicRoughnessMap; // glTF: G = Roughness, B = Metallic
    int normalMap;
    int emissiveMap;
};

layout(std430, set = 0, binding = 5) readonly buffer SceneMaterialBuffer
{
    SceneMaterial materials[];
};

layout(set = 0, binding = 6) uniform sampler2D uMaterialTextures[];

layout(std430, set = 0, binding = 7) readonly buffer FrameDataBuffer
{
    uvec4 frameInfo; // x = Frame number, y = Accumulated frame count in the history
} frameData;

struct SceneTransform
{
    mat4 model;
    mat4 normalMatrix;
};

layout(std430, set = 0, binding = 10) readonly buffer SceneTransformBuffer
{
    SceneTransform transforms[];
};

// Emitters found by the flux pass
struct Emitter
{
    uint objectId;      // Geometry info, transform and material index
    uint aliasOffset;   // First alias table entry of its triangles
    uint triangleCount; // All triangles of the mesh (zero flux ones too)
    uint alias;         // Light alias table: Light taken when this entry is not kept
    float threshold;    // Light alias table: Probability of keeping this entry
    float probability;  // Selection probability of this light (flux / total flux of all lights)
    float _padding[2];
};

layout(std430, set = 0, binding = 11) readonly buffer EmitterBuffer
{
    Emitter emitters[];
};

struct AliasEntry
{
    float threshold;   // Probability of keeping this entry
    uint alias;        // Triangle taken otherwise
    float probability; // Selection probability of this triangle (flux / total flux of the emitter)
    float _padding;
};

layout(std430, set = 0, binding = 12) readonly buffer AliasTableBuffer
{
    AliasEntry aliasEntries[];
};

const uint kMaxSamplesPerPixel = 64;

// Surface types written into the G-buffer
const uint kSurfaceTypeLit = 1;
const uint kSurfaceTypeEmissive = 2;

// Shadow rays use the second miss shader and stop just before the sampled light point, so the emitter itself doesn't
// block its own light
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

// R3 low-discrepancy sequence (Roberts)
vec3 r3Sequence(uint sampleIndex)
{
    const uvec3 alpha = uvec3(3518319155u, 2882110345u, 2360945575u);
    const uvec3 value = uvec3(0x80000000u) + alpha * sampleIndex;
    return vec3(value >> 8) * (1.0 / 16777216.0);
}

// x = Light selection, yz = Point on the light
vec3 sampleBlueNoise3D(uvec2 pixel, uint sampleIndex)
{
    const uint textureIndex = scene.lightInfo.z;
    const uvec2 size = uvec2(textureSize(uMaterialTextures[textureIndex], 0));
    const float lightNoise = texelFetch(uMaterialTextures[textureIndex], ivec2((pixel + uvec2(61, 29)) % size), 0).r;
    const vec2 pointNoise = texelFetch(uMaterialTextures[textureIndex], ivec2(pixel % size), 0).rg;
    return fract(vec3(lightNoise, pointNoise) + r3Sequence(sampleIndex));
}

// Emitted radiance of a material at a texture coordinate, without the emissive scale of the scene, this is also the
// color the camera sees on an emissive surface, the light estimation multiplies it with the emissive scale
vec3 emissionAt(SceneMaterial material, vec2 uv)
{
    const vec3 emission = material.emissiveColor.rgb * material.emissiveStrength;
    return material.emissiveMap >= 0 ? emission * sampleTexture(material.emissiveMap, uv).rgb : emission;
}

// Selects an entry with an alias table: A random entry is taken, then kept with its threshold or replaced with its
// alias, "u" is rescaled to a new random number in [0, 1)
uint selectAliasEntry(float threshold, uint alias, uint entryIndex, float v, inout float u)
{
    if (v < threshold) {
        u = v / threshold;
        return entryIndex;
    }
    u = (v - threshold) / (1.0 - threshold);
    return alias;
}

// Selects a light with the alias table of the lights, so a light with more flux is selected more often
uint selectLight(uint emitterCount, float u, out float probability)
{
    const float scaledU = u * float(emitterCount);
    const uint entryIndex = min(uint(scaledU), emitterCount - 1);
    const Emitter entry = emitters[entryIndex];

    // Rescaled random number is not needed, the triangle and the point use their own random numbers
    float unusedU = 0.0;
    const uint emitterIndex = selectAliasEntry(entry.threshold, entry.alias, entryIndex, scaledU - entryIndex, unusedU);

    probability = emitters[emitterIndex].probability;
    return emitterIndex;
}

// Selects a triangle of the emitter with the alias table of its triangles, "u" is reused for the point on the triangle
uint selectTriangle(Emitter emitter, inout float u, out float probability)
{
    const float scaledU = u * float(emitter.triangleCount);
    const uint entryIndex = min(uint(scaledU), emitter.triangleCount - 1);
    const AliasEntry entry = aliasEntries[emitter.aliasOffset + entryIndex];

    const uint triangleIndex = selectAliasEntry(entry.threshold, entry.alias, entryIndex, scaledU - entryIndex, u);
    u = clamp(u, 0.0, 0.99999994);

    probability = aliasEntries[emitter.aliasOffset + triangleIndex].probability;
    return triangleIndex;
}

// Samples a point on a triangle of the emitter, triangle is selected by its flux and the point is uniform on the
// triangle, returns false when the sample can't contribute
bool sampleEmitterTriangle(Emitter emitter, SceneMaterial material, vec2 u, out vec3 lightPoint, out vec3 lightNormal,
        out float pdfArea, out vec3 radiance)
{
    const SceneGeometryInfo geometryInfo = geometryInfos[emitter.objectId];
    const SceneTransform transform = transforms[emitter.objectId];

    float triangleProbability;
    const uint triangleIndex = selectTriangle(emitter, u.x, triangleProbability);
    if (triangleProbability <= 0.0) {
        return false;
    }

    const uint firstIndexOffset = geometryInfo.indexOffset + triangleIndex * 3 * kIndexSize;
    const uint i0 = readIndex(firstIndexOffset);
    const uint i1 = readIndex(firstIndexOffset + kIndexSize);
    const uint i2 = readIndex(firstIndexOffset + 2 * kIndexSize);

    // Vertex positions in world space
    const uint positionOffset = geometryInfo.attributeOffsets[kPositionAttributeIndex];
    const vec3 p0 = (transform.model * vec4(readVec3(positionOffset + i0 * kVec3Size), 1.0)).xyz;
    const vec3 p1 = (transform.model * vec4(readVec3(positionOffset + i1 * kVec3Size), 1.0)).xyz;
    const vec3 p2 = (transform.model * vec4(readVec3(positionOffset + i2 * kVec3Size), 1.0)).xyz;

    const vec3 crossEdges = cross(p1 - p0, p2 - p0);
    const float doubleArea = length(crossEdges);
    if (doubleArea < 1e-10) {
        return false;
    }

    // Uniform point on the triangle (square root mapping of the random numbers to barycentric coordinates)
    const float sqrtU = sqrt(u.x);
    const vec3 barycentrics = vec3(1.0 - sqrtU, u.y * sqrtU, (1.0 - u.y) * sqrtU);
    lightPoint = p0 * barycentrics.x + p1 * barycentrics.y + p2 * barycentrics.z;

    // Emitted radiance comes from the emissive texture at the sampled point
    const uint texCoordOffset = geometryInfo.attributeOffsets[kTexCoordAttributeIndex];
    const vec2 uv = (readVec2(texCoordOffset + i0 * kVec2Size) * barycentrics.x +
    readVec2(texCoordOffset + i1 * kVec2Size) * barycentrics.y +
    readVec2(texCoordOffset + i2 * kVec2Size) * barycentrics.z) *
    material.uvScale;
    radiance = emissionAt(material, uv) * scene.ambientColor.w;
    if (all(equal(radiance, vec3(0.0)))) {
        return false;
    }

    // Geometric normal gives the cosine on the light, the vertex normals only decide which side emits
    const uint normalOffset = geometryInfo.attributeOffsets[kNormalAttributeIndex];
    const vec3 objectNormal = readVec3(normalOffset + i0 * kVec3Size) * barycentrics.x +
    readVec3(normalOffset + i1 * kVec3Size) * barycentrics.y +
    readVec3(normalOffset + i2 * kVec3Size) * barycentrics.z;
    lightNormal = crossEdges / doubleArea;
    if (dot(lightNormal, mat3(transform.normalMatrix) * objectNormal) < 0.0) {
        lightNormal = -lightNormal;
    }

    pdfArea = triangleProbability * 2.0 / doubleArea;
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

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return a2 / max(denom, 0.0000001);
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

    // Transform of the instance comes from the TLAS: normals are transformed with the inverse transpose of the object
    // to world matrix (vector * matrix multiplies with the transpose), tangents with the object to world matrix
    const vec3 vertexNormal = normalize(objectNormal * mat3(gl_WorldToObjectEXT));
    const vec3 V = -normalize(gl_WorldRayDirectionEXT);
    vec3 N = vertexNormal;

    // Normal mapping: tangent space normal is transformed to world space with the TBN basis. Tangent is
    // re-orthogonalized against the interpolated normal (Gram-Schmidt) and bitangent is built from the handedness sign.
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

    // Get material values of the object (textures replace the constant values)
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
    if (material.metallicRoughnessMap >= 0) {
        const vec4 metallicRoughness = sampleTexture(material.metallicRoughnessMap, uv);
        roughness = metallicRoughness.g;
        metallic = metallicRoughness.b;
    }
    roughness = clamp(roughness, 0.04, 1.0);

    // Every sample selects one light by its flux, then a triangle of the light by its flux and a point on the triangle,
    // so the cost doesn't grow with the light count. Probabilities of the selections are multiplied into the density:
    // Lo = 1/N * sum(brdf * emitted radiance * visibility * cos(surface) * cos(light) / (distance^2 * pdfArea))
    const vec3 hitPosition = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    const vec3 shadowRayOrigin = offsetRayOrigin(hitPosition, geometricNormal);
    const uvec2 pixel = gl_LaunchIDEXT.xy;
    const uint emitterCount = scene.lightInfo.x;
    const uint samplesPerPixel = scene.lightInfo.y;
    vec3 Lo = vec3(0.0);
    for (uint sampleIndex = 0; sampleIndex < samplesPerPixel && emitterCount > 0; ++sampleIndex) {
        // Every frame and sample uses a different index of the sequence, so the accumulated frames add new sample
        // points instead of repeating the same ones, light selection uses its own blue noise value (shifted texel), so
        // the random numbers of the point are not shared with it
        const uint sequenceIndex = frameData.frameInfo.x * samplesPerPixel + sampleIndex;
        const vec3 xi = sampleBlueNoise3D(pixel, sequenceIndex);
        const float lightU = xi.x;
        const vec2 u = xi.yz;

        float lightProbability;
        const Emitter emitter = emitters[selectLight(emitterCount, lightU, lightProbability)];
        if (lightProbability <= 0.0) {
            continue;
        }

        vec3 lightPoint;
        vec3 lightNormal;
        float pdfArea;
        vec3 radiance;
        if (!sampleEmitterTriangle(emitter, materials[emitter.objectId], u, lightPoint, lightNormal, pdfArea,
                radiance)) {
            continue;
        }
        pdfArea *= lightProbability;

        const vec3 toLight = lightPoint - hitPosition;
        const float distanceSquared = dot(toLight, toLight);
        const vec3 L = toLight * inversesqrt(distanceSquared);

        // Point must be in front of the surface and the emitter must face the surface, shadow ray is traced only for
        // the samples that can contribute
        const float NdotL = dot(N, L);
        const float cosLight = dot(lightNormal, -L);
        if (NdotL <= 0.0 || cosLight <= 0.0 || dot(geometricNormal, L) <= 0.0) {
            continue;
        }
        if (!isLightPointVisible(shadowRayOrigin, lightPoint)) {
            continue;
        }

        // Area density is converted to solid angle density with distance^2 / cos(light)
        const float geometryTerm = NdotL * cosLight / (distanceSquared * pdfArea);
        Lo += cookTorrance(N, V, L, albedo, roughness, metallic) * radiance * geometryTerm;
    }
    Lo /= float(max(samplesPerPixel, 1u));

    // Constant ambient term, emissive surfaces also show their emission and are not filtered
    const vec3 emission = emissionAt(material, uv) * scene.ambientColor.w;
    const vec3 visibleEmission = emission / max(max(emission.r, max(emission.g, emission.b)), 1.0);
    const bool isEmissive = any(greaterThan(visibleEmission, vec3(0.0)));
    payload.radiance = Lo + albedo * scene.ambientColor.rgb + visibleEmission;
    payload.hitDistance = gl_HitTEXT;
    payload.normal = dot(vertexNormal, V) < 0.0 ? -vertexNormal : vertexNormal;
    payload.surfaceType = isEmissive ? kSurfaceTypeEmissive : kSurfaceTypeLit;
    payload.albedo = albedo;
}
