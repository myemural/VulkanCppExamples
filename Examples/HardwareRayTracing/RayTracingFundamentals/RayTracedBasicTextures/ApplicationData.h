/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    08.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <glm/glm.hpp>

#include "MathUtils.h"
#include "Vertex.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_traced_basic_textures
{

struct MeshVertex
{
    glm::vec4 position; // xyz = Object space position, w = 1
    glm::vec4 normal;   // xyz = Object space normal, w = 0
    glm::vec4 texCoord; // xy = Texture coordinate, zw = unused
};

struct BlinnPhongMaterial
{
    glm::vec4 diffuseColor;            // rgb = Diffuse Color
    glm::vec4 specularColor;           // rgb = Specular Color, a = Shininess
    std::uint32_t diffuseTextureIndex; // Index of the diffuse texture in the bindless texture array
    float uvScale;                     // Texture coordinates are multiplied with this value
    std::uint32_t _padding[2];
};

// Vertex Data for Cube (each face has its own 4 vertices, so every face keeps its own normal and texture coordinates)
// clang-format off
inline const std::vector<MeshVertex> cubeVertices {
    // Front face (+Z)
    {glm::vec4{-0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}, glm::vec4{1.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}, glm::vec4{1.0f, 0.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f,  1.0f, 0.0f}, glm::vec4{0.0f, 0.0f, 0.0f, 0.0f}},

    // Back face (-Z)
    {glm::vec4{ 0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}, glm::vec4{1.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}, glm::vec4{1.0f, 0.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  0.0f, -1.0f, 0.0f}, glm::vec4{0.0f, 0.0f, 0.0f, 0.0f}},

    // Left face (-X)
    {glm::vec4{-0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 0.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{-1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 0.0f, 0.0f, 0.0f}},

    // Right face (+X)
    {glm::vec4{ 0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 0.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 1.0f,  0.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 0.0f, 0.0f, 0.0f}},

    // Top face (+Y)
    {glm::vec4{-0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f,  0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 0.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f,  0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f,  1.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 0.0f, 0.0f, 0.0f}},

    // Bottom face (-Y)
    {glm::vec4{-0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f, -0.5f, -0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}, glm::vec4{1.0f, 0.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f, -0.5f,  0.5f, 1.0f}, glm::vec4{ 0.0f, -1.0f,  0.0f, 0.0f}, glm::vec4{0.0f, 0.0f, 0.0f, 0.0f}}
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
    {glm::vec4{-0.5f, 0.0f,  0.5f, 1.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f, 0.0f,  0.5f, 1.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}, glm::vec4{1.0f, 1.0f, 0.0f, 0.0f}},
    {glm::vec4{ 0.5f, 0.0f, -0.5f, 1.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}, glm::vec4{1.0f, 0.0f, 0.0f, 0.0f}},
    {glm::vec4{-0.5f, 0.0f, -0.5f, 1.0f}, glm::vec4{0.0f, 1.0f, 0.0f, 0.0f}, glm::vec4{0.0f, 0.0f, 0.0f, 0.0f}}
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

// Texture indices in the bindless texture array
inline constexpr std::uint32_t kWoodFloorTextureIndex = 0;
inline constexpr std::uint32_t kCrateTextureIndex = 1;
inline constexpr std::uint32_t kTextureCount = 2;

// Material indices
inline constexpr auto kGroundMaterialIndex = 0U;
inline constexpr auto kFirstCubeMaterialIndex = 1U;

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kMissShaderIndex = 1;
inline constexpr std::uint32_t kClosestHitShaderIndex = 2;

// Shader group indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenGroupIndex = 0;
inline constexpr std::uint32_t kMissGroupIndex = 1;
inline constexpr std::uint32_t kHitGroupIndex = 2;
inline constexpr std::uint32_t kShaderGroupCount = 3;

// Materials of the scene
// clang-format off
inline const std::vector<BlinnPhongMaterial> materials {
    {glm::vec4{1.0f, 1.0f, 1.0f, 1.0f}, glm::vec4{0.2f, 0.2f, 0.2f,   32.0f}, kWoodFloorTextureIndex, 6.0f}, // Ground (Wood floor)
    {glm::vec4{1.0f, 1.0f, 1.0f, 1.0f}, glm::vec4{0.05f, 0.05f, 0.05f,   8.0f}, kCrateTextureIndex, 1.0f},   // Matte crate
    {glm::vec4{1.0f, 1.0f, 1.0f, 1.0f}, glm::vec4{0.5f, 0.5f, 0.5f,   64.0f}, kCrateTextureIndex, 1.0f}      // Varnished crate
};
// clang-format on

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

} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_traced_basic_textures
