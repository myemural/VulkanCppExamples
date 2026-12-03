// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

struct RayPayload
{
    float3 color;
};

static const float3 kVertexColors[3] = {float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0)};

[shader("closesthit")]
void main(inout RayPayload payload, in BuiltInTriangleIntersectionAttributes attribs)
{
    // Barycentric coordinates of the hit point for vertex 1 and vertex 2
    const float2 hitBarycentrics = attribs.barycentrics;
    const float3 barycentrics = float3(1.0 - hitBarycentrics.x - hitBarycentrics.y, hitBarycentrics.x, hitBarycentrics.y);

    payload.color = kVertexColors[0] * barycentrics.x + kVertexColors[1] * barycentrics.y +
                    kVertexColors[2] * barycentrics.z;
}
