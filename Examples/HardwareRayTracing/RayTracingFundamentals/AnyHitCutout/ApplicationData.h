/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    09.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <glm/glm.hpp>

#include "MathUtils.h"
#include "Vertex.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::any_hit_cutout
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
    std::uint32_t opacityTextureIndex; // Index of the opacity texture, kNoTextureIndex for opaque materials
    float uvScale;                     // Texture coordinates are multiplied with this value
    float alphaCutoff;                 // Hits with smaller opacity are ignored by the any-hit shader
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

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 2.5f, 6.0f);
inline constexpr auto kCameraStartPitch = -10.0f;                          // In degree
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kLightDirection = glm::vec3(0.4f, 0.4f, 0.4f);       // Direction towards the light (world space)
inline constexpr auto kAmbientIntensity = 0.15f;
inline constexpr auto kSpecularColor = glm::vec3(0.6f, 0.6f, 0.6f);
inline constexpr auto kShininess = 32.0f;
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Top color of the sky comes from ClearColor

// Texture indices in the bindless texture array
inline constexpr std::uint32_t kWallStoneTextureIndex = 0;
inline constexpr std::uint32_t kChainlinkTextureIndex = 1;
inline constexpr std::uint32_t kChainlinkOpacityTextureIndex = 2;
inline constexpr std::uint32_t kTextureCount = 3;
inline constexpr std::uint32_t kNoTextureIndex = 0xFFFFFFFF; // Material has no texture of that kind

// Material indices
inline constexpr auto kFloorMaterialIndex = 0U;
inline constexpr auto kStoneMaterialIndex = 1U;
inline constexpr auto kChainlinkMaterialIndex = 2U;

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kMissShaderIndex = 1;
inline constexpr std::uint32_t kClosestHitShaderIndex = 2;
inline constexpr std::uint32_t kAnyHitShaderIndex = 3;

// Shader group indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenGroupIndex = 0;
inline constexpr std::uint32_t kMissGroupIndex = 1;
inline constexpr std::uint32_t kHitGroupIndex = 2;
inline constexpr std::uint32_t kShaderGroupCount = 3;

// Ray flags of the primary rays
inline constexpr std::uint32_t kRayFlagsNone = 0x00;
inline constexpr std::uint32_t kRayFlagsOpaque = 0x01;

// Materials of the scene
// clang-format off
inline const std::vector<BlinnPhongMaterial> materials {
    {glm::vec4{1.0f, 1.0f, 1.0f, 1.0f}, glm::vec4{0.1f, 0.1f, 0.1f,   16.0f},
        kWallStoneTextureIndex, kNoTextureIndex, 4.0f, 0.0f}, // Floor
    {glm::vec4{1.0f, 1.0f, 1.0f, 1.0f}, glm::vec4{0.1f, 0.1f, 0.1f,   16.0f},
        kWallStoneTextureIndex, kNoTextureIndex, 1.0f, 0.0f}, // Stone for pillars
    {glm::vec4{1.0f, 1.0f, 1.0f, 1.0f}, glm::vec4{0.6f, 0.6f, 0.6f,   64.0f},
        kChainlinkTextureIndex, kChainlinkOpacityTextureIndex, 2.0f, 0.5f}     // Chainlink fence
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
    glm::uvec4 traceOptions;  // x = Ray flags of the primary rays (kRayFlagsNone or kRayFlagsOpaque)
};

struct SceneObjectDesc
{
    glm::vec3 position;
    glm::vec3 eulerAngles; // In degree, applied in X, Y, Z order
    glm::vec3 scale;
    std::uint32_t meshIndex;
    std::uint32_t materialIndex;
};

// Objects of the scene
// clang-format off
inline const std::vector<SceneObjectDesc> sceneObjects {
    // Floor
    {{ 0.0f, -0.5f,  -4.0f}, { 0.0f, 0.0f, 0.0f}, {8.0f, 1.0f, 16.0f}, kCubeMeshIndex,  kFloorMaterialIndex},
    // Pillars
    {{-2.5f,  1.5f,  -2.0f}, { 0.0f, 0.0f, 0.0f}, {1.0f, 3.0f,  1.0f}, kCubeMeshIndex,  kStoneMaterialIndex},
    {{ 2.5f,  1.5f,  -2.0f}, { 0.0f, 0.0f, 0.0f}, {1.0f, 3.0f,  1.0f}, kCubeMeshIndex,  kStoneMaterialIndex},
    {{-2.5f,  1.5f,  -6.0f}, { 0.0f, 0.0f, 0.0f}, {1.0f, 3.0f,  1.0f}, kCubeMeshIndex,  kStoneMaterialIndex},
    {{ 2.5f,  1.5f,  -6.0f}, { 0.0f, 0.0f, 0.0f}, {1.0f, 3.0f,  1.0f}, kCubeMeshIndex,  kStoneMaterialIndex},
    // Chainlink fences between the pillars
    {{ 0.0f,  1.5f,  -2.0f}, {90.0f, 0.0f, 0.0f}, {4.0f, 1.0f,  3.0f}, kPlaneMeshIndex, kChainlinkMaterialIndex},
    {{ 0.0f,  1.5f,  -6.0f}, {90.0f, 0.0f, 0.0f}, {4.0f, 1.0f,  3.0f}, kPlaneMeshIndex, kChainlinkMaterialIndex},
    // Cube behind the fences
    {{ 0.0f,  1.0f, -10.0f}, { 0.0f, 0.0f, 0.0f}, {2.0f, 2.0f,  2.0f}, kCubeMeshIndex,  kStoneMaterialIndex}
};
// clang-format on

} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::any_hit_cutout
