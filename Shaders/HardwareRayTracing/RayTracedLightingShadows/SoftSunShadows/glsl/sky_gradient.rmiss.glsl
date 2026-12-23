#version 460
#extension GL_EXT_ray_tracing : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

// Primary ray payload
struct PrimaryPayload
{
    vec3 radiance;      // Linear HDR radiance (tone mapping is done in the present pass)
    float hitDistance;  // Distance from the camera to the hit point
    vec3 normal;        // World space normal of the hit point
    uint surfaceType;   // 0 = Background, 1 = Lit surface, 2 = Emissive surface
    vec3 albedo;        // Base color of the hit point
};

layout(location = 0) rayPayloadInEXT PrimaryPayload payload;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 ambientColor;   // rgb = Constant ambient light
    uvec4 lightInfo;     // x = Samples per pixel, y = Blue noise texture ID
} scene;

layout(std430, set = 0, binding = 7) readonly buffer FrameDataBuffer
{
    uvec4 frameInfo;     // x = Frame number, y = Accumulated frame count in the history (0 = reset)
    vec4 sunDirection;   // xyz = Direction towards the sun center, w = Cosine of the angular radius of the sun
    vec4 sunIrradiance;  // rgb = Irradiance of the sun on a surface facing it
} frameData;

// Brightest channel of the visible sun disk., real sun radiance is huge (irradiance / solid angle), so the disk is only
// shown with a fixed brightness above the sky
const float kVisibleSunPeak = 4.0;

void main()
{
    // Map the Y component of the Y direction from [-1, 1] to [0, 1]
    const vec3 direction = normalize(gl_WorldRayDirectionEXT);
    const float t = direction.y * 0.5 + 0.5;
    vec3 radiance = mix(scene.skyBottomColor.rgb, scene.skyTopColor.rgb, t);

    // Sun disk: Directions inside the cone of the sun (not visible when the angular radius is 0)
    if (dot(direction, frameData.sunDirection.xyz) > frameData.sunDirection.w) {
        const vec3 sunColor = frameData.sunIrradiance.rgb;
        radiance = sunColor * (kVisibleSunPeak / max(max(sunColor.r, sunColor.g), sunColor.b));
    }

    payload.radiance = radiance;
    payload.hitDistance = 0.0;
    payload.normal = vec3(0.0);
    payload.surfaceType = 0;
    payload.albedo = vec3(0.0);
}
