#version 460
#extension GL_EXT_ray_tracing : require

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
};

struct MeshInfo
{
    vec4 baseColor;
    uint firstIndex;
    uint vertexOffset;
};

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

// Barycentric coordinates of the hit point for vertex 1 and vertex 2
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor;
    vec4 skyTopColor;
    vec4 lightDirection;
    vec4 specular;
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

void main()
{
    // Mesh index was written into the gl_InstanceCustomIndexEXT field of the instance
    const MeshInfo mesh = meshInfos[gl_InstanceCustomIndexEXT];

    // gl_PrimitiveID is the index of the hit triangle in the BLAS geometry of its own BLAS
    // And the index values are relative to the first vertex of the mesh
    const uint indexBase = mesh.firstIndex + gl_PrimitiveID * 3;
    const uint i0 = mesh.vertexOffset + indices[indexBase + 0];
    const uint i1 = mesh.vertexOffset + indices[indexBase + 1];
    const uint i2 = mesh.vertexOffset + indices[indexBase + 2];

    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    const vec3 objectNormal = normalize(vertices[i0].normal.xyz * barycentrics.x +
                                        vertices[i1].normal.xyz * barycentrics.y +
                                        vertices[i2].normal.xyz * barycentrics.z);

    // Normals are transformed with the inverse transpose of the object to world matrix
    const vec3 worldNormal = normalize(vec3(objectNormal * gl_WorldToObjectEXT));

    // Blinn-Phong: View direction is the opposite of the ray direction, half vector is between light and the view
    const vec3 lightDirection = normalize(scene.lightDirection.xyz);
    const vec3 viewDirection = -normalize(gl_WorldRayDirectionEXT);
    const vec3 halfVector = normalize(lightDirection + viewDirection);

    const float ambient = scene.lightDirection.w;
    const float NdotL = max(dot(worldNormal, lightDirection), 0.0);
    const float diffuse = (1.0 - ambient) * NdotL;

    // Specular is applied only on the lit side of the surface
    const float shininess = scene.specular.w;
    const float specular = NdotL > 0.0 ? pow(max(dot(worldNormal, halfVector), 0.0), shininess) : 0.0;

    payloadColor = mesh.baseColor.rgb * (ambient + diffuse) + scene.specular.rgb * specular;
}
