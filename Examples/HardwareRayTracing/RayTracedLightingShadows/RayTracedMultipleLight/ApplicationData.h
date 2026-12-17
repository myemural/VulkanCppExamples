/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    17.12.2026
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

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_multiple_light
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
inline constexpr float kCenterSphereScale = 1.6f;

// Directional light
inline constexpr auto kDirectionalLightDirection = glm::vec3(-0.4f, -1.0f, -0.3f); // Direction the light travels to
inline constexpr auto kDirectionalLightColor = glm::vec3(1.0f, 0.95f, 0.85f);
inline constexpr float kDirectionalLightIntensity = 0.8f;

// Point lights
inline constexpr std::array kPointLightPositions{glm::vec3(-6.0f, 1.5f, -5.0f), glm::vec3(6.0f, 1.5f, -5.0f),
                                                 glm::vec3(-6.0f, 1.5f, 5.0f), glm::vec3(6.0f, 1.5f, 5.0f)};
inline constexpr std::array kPointLightColors{glm::vec3(1.0f, 0.25f, 0.2f), glm::vec3(0.25f, 1.0f, 0.3f),
                                              glm::vec3(0.3f, 0.45f, 1.0f), glm::vec3(1.0f, 0.85f, 0.3f)};
inline constexpr float kPointLightIntensity = 12.0f;
inline constexpr float kPointLightRange = 9.0f;
inline constexpr float kPointLightIndicatorScale = 0.3f;

// Spot lights
inline constexpr std::array kSpotLightColors{glm::vec3(1.0f, 1.0f, 0.95f), glm::vec3(0.6f, 0.9f, 1.0f)};
inline constexpr float kSpotLightIntensity = 40.0f;
inline constexpr float kSpotLightRange = 14.0f;
inline constexpr float kSpotLightInnerConeAngle = 15.0f; // In degree
inline constexpr float kSpotLightOuterConeAngle = 25.0f; // In degree
inline constexpr float kSpotLightCircleRadius = 4.0f;    // Radius of the circle the spot lights move on
inline constexpr float kSpotLightHeight = 4.5f;
inline constexpr float kSpotLightTargetRadius = 1.5f;    // Spot lights look at a point on this circle on the floor
inline constexpr float kSpotLightAngularSpeed = 0.5f;    // In radian per second
inline constexpr auto kSpotLightIndicatorScale = glm::vec3(0.4f, 0.6f, 0.4f);

inline constexpr std::uint32_t kLightCount = 1U + kPointLightPositions.size() + kSpotLightColors.size();
inline constexpr std::uint32_t kFirstPointLightIndex = 1U;
inline constexpr std::uint32_t kFirstSpotLightIndex = kFirstPointLightIndex + kPointLightPositions.size();

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 6.0f, 13.0f);
inline constexpr float kCameraStartPitch = -25.0f; // In degree, camera looks down to the scene at the start
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kAmbientColor = glm::vec3(0.03f, 0.035f, 0.045f);
inline constexpr auto kSkyTopColor = glm::vec3(0.05f, 0.05f, 0.05f);

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kMissShaderIndex = 1;
inline constexpr std::uint32_t kClosestHitShaderIndex = 2;

// Shader group indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenGroupIndex = 0;
inline constexpr std::uint32_t kMissGroupIndex = 1;
inline constexpr std::uint32_t kHitGroupIndex = 2;
inline constexpr std::uint32_t kShaderGroupCount = 3;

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

struct SceneObjectInfo
{
    common::scene::BuiltinMeshType meshType;
    glm::vec3 position; // Center of the object
    glm::vec3 scale;
};

inline constexpr std::array kSceneObjects{
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(-3.0f, 0.6f, -1.0f), glm::vec3(1.2f)},
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(3.0f, 0.8f, -1.0f),
                    glm::vec3(1.0f, 1.6f, 1.0f)},
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(-1.8f, 0.5f, 2.6f), glm::vec3(1.0f)},
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(2.0f, 0.4f, 2.6f), glm::vec3(0.8f)}};

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_multiple_light
