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

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

// Barycentric coordinates of the hit point for vertex 1 and vertex 2
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 lightDirection; // xyz = Normalized direction towards the light (world-space), w = Ambient intensity
    uvec4 traceOptions;  // x = Ray flags of the primary rays (kRayFlagsNone or kRayFlagsOpaque)
} scene;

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

void main()
{
    // gl_InstanceID is the index of the hit instance in the BLAS instance array
    // gl_InstanceCustomIndexEXT is the user value written into the instance
    const MeshInfo mesh = meshInfos[instanceMeshIndices[gl_InstanceID]];
    const BlinnPhongMaterial material = materials[gl_InstanceCustomIndexEXT];

    // gl_PrimitiveID is the index of the hit triangle inside the geometry of its own BLAS
    // And the index values are relative to the first vertex of the mesh
    const uint indexBase = mesh.firstIndex + gl_PrimitiveID * 3;
    const uint i0 = mesh.vertexOffset + indices[indexBase + 0];
    const uint i1 = mesh.vertexOffset + indices[indexBase + 1];
    const uint i2 = mesh.vertexOffset + indices[indexBase + 2];

    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    const vec3 objectNormal = normalize(vertices[i0].normal.xyz * barycentrics.x +
                                        vertices[i1].normal.xyz * barycentrics.y +
                                        vertices[i2].normal.xyz * barycentrics.z);

    const vec2 texCoord = vertices[i0].texCoord.xy * barycentrics.x + vertices[i1].texCoord.xy * barycentrics.y +
                          vertices[i2].texCoord.xy * barycentrics.z;

    // Ray tracing shaders have no screen space derivatives, so the mip level can't be selected automatically and
    // texture() can't be used, the texture is sampled with an explicit LOD, texture index may differ between
    // invocations, so it is marked as non-uniform.
    const vec3 diffuseTexture =
               textureLod(textures[nonuniformEXT(material.diffuseTextureIndex)], texCoord * material.uvScale, 0.0).rgb;
    const vec3 albedo = material.diffuseColor.rgb * diffuseTexture;

    // Normals are transformed with the inverse transpose of the object to world matrix
    vec3 worldNormal = normalize(vec3(objectNormal * gl_WorldToObjectEXT));

    // Fences are single planes seen from both sides, so the normal is flipped when the back side is hit
    if (dot(worldNormal, gl_WorldRayDirectionEXT) > 0.0) {
        worldNormal = -worldNormal;
    }

    // Blinn-Phong: View direction is the opposite of the ray direction, half vector is between light and the view
    const vec3 lightDirection = normalize(scene.lightDirection.xyz);
    const vec3 viewDirection = -normalize(gl_WorldRayDirectionEXT);
    const vec3 halfVector = normalize(lightDirection + viewDirection);

    const float ambient = scene.lightDirection.w;
    const float NdotL = max(dot(worldNormal, lightDirection), 0.0);
    const float diffuse = (1.0 - ambient) * NdotL;

    // Specular is applied only on the lit side of the surface
    const float shininess = material.specularColor.w;
    const float specular = NdotL > 0.0 ? pow(max(dot(worldNormal, halfVector), 0.0), shininess) : 0.0;

    payloadColor = albedo * (ambient + diffuse) + material.specularColor.rgb * specular;
}
