#version 460
#extension GL_EXT_ray_tracing : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

struct BlinnPhongMaterial
{
    vec4 diffuseColor;  // rgb = Diffuse Color
    vec4 specularColor; // rgb = Specular Color, a = Shininess
};

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

// Barycentric coordinates of the hit point for vertex 1 and vertex 2
hitAttributeEXT vec2 hitBarycentrics;

layout(set = 0, binding = 7, std430) readonly buffer MaterialBuffer
{
    BlinnPhongMaterial materials[];
};

// Data placed after the group handle of the hit record in the SBT
layout(shaderRecordEXT, std430) buffer HitRecord
{
    vec4 color;  // rgb = Edge color
    vec4 params; // x = Edge width (in barycentric units), y = Fill brightness
} hitRecord;

void main()
{
    const vec3 barycentrics = vec3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    // A barycentric coordinate is 0 on the edge opposite to its vertex
    // So the smallest one is the distance to the closest edge
    const float edgeDistance = min(barycentrics.x, min(barycentrics.y, barycentrics.z));

    const BlinnPhongMaterial material = materials[gl_InstanceCustomIndexEXT];
    const vec3 fillColor = material.diffuseColor.rgb * hitRecord.params.y;

    payloadColor = edgeDistance < hitRecord.params.x ? hitRecord.color.rgb : fillColor;
}
