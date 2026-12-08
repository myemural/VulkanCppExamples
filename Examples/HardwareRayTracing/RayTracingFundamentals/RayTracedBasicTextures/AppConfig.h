/**
 * @file    AppConfig.h
 * @brief   This header file keeps example specific constants and settings.
 * @author  Mustafa Yemural (myemural)
 * @date    08.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_traced_basic_textures
{
namespace constants
{
    // Shaders
    inline constexpr auto kRayGenShaderFile = "primary_ray.rgen.spv";
    inline constexpr auto kMissShaderFile = "sky_gradient.rmiss.spv";
    inline constexpr auto kClosestHitShaderFile = "blinn_phong.rchit.spv";
    inline constexpr auto kPresentVertexShaderFile = "fullscreen_triangle.vert.spv";
    inline constexpr auto kPresentFragmentShaderFile = "present.frag.spv";
    inline constexpr auto kRayGenShaderKey = "rgenPrimaryRay";
    inline constexpr auto kMissShaderKey = "rmissSkyGradient";
    inline constexpr auto kClosestHitShaderKey = "rchitBlinnPhong";
    inline constexpr auto kPresentVertexShaderKey = "vertPresent";
    inline constexpr auto kPresentFragmentShaderKey = "fragPresent";

    // Buffers
    inline constexpr auto kVertexBuffer = "vertexBuffer";
    inline constexpr auto kIndexBuffer = "indexBuffer";
    inline constexpr auto kMeshInfoBuffer = "meshInfoBuffer";
    inline constexpr auto kInstanceInfoBuffer = "instanceInfoBuffer";
    inline constexpr auto kMaterialBuffer = "materialBuffer";
    inline constexpr auto kInstanceBuffer = "instanceBuffer";
    inline constexpr auto kSceneUniformBuffer = "sceneUniformBuffer";

    // Acceleration Structures
    inline constexpr auto kCubeBlas = "cubeBlas";
    inline constexpr auto kPlaneBlas = "planeBlas";
    inline constexpr auto kSceneTlas = "sceneTlas";

    // Images and Image Views
    inline constexpr auto kRadianceImage = "radianceImage";
    inline constexpr auto kRadianceImageView = "radianceImageView";
    inline constexpr auto kWoodFloorImage = "woodFloorImage";
    inline constexpr auto kWoodFloorImageView = "woodFloorImageView";
    inline constexpr auto kCrateImage = "crateImage";
    inline constexpr auto kCrateImageView = "crateImageView";

    // Samplers
    inline constexpr auto kPresentSampler = "presentSampler";
    inline constexpr auto kTextureSampler = "textureSampler";

    // Descriptor Sets and Layouts
    inline constexpr auto kRayTraceDescSet = "rayTraceDescSet";
    inline constexpr auto kRayTraceDescSetLayout = "rayTraceDescSetLayout";
    inline constexpr auto kPresentDescSet = "presentDescSet";
    inline constexpr auto kPresentDescSetLayout = "presentDescSetLayout";

    // Textures
    inline constexpr auto kWoodFloorTexturePath = "Textures/Wood_Floor_015_basecolor.png";
    inline constexpr auto kCrateTexturePath = "Textures/crate1_diffuse.png";
} // namespace constants

namespace AppSettings
{
    constexpr auto ClearColor = "AppSettings.ClearColor";
    constexpr auto MouseSensitivity = "AppSettings.MouseSensitivity";
    constexpr auto CameraSpeed = "AppSettings.CameraSpeed";
} // namespace AppSettings
} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_traced_basic_textures
