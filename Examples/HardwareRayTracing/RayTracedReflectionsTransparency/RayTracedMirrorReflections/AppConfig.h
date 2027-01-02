/**
 * @file    AppConfig.h
 * @brief   This header file keeps example specific constants and settings.
 * @author  Mustafa Yemural (myemural)
 * @date    02.01.2027
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

namespace examples::hardware_ray_tracing::ray_traced_reflections_transparency::ray_traced_mirror_reflections
{
namespace constants
{
    // Shaders
    inline constexpr auto kRayGenShaderFile = "primary_ray.rgen.spv";
    inline constexpr auto kEnvironmentMissShaderFile = "hdr_environment.rmiss.spv";
    inline constexpr auto kClosestHitShaderFile = "pbr.rchit.spv";
    inline constexpr auto kAtrousFilterComputeShaderFile = "atrous_filter.comp.spv";
    inline constexpr auto kPresentVertexShaderFile = "fullscreen_triangle.vert.spv";
    inline constexpr auto kPresentFragmentShaderFile = "present.frag.spv";
    inline constexpr auto kRayGenShaderKey = "rgenPrimaryRay";
    inline constexpr auto kEnvironmentMissShaderKey = "rmissEnvironment";
    inline constexpr auto kClosestHitShaderKey = "rchitPbr";
    inline constexpr auto kAtrousFilterComputeShaderKey = "compAtrousFilter";
    inline constexpr auto kPresentVertexShaderKey = "vertPresent";
    inline constexpr auto kPresentFragmentShaderKey = "fragPresent";

    // Buffers
    inline constexpr auto kSceneUniformBuffer = "sceneUniformBuffer";
    inline constexpr auto kFrameDataStorageBuffer = "frameDataStorageBuffer";

    // Images and Image Views
    inline constexpr auto kAccumulationImage = "accumulationImage";
    inline constexpr auto kAccumulationImageView = "accumulationImageView";
    inline constexpr auto kNormalDepthImage = "normalDepthImage";
    inline constexpr auto kNormalDepthImageView = "normalDepthImageView";
    inline constexpr auto kAlbedoImage = "albedoImage";
    inline constexpr auto kAlbedoImageView = "albedoImageView";
    inline constexpr auto kFilteredImage = "filteredImage";
    inline constexpr auto kFilteredImageView = "filteredImageView";
    inline constexpr auto kAtrousPingImage = "atrousPingImage";
    inline constexpr auto kAtrousPingImageView = "atrousPingImageView";
    inline constexpr auto kAtrousPongImage = "atrousPongImage";
    inline constexpr auto kAtrousPongImageView = "atrousPongImageView";

    // Samplers
    inline constexpr auto kPresentSampler = "presentSampler";
    inline constexpr auto kTextureSampler = "textureSampler";
    inline constexpr auto kEnvironmentSampler = "environmentSampler";

    // Descriptor Sets and Layouts
    inline constexpr auto kRayTraceDescSet = "rayTraceDescSet";
    inline constexpr auto kRayTraceDescSetLayout = "rayTraceDescSetLayout";
    inline constexpr auto kFilterDescSet = "filterDescSet";
    inline constexpr auto kFilterDescSetLayout = "filterDescSetLayout";
    inline constexpr auto kPresentDescSet = "presentDescSet";
    inline constexpr auto kPresentDescSetLayout = "presentDescSetLayout";

    // Textures
    inline constexpr auto kEnvironmentTexturePath = "Textures/sundowner_deck_2k.hdr";
    inline constexpr auto kEnvironmentTexture = "environmentTexture";
    inline constexpr auto kGroundAlbedoTexturePath = "Textures/Linoleum_Floor_001_basecolor.png";
    inline constexpr auto kGroundAlbedoTexture = "groundAlbedoTexture";
    inline constexpr auto kGroundNormalTexturePath = "Textures/Linoleum_Floor_001_normal.png";
    inline constexpr auto kGroundNormalTexture = "groundNormalTexture";
    inline constexpr auto kGroundRoughnessTexturePath = "Textures/Linoleum_Floor_001_roughness.png";
    inline constexpr auto kGroundRoughnessTexture = "groundRoughnessTexture";

    inline constexpr auto kBlueNoiseTexturePath = "Textures/BlueNoise_128x128_RG.png";
    inline constexpr auto kBlueNoiseTexture = "blueNoiseTexture";

    // Scene Objects
    inline constexpr auto kRootObject = "root";
    inline constexpr auto kGroundObject = "ground";
    inline constexpr auto kSceneObjectPrefix = "sceneObject";
} // namespace constants

namespace AppSettings
{
    constexpr auto ClearColor = "AppSettings.ClearColor";
    constexpr auto MouseSensitivity = "AppSettings.MouseSensitivity";
    constexpr auto CameraSpeed = "AppSettings.CameraSpeed";
} // namespace AppSettings
} // namespace examples::hardware_ray_tracing::ray_traced_reflections_transparency::ray_traced_mirror_reflections
