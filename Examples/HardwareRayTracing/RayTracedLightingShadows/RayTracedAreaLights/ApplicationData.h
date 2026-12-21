/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    21.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <array>


#include <glm/glm.hpp>

#include "BuiltinPrimitives.h"
#include "Material.h"
#include "SceneConfig.h"

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_area_lights
{

inline const std::vector enabledMaterialComponents{
    common::scene::MaterialComponent::ALBEDO_COLOR_VEC4,    common::scene::MaterialComponent::EMISSIVE_COLOR_VEC4,
    common::scene::MaterialComponent::ROUGHNESS_FLOAT,      common::scene::MaterialComponent::METALLIC_FLOAT,
    common::scene::MaterialComponent::UV_SCALE_FLOAT,       common::scene::MaterialComponent::EMISSIVE_STRENGTH_FLOAT,
    common::scene::MaterialComponent::ALBEDO_MAP_TEXTURE,   common::scene::MaterialComponent::ROUGHNESS_MAP_TEXTURE,
    common::scene::MaterialComponent::METALLIC_MAP_TEXTURE, common::scene::MaterialComponent::NORMAL_MAP_TEXTURE};

inline const std::vector attributeLayouts{
    std::pair(common::scene::AttributeType::POSITION, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TEXCOORD, common::scene::AccessorType::VEC2),
    std::pair(common::scene::AttributeType::NORMAL, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TANGENT, common::scene::AccessorType::VEC4)};

// Sampling techniques of the light sample points (same values in the closest hit shader)
enum class SamplingTechnique : std::uint32_t
{
    WHITE_NOISE = 0,     // Independent random numbers (hash) for every sample
    LOW_DISCREPANCY = 1, // R2 sequence, shifted with a random offset for every pixel
    BLUE_NOISE = 2       // Blue noise texture, shifted with the R2 sequence for every sample
};

// Constants
inline constexpr float kRoomHalfWidth = 5.0f;
inline constexpr float kRoomHeight = 6.0f;
inline constexpr float kRoomHalfDepth = 10.0f;
inline constexpr float kFloorUvScale = 4.0f;

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 3.0f, 9.0f);
inline constexpr float kCameraStartPitch = -6.0f; // In degree, camera looks down to the scene at the start
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kAmbientColor = glm::vec3(0.01f);
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f);

inline constexpr auto kCeilingLightPosition = glm::vec3(0.0f, kRoomHeight - 0.01f, -1.0f);
inline constexpr auto kCeilingLightSize = glm::vec2(3.0f, 2.0f); // Width (x) and depth (z)
inline constexpr auto kCeilingLightColor = glm::vec3(1.0f, 0.92f, 0.8f);
inline constexpr float kCeilingLightIntensity = 20.0f;           // Emissive strength

inline constexpr std::array kSphereLightPositions{glm::vec3(-4.0f, 2.8f, 2.0f), glm::vec3(4.0f, 2.8f, -4.0f)};
inline constexpr std::array kSphereLightColors{glm::vec3(0.0f, 0.0f, 0.9f), glm::vec3(0.9f, 0.0f, 0.9f)};
inline constexpr float kSphereLightIntensity = 40.0f; // Emissive strength
inline constexpr float kSphereLightRadius = 0.4f;

inline constexpr std::uint32_t kEmissiveObjectCount = 1U + kSphereLightPositions.size();

// Samples per pixel for each light
inline constexpr std::uint32_t kInitialSamplesPerPixel = 4U;
inline constexpr std::uint32_t kMinSamplesPerPixel = 1U;
inline constexpr std::uint32_t kMaxSamplesPerPixel = 64U;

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
    glm::vec4 ambientColor;   // rgb = Constant ambient light
    glm::uvec4 lightInfo; // x = Emissive object count, y = Samples per pixel, z = Sampling method, w = Blue noise tex
};

struct RoomSurfaceInfo
{
    glm::vec3 position;
    glm::vec3 eulerAngles;
    glm::vec3 scale;
    glm::vec3 albedo;
};

struct SceneObjectInfo
{
    common::scene::BuiltinMeshType meshType;
    glm::vec3 position; // Center of the object
    glm::vec3 scale;
    float yaw;          // In degree
    glm::vec3 albedo;
    float roughness;
    float metallic;
};

// Floor, ceiling, back, front, left and right surfaces of the room
inline constexpr std::array kRoomSurfaces{
    RoomSurfaceInfo{glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(10.0f, 1.0f, 20.0f), glm::vec3(1.0f)},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight, 0.0f), glm::vec3(180.0f, 0.0f, 0.0f), glm::vec3(10.0f, 1.0f, 20.0f),
                    glm::vec3(0.8f)},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight * 0.5f, -kRoomHalfDepth), glm::vec3(90.0f, 0.0f, 0.0f),
                    glm::vec3(10.0f, 1.0f, 6.0f), glm::vec3(0.8f)},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight * 0.5f, kRoomHalfDepth), glm::vec3(-90.0f, 0.0f, 0.0f),
                    glm::vec3(10.0f, 1.0f, 6.0f), glm::vec3(0.8f)},
    RoomSurfaceInfo{glm::vec3(-kRoomHalfWidth, kRoomHeight * 0.5f, 0.0f), glm::vec3(0.0f, 0.0f, -90.0f),
                    glm::vec3(6.0f, 1.0f, 20.0f), glm::vec3(0.75f, 0.12f, 0.10f)},
    RoomSurfaceInfo{glm::vec3(kRoomHalfWidth, kRoomHeight * 0.5f, 0.0f), glm::vec3(0.0f, 0.0f, 90.0f),
                    glm::vec3(6.0f, 1.0f, 20.0f), glm::vec3(0.12f, 0.55f, 0.15f)}};

inline constexpr std::array kSceneObjects{
    SceneObjectInfo{common::scene::BuiltinMeshType::CONE, glm::vec3(2.3f, 0.8f, -2.5f), glm::vec3(1.6f),
                    0.0f, glm::vec3(0.15f, 0.35f, 0.80f), 0.2f, 1.0f},
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(1.4f, 0.45f, 0.8f), glm::vec3(0.9f), 0.0f,
                    glm::vec3(0.20f, 0.70f, 0.25f), 0.3f, 0.0f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(-1.0f, 0.35f, 1.2f), glm::vec3(0.7f), -25.0f,
                    glm::vec3(0.90f, 0.45f, 0.10f), 0.6f, 0.5f}};

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_area_lights
