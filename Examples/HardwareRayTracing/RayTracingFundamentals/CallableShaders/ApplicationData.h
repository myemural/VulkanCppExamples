/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    10.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <glm/glm.hpp>

#include "MathUtils.h"
#include "Vertex.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::callable_shaders
{

struct MeshVertex
{
    glm::vec4 position; // xyz = Object space position, w = 1
    glm::vec4 normal;   // xyz = Object space normal, w = 0
};

struct BlinnPhongMaterial
{
    glm::vec4 diffuseColor;        // rgb = Diffuse Color
    glm::vec4 specularColor;       // rgb = Specular Color, a = Shininess
    glm::vec4 patternColor;        // rgb = Second color of the pattern, w = Pattern scale (cells per object unit)
    std::uint32_t patternCallable; // Index of the pattern callable in the callable region of the SBT
    std::uint32_t _padding[3];
};

// Vertex Data for Cube (each face has its own 4 vertices, so every face keeps its own normal)
// clang-format off
inline const std::vector<MeshVertex> cubeVertices {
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
inline const std::vector<std::uint32_t> cubeIndices {
    0,  1,  2,  2,  3,  0,  // Front
    4,  5,  6,  6,  7,  4,  // Back
    8,  9,  10, 10, 11, 8,  // Left
    12, 13, 14, 14, 15, 12, // Right
    16, 17, 18, 18, 19, 16, // Top
    20, 21, 22, 22, 23, 20  // Bottom
};
// clang-format on

// Vertex Data for Plane (lies on the XZ plane, faces +Y)
// clang-format off
inline const std::vector<MeshVertex> planeVertices {
    {glm::vec4{-0.5f, 0.0f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 0
    {glm::vec4{ 0.5f, 0.0f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 1
    {glm::vec4{ 0.5f,  0.0f,  -0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 2
    {glm::vec4{-0.5f,  0.0f,  -0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}}, // 3
};
// clang-format on

// Index Data for Plane (counter-clockwise when seen from above)
// clang-format off
inline const std::vector<std::uint32_t> planeIndices {
    0,  1,  2,  2,  3,  0
};
// clang-format on

// Constants
inline constexpr auto kPlaneMeshIndex = 0U;
inline constexpr auto kCubeMeshIndex = 1U;
inline constexpr auto kMeshCount = 2U;

inline constexpr auto kGroundMaterialIndex = 0U;
inline constexpr auto kFirstCubeMaterialIndex = 1U;

inline constexpr auto kPlaneSize = 20.0f;          // Edge length og the ground plane
inline constexpr auto kCubeGridSize = 5;           // Cubes are placed on the kCubeGridSize x kCubeGridSize grid
inline constexpr auto kCubeGridSpacing = 2.5f;     // Distance between the centers of two neighbor grid cells
inline constexpr auto kCubeMinScale = 0.5f;        // Smallest uniform scale of a cube
inline constexpr auto kCubeScaleStep = 0.2f;       // Scale difference between two sizes
inline constexpr auto kCubeScaleVariations = 5;    // Number of different cube sizes
inline constexpr auto kCubeYawStepDegrees = 17.0f; // Yaw difference between two consecutive cubes
inline constexpr auto kPillarFrequency = 3;        // Every third cube is stretched along Y (non-uniform scale)
inline constexpr auto kPillarHeightScale = 2.5f;   // Height multiplier of the stretched cube
inline constexpr auto kInstanceCount = 1U + kCubeGridSize * kCubeGridSize; // One plane and the cube grid

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 5.0f, 13.0f);
inline constexpr auto kCameraStartPitch = -20.0f;                          // In degree
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kLightDirection = glm::vec3(0.4f, 0.4f, 0.4f);       // Direction towards the light (world space)
inline constexpr auto kAmbientIntensity = 0.15f;
inline constexpr auto kSpecularColor = glm::vec3(0.6f, 0.6f, 0.6f);
inline constexpr auto kShininess = 32.0f;
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Top color of the sky comes from ClearColor

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kMissShaderIndex = 1;
inline constexpr std::uint32_t kClosestHitShaderIndex = 2;
inline constexpr std::uint32_t kCheckerCallableShaderIndex = 3;
inline constexpr std::uint32_t kStripesCallableShaderIndex = 4;
inline constexpr std::uint32_t kDotsCallableShaderIndex = 5;

// Shader group indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenGroupIndex = 0;
inline constexpr std::uint32_t kMissGroupIndex = 1;
inline constexpr std::uint32_t kHitGroupIndex = 2;
inline constexpr std::uint32_t kCheckerCallableGroupIndex = 3;
inline constexpr std::uint32_t kStripesCallableGroupIndex = 4;
inline constexpr std::uint32_t kDotsCallableGroupIndex = 5;
inline constexpr std::uint32_t kShaderGroupCount = 6;

// Callable record indices in the callable region of the SBT
inline constexpr std::uint32_t kCheckerCallableIndex = 0;
inline constexpr std::uint32_t kStripesCallableIndex = 1;
inline constexpr std::uint32_t kDotsCallableIndex = 2;
inline constexpr std::uint32_t kCallableCount = 3;

struct MeshInfo
{
    std::uint32_t firstIndex;   // Index of the first index of the mesh in the shared index buffer
    std::uint32_t vertexOffset; // Index of the first vertex of the mesh in the shared vertex buffer
};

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
};

// Materials of the scene
// clang-format off
inline const std::vector<BlinnPhongMaterial> materials {
    {glm::vec4{0.35f, 0.35f, 0.38f, 1.0f}, glm::vec4{0.10f, 0.10f, 0.10f,   8.0f},
        glm::vec4{0.85f, 0.85f, 0.85f, 10.0f}, kCheckerCallableIndex}, // 0: Ground (gray and white checker)
    {glm::vec4{0.85f, 0.45f, 0.20f, 1.0f}, glm::vec4{0.30f, 0.30f, 0.30f,  32.0f},
    glm::vec4{0.90f, 0.90f, 0.90f, 6.0f}, kStripesCallableIndex}, // 1: Orange and white sprites
    {glm::vec4{0.15f, 0.35f, 0.85f, 1.0f}, glm::vec4{0.60f, 0.60f, 0.60f,  64.0f},
    glm::vec4{0.95f, 0.95f, 0.95f, 3.0f}, kDotsCallableIndex},    // 2: White dots on blue
    {glm::vec4{0.75f, 0.12f, 0.10f, 1.0f}, glm::vec4{0.40f, 0.40f, 0.40f, 48.0f},
    glm::vec4{0.05f, 0.05f, 0.05f, 4.0f}, kCheckerCallableIndex}  // 3: Red and black checker
};
// clang-format on

} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::callable_shaders
