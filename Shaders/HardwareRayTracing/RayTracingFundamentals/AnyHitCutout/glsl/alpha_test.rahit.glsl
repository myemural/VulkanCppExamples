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

struct Vertex
{
    vec4 position;
    vec4 normal;
    vec4 texCoord;
};

struct MeshInfo
{
    uint firstIndex;
    uint vertexOffset;
};

struct BlinnPhongMaterial
{
    vec4 diffuseColor;        // rgb = Diffuse Color
    vec4 specularColor;       // rgb = Specular Color, a = Shininess
    uint diffuseTextureIndex; // Index of the diffuse texture in the texture array
    uint opacityTextureIndex; // Index of the opacity texture, kNoTextureIndex for opaque materials
    float uvScale;            // Texture coordinates are multiplied with this value
    float alphaCutoff;        // Hits with smaller opacity are ignored by the any-hit shader
};

// Barycentric coordinates of the hit point for vertex 1 and vertex 2
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 3, std430) readonly buffer VertexBuffer
{
    Vertex vertices[];
};

layout(set = 0, binding = 4, std430) readonly buffer IndexBuffer
{
    uint indices[];
};

layout(set = 0, binding = 5, std430) readonly buffer MeshInfoBuffer
{
    MeshInfo meshInfos[];
};

// Mesh index of each instance, in the smae order as the TLAS instances
layout(set = 0, binding = 6, std430) readonly buffer InstanceInfoBuffer
{
    uint instanceMeshIndices[];
};

layout(set = 0, binding = 7, std430) readonly buffer MaterialBuffer
{
    BlinnPhongMaterial materials[];
};

// Bindless texture array, the material selects its element with an index
layout(set = 0, binding = 8) uniform sampler2D textures[];

const uint kNoTextureIndex = 0xFFFFFFFFu;

void main()
{
    const MeshInfo mesh = meshInfos[instanceMeshIndices[gl_InstanceID]];
    const BlinnPhongMaterial material = materials[gl_InstanceCustomIndexEXT];

    // Material without an opacity texture is fully opaque, so the hit is accepted as it is
    if (material.opacityTextureIndex == kNoTextureIndex) {
        return;
    }

    const uint indexBase = mesh.firstIndex + gl_PrimitiveID * 3;
    const uint i0 = mesh.vertexOffset + indices[indexBase + 0];
    const uint i1 = mesh.vertexOffset + indices[indexBase + 1];
    const uint i2 = mesh.vertexOffset + indices[indexBase + 2];

    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    const vec2 texCoord = vertices[i0].texCoord.xy * barycentrics.x + vertices[i1].texCoord.xy * barycentrics.y +
                          vertices[i2].texCoord.xy * barycentrics.z;

    // Opacity is stored in the red channel of the opacity texture
    const float opacity =
                textureLod(textures[nonuniformEXT(material.opacityTextureIndex)], texCoord * material.uvScale, 0.0).r;

    // Ignoring the hit makes the traversal continue as if this triangle was not there
    // If the hit is not ignored, it becomes a candidate for the closest hit
    if (opacity < material.alphaCutoff) {
        ignoreIntersectionEXT;
    }
}
