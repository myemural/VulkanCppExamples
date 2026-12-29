/**
 * @file    AppConfig.h
 * @brief   This header file keeps example specific constants and settings.
 * @author  Mustafa Yemural (myemural)
 * @date    29.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::temporal_reprojection_denoising
{
namespace constants
{
    // Shaders
    inline constexpr auto kRayGenShaderFile = "primary_ray.rgen.spv";
    inline constexpr auto kSkyMissShaderFile = "sky_gradient.rmiss.spv";
    inline constexpr auto kShadowMissShaderFile = "shadow.rmiss.spv";
    inline constexpr auto kClosestHitShaderFile = "pbr.rchit.spv";
    inline constexpr auto kTemporalAccumulationComputeShaderFile = "temporal_accumulation.comp.spv";
    inline constexpr auto kAtrousFilterComputeShaderFile = "atrous_filter.comp.spv";
    inline constexpr auto kPresentVertexShaderFile = "fullscreen_triangle.vert.spv";
    inline constexpr auto kPresentFragmentShaderFile = "present.frag.spv";
    inline constexpr auto kRayGenShaderKey = "rgenPrimaryRay";
    inline constexpr auto kSkyMissShaderKey = "rmissSkyGradient";
    inline constexpr auto kShadowMissShaderKey = "rmissShadow";
    inline constexpr auto kClosestHitShaderKey = "rchitPbr";
    inline constexpr auto kTemporalAccumulationComputeShaderKey = "compTemporalAccumulation";
    inline constexpr auto kAtrousFilterComputeShaderKey = "compAtrousFilter";
    inline constexpr auto kPresentVertexShaderKey = "vertPresent";
    inline constexpr auto kPresentFragmentShaderKey = "fragPresent";

    // Buffers
    inline constexpr auto kSceneUniformBuffer = "sceneUniformBuffer";
    inline constexpr auto kFrameDataStorageBuffer = "frameDataStorageBuffer";
    inline constexpr auto kReprojectionDataStorageBuffer = "reprojectionDataStorageBuffer";

    // Images and Image Views
    inline constexpr auto kNoisyImage = "noisyImage";
    inline constexpr auto kNoisyImageView = "noisyImageView";
    inline constexpr auto kNormalDepthImage = "normalDepthImage";
    inline constexpr auto kNormalDepthImageView = "normalDepthImageView";
    inline constexpr auto kAlbedoImage = "albedoImage";
    inline constexpr auto kAlbedoImageView = "albedoImageView";
    inline constexpr auto kMotionImage = "motionImage";
    inline constexpr auto kMotionImageView = "motionImageView";
    inline constexpr auto kPreviousNormalDepthImage = "previousNormalDepthImage";
    inline constexpr auto kPreviousNormalDepthImageView = "previousNormalDepthImageView";
    inline constexpr auto kTemporalImage = "temporalImage";
    inline constexpr auto kTemporalImageView = "temporalImageView";
    inline constexpr auto kTemporalLengthImage = "temporalLengthImage";
    inline constexpr auto kTemporalLengthImageView = "temporalLengthImageView";
    inline constexpr auto kHistoryImage = "historyImage";
    inline constexpr auto kHistoryImageView = "historyImageView";
    inline constexpr auto kHistoryLengthImage = "historyLengthImage";
    inline constexpr auto kHistoryLengthImageView = "historyLengthImageView";
    inline constexpr auto kFilteredImage = "filteredImage";
    inline constexpr auto kFilteredImageView = "filteredImageView";
    inline constexpr auto kAtrousPingImage = "atrousPingImage";
    inline constexpr auto kAtrousPingImageView = "atrousPingImageView";
    inline constexpr auto kAtrousPongImage = "atrousPongImage";
    inline constexpr auto kAtrousPongImageView = "atrousPongImageView";

    // Samplers
    inline constexpr auto kPresentSampler = "presentSampler";
    inline constexpr auto kTextureSampler = "textureSampler";

    // Descriptor Sets and Layouts
    inline constexpr auto kRayTraceDescSet = "rayTraceDescSet";
    inline constexpr auto kRayTraceDescSetLayout = "rayTraceDescSetLayout";
    inline constexpr auto kTemporalDescSet = "temporalDescSet";
    inline constexpr auto kTemporalDescSetLayout = "temporalDescSetLayout";
    inline constexpr auto kFilterDescSet = "filterDescSet";
    inline constexpr auto kFilterDescSetLayout = "filterDescSetLayout";
    inline constexpr auto kPresentDescSet = "presentDescSet";
    inline constexpr auto kPresentDescSetLayout = "presentDescSetLayout";

    // Textures
    inline constexpr auto kMetalAlbedoTexturePath = "Textures/Metal_Damaged_001_basecolor.jpg";
    inline constexpr auto kMetalAlbedoTexture = "metalAlbedoTexture";
    inline constexpr auto kMetalNormalTexturePath = "Textures/Metal_Damaged_001_normal.jpg";
    inline constexpr auto kMetalNormalTexture = "metalNormalTexture";
    inline constexpr auto kMetalRoughnessTexturePath = "Textures/Metal_Damaged_001_roughness.jpg";
    inline constexpr auto kMetalRoughnessTexture = "metalRoughnessTexture";
    inline constexpr auto kMetalMetallicTexturePath = "Textures/Metal_Damaged_001_metallic.jpg";
    inline constexpr auto kMetalMetallicTexture = "metalMetallicTexture";

    inline constexpr auto kBlueNoiseTexturePath = "Textures/BlueNoise_128x128_RG.png";
    inline constexpr auto kBlueNoiseTexture = "blueNoiseTexture";

    // Models
    inline constexpr auto kSuzanneModelPath = "Models/SuzanneDetailed.glb";

    // Scene Objects
    inline constexpr auto kRootObject = "root";
    inline constexpr auto kRoomSurfacePrefix = "roomSurface";
    inline constexpr auto kSceneObjectPrefix = "sceneObject";
    inline constexpr auto kMovingObject = "movingObject";
    inline constexpr auto kSuzannePrefix = "suzanne";
    inline constexpr auto kAreaLightObjectPrefix = "areaLight";
} // namespace constants

namespace AppSettings
{
    constexpr auto ClearColor = "AppSettings.ClearColor";
    constexpr auto MouseSensitivity = "AppSettings.MouseSensitivity";
    constexpr auto CameraSpeed = "AppSettings.CameraSpeed";
} // namespace AppSettings
} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::temporal_reprojection_denoising
