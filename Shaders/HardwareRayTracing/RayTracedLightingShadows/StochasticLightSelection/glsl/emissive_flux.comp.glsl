#version 450
#extension GL_EXT_nonuniform_qualifier : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, set = 0, binding = 0) readonly buffer SceneGeometryBuffer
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

layout(std430, set = 0, binding = 1) readonly buffer SceneGeometryInfoBuffer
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

layout(std430, set = 0, binding = 2) readonly buffer SceneMaterialBuffer
{
    SceneMaterial materials[];
};

struct SceneTransform
{
    mat4 model;
    mat4 normalMatrix;
};

layout(std430, set = 0, binding = 3) readonly buffer SceneTransformBuffer
{
    SceneTransform transforms[];
};

layout(set = 0, binding = 4) uniform sampler2D sceneTextures[];

// Flux of every triangle of every renderable object (each object has a range)
layout(std430, set = 0, binding = 5) writeonly buffer TriangleFluxBuffer
{
    float triangleFluxes[];
};

layout(push_constant) uniform FluxPushConstants
{
    uint objectId;
    uint outputOffset; // First triangle of the object in the flux buffer
    uint triangleCount;
} object;

// Attribute layout of the scene: 0 = POSITION (vec3), 1 = TEXCOORD (vec2), 2 = NORMAL (vec3), 3 = TANGENT (vec4)
const uint kPositionAttributeIndex = 0;
const uint kTexCoordAttributeIndex = 1;
const uint kVec2Size = 8;
const uint kVec3Size = 12;
const uint kIndexSize = 2;

// Texture is sampled on a 4 x 4 grid of points on the triangle
const uint kGridSize = 4;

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

float luminance(vec3 color)
{
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

void main()
{
    const uint triangleIndex = gl_GlobalInvocationID.x;
    if (triangleIndex >= object.triangleCount) {
        return;
    }

    const SceneMaterial material = materials[object.objectId];
    const vec3 emission = material.emissiveColor.rgb * material.emissiveStrength;
    if (luminance(emission) <= 0.0) {
        triangleFluxes[object.outputOffset + triangleIndex] = 0.0;
        return;
    }

    const SceneGeometryInfo geometryInfo = geometryInfos[object.objectId];
    const mat4 model = transforms[object.objectId].model;
    const uint firstIndexOffset = geometryInfo.indexOffset + triangleIndex * 3 * kIndexSize;
    const uint i0 = readIndex(firstIndexOffset);
    const uint i1 = readIndex(firstIndexOffset + kIndexSize);
    const uint i2 = readIndex(firstIndexOffset + 2 * kIndexSize);

    // Area in world space
    const uint positionOffset = geometryInfo.attributeOffsets[kPositionAttributeIndex];
    const vec3 p0 = (model * vec4(readVec3(positionOffset + i0 * kVec3Size), 1.0)).xyz;
    const vec3 p1 = (model * vec4(readVec3(positionOffset + i1 * kVec3Size), 1.0)).xyz;
    const vec3 p2 = (model * vec4(readVec3(positionOffset + i2 * kVec3Size), 1.0)).xyz;
    const float area = 0.5 * length(cross(p1 - p0, p2 - p0));

    // Average emissive texture color over the triangle: Points of a grid mapped uniformly onto the triangle
    vec3 averageTexture = vec3(1.0);
    if (material.emissiveMap >= 0) {
        const uint texCoordOffset = geometryInfo.attributeOffsets[kTexCoordAttributeIndex];
        const vec2 t0 = readVec2(texCoordOffset + i0 * kVec2Size) * material.uvScale;
        const vec2 t1 = readVec2(texCoordOffset + i1 * kVec2Size) * material.uvScale;
        const vec2 t2 = readVec2(texCoordOffset + i2 * kVec2Size) * material.uvScale;

        vec3 textureSum = vec3(0.0);
        for (uint y = 0; y < kGridSize; ++y) {
            for (uint x = 0; x < kGridSize; ++x) {
                const vec2 u = (vec2(x, y) + 0.5) / float(kGridSize);
                const float sqrtU = sqrt(u.x);
                const vec3 barycentrics = vec3(1.0 - sqrtU, u.y * sqrtU, (1.0 - u.y) * sqrtU);
                const vec2 uv = t0 * barycentrics.x + t1 * barycentrics.y + t2 * barycentrics.z;
                textureSum += textureLod(sceneTextures[nonuniformEXT(material.emissiveMap)], uv, 0.0).rgb;
            }
        }
        averageTexture = textureSum / float(kGridSize * kGridSize);
    }

    // Lambertian emitter: flux = PI * radiance * area (luminance is used, so the selection doesn't depend on color)
    triangleFluxes[object.outputOffset + triangleIndex] = PI * luminance(emission * averageTexture) * area;
}
