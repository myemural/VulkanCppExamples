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

// Shadow ray payload: Shadow miss shader sets it to false when nothing is hit
layout(location = 1) rayPayloadEXT bool isShadowed;

// Barycentric coordinates of the hit point inside the triangle (weights of the second and third vertices)
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevelAS;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 ambientColor;   // rgb = Constant ambient light
    uvec4 lightInfo;     // x = Samples per pixel, y = Blue noise texture ID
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
    float roughness;
    float metallic;
    float uvScale;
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
    uvec4 frameInfo;     // x = Frame number, y = Accumulated frame count in the history (0 = reset)
    vec4 sunDirection;   // xyz = Direction towards the sun center, w = Cosine of the angular radius of the sun
    vec4 sunIrradiance;  // rgb = Irradiance of the sun on a surface facing it (doesn't depend on its angular size)
} frameData;

const uint kMaxSamplesPerPixel = 64;

// Surface types written into the G-buffer
const uint kSurfaceTypeLit = 1;

// Shadow rays use the second miss shader, the sun is infinitely far away
const uint kShadowMissIndex = 1;
const float kShadowRayTMax = 10000.0;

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

// Samples a direction uniformly inside the cone around the sun direction, cosine of the angle to the center is
// uniform in [cosThetaMax, 1], so the directions are uniform over the solid angle of the sun disk:
// "pdf = 1 / (2 * PI * (1 - cosThetaMax))", angular radius 0 (cosThetaMax = 1) gives the sun direction itself
vec3 sampleSunDirection(vec3 sunDirection, float cosThetaMax, vec2 u)
{
    const float cosTheta = 1.0 - u.x * (1.0 - cosThetaMax);
    const float sinTheta = sqrt(max(1.0 - cosTheta * cosTheta, 0.0));
    const float phi = 2.0 * PI * u.y;

    // Orthonormal basis around the sun direction
    const vec3 helper = abs(sunDirection.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    const vec3 tangent = normalize(cross(helper, sunDirection));
    const vec3 bitangent = cross(sunDirection, tangent);

    return normalize(tangent * (cos(phi) * sinTheta) + bitangent * (sin(phi) * sinTheta) + sunDirection * cosTheta);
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

// Traces a shadow ray towards the sun, returns true when nothing blocks the sun in that direction
bool isSunVisible(vec3 shadowRayOrigin, vec3 direction)
{
    const uint shadowRayFlags = gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT | gl_RayFlagsOpaqueEXT;

    isShadowed = true;
    traceRayEXT(topLevelAS, shadowRayFlags, 0xFF, 0, 0, kShadowMissIndex, shadowRayOrigin, 0.0, direction, kShadowRayTMax, 1);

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

    // Estimate the sun light with Monte Carlo integration over the sun disk
    // Changing the angular size of the sun only changes the softness of the shadows, not the brightness
    const vec3 hitPosition = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    const vec3 shadowRayOrigin = offsetRayOrigin(hitPosition, geometricNormal);
    const uvec2 pixel = gl_LaunchIDEXT.xy;
    const uint samplesPerPixel = scene.lightInfo.x;
    const vec3 sunDirection = frameData.sunDirection.xyz;
    const float cosThetaMax = frameData.sunDirection.w;
    const vec3 sunIrradiance = frameData.sunIrradiance.rgb;

    vec3 sunSum = vec3(0.0);
    for (uint sampleIndex = 0; sampleIndex < samplesPerPixel; ++sampleIndex) {
        // Every frame and sample uses a different index of the sequence, so the accumulated frames add new
        // directions
        const uint sequenceIndex = frameData.frameInfo.x * kMaxSamplesPerPixel + sampleIndex;
        const vec3 L = sampleSunDirection(sunDirection, cosThetaMax, sampleBlueNoise2D(pixel, sequenceIndex));

        // Direction must be in front of the surface (shading and geometric normal), shadow ray is traced only for the
        // samples that can contribute
        const float NdotL = dot(N, L);
        if (NdotL <= 0.0 || dot(geometricNormal, L) <= 0.0) {
            continue;
        }
        if (!isSunVisible(shadowRayOrigin, L)) {
            continue;
        }

        sunSum += cookTorrance(N, V, L, albedo, roughness, metallic) * sunIrradiance * NdotL;
    }
    const vec3 Lo = sunSum / float(max(samplesPerPixel, 1u));

    // Constant ambient term for the light of the sky
    payload.radiance = Lo + albedo * scene.ambientColor.rgb;
    payload.hitDistance = gl_HitTEXT;
    payload.normal = dot(vertexNormal, V) < 0.0 ? -vertexNormal : vertexNormal; // Normal facing the camera
    payload.surfaceType = kSurfaceTypeLit;
    payload.albedo = albedo;
}
