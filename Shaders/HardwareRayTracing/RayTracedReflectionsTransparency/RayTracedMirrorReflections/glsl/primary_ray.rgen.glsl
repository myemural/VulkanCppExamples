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

layout(location = 0) rayPayloadEXT ReflectionPayload payload;

layout(set = 0, binding = 0) uniform accelerationStructureEXT topLevelAS;
layout(set = 0, binding = 1, rgba32f) uniform image2D accumulationImage;

layout(set = 0, binding = 2) uniform SceneUbo
{
    vec4 lightDirection;  // xyz = Direction towards the directional light
    vec4 lightIrradiance; // rgb = Irradiance of the light on a surface facing it
    vec4 ambientColor;    // rgb = Constant ambient light
    uvec4 renderInfo;     // x = Samples per pixel, y = Blue noise texture ID, z = Bounce count, w = HDR texture ID
} scene;

layout(set = 0, binding = 6) uniform sampler2D uMaterialTextures[];

// Only the frame info is used here, the transforms of the emissive objects are read by the closest hit shader
layout(std430, set = 0, binding = 7) readonly buffer FrameDataBuffer
{
    uvec4 frameInfo; // x = Frame number, y = Accumulated frame count in the history (0 = reset)
} frameData;

// G-buffer: rgb = normal, a = hit distance / rgb = albedo, a = surface type
layout(set = 0, binding = 8, rgba16f) uniform writeonly image2D normalDepthImage;
layout(set = 0, binding = 9, rgba16f) uniform writeonly image2D albedoImage;

layout(push_constant) uniform CameraPushConstants
{
    mat4 viewInverse;
    mat4 projInverse;
} camera;

const uint kMaxSamplesPerPixel = 64;
const float kRayTMin = 0.001;
const float kRayTMax = 10000.0;

// Paths with a very small throughput don't change the pixel anymore
const float kMinThroughput = 0.001;

// R2 low-discrepancy sequence (Roberts)
vec2 r2Sequence(uint sampleIndex)
{
    const uvec2 alpha = uvec2(3242174889u, 2447445414u); // 2^32 * (0.7548776662466927, 0.5698402909980532)
    const uvec2 value = uvec2(0x80000000u) + alpha * sampleIndex;
    return vec2(value >> 8) * (1.0 / 16777216.0);
}

// Blue noise value of the pixel (texture is tiled on the screen), shifted with the R2 sequence for every sample, so
// the sub-pixel positions of a pixel are well distributed and they change in every frame
vec2 sampleBlueNoise2D(uvec2 pixel, uint sampleIndex)
{
    const uint textureIndex = scene.renderInfo.y;
    const ivec2 texel = ivec2(pixel % uvec2(textureSize(uMaterialTextures[nonuniformEXT(textureIndex)], 0)));
    const vec2 blueNoise = texelFetch(uMaterialTextures[nonuniformEXT(textureIndex)], texel, 0).rg;
    return fract(blueNoise + r2Sequence(sampleIndex));
}

void main()
{
    const ivec2 pixel = ivec2(gl_LaunchIDEXT.xy);
    const uint samplesPerPixel = max(scene.renderInfo.x, 1u);
    const uint bounceCount = scene.renderInfo.z;

    // Camera position in world space
    const vec3 cameraOrigin = (camera.viewInverse * vec4(0.0, 0.0, 0.0, 1.0)).xyz;

    vec3 pixelRadiance = vec3(0.0);
    for (uint sampleIndex = 0; sampleIndex < samplesPerPixel; ++sampleIndex) {
        // Jittered position inside the pixel: The scene has no noise, so the samples only remove the aliasing of the
        // edges (and of the reflected edges), accumulated frames add new positions
        const uint sequenceIndex = frameData.frameInfo.x * kMaxSamplesPerPixel + sampleIndex;
        const vec2 subPixel = vec2(gl_LaunchIDEXT.xy) + sampleBlueNoise2D(gl_LaunchIDEXT.xy, sequenceIndex);
        const vec2 ndc = subPixel / vec2(gl_LaunchSizeEXT.xy) * 2.0 - 1.0;

        const vec4 target = camera.projInverse * vec4(ndc, 1.0, 1.0);
        vec3 origin = cameraOrigin;
        vec3 direction = (camera.viewInverse * vec4(normalize(target.xyz / target.w), 0.0)).xyz;

        // Iterative tracing: Every ray is traced from here, the closest hit shader only returns the next ray. Bounce
        // count is the number of reflections, a path that is still on a mirror after the last one stays black
        vec3 throughput = vec3(1.0);
        for (uint bounce = 0; bounce <= bounceCount; ++bounce) {
            payload.radiance = vec3(0.0);
            payload.hitDistance = 0.0;
            payload.normal = vec3(0.0);
            payload.surfaceType = 0;
            payload.albedo = vec3(0.0);
            payload.reflectance = vec3(0.0);

            // SBT record offset = 0, SBT record stride = 0, miss index = 0, payload location = 0
            traceRayEXT(topLevelAS, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, origin, kRayTMin, direction, kRayTMax, 0);

            pixelRadiance += throughput * payload.radiance;

            // G-buffer of the filter comes from the primary hit of the first sample
            if (bounce == 0 && sampleIndex == 0) {
                imageStore(normalDepthImage, pixel, vec4(payload.normal, payload.hitDistance));
                imageStore(albedoImage, pixel, vec4(payload.albedo, float(payload.surfaceType)));
            }

            // Mirror reflects the light of the next hit with its Fresnel reflectance
            throughput *= payload.reflectance;
            if (max(throughput.r, max(throughput.g, throughput.b)) < kMinThroughput) {
                break;
            }
            origin = payload.nextOrigin;
            direction = payload.nextDirection;
        }
    }
    pixelRadiance /= float(samplesPerPixel);

    // Progressive accumulation: Running average of the frames, "mix(history, current, 1 / (N + 1))"
    const uint historyFrameCount = frameData.frameInfo.y;
    vec3 radiance = pixelRadiance;
    if (historyFrameCount > 0) {
        const vec3 history = imageLoad(accumulationImage, pixel).rgb;
        radiance = mix(history, radiance, 1.0 / float(historyFrameCount + 1));
    }
    imageStore(accumulationImage, pixel, vec4(radiance, float(historyFrameCount + 1)));
}
