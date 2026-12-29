#version 450

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

// Samples of this frame: rgb = Direct light, a = Ambient occlusion
layout(set = 0, binding = 0, rgba16f) uniform readonly image2D noisyImage;
// rgb = Normal, a = Hit distance
layout(set = 0, binding = 1, rgba16f) uniform readonly image2D normalDepthImage;
// rgb = Albedo, a = Surface type (0 = Background, 1 = Lit surface, 2 = Emissive surface)
layout(set = 0, binding = 2, rgba16f) uniform readonly image2D albedoImage;
// xy = Motion in pixels, z = Distance from the previous camera to the hit point, w = 1 when it can be reprojected
layout(set = 0, binding = 3, rgba16f) uniform readonly image2D motionImage;
// History of the previous frame: normal and hit distance, temporal result and history length
layout(set = 0, binding = 4, rgba16f) uniform readonly image2D previousNormalDepthImage;
layout(set = 0, binding = 5, rgba16f) uniform readonly image2D historyImage;
layout(set = 0, binding = 6, r32f) uniform readonly image2D historyLengthImage;
// Result of this frame (copied into the history images at the end of the frame)
layout(set = 0, binding = 7, rgba16f) uniform writeonly image2D temporalImage;
layout(set = 0, binding = 8, r32f) uniform writeonly image2D temporalLengthImage;

layout(push_constant) uniform TemporalPushConstants
{
    uint temporalEnabled;  // 0 = History is not used, only the samples of this frame are filtered
    uint historyValid;     // 0 = History images are not written yet (first frame)
    uint maxHistoryLength; // Upper limit of the history length
} settings;

const uint kSurfaceTypeLit = 1;

const float kDepthTolerance = 0.03;  // Allowed difference of the previous hit distance (relative to the distance)
const float kNormalThreshold = 0.9;  // Minimum cosine between the current and the previous normal
const float kMinValidWeight = 0.01;  // Less valid bilinear weight than this means a disocclusion

uint getSurfaceType(vec4 albedoAndType)
{
    return uint(albedoAndType.a + 0.5);
}

// Starts a new history with the samples of this frame (first frame, disocclusion or temporal accumulation is off)
void storeWithoutHistory(ivec2 pixel, vec4 current, float historyLength)
{
    imageStore(temporalImage, pixel, current);
    imageStore(temporalLengthImage, pixel, vec4(historyLength));
}

void main()
{
    const ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    const ivec2 imageSizeInPixels = imageSize(temporalImage);
    if (any(greaterThanEqual(pixel, imageSizeInPixels))) {
        return;
    }

    const vec4 current = imageLoad(noisyImage, pixel);

    // Background and emissive pixels have no noise, they are copied (history length 0)
    if (getSurfaceType(imageLoad(albedoImage, pixel)) != kSurfaceTypeLit) {
        storeWithoutHistory(pixel, current, 0.0);
        return;
    }

    const vec4 motion = imageLoad(motionImage, pixel);
    if (settings.temporalEnabled == 0 || settings.historyValid == 0 || motion.w == 0.0) {
        storeWithoutHistory(pixel, current, 1.0);
        return;
    }

    // Reprojection: Position of this hit point in the previous frame (in pixels, pixel centers are at +0.5)
    const vec3 normal = imageLoad(normalDepthImage, pixel).xyz;
    const float expectedPreviousDistance = motion.z;
    const vec2 previousPixelCenter = vec2(pixel) + vec2(0.5) - motion.xy;

    // Bilinear interpolation of the four history pixels around the previous position, every pixel is used only when it
    // shows the same surface (hit distance and normal match), otherwise it belongs to another object (disocclusion)
    const vec2 samplePosition = previousPixelCenter - vec2(0.5);
    const ivec2 basePixel = ivec2(floor(samplePosition));
    const vec2 fraction = samplePosition - vec2(basePixel);

    vec4 historySum = vec4(0.0);
    float historyLengthSum = 0.0;
    float weightSum = 0.0;
    for (int y = 0; y <= 1; ++y) {
        for (int x = 0; x <= 1; ++x) {
            const ivec2 historyPixel = basePixel + ivec2(x, y);
            if (any(lessThan(historyPixel, ivec2(0))) || any(greaterThanEqual(historyPixel, imageSizeInPixels))) {
                continue;
            }

            const vec4 previousNormalDepth = imageLoad(previousNormalDepthImage, historyPixel);
            const bool sameDepth = abs(previousNormalDepth.w - expectedPreviousDistance) <=
            kDepthTolerance * expectedPreviousDistance;
            const bool sameNormal = dot(previousNormalDepth.xyz, normal) >= kNormalThreshold;
            if (!sameDepth || !sameNormal) {
                continue;
            }

            const float weight = (x == 0 ? 1.0 - fraction.x : fraction.x) * (y == 0 ? 1.0 - fraction.y : fraction.y);
            historySum += weight * imageLoad(historyImage, historyPixel);
            historyLengthSum += weight * imageLoad(historyLengthImage, historyPixel).r;
            weightSum += weight;
        }
    }

    // Disocclusion: The surface was not visible in the previous frame (or was outside of the screen)
    if (weightSum < kMinValidWeight) {
        storeWithoutHistory(pixel, current, 1.0);
        return;
    }

    vec4 history = historySum / weightSum;
    const float historyLength = historyLengthSum / weightSum;

    // Neighborhood clamp: History is limited to the value range of the 3x3 neighborhood of this frame, so the old
    // values of a changed surface (moving shadows and lights) don't stay as ghosts
    vec4 neighborhoodMin = current;
    vec4 neighborhoodMax = current;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            const ivec2 neighborPixel = clamp(pixel + ivec2(x, y), ivec2(0), imageSizeInPixels - 1);
            if (getSurfaceType(imageLoad(albedoImage, neighborPixel)) != kSurfaceTypeLit) {
                continue;
            }
            const vec4 neighbor = imageLoad(noisyImage, neighborPixel);
            neighborhoodMin = min(neighborhoodMin, neighbor);
            neighborhoodMax = max(neighborhoodMax, neighbor);
        }
    }
    history = clamp(history, neighborhoodMin, neighborhoodMax);

    // Temporal accumulation: Average of the frames in the history, "mix(history, current, 1 / N)", after the limit it
    // becomes an exponential moving average, so old frames fade out
    const float newHistoryLength = min(historyLength + 1.0, float(settings.maxHistoryLength));
    const vec4 result = mix(history, current, 1.0 / newHistoryLength);

    imageStore(temporalImage, pixel, result);
    imageStore(temporalLengthImage, pixel, vec4(newHistoryLength));
}
