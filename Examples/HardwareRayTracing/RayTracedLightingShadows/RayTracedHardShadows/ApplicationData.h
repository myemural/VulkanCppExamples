/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    19.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <glm/glm.hpp>

#include "Material.h"
#include "SceneConfig.h"

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_hard_shadows
{

inline const std::vector enabledMaterialComponents{
    common::scene::MaterialComponent::ALBEDO_COLOR_VEC4,    common::scene::MaterialComponent::ROUGHNESS_FLOAT,
    common::scene::MaterialComponent::METALLIC_FLOAT,       common::scene::MaterialComponent::UV_SCALE_FLOAT,
    common::scene::MaterialComponent::ALBEDO_MAP_TEXTURE,   common::scene::MaterialComponent::ROUGHNESS_MAP_TEXTURE,
    common::scene::MaterialComponent::METALLIC_MAP_TEXTURE, common::scene::MaterialComponent::NORMAL_MAP_TEXTURE};

inline const std::vector attributeLayouts{
    std::pair(common::scene::AttributeType::POSITION, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TEXCOORD, common::scene::AccessorType::VEC2),
    std::pair(common::scene::AttributeType::NORMAL, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TANGENT, common::scene::AccessorType::VEC4)};

// Constants
inline constexpr float kFloorSize = 20.0f;
inline constexpr float kFloorUvScale = 5.0f;
inline constexpr float kCenterSphereScale = 2.0f;
inline constexpr std::uint32_t kOrbitCubeCount = 6U;
inline constexpr float kOrbitRadius = 3.2f;
inline constexpr float kOrbitHeight = 1.0f;
inline constexpr float kOrbitCubeScale = 0.7f;
inline constexpr float kBouncingRingRadius = 5.5f; // Bouncing spheres are placed on a ring around the center
inline constexpr float kBouncingSphereScale = 0.8f;
inline constexpr std::array kBouncingSphereColors{glm::vec3(0.80f, 0.10f, 0.10f), glm::vec3(0.10f, 0.55f, 0.15f),
                                                  glm::vec3(0.10f, 0.30f, 0.80f), glm::vec3(0.90f, 0.65f, 0.10f)};
inline constexpr float kBouncingSphereRoughness = 0.35f;

inline constexpr auto kPillarCount = 4U;
inline constexpr auto kPillarRingRadius = 7.5f;
inline constexpr auto kPillarScale = glm::vec3(0.5f, 3.0f, 0.5f);
inline constexpr auto kPillarColor = glm::vec3(0.75f, 0.72f, 0.68f);

inline constexpr float kOrbitSpeed = 30.0f;        // In degree per second, rotation of the orbit group
inline constexpr float kCubeSpinSpeed = 90.0f;     // In degree per second, rotation of each cube around itself
inline constexpr float kBounceHeight = 1.5f;       // Maximum height of the bottom of the spheres from the floor
inline constexpr float kBounceSpeed = 3.0f;        // In radian per second
inline constexpr float kBouncePhaseOffset = 1.57f; // Phase difference between two neighbor spheres (in radian)

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 4.5f, 11.0f);
inline constexpr auto kCameraStartPitch = -20.0f;  // In degree
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kLightDirection = glm::vec3(0.5f, 0.4f, 0.4f); // Direction towards the light (world space)
inline constexpr auto kLightColor = glm::vec3(1.0f, 0.97f, 0.92f);
inline constexpr auto kLightIntensity = 6.0f;
inline constexpr auto kAmbientIntensity = 0.06f;
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Top color of the sky comes from ClearColor

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kSkyMissShaderIndex = 1;
inline constexpr std::uint32_t kShadowMissShaderIndex = 2;
inline constexpr std::uint32_t kClosestHitShaderIndex = 3;

// Shader group indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenGroupIndex = 0;
inline constexpr std::uint32_t kSkyMissGroupIndex = 1;
inline constexpr std::uint32_t kShadowMissGroupIndex = 2;
inline constexpr std::uint32_t kHitGroupIndex = 3;
inline constexpr std::uint32_t kShaderGroupCount = 4;

inline constexpr std::uint32_t kMaxRayRecursionDepth = 2;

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

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_hard_shadows
