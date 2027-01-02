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

layout(set = 0, binding = 0) uniform sampler2D filteredImage;

// Fixed exposure (in EV): Values of the HDR map are already in a good range, so they are only tone mapped
const float kExposure = 0.0;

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
    // Accumulation and filtering are done in linear HDR, so tone mapping is applied only here
    const vec3 radiance = texture(filteredImage, fragUv).rgb;
    vec3 exposedColor = radiance * exp2(kExposure);

    outColor = vec4(tonemapAces(exposedColor), 1.0);
}
