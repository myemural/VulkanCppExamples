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
    vec4 skyBottomColor;   // rgb = Sky color for the rays looking down
    vec4 skyTopColor;      // rgb = Sky color for the rays looking up
    vec4 ambientColor;     // rgb = Constant ambient light, w = Radiance scale of the screen
    uvec4 lightInfo;       // x = Screen object ID, y = Samples per pixel, z = Blue noise texture ID
    vec4 screenOrigin;     // xyz = World position of the screen at uv (0, 0), the top left corner
    vec4 screenAxisU;      // xyz = Position change from u = 0 to u = 1 (width edge)
    vec4 screenAxisV;      // xyz = Position change from v = 0 to v = 1 (height edge)
    ivec4 imageTextureIds; // Texture IDs of the screen images, frame data selects one of them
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
}
