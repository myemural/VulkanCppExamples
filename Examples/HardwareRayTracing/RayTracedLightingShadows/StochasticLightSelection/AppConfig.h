/**
 * @file    AppConfig.h
 * @brief   This header file keeps example specific constants and settings.
 * @author  Mustafa Yemural (myemural)
 * @date    30.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::stochastic_light_selection
{
namespace constants
{
    // Shaders
    inline constexpr auto kRayGenShaderFile = "primary_ray.rgen.spv";
    inline constexpr auto kSkyMissShaderFile = "sky_gradient.rmiss.spv";
    inline constexpr auto kShadowMissShaderFile = "shadow.rmiss.spv";
    inline constexpr auto kClosestHitShaderFile = "pbr.rchit.spv";
    inline constexpr auto kAtrousFilterComputeShaderFile = "atrous_filter.comp.spv";
    inline constexpr auto kEmissiveFluxComputeShaderFile = "emissive_flux.comp.spv";
    inline constexpr auto kPresentVertexShaderFile = "fullscreen_triangle.vert.spv";
    inline constexpr auto kPresentFragmentShaderFile = "present.frag.spv";
    inline constexpr auto kRayGenShaderKey = "rgenPrimaryRay";
    inline constexpr auto kSkyMissShaderKey = "rmissSkyGradient";
    inline constexpr auto kShadowMissShaderKey = "rmissShadow";
    inline constexpr auto kClosestHitShaderKey = "rchitPbr";
    inline constexpr auto kAtrousFilterComputeShaderKey = "compAtrousFilter";
    inline constexpr auto kEmissiveFluxComputeShaderKey = "compEmissiveFlux";
    inline constexpr auto kPresentVertexShaderKey = "vertPresent";
    inline constexpr auto kPresentFragmentShaderKey = "fragPresent";

    // Buffers
    inline constexpr auto kSceneUniformBuffer = "sceneUniformBuffer";
    inline constexpr auto kFrameDataStorageBuffer = "frameDataStorageBuffer";
    inline constexpr auto kTriangleFluxStorageBuffer = "triangleFluxStorageBuffer";
    inline constexpr auto kEmitterStorageBuffer = "emitterStorageBuffer";
    inline constexpr auto kAliasTableStorageBuffer = "aliasTableStorageBuffer";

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

    // Descriptor Sets and Layouts
    inline constexpr auto kRayTraceDescSet = "rayTraceDescSet";
    inline constexpr auto kRayTraceDescSetLayout = "rayTraceDescSetLayout";
    inline constexpr auto kFilterDescSet = "filterDescSet";
    inline constexpr auto kFilterDescSetLayout = "filterDescSetLayout";
    inline constexpr auto kFluxDescSet = "fluxDescSet";
    inline constexpr auto kFluxDescSetLayout = "fluxDescSetLayout";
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
    inline constexpr auto kLanternModelPath = "Models/Lantern.glb";
    inline constexpr auto kSuzanneModelPath = "Models/SuzanneDetailed.glb";

    // Scene Objects
    inline constexpr auto kRootObject = "root";
    inline constexpr auto kRoomSurfacePrefix = "roomSurface";
    inline constexpr auto kMetalSphereObject = "metalSphere";
    inline constexpr auto kMetalCubeObject = "metalCube";
    inline constexpr auto kSceneObjectPrefix = "sceneObject";
    inline constexpr auto kLanternPrefix = "lantern";
    inline constexpr auto kSuzannePrefix = "suzanne";
    inline constexpr auto kAreaLightPrefix = "areaLight";
} // namespace constants

namespace AppSettings
{
    constexpr auto ClearColor = "AppSettings.ClearColor";
    constexpr auto MouseSensitivity = "AppSettings.MouseSensitivity";
    constexpr auto CameraSpeed = "AppSettings.CameraSpeed";
} // namespace AppSettings
} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::stochastic_light_selection
