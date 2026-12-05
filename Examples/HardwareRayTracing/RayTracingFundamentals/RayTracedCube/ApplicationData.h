/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    05.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <glm/glm.hpp>

#include "MathUtils.h"
#include "Vertex.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_traced_cube
{

struct CubeVertex
{
    glm::vec4 position; // xyz = Object space position, w = 1
    glm::vec4 normal;   // xyz = Object space normal, w = 0
};

// Vertex Data for Cube (each face has its own 4 vertices, so every face keeps its own normal)
// clang-format off
inline const std::vector<CubeVertex> vertices {
    // Front face (+Z)
    {glm::vec4{-0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}}, // 0
    {glm::vec4{ 0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}}, // 1
    {glm::vec4{ 0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}}, // 2
    {glm::vec4{-0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}}, // 3

    // Back face (-Z)
    {glm::vec4{ 0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}}, // 4
    {glm::vec4{-0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}}, // 5
    {glm::vec4{-0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}}, // 6
    {glm::vec4{ 0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}}, // 7

    // Left face (-X)
    {glm::vec4{-0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}}, // 8
    {glm::vec4{-0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}}, // 9
    {glm::vec4{-0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}}, // 10
    {glm::vec4{-0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}}, // 11

    // Right face (+X)
    {glm::vec4{ 0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}}, // 12
    {glm::vec4{ 0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}}, // 13
    {glm::vec4{ 0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}}, // 14
    {glm::vec4{ 0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}}, // 15

    // Top face (+Y)
    {glm::vec4{-0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 16
    {glm::vec4{ 0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 17
    {glm::vec4{ 0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 18
    {glm::vec4{-0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 19

    // Bottom face (-Y)
    {glm::vec4{-0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}}, // 20
    {glm::vec4{ 0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}}, // 21
    {glm::vec4{ 0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}}, // 22
    {glm::vec4{-0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}}  // 23
};
// clang-format on

// Index Data for Cube (counter-clockwise when the face is seen from outside)
// clang-format off
inline const std::vector<std::uint32_t> indices {
    0,  1,  2,  2,  3,  0,  // Front
    4,  5,  6,  6,  7,  4,  // Back
    8,  9,  10, 10, 11, 8,  // Left
    12, 13, 14, 14, 15, 12, // Right
    16, 17, 18, 18, 19, 16, // Top
    20, 21, 22, 22, 23, 20  // Bottom
};
// clang-format on

// Constants
inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 0.0f, 3.0f);
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kCubeRotationAngles = glm::vec3(25.0f, 35.0f, 0.0f); // Euler angles (in degree) of the instance
inline constexpr auto kCubeAlbedo = glm::vec3(0.85f, 0.45f, 0.20f);        // Diffuse color of the cube (linear)
inline constexpr auto kLightDirection = glm::vec3(0.4f, 1.0f, 0.6f);       // Direction towards the light (world space)
inline constexpr float kAmbientIntensity = 0.15f;
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Bottom color of the sky comes from ClearColor

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kMissShaderIndex = 1;
inline constexpr std::uint32_t kClosestHitShaderIndex = 2;

// Shader group indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenGroupIndex = 0;
inline constexpr std::uint32_t kMissGroupIndex = 1;
inline constexpr std::uint32_t kHitGroupIndex = 2;
inline constexpr std::uint32_t kShaderGroupCount = 3;

struct CameraPushConstants
{
    glm::mat4 viewInverse; // Transforms camera-space to world-space
    glm::mat4 projInverse; // Transforms clip-space to camera-space
};

struct alignas(16) SceneUbo
{
    glm::vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    glm::vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    glm::vec4 lightDirection; // xyz = Normalized direction towards the light (world-space), w = Ambient intensity
    glm::vec4 albedo;         // rgb = Diffuse color of the cube
};

} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_traced_cube
