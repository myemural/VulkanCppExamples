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

// Shared with the a-trous filter, only the first three members are used here
layout(push_constant) uniform FilterPushConstants
{
    vec4 ambientColor;     // rgb = Constant ambient light
    uint filterEnabled;    // 0 = Accumulated image is only composited
    uint totalSampleCount; // Samples per pixel x accumulated frames
    uint stepSize;
    uint inputImage;
    uint outputImage;
} settings;

const uint kSurfaceTypeLit = 1;

const int kMaxRadius = 6;             // Largest kernel radius in pixels
const float kSpatialSigma = 6.0;      // Spatial standard deviation (in pixels) for a single sample
const float kMinSpatialSigma = 0.5;   // Filter is skipped below this value (it would barely change the image)
const float kDepthTolerance = 0.01;   // Allowed difference from the predicted depth (relative to the distance)
const float kNormalPower = 64.0;      // Sharpness of the normal weight
const float kMinAlbedo = 0.02;        // Avoids the division by a black albedo in the demodulation

uint getSurfaceType(vec4 albedoAndType)
{
    return uint(albedoAndType.a + 0.5);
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

void main()
{
    const ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    const ivec2 imageSizeInPixels = imageSize(filteredImage);
    if (any(greaterThanEqual(pixel, imageSizeInPixels))) {
        return;
    }

    const vec4 centerColor = imageLoad(accumulationImage, pixel);
    const vec4 centerAlbedo = imageLoad(albedoImage, pixel);

    // Background and emissive pixels are not noisy and have no ambient occlusion, they are copied
    if (getSurfaceType(centerAlbedo) != kSurfaceTypeLit) {
        imageStore(filteredImage, pixel, vec4(centerColor.rgb, 1.0));
        return;
    }

    // Composite: Direct light (demodulated, so the albedo is applied once) + ambient light x ambient occlusion
    const vec3 albedo = max(centerAlbedo.rgb, vec3(kMinAlbedo));

    // More samples mean less noise, so the spatial filter gets smaller: Noise of the average decreases with
    // "1 / sqrt(sample count)", both the samples per pixel and the accumulated frames add samples
    const float spatialSigma = kSpatialSigma / sqrt(float(max(settings.totalSampleCount, 1u)));
    if (settings.filterEnabled == 0 || spatialSigma < kMinSpatialSigma) {
        const vec3 composited = centerColor.rgb + albedo * settings.ambientColor.rgb * centerColor.a;
        imageStore(filteredImage, pixel, vec4(composited, centerColor.a));
        return;
    }

    const vec4 centerNormalDepth = imageLoad(normalDepthImage, pixel);
    const vec3 centerNormal = centerNormalDepth.xyz;
    const float centerDepth = centerNormalDepth.w;
    const int radius = min(int(ceil(2.0 * spatialSigma)), kMaxRadius);

    // Screen space depth gradient of the center pixel, depth of a neighbor is compared with the depth predicted from
    // this gradient, so a surface seen at a grazing angle (floor) is not rejected only because its depth changes fast
    const float depthLeft = loadDepth(pixel - ivec2(1, 0), imageSizeInPixels, centerDepth);
    const float depthRight = loadDepth(pixel + ivec2(1, 0), imageSizeInPixels, centerDepth);
    const float depthDown = loadDepth(pixel - ivec2(0, 1), imageSizeInPixels, centerDepth);
    const float depthUp = loadDepth(pixel + ivec2(0, 1), imageSizeInPixels, centerDepth);
    const vec2 depthGradient = vec2(minAbs(depthRight - centerDepth, centerDepth - depthLeft),
                                    minAbs(depthUp - centerDepth, centerDepth - depthDown));

    vec3 lightingSum = vec3(0.0);
    float occlusionSum = 0.0;
    float weightSum = 0.0;
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            const ivec2 neighborPixel = pixel + ivec2(x, y);
            if (any(lessThan(neighborPixel, ivec2(0))) || any(greaterThanEqual(neighborPixel, imageSizeInPixels))) {
                continue;
            }

            // Only lit surfaces are mixed (light objects and background have no noise and would bleed into them)
            const vec4 neighborAlbedo = imageLoad(albedoImage, neighborPixel);
            if (getSurfaceType(neighborAlbedo) != kSurfaceTypeLit) {
                continue;
            }

            const vec4 neighborNormalDepth = imageLoad(normalDepthImage, neighborPixel);
            const vec4 neighborColor = imageLoad(accumulationImage, neighborPixel);

            // Spatial Gaussian x depth weight (difference from the predicted depth, relative to the distance) x normal
            // weight (pixels on a different facing surface are rejected)
            const float spatialWeight = exp(-float(x * x + y * y) / (2.0 * spatialSigma * spatialSigma));
            const float predictedDepth = centerDepth + dot(depthGradient, vec2(x, y));
            const float depthWeight =
            exp(-abs(neighborNormalDepth.w - predictedDepth) / (kDepthTolerance * centerDepth));
            const float normalWeight = pow(max(dot(centerNormal, neighborNormalDepth.xyz), 0.0), kNormalPower);
            const float weight = spatialWeight * depthWeight * normalWeight;

            // Demodulation: Lighting without the albedo is smooth, so the texture details are not blurred, ambient
            // occlusion doesn't contain the albedo, so it is filtered as it is
            lightingSum += weight * neighborColor.rgb / max(neighborAlbedo.rgb, vec3(kMinAlbedo));
            occlusionSum += weight * neighborColor.a;
            weightSum += weight;
        }
    }

    // Center pixel always has the weight 1, so weightSum is never zero, albedo of the center pixel is applied again
    const vec3 filteredLighting = lightingSum / weightSum;
    const float filteredOcclusion = occlusionSum / weightSum;
    const vec3 composited = albedo * (filteredLighting + settings.ambientColor.rgb * filteredOcclusion);
    imageStore(filteredImage, pixel, vec4(composited, filteredOcclusion));
}
