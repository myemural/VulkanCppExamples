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
    vec3 radiance;          // Linear HDR radiance of the direct light (tone mapping is done in the present pass)
    float hitDistance;      // Distance from the camera to the hit point
    vec3 normal;            // World space normal of the hit point
    uint surfaceType;       // 0 = Background, 1 = Lit surface, 2 = Emissive surface
    vec3 albedo;            // Base color of the hit point
    float ambientOcclusion; // Unoccluded fraction of the hemisphere (1 = nothing blocks the ambient light)
    vec3 previousPosition;  // World position of the hit point in the previous frame (objects may have moved)
};

layout(location = 0) rayPayloadEXT PrimaryPayload payload;

layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevelAS;
// Samples of this frame: rgb = Direct light, a = Ambient occlusion (temporal accumulation is done in a compute pass)
layout(set = 0, binding = 1, rgba16f) uniform writeonly image2D noisyImage;

// G-buffer: rgb = normal, a = hit distance / rgb = albedo, a = surface type
layout(set = 0, binding = 8, rgba16f) uniform writeonly image2D normalDepthImage;
layout(set = 0, binding = 9, rgba16f) uniform writeonly image2D albedoImage;

// Camera of the previous frame, the previous transforms of the objects are read by the closest hit shader
layout(std430, set = 0, binding = 10) readonly buffer ReprojectionDataBuffer
{
    mat4 previousViewProjection;
    vec4 previousCameraPosition; // xyz = Camera position in the previous frame
} reprojection;

// xy = Motion in pixels (current pixel - previous pixel), z = Distance from the previous camera to the hit point,
// w = 1 when the pixel can be reprojected
layout(set = 0, binding = 11, rgba16f) uniform writeonly image2D motionImage;

layout(push_constant) uniform CameraPushConstants
{
    mat4 viewInverse;
    mat4 projInverse;
} camera;

const float kRayTMin = 0.001;
const float kRayTMax = 10000.0;

void main()
{
    const ivec2 pixel = ivec2(gl_LaunchIDEXT.xy);

    // Pixel center in normalized device coordinates ([-1, 1], y is down because of the flipped projection)
    const vec2 pixelCenter = vec2(gl_LaunchIDEXT.xy) + vec2(0.5);
    const vec2 ndc = pixelCenter / vec2(gl_LaunchSizeEXT.xy) * 2.0 - 1.0;

    // Camera position and the direction through the pixel in world space
    const vec4 origin = camera.viewInverse * vec4(0.0, 0.0, 0.0, 1.0);
    const vec4 target = camera.projInverse * vec4(ndc, 1.0, 1.0);
    const vec4 direction = camera.viewInverse * vec4(normalize(target.xyz / target.w), 0.0);

    payload.radiance = vec3(0.0);
    payload.hitDistance = 0.0;
    payload.normal = vec3(0.0);
    payload.surfaceType = 0;
    payload.albedo = vec3(0.0);
    payload.ambientOcclusion = 1.0;
    payload.previousPosition = vec3(0.0);

    // SBT record offset = 0, SBT record stride = 0, miss index = 0, payload location = 0
    traceRayEXT(topLevelAS, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, origin.xyz, kRayTMin, direction.xyz, kRayTMax, 0);

    // Direct light and ambient occlusion are kept separately (rgb and a), so they can be filtered separately
    imageStore(noisyImage, pixel, vec4(payload.radiance, payload.ambientOcclusion));

    // Motion: Previous position of the hit point is projected with the previous camera, the difference to this pixel
    // is the motion (same NDC to pixel mapping as above, so the flipped projection is handled the same way)
    vec4 motion = vec4(0.0);
    if (payload.surfaceType != 0) {
        const vec4 previousClip = reprojection.previousViewProjection * vec4(payload.previousPosition, 1.0);
        if (previousClip.w > 0.0) {
            const vec2 previousNdc = previousClip.xy / previousClip.w;
            const vec2 previousPixelCenter = (previousNdc * 0.5 + 0.5) * vec2(gl_LaunchSizeEXT.xy);
            const float previousDistance = length(payload.previousPosition - reprojection.previousCameraPosition.xyz);
            motion = vec4(pixelCenter - previousPixelCenter, previousDistance, 1.0);
        }
    }
    imageStore(motionImage, pixel, motion);

    imageStore(normalDepthImage, pixel, vec4(payload.normal, payload.hitDistance));
    imageStore(albedoImage, pixel, vec4(payload.albedo, float(payload.surfaceType)));
}
