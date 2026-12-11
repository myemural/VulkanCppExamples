#version 460
#extension GL_EXT_ray_tracing : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

struct Sphere
{
    vec4 centerRadius; // xyz = Object space center, w = Radius
    vec4 color;        // rgb = Diffuse color
};

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

// Object-space normal written by the intersection shader (procedural geometry has no barycentric coordinates)
hitAttributeEXT vec3 hitNormal;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 lightDirection; // xyz = Normalized direction towards the light (world-space), w = Ambient intensity
    vec4 specular;       // rgb = Specular color, w = Shininess
} scene;

layout(set = 0, binding = 3, std430) readonly buffer SphereBuffer
{
    Sphere spheres[];
};

void main()
{
    const Sphere sphere = spheres[gl_PrimitiveID];

    // Normals are transformed with the inverse transpose of the object to world matrix
    const vec3 worldNormal = normalize(vec3(normalize(hitNormal) * gl_WorldToObjectEXT));

    // Blinn-Phong: View direction is the opposite of the ray direction, half vector is between light and view
    const vec3 lightDirection = normalize(scene.lightDirection.xyz);
    const vec3 viewDirection = -normalize(gl_WorldRayDirectionEXT);
    const vec3 halfVector = normalize(lightDirection + viewDirection);

    const float ambient = scene.lightDirection.w;
    const float NdotL = max(dot(worldNormal, lightDirection), 0.0);
    const float diffuse = (1.0 - ambient) * NdotL;

    // Specular is applied only on the lit side of the surface
    const float shininess = scene.specular.w;
    const float specular = NdotL > 0.0 ? pow(max(dot(worldNormal, halfVector), 0.0), shininess) : 0.0;

    payloadColor = sphere.color.rgb * (ambient + diffuse) + scene.specular.rgb * specular;
}
