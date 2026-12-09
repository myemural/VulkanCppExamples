#version 460
#extension GL_EXT_ray_tracing : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

layout(location = 0) rayPayloadEXT vec3 payloadColor;

layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevelAS;
layout(set = 0, binding = 1, rgba16f) uniform writeonly image2D outRadiance;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 lightDirection; // xyz = Normalized direction towards the light (world-space), w = Ambient intensity
    uvec4 traceOptions;  // x = Ray flags of the primary rays (kRayFlagsNone or kRayFlagsOpaque)
} scene;

layout(push_constant) uniform CameraPushConstants
{
    mat4 viewInverse;
    mat4 projInverse;
} pc;

const float kRayTMin = 0.001;
const float kRayTMax = 10000.0;

void main()
{
    // Pixel center in normalized device coordinates ([-1, 1], y is down because of the flipped projection)
    const vec2 pixelCenter = vec2(gl_LaunchIDEXT.xy) + vec2(0.5);
    const vec2 ndc = pixelCenter / vec2(gl_LaunchSizeEXT.xy) * 2.0 - 1.0;

    // Camera position and the direction through the pixel in world space
    const vec4 origin = pc.viewInverse * vec4(0.0, 0.0, 0.0, 1.0);
    const vec4 target = pc.projInverse * vec4(ndc, 1.0, 1.0);
    const vec4 direction = pc.viewInverse * vec4(normalize(target.xyz / target.w), 0.0);

    payloadColor = vec3(0.0);

    // SBT record offset = 0, SBT record stride = 0, miss index = 0, payload location = 0
    // gl_RayFlagsNonEXT: Geometry flags decide, any-hit is invoked for non-opaque geometries
    // gl_RayFlagsOpaqueEXT: All geometries are treated as opaque, any-hit is never invoked
    const uint rayFlags = scene.traceOptions.x;
    traceRayEXT(topLevelAS, rayFlags, 0xFF, 0, 0, 0, origin.xyz, kRayTMin, direction.xyz, kRayTMax, 0);

    imageStore(outRadiance, ivec2(gl_LaunchIDEXT.xy), vec4(payloadColor, 1.0));
}
