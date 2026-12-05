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

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

// Barycentric coordinates of the hit point for vertex 1 and vertex 2
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor;
    vec4 skyTopColor;
    vec4 lightDirection;
    vec4 albedo;
} scene;

layout(set = 0, binding = 3, std430) readonly buffer VertexBuffer
{
    Vertex vertices[];
};

layout(set = 0, binding = 4, std430) readonly buffer IndexBuffer
{
    uint indices[];
};

void main()
{
    // gl_PrimitiveID is the index of the hit triangle in the BLAS geometry
    const uint i0 = indices[gl_PrimitiveID * 3 + 0];
    const uint i1 = indices[gl_PrimitiveID * 3 + 1];
    const uint i2 = indices[gl_PrimitiveID * 3 + 2];

    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    const vec3 objectNormal = normalize(vertices[i0].normal.xyz * barycentrics.x +
                                        vertices[i1].normal.xyz * barycentrics.y +
                                        vertices[i2].normal.xyz * barycentrics.z);

    // Normals are transformed with the inverse transpose of the object to world matrix
    const vec3 worldNormal = normalize(vec3(objectNormal * gl_WorldToObjectEXT));

    const float ambient = scene.lightDirection.w;
    const float diffuse = max(dot(worldNormal, normalize(scene.lightDirection.xyz)), 0.0);

    payloadColor = scene.albedo.rgb * (ambient + (1.0 - ambient) * diffuse);
}
