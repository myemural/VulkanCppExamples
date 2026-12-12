/**
 * @file    AppConfig.h
 * @brief   This header file keeps example specific constants and settings.
 * @author  Mustafa Yemural (myemural)
 * @date    12.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_query_basics
{
namespace constants
{
    // Shaders
    inline constexpr auto kVertexShaderFile = "fullscreen_triangle.vert.spv";
    inline constexpr auto kFragmentShaderFile = "ray_query_scene.frag.spv";
    inline constexpr auto kVertexShaderKey = "vertFullscreenTriangle";
    inline constexpr auto kFragmentShaderKey = "fragRayqueryScene";

    // Buffers
    inline constexpr auto kVertexBuffer = "vertexBuffer";
    inline constexpr auto kIndexBuffer = "indexBuffer";
    inline constexpr auto kMeshInfoBuffer = "meshInfoBuffer";
    inline constexpr auto kInstanceBuffer = "instanceBuffer";
    inline constexpr auto kSceneUniformBuffer = "sceneUniformBuffer";

    // Acceleration Structures
    inline constexpr auto kCubeBlas = "cubeBlas";
    inline constexpr auto kPlaneBlas = "planeBlas";
    inline constexpr auto kSceneTlas = "sceneTlas";

    // Descriptor Sets and Layouts
    inline constexpr auto kSceneDescSet = "sceneDescSet";
    inline constexpr auto kSceneDescSetLayout = "sceneDescSetLayout";
} // namespace constants

namespace AppSettings
{
    constexpr auto ClearColor = "AppSettings.ClearColor";
    constexpr auto MouseSensitivity = "AppSettings.MouseSensitivity";
    constexpr auto CameraSpeed = "AppSettings.CameraSpeed";
} // namespace AppSettings
} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_query_basics
