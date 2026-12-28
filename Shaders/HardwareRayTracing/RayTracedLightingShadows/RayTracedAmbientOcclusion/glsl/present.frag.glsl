#version 450

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

layout(location = 0) in vec2 fragUv;

layout(location = 0) out vec4 outColor;

// rgb = Composited radiance, a = Filtered ambient occlusion
layout(set = 0, binding = 0) uniform sampler2D filteredImage;

layout(push_constant) uniform PresentPushConstants
{
    uint showAmbientOcclusion; // 1 = Only the filtered ambient occlusion is shown
} pc;

const float kExposure = 0.8;

// ACES Filmic (Narkowicz fit)
// Reference: https://knarkowicz.wordpress.com/2016/01/06/aces-filmic-tone-mapping-curve/
vec3 tonemapAces(vec3 color)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

void main()
{
    const vec4 filtered = texture(filteredImage, fragUv);

    // Ambient occlusion is already in [0, 1], so it is shown without exposure and tone mapping
    if (pc.showAmbientOcclusion != 0) {
        outColor = vec4(vec3(filtered.a), 1.0);
        return;
    }

    // Accumulation and filtering are done in linear HDR, so tone mapping is applied only here
    const vec3 radiance = filtered.rgb;
    vec3 exposedColor = radiance * exp2(kExposure);

    outColor = vec4(tonemapAces(exposedColor), 1.0);
}
