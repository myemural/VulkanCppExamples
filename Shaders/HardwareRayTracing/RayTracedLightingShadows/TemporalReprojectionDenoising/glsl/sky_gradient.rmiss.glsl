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
    vec3 radiance;          // Linear HDR radiance (tone mapping is done in the present pass)
    float hitDistance;      // Distance from the camera to the hit point
    vec3 normal;            // World space normal of the hit point
    uint surfaceType;       // 0 = Background, 1 = Lit surface, 2 = Emissive surface
    vec3 albedo;            // Base color of the hit point
    float ambientOcclusion; // Unoccluded fraction of the hemisphere (1 = nothing blocks the ambient light)
    vec3 previousPosition;  // World position of the hit point in the previous frame (objects may have moved)
};

layout(location = 0) rayPayloadInEXT PrimaryPayload payload;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    vec4 ambientColor;   // rgb = Constant ambient light (not used by the shaders), a = Ambient occlusion radius
    uvec4 lightInfo;     // x = Emissive object count, y = Samples per pixel, z = Blue noise texture ID
} scene;

void main()
{
    // Map the Y component of the Y direction from [-1, 1] to [0, 1]
    const float t = normalize(gl_WorldRayDirectionEXT).y * 0.5 + 0.5;
    payload.radiance = mix(scene.skyBottomColor.rgb, scene.skyTopColor.rgb, t);
    payload.hitDistance = 0.0;
    payload.normal = vec3(0.0);
    payload.surfaceType = 0;
    payload.albedo = vec3(0.0);
    payload.ambientOcclusion = 1.0;
    payload.previousPosition = vec3(0.0); // Background has no motion
}
