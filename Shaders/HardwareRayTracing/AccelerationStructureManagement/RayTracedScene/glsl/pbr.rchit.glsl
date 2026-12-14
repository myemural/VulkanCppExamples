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

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

// Barycentric coordinates of the hit point inside the triangle (weights of the second and third vertices)
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 lightDirection; // xyz = Direction towards the light, w = Ambient intensity
    vec4 lightColor;     // rgb = Light color, w = Light intensity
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

struct SceneTransform
{
    mat4 model;
    mat4 normalMatrix;
};

layout(std430, set = 0, binding = 5) readonly buffer SceneTransformBuffer
{
    SceneTransform transforms[];
};

struct SceneMaterial
{
    vec4 albedoColor;
    float roughness;
    float metallic;
    int albedoMap;
    int roughnessMap;
    int metallicMap;
};

layout(std430, set = 0, binding = 6) readonly buffer SceneMaterialBuffer
{
    SceneMaterial materials[];
};

layout(set = 0, binding = 7) uniform sampler2D uMaterialTextures[];

// Attribute layout of the scene: 0 = POSITION (vec3), 1 = TEXCOORD (vec2), 2 = NORMAL (vec3)
const uint kUvAttributeIndex = 1;
const uint kNormalAttributeIndex = 2;
const uint kVec2Size = 8;
const uint kVec3Size = 12;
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
    return vec3(uintBitsToFloat(geometryWords[wordIndex]), uintBitsToFloat(geometryWords[wordIndex + 1]),
                uintBitsToFloat(geometryWords[wordIndex + 2]));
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

void main()
{
    // Object ID of the hit object (written into the instance custom index by the scene)
    const uint objectId = gl_InstanceCustomIndexEXT;
    const SceneGeometryInfo geometryInfo = geometryInfos[objectId];

    // Indices of the hit triangle (gl_PrimitiveID is the triangle index inside the mesh)
    const uint firstIndexOffset = geometryInfo.indexOffset + gl_PrimitiveID * 3 * kIndexSize;
    const uint i0 = readIndex(firstIndexOffset);
    const uint i1 = readIndex(firstIndexOffset + kIndexSize);
    const uint i2 = readIndex(firstIndexOffset + 2 * kIndexSize);

    // Calculate the barycentric coordinates
    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    // Interpolate the object space normal with the barycentric coordinates
    const uint normalOffset = geometryInfo.attributeOffsets[kNormalAttributeIndex];
    const vec3 n0 = readVec3(normalOffset + i0 * kVec3Size);
    const vec3 n1 = readVec3(normalOffset + i1 * kVec3Size);
    const vec3 n2 = readVec3(normalOffset + i2 * kVec3Size);
    const vec3 objectNormal = n0 * barycentrics.x + n1 * barycentrics.y + n2 * barycentrics.z;

    // Interpolate the UV with the barycentric coordinates
    const uint uvOffset = geometryInfo.attributeOffsets[kUvAttributeIndex];
    const vec2 uv0 = readVec2(uvOffset + i0 * kVec2Size);
    const vec2 uv1 = readVec2(uvOffset + i1 * kVec2Size);
    const vec2 uv2 = readVec2(uvOffset + i2 * kVec2Size);
    const vec2 uv = uv0 * barycentrics.x + uv1 * barycentrics.y + uv2 * barycentrics.z;

    // Transform the normal to world space with the normal matrix of the scene transform buffer
    vec3 N = normalize(mat3(transforms[objectId].normalMatrix) * objectNormal);
    const vec3 V = -normalize(gl_WorldRayDirectionEXT);

    // Face culling is disabled for the instances, so back faces are shaded with the flipped normal
    if (dot(N, V) < 0.0) {
        N = -N;
    }

    const vec3 L = normalize(scene.lightDirection.xyz);
    const vec3 H = normalize(L + V);

    // Get material values of the object
    const SceneMaterial material = materials[objectId];

    vec3 albedo = material.albedoColor.rgb;
    if (material.albedoMap != -1) {
        albedo = textureLod(uMaterialTextures[nonuniformEXT(material.albedoMap)], uv, 0.0).rgb;
    }

    float roughness = material.roughness;
    if (material.roughnessMap != -1) {
        roughness = textureLod(uMaterialTextures[nonuniformEXT(material.roughnessMap)], uv, 0.0).r;
    }
    roughness = clamp(roughness, 0.04, 1.0);

    float metallic = material.metallic;
    if (material.metallicMap != -1) {
        metallic = textureLod(uMaterialTextures[nonuniformEXT(material.metallicMap)], uv, 0.0).r;
    }

    const vec3 radiance = scene.lightColor.rgb * scene.lightColor.w;

    // Calculate required dot products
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
    const vec3 diffuseBrdf = kD * albedo / PI;

    // Outgoing light (direct light without shadows and a constant ambient term)
    const vec3 Lo = (diffuseBrdf + specular) * radiance * NdotL;
    const vec3 ambient = albedo * scene.lightDirection.w;
    const vec3 color = Lo + ambient;

    // Apply simple reinhard tone mapping for HDR to LDR
    payloadColor = color / (color + vec3(1.0));
}
