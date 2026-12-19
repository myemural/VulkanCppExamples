/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    20.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <array>

#include <glm/glm.hpp>

#include "Material.h"
#include "SceneConfig.h"

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_shadows_multiple
{

inline const std::vector enabledMaterialComponents{
    common::scene::MaterialComponent::ALBEDO_COLOR_VEC4,     common::scene::MaterialComponent::EMISSIVE_COLOR_VEC4,
    common::scene::MaterialComponent::ROUGHNESS_FLOAT,       common::scene::MaterialComponent::METALLIC_FLOAT,
    common::scene::MaterialComponent::UV_SCALE_FLOAT,        common::scene::MaterialComponent::ALBEDO_MAP_TEXTURE,
    common::scene::MaterialComponent::ROUGHNESS_MAP_TEXTURE, common::scene::MaterialComponent::METALLIC_MAP_TEXTURE,
    common::scene::MaterialComponent::NORMAL_MAP_TEXTURE};

inline const std::vector attributeLayouts{
    std::pair(common::scene::AttributeType::POSITION, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TEXCOORD, common::scene::AccessorType::VEC2),
    std::pair(common::scene::AttributeType::NORMAL, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TANGENT, common::scene::AccessorType::VEC4)};

enum class LightType : std::int32_t
{
    DIRECTIONAL = 0,
    POINT = 1,
    SPOT = 2
};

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
inline constexpr auto kDirectionalLightDirection = glm::vec3(-0.7f, -0.6f, -0.4f); // Direction the light travels to
inline constexpr auto kDirectionalLightColor = glm::vec3(1.0f, 0.95f, 0.85f);
inline constexpr auto kDirectionalLightIntensity = 1.0f;
inline constexpr auto kAmbientColor = glm::vec3(0.03f, 0.035f, 0.045f);
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Top color of the sky comes from ClearColor

inline constexpr std::array kPointLightPositions{glm::vec3(6.5f, 1.5f, 0.0f), glm::vec3(0.0f, 1.5f, 6.5f),
                                                 glm::vec3(-6.5f, 1.5f, 0.0f), glm::vec3(0.0f, 1.5f, -6.5f)};
inline constexpr std::array kPointLightColors{glm::vec3(1.0f, 0.25f, 0.2f), glm::vec3(0.25f, 1.0f, 0.3f),
                                              glm::vec3(0.3f, 0.45f, 1.0f), glm::vec3(1.0f, 0.85f, 0.3f)};
inline constexpr float kPointLightIntensity = 12.0f;
inline constexpr float kPointLightRange = 9.0f;
inline constexpr float kPointLightIndicatorScale = 0.3f;

inline constexpr std::array kSpotLightColors{glm::vec3(1.0f, 1.0f, 0.95f), glm::vec3(0.6f, 0.9f, 1.0f)};
inline constexpr float kSpotLightIntensity = 40.0f;
inline constexpr float kSpotLightRange = 14.0f;
inline constexpr float kSpotLightInnerConeAngle = 15.0f; // In degree
inline constexpr float kSpotLightOuterConeAngle = 25.0f; // In degree
inline constexpr float kSpotLightCircleRadius = 4.0f;    // Radius of the circle the spot lights move on
inline constexpr float kSpotLightHeight = 4.5f;
inline constexpr float kSpotLightTargetRadius = 1.5f; // Spot lights look at a point on this circle on the floor
inline constexpr float kSpotLightAngularSpeed = 0.5f; // In radian per second
inline constexpr auto kSpotLightIndicatorScale = glm::vec3(0.4f, 0.6f, 0.4f);

inline constexpr std::uint32_t kLightCount = 1U + kPointLightPositions.size() + kSpotLightColors.size();
inline constexpr std::uint32_t kFirstPointLightIndex = 1U;
inline constexpr std::uint32_t kFirstSpotLightIndex = kFirstPointLightIndex + kPointLightPositions.size();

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

inline constexpr std::uint8_t kShadowCasterMask = 0x01;
inline constexpr std::uint8_t kLightIndicatorMask = 0x02;

struct LightGpu
{
    glm::vec3 color{1.0f};          // Linear color of the light
    float intensity = 1.0f;         // Multiplier of the color (radiance scale)
    glm::vec3 position{0.0f};       // World position (point and spot)
    float range = 0.0f;             // Distance where the light reaches zero (point and spot)
    glm::vec3 direction{0.0f};      // Normalized direction the light travels to (directional and spot)
    std::int32_t type = 0;          // LightType
    float cosInnerConeAngle = 1.0f; // Full intensity inside this angle (spot)
    float cosOuterConeAngle = 1.0f; // Zero intensity outside this angle (spot)
    float padding0 = 0.0f;
    float padding1 = 0.0f;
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
    glm::vec4 ambientColor;   // rgb = Constant ambient light
    glm::uvec4 lightInfo;     // x = Light count in the light buffer
};

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_shadows_multiple
