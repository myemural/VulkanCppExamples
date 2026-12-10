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
    const vec3 cell = floor(patternData.positionScale.xyz * patternData.positionScale.w);

    // Sum of the cell coordinates is even or odd in turn in every direction
    const bool isEvenCell = mod(cell.x + cell.y + cell.z, 2.0) < 1.0;

    patternData.result = isEvenCell ? patternData.color0.rgb : patternData.color1.rgb;
}
