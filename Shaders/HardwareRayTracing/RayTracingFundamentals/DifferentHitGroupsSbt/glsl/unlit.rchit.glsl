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

layout(set = 0, binding = 7, std430) readonly buffer MaterialBuffer
{
    BlinnPhongMaterial materials[];
};

// Data placed after the group handle of the hit record in the SBT
layout(shaderRecordEXT, std430) buffer HitRecord
{
    vec4 color;  // rgb = Tint color
    vec4 params; // Unused
} hitRecord;

void main()
{
    const BlinnPhongMaterial material = materials[gl_InstanceCustomIndexEXT];

    payloadColor = material.diffuseColor.rgb * hitRecord.color.rgb;
}
