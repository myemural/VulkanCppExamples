#version 450

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

// rgb = Average direct light of the accumulated frames, a = Average ambient occlusion
layout(set = 0, binding = 0, rgba32f) uniform readonly image2D accumulationImage;
// rgb = Normal, a = Hit distance
layout(set = 0, binding = 1, rgba16f) uniform readonly image2D normalDepthImage;
// rgb = Albedo, a = Surface type (0 = Background, 1 = Lit surface, 2 = Emissive surface)
layout(set = 0, binding = 2, rgba16f) uniform readonly image2D albedoImage;
// rgb = Composited radiance (direct light + ambient light x ambient occlusion), a = Filtered ambient occlusion
layout(set = 0, binding = 3, rgba16f) uniform writeonly image2D filteredImage;
// Results of the iterations: rgb = Demodulated direct light (without the albedo), a = Ambient occlusion
layout(set = 0, binding = 4, rgba16f) uniform image2D atrousPingImage;
layout(set = 0, binding = 5, rgba16f) uniform image2D atrousPongImage;

// Shared with the bilateral filter
layout(push_constant) uniform FilterPushConstants
{
    vec4 ambientColor;     // rgb = Constant ambient light
    uint filterEnabled;    // Not used by the a-trous filter
    uint totalSampleCount; // Not used by the a-trous filter (the application selects the iteration count)
    uint stepSize;         // Distance between the kernel taps in pixels (2^iteration)
    uint inputImage;       // 0 = Accumulation image, 1 = Ping image, 2 = Pong image
    uint outputImage;      // 0 = Filtered image (last iteration), 1 = Ping image, 2 = Pong image
} settings;

const uint kSurfaceTypeLit = 1;

const uint kAccumulationImage = 0;
const uint kFilteredImage = 0;
const uint kPingImage = 1;

// B3 spline kernel (1/16, 1/4, 3/8, 1/4, 1/16), the 5x5 kernel is the product of the horizontal and vertical weights
const float kKernelWeights[3] = float[](3.0 / 8.0, 1.0 / 4.0, 1.0 / 16.0);

const float kDepthTolerance = 0.01;   // Allowed difference from the predicted depth (relative to the distance)
const float kNormalPower = 64.0;      // Sharpness of the normal weight
const float kLuminanceSigma = 2.0;    // Allowed relative luminance difference of the direct light (first iteration)
const float kOcclusionSigma = 2.0;    // Allowed ambient occlusion difference (first iteration)
const float kMinLuminance = 0.01;     // Keeps the relative difference finite in dark areas
const float kMinAlbedo = 0.02;        // Avoids the division by a black albedo in the demodulation

uint getSurfaceType(vec4 albedoAndType)
{
    return uint(albedoAndType.a + 0.5);
}

float luminance(vec3 color)
{
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

// Luminance difference relative to the brighter value (in [0, 1]), so the weight doesn't depend on the brightness of
// the light and a dark pixel in a noisy penumbra is not cut off from its lit neighbors
float relativeDifference(float a, float b)
{
    return abs(a - b) / (max(a, b) + kMinLuminance);
}

// Returns the difference with the smaller magnitude, so the gradient doesn't cross an edge on one side
float minAbs(float a, float b)
{
    return abs(a) < abs(b) ? a : b;
}

// Hit distance of a pixel (clamped to the image), or the fallback value for pixels which are not lit surfaces
float loadDepth(ivec2 pixel, ivec2 imageSizeInPixels, float fallback)
{
    const ivec2 clampedPixel = clamp(pixel, ivec2(0), imageSizeInPixels - 1);
    if (getSurfaceType(imageLoad(albedoImage, clampedPixel)) != kSurfaceTypeLit) {
        return fallback;
    }
    return imageLoad(normalDepthImage, clampedPixel).w;
}

// Input of this iteration: The first iteration demodulates the accumulated direct light (divides it by the albedo), so
// the texture details are not blurred, the next iterations read the result of the previous iteration
vec4 loadInput(ivec2 pixel, vec3 albedo)
{
    if (settings.inputImage == kAccumulationImage) {
        const vec4 accumulated = imageLoad(accumulationImage, pixel);
        return vec4(accumulated.rgb / max(albedo, vec3(kMinAlbedo)), accumulated.a);
    }
    return settings.inputImage == kPingImage ? imageLoad(atrousPingImage, pixel) : imageLoad(atrousPongImage, pixel);
}

void storeOutput(ivec2 pixel, vec4 value)
{
    if (settings.outputImage == kPingImage) {
        imageStore(atrousPingImage, pixel, value);
    } else {
        imageStore(atrousPongImage, pixel, value);
    }
}

void main()
{
    const ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    const ivec2 imageSizeInPixels = imageSize(filteredImage);
    if (any(greaterThanEqual(pixel, imageSizeInPixels))) {
        return;
    }

    // Background and emissive pixels are not noisy and have no ambient occlusion, the last iteration copies them
    const vec4 centerAlbedo = imageLoad(albedoImage, pixel);
    if (getSurfaceType(centerAlbedo) != kSurfaceTypeLit) {
        if (settings.outputImage == kFilteredImage) {
            imageStore(filteredImage, pixel, vec4(imageLoad(accumulationImage, pixel).rgb, 1.0));
        }
        return;
    }

    const vec4 centerSignal = loadInput(pixel, centerAlbedo.rgb);
    const vec4 centerNormalDepth = imageLoad(normalDepthImage, pixel);
    const vec3 centerNormal = centerNormalDepth.xyz;
    const float centerDepth = centerNormalDepth.w;
    const float centerLuminance = luminance(centerSignal.rgb);
    const int stepSize = int(settings.stepSize);

    // Screen space depth gradient of the center pixel (same as the bilateral filter), the taps are "stepSize" pixels
    // away, so the predicted depth uses the real pixel offset
    const float depthLeft = loadDepth(pixel - ivec2(1, 0), imageSizeInPixels, centerDepth);
    const float depthRight = loadDepth(pixel + ivec2(1, 0), imageSizeInPixels, centerDepth);
    const float depthDown = loadDepth(pixel - ivec2(0, 1), imageSizeInPixels, centerDepth);
    const float depthUp = loadDepth(pixel + ivec2(0, 1), imageSizeInPixels, centerDepth);
    const vec2 depthGradient = vec2(minAbs(depthRight - centerDepth, centerDepth - depthLeft),
            minAbs(depthUp - centerDepth, centerDepth - depthDown));

    // Value weights get stricter in every iteration (sigma is halved), the noise is already smaller after the first
    // iterations, so the larger steps keep the real edges (shadow borders, creases) sharp
    const float iterationScale = 1.0 / float(stepSize);
    const float luminanceSigma = kLuminanceSigma * iterationScale;
    const float occlusionSigma = kOcclusionSigma * iterationScale;

    vec3 lightingSum = vec3(0.0);
    float lightingWeightSum = 0.0;
    float occlusionSum = 0.0;
    float occlusionWeightSum = 0.0;
    for (int y = -2; y <= 2; ++y) {
        for (int x = -2; x <= 2; ++x) {
            // Taps have holes between them ("a trous"), so a 5x5 kernel covers "4 x stepSize + 1" pixels
            const ivec2 offset = ivec2(x, y) * stepSize;
            const ivec2 neighborPixel = pixel + offset;
            if (any(lessThan(neighborPixel, ivec2(0))) || any(greaterThanEqual(neighborPixel, imageSizeInPixels))) {
                continue;
            }

            // Only lit surfaces are mixed (light objects and background have no noise and would bleed into them)
            const vec4 neighborAlbedo = imageLoad(albedoImage, neighborPixel);
            if (getSurfaceType(neighborAlbedo) != kSurfaceTypeLit) {
                continue;
            }

            const vec4 neighborNormalDepth = imageLoad(normalDepthImage, neighborPixel);
            const vec4 neighborSignal = loadInput(neighborPixel, neighborAlbedo.rgb);

            // Kernel weight x depth weight (difference from the predicted depth) x normal weight, shared by the
            // direct light and the ambient occlusion
            const float kernelWeight = kKernelWeights[abs(x)] * kKernelWeights[abs(y)];
            const float predictedDepth = centerDepth + dot(depthGradient, vec2(offset));
            const float depthWeight =
            exp(-abs(neighborNormalDepth.w - predictedDepth) / (kDepthTolerance * centerDepth));
            const float normalWeight = pow(max(dot(centerNormal, neighborNormalDepth.xyz), 0.0), kNormalPower);
            const float geometryWeight = kernelWeight * depthWeight * normalWeight;

            // Each signal has its own value weight, so an edge of one doesn't stop the filtering of the other
            const float lightingWeight = geometryWeight *
            exp(-relativeDifference(luminance(neighborSignal.rgb), centerLuminance) / luminanceSigma);
            const float occlusionWeight =
            geometryWeight * exp(-abs(neighborSignal.a - centerSignal.a) / occlusionSigma);

            lightingSum += lightingWeight * neighborSignal.rgb;
            lightingWeightSum += lightingWeight;
            occlusionSum += occlusionWeight * neighborSignal.a;
            occlusionWeightSum += occlusionWeight;
        }
    }

    // Center tap always has a positive weight, so the weight sums are never zero
    const vec4 filteredSignal = vec4(lightingSum / lightingWeightSum, occlusionSum / occlusionWeightSum);

    if (settings.outputImage != kFilteredImage) {
        storeOutput(pixel, filteredSignal);
        return;
    }

    // Last iteration composites: Albedo is applied again to the direct light and to the ambient light
    const vec3 albedo = max(centerAlbedo.rgb, vec3(kMinAlbedo));
    const vec3 composited = albedo * (filteredSignal.rgb + settings.ambientColor.rgb * filteredSignal.a);
    imageStore(filteredImage, pixel, vec4(composited, filteredSignal.a));
}
