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

[[vk::binding(0, 0)]] RaytracingAccelerationStructure topLevelAS;
[[vk::binding(1, 0)]] [[vk::image_format("rgba16f")]] RWTexture2D<float4> outRadiance;
[[vk::binding(2, 0)]] ConstantBuffer<SceneUbo> scene;

static const float kRayTMin = 0.001;
static const float kRayTMax = 10000.0;

[shader("raygeneration")]
void main()
{
    const uint2 launchId = DispatchRaysIndex().xy;
    const uint2 launchSize = DispatchRaysDimensions().xy;

    // Pixel center in normalized device coordinates ([-1, 1], y is down because of the flipped projection)
    const float2 pixelCenter = float2(launchId) + float2(0.5, 0.5);
    const float2 ndc = pixelCenter / float2(launchSize) * 2.0 - 1.0;

    // Camera position and the direction through the pixel in world space
    const float4 origin = mul(scene.viewInverse, float4(0.0, 0.0, 0.0, 1.0));
    const float4 target = mul(scene.projInverse, float4(ndc, 1.0, 1.0));
    const float4 direction = mul(scene.viewInverse, float4(normalize(target.xyz / target.w), 0.0));

    RayDesc ray;
    ray.Origin = origin.xyz;
    ray.Direction = direction.xyz;
    ray.TMin = kRayTMin;
    ray.TMax = kRayTMax;

    RayPayload payload;
    payload.color = float3(0.0, 0.0, 0.0);

    // SBT record offset = 0, SBT record stride = 0, miss index = 0, payload location = 0
    TraceRay(topLevelAS, RAY_FLAG_FORCE_OPAQUE, 0xFF, 0, 0, 0, ray, payload);

    outRadiance[launchId] = float4(payload.color, 1.0);
}
