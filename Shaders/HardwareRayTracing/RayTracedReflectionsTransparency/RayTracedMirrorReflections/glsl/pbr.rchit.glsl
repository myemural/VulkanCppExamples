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

// Reflection ray payload
struct ReflectionPayload
{
    vec3 radiance;      // Light leaving the hit point towards the ray (without its reflection)
    float hitDistance;  // Distance from the ray origin to the hit point (0 = miss)
    vec3 normal;        // World space normal of the hit point (facing the ray)
    uint surfaceType;   // 0 = Background, 1 = Lit surface, 2 = Mirror surface
    vec3 albedo;        // Base color of the hit point
    vec3 reflectance;   // Fresnel reflectance of the mirror (0 = path ends here)
    vec3 nextOrigin;    // Origin of the reflected ray (moved out of the surface)
    vec3 nextDirection; // Direction of the reflected ray
};

layout(location = 0) rayPayloadInEXT ReflectionPayload payload;

// Barycentric coordinates of the hit point inside the triangle (weights of the second and third vertices)
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 lightDirection;  // xyz = Direction towards the directional light
    vec4 lightIrradiance; // rgb = Irradiance of the light on a surface facing it
    vec4 ambientColor;    // rgb = Constant ambient light
    uvec4 renderInfo;     // x = Samples per pixel, y = Blue noise texture ID, z = Bounce count, w = HDR texture ID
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

// Surface types written into the G-buffer
const uint kSurfaceTypeLit = 1;
const uint kSurfaceTypeMirror = 2;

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

    // Normals are transformed with the inverse transpose of the object to world matrix of the TLAS instance
    const vec3 rayDirection = normalize(gl_WorldRayDirectionEXT);
    const vec3 V = -rayDirection;
    const vec3 vertexNormal = normalize(objectNormal * mat3(gl_WorldToObjectEXT));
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

    const vec3 hitPosition = gl_WorldRayOriginEXT + rayDirection * gl_HitTEXT;

    payload.hitDistance = gl_HitTEXT;
    payload.normal = N;
    payload.albedo = albedo;

    // Mirror (metallic = 1, roughness is not used): It doesn't reflect the light itself, it returns the reflected ray
    // and its Fresnel reflectance, albedo is the reflectance at normal incidence (F0) of the metal
    if (metallic >= 1.0) {
        vec3 reflectedDirection = reflect(rayDirection, N);

        // Interpolated normal may turn the reflection below the triangle at the silhouettes, then the geometric normal
        // is used, so the ray doesn't go into the surface
        if (dot(reflectedDirection, geometricNormal) <= 0.0) {
            reflectedDirection = reflect(rayDirection, geometricNormal);
        }

        payload.radiance = vec3(0.0);
        payload.surfaceType = kSurfaceTypeMirror;
        payload.reflectance = fresnelSchlick(max(dot(N, V), 0.0), albedo);
        payload.nextOrigin = offsetRayOrigin(hitPosition, geometricNormal);
        payload.nextDirection = reflectedDirection;
        return;
    }

    // Diffuse surface: Directional light without shadow and a constant ambient term, the path ends here
    const vec3 L = normalize(scene.lightDirection.xyz);
    const float NdotL = max(dot(N, L), 0.0);
    const vec3 Lo = cookTorrance(N, V, L, albedo, roughness, material.metallic) * scene.lightIrradiance.rgb * NdotL;

    payload.radiance = Lo + albedo * scene.ambientColor.rgb;
    payload.surfaceType = kSurfaceTypeLit;
    payload.reflectance = vec3(0.0);
}
