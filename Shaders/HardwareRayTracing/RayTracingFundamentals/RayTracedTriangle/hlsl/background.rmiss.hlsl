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

struct SceneUbo
{
    float4x4 viewInverse;
    float4x4 projInverse;
    float4 missColor;
};
[[vk::binding(2, 0)]] ConstantBuffer<SceneUbo> scene;

[shader("miss")]
void main(inout RayPayload payload)
{
    payload.color = scene.missColor.rgb;
}
