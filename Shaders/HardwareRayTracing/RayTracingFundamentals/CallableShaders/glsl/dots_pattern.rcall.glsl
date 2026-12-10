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
    const vec3 absNormal = abs(patternData.normal.xyz);

    // Project the position onto the plane of the face (drop the dominant axis of the normal)
    vec2 faceCoordinate;
    if (absNormal.x >= absNormal.y && absNormal.x >= absNormal.z) {
        faceCoordinate = position.yz;
    } else if (absNormal.y >= absNormal.z) {
        faceCoordinate = position.xz;
    } else {
        faceCoordinate = position.xy;
    }

    // Distance to the center of the grid cell decides whether the point is inside the dot
    const vec2 cellPosition = fract(faceCoordinate * patternData.positionScale.w) - 0.5;
    const bool isInsideDot = length(cellPosition) < 0.3;

    patternData.result = isInsideDot ? patternData.color1.rgb : patternData.color0.rgb;
}
