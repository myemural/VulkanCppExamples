// ------------------------------------------------------------------------
// Author: Mustafa Yemural
// Description:
// ------------------------------------------------------------------------
// Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
// Licensed under the MIT License.
// ------------------------------------------------------------------------

struct PSInput
{
    [[vk::location(0)]] float2 uv : TEXCOORD0;
};

[[vk::binding(0, 0)]] SamplerState radianceSampler;
[[vk::binding(0, 0)]] Texture2D radianceImage;

[shader("fragment")]
float4 main(PSInput input) : SV_Target
{
    return float4(radianceImage.Sample(radianceSampler, input.uv).rgb, 1.0);
}
