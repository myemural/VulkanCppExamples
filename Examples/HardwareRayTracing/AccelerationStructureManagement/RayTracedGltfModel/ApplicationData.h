/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    14.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <glm/glm.hpp>

#include "Material.h"
#include "SceneConfig.h"

namespace examples::hardware_ray_tracing::acceleration_structure_management::ray_traced_gltf_model
{

inline const std::vector enabledMaterialComponents{common::scene::MaterialComponent::ALBEDO_COLOR_VEC4,
                                                   common::scene::MaterialComponent::ROUGHNESS_FLOAT,
                                                   common::scene::MaterialComponent::METALLIC_FLOAT,
                                                   common::scene::MaterialComponent::UV_SCALE_FLOAT,
                                                   common::scene::MaterialComponent::ALBEDO_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::ROUGHNESS_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::METALLIC_ROUGHNESS_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::NORMAL_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::EMISSIVE_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::AMBIENT_OCCLUSION_MAP_TEXTURE};

inline const std::vector attributeLayouts{
    std::pair(common::scene::AttributeType::POSITION, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TEXCOORD, common::scene::AccessorType::VEC2),
    std::pair(common::scene::AttributeType::NORMAL, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TANGENT, common::scene::AccessorType::VEC4)};

// Constants
inline constexpr float kFloorSize = 16.0f;
inline constexpr float kFloorUvScale = 4.0f;
inline constexpr auto kHelmetPosition = glm::vec3(0.0f, 0.95f, 0.0f);

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 1.6f, 4.0f);
inline constexpr auto kCameraStartPitch = -10.0f;                    // In degree
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kLightDirection = glm::vec3(0.5f, 0.4f, 0.4f); // Direction towards the light (world space)
inline constexpr auto kLightColor = glm::vec3(1.0f, 0.97f, 0.92f);
inline constexpr auto kLightIntensity = 6.0f;
inline constexpr auto kAmbientIntensity = 0.06f;
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Top color of the sky comes from ClearColor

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
    glm::vec4 lightColor;     // rgb = Light color, w = Light intensity
};

} // namespace examples::hardware_ray_tracing::acceleration_structure_management::ray_traced_gltf_model
