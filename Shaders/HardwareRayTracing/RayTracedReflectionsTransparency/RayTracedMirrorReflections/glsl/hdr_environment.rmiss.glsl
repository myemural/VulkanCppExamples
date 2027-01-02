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

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 lightDirection;  // xyz = Direction towards the directional light
    vec4 lightIrradiance; // rgb = Irradiance of the light on a surface facing it
    vec4 ambientColor;    // rgb = Constant ambient light
    uvec4 renderInfo;     // x = Samples per pixel, y = Blue noise texture ID, z = Bounce count, w = HDR texture ID
} scene;

layout(set = 0, binding = 6) uniform sampler2D uMaterialTextures[];

const float PI = 3.14159265;

// Equirectangular mapping: Longitude (around the Y axis) is mapped to u, latitude to v. First row of the image is the
// top of the sky (v = 0 for the direction +Y)
vec2 directionToEquirectUv(vec3 direction)
{
    const float u = atan(direction.z, direction.x) / (2.0 * PI) + 0.5;
    const float v = 0.5 - asin(clamp(direction.y, -1.0, 1.0)) / PI;
    return vec2(u, v);
}

void main()
{
    // Missed rays see the sky: Camera rays draw the background and the reflected rays bring it into the mirrors.
    // Radiance of the HDR map is used as it is, exposure and tone mapping are applied in the present pass
    const vec3 direction = normalize(gl_WorldRayDirectionEXT);
    const uint environmentTextureId = scene.renderInfo.w;
    const vec2 uv = directionToEquirectUv(direction);

    payload.radiance = textureLod(uMaterialTextures[nonuniformEXT(environmentTextureId)], uv, 0.0).rgb;
    payload.hitDistance = 0.0;
    payload.normal = vec3(0.0);
    payload.surfaceType = 0;
    payload.albedo = vec3(0.0);
    payload.reflectance = vec3(0.0);
}
