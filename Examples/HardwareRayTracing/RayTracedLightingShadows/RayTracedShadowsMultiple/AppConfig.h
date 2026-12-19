/**
 * @file    AppConfig.h
 * @brief   This header file keeps example specific constants and settings.
 * @author  Mustafa Yemural (myemural)
 * @date    20.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_shadows_multiple
{
namespace constants
{
    // Shaders
    inline constexpr auto kRayGenShaderFile = "primary_ray.rgen.spv";
    inline constexpr auto kSkyMissShaderFile = "sky_gradient.rmiss.spv";
    inline constexpr auto kShadowMissShaderFile = "shadow.rmiss.spv";
    inline constexpr auto kClosestHitShaderFile = "pbr.rchit.spv";
    inline constexpr auto kPresentVertexShaderFile = "fullscreen_triangle.vert.spv";
    inline constexpr auto kPresentFragmentShaderFile = "present.frag.spv";
    inline constexpr auto kRayGenShaderKey = "rgenPrimaryRay";
    inline constexpr auto kSkyMissShaderKey = "rmissSkyGradient";
    inline constexpr auto kShadowMissShaderKey = "rmissShadow";
    inline constexpr auto kClosestHitShaderKey = "rchitPbr";
    inline constexpr auto kPresentVertexShaderKey = "vertPresent";
    inline constexpr auto kPresentFragmentShaderKey = "fragPresent";

    // Buffers
    inline constexpr auto kSceneUniformBuffer = "sceneUniformBuffer";
    inline constexpr auto kLightStorageBuffer = "lightStorageBuffer";

    // Images and Image Views
    inline constexpr auto kRadianceImage = "radianceImage";
    inline constexpr auto kRadianceImageView = "radianceImageView";

    // Samplers
    inline constexpr auto kPresentSampler = "presentSampler";
    inline constexpr auto kTextureSampler = "textureSampler";

    // Descriptor Sets and Layouts
    inline constexpr auto kRayTraceDescSet = "rayTraceDescSet";
    inline constexpr auto kRayTraceDescSetLayout = "rayTraceDescSetLayout";
    inline constexpr auto kPresentDescSet = "presentDescSet";
    inline constexpr auto kPresentDescSetLayout = "presentDescSetLayout";

    // Textures
    inline constexpr auto kFloorAlbedoTexturePath = "Textures/Linoleum_Floor_001_basecolor.png";
    inline constexpr auto kFloorAlbedoTexture = "floorAlbedoTexture";
    inline constexpr auto kFloorNormalTexturePath = "Textures/Linoleum_Floor_001_normal.png";
    inline constexpr auto kFloorNormalTexture = "floorNormalTexture";
    inline constexpr auto kFloorRoughnessTexturePath = "Textures/Linoleum_Floor_001_roughness.png";
    inline constexpr auto kFloorRoughnessTexture = "floorRoughnessTexture";
    inline constexpr auto kMetalAlbedoTexturePath = "Textures/Metal_Damaged_001_basecolor.jpg";
    inline constexpr auto kMetalAlbedoTexture = "metalAlbedoTexture";
    inline constexpr auto kMetalNormalTexturePath = "Textures/Metal_Damaged_001_normal.jpg";
    inline constexpr auto kMetalNormalTexture = "metalNormalTexture";
    inline constexpr auto kMetalRoughnessTexturePath = "Textures/Metal_Damaged_001_roughness.jpg";
    inline constexpr auto kMetalRoughnessTexture = "metalRoughnessTexture";
    inline constexpr auto kMetalMetallicTexturePath = "Textures/Metal_Damaged_001_metallic.jpg";
    inline constexpr auto kMetalMetallicTexture = "metalMetallicTexture";

    // Scene Objects
    inline constexpr auto kRootObject = "root";
    inline constexpr auto kFloorObject = "floor";
    inline constexpr auto kCenterSphereObject = "centerSphere";
    inline constexpr auto kOrbitObject = "orbit";
    inline constexpr auto kOrbitCubeObject = "orbitCube";
    inline constexpr auto kBouncingSphereObject = "bouncingSphere";
    inline constexpr auto kPillarObject = "pillar";
    inline constexpr auto kPointLightObjectPrefix = "pointLight";
    inline constexpr auto kSpotlightObjectPrefix = "spotlight";
} // namespace constants

namespace AppSettings
{
    constexpr auto ClearColor = "AppSettings.ClearColor";
    constexpr auto MouseSensitivity = "AppSettings.MouseSensitivity";
    constexpr auto CameraSpeed = "AppSettings.CameraSpeed";
} // namespace AppSettings
} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_shadows_multiple
