#version 460
#extension GL_EXT_ray_tracing : require

// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

// Data exchanged with the pattern callable shaders
struct PatternCallData
{
    vec4 positionScale; // xyz = Object-space position, w = Pattern scale
    vec4 normal;        // xyz = Object-space normal
    vec4 color0;        // rgb = First color
    vec4 color1;        // rgb = Second color
    vec3 result;        // Written by the callable shader
};

layout(location = 0) callableDataInEXT PatternCallData patternData;

void main()
{
    const vec3 position = patternData.positionScale.xyz;
    const float stripeCoordinate = (position.x + position.y + position.z) * patternData.positionScale.w;

    // First half of each period takes the first color, second half takes the second color
    const bool isFirstColor = fract(stripeCoordinate) < 0.5;

    patternData.result = isFirstColor ? patternData.color0.rgb : patternData.color1.rgb;
}
