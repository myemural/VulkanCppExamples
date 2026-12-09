#version 460
#extension GL_EXT_ray_tracing : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

layout(location = 0) rayPayloadInEXT vec3 payloadColor;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 lightDirection; // xyz = Normalized direction towards the light (world-space), w = Ambient intensity
    uvec4 traceOptions;  // x = Ray flags of the primary rays (kRayFlagsNone or kRayFlagsOpaque)
} scene;

void main()
{
    // Map the Y component of the Y direction from [-1, 1] to [0, 1]
    const float t = normalize(gl_WorldRayDirectionEXT).y * 0.5 + 0.5;
    payloadColor = mix(scene.skyBottomColor.rgb, scene.skyTopColor.rgb, t);
}
