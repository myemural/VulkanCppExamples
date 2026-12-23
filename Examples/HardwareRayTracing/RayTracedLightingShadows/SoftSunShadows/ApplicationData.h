/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    23.12.2026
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

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::soft_sun_shadows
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
inline constexpr auto kGroundSize = 40.0f;
inline constexpr auto kGroundAlbedo = glm::vec3(0.55f);

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 4.0f, 14.0f);
inline constexpr auto kCameraStartPitch = -15.0f;                               // In degree
inline constexpr auto kAccumulationImageFormat = VK_FORMAT_R32G32B32A32_SFLOAT; // Many frames are averaged
inline constexpr auto kGBufferImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kFilteredImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kAmbientColor = glm::vec3(0.12f, 0.14f, 0.18f);
inline constexpr auto kSkyTopColor = glm::vec3(0.25f, 0.45f, 0.80f);

inline constexpr auto kSunElevation = 30.0f;                                     // In degree
inline constexpr auto kSunStartAzimuth = 40.0f;                                  // In degree
inline constexpr auto kSunAzimuthSpeed = 8.0f;                                   // In degree per second
inline constexpr auto kSunIrradiance = glm::vec3(1.0f, 0.95f, 0.85f) * 3.0f;     // Same for every angular size
inline constexpr std::array kSunAngularDiameters{0.0f, 0.53f, 2.0f, 4.0f, 8.0f}; // In degree
inline constexpr std::size_t kInitialSunAngularDiameterIndex = 1;

inline constexpr auto kStoneAlbedo = glm::vec3(0.80f, 0.78f, 0.72f);

// Samples per pixel for each light
inline constexpr std::uint32_t kInitialSamplesPerPixel = 4U;
inline constexpr std::uint32_t kMinSamplesPerPixel = 1U;
inline constexpr std::uint32_t kMaxSamplesPerPixel = 64U;

// History length is limited, after that the accumulation becomes an exponential moving average
inline constexpr std::uint32_t kMaxAccumulatedFrameCount = 4096U;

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

// Compute shader work group size of the bilateral filter
inline constexpr std::uint32_t kFilterWorkGroupSize = 8;

struct FrameDataGpu
{
    glm::uvec4 frameInfo;    // x = Frame number (changes the noise), y = Accumulated frame count in the history
    glm::vec4 sunDirection;  // xyz = Direction towards the sun center, w = Cosine of the angular radius of the sun
    glm::vec4 sunIrradiance; // rgb = Irradiance of the sun on a surface facing it
};

struct CameraPushConstants
{
    glm::mat4 viewInverse; // Transforms camera-space to world-space
    glm::mat4 projInverse; // Transforms clip-space to camera-space
};

struct FilterPushConstants
{
    std::uint32_t filterEnabled;   // 0 = Accumulated image is copied without filtering
    std::uint32_t samplesPerPixel; // Sun samples in one frame, filter radius shrinks with the sample count
};

struct alignas(16) SceneUbo
{
    glm::vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    glm::vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    glm::vec4 ambientColor;   // rgb = Constant ambient light
    glm::uvec4 lightInfo;     // x = Samples per pixel, y = Blue noise texture ID
};

struct SceneObjectInfo
{
    common::scene::BuiltinMeshType meshType;
    glm::vec3 position; // Center of the object
    glm::vec3 scale;
    float yaw;
    glm::vec3 albedo;
    float roughness;
};

inline constexpr std::array kSceneObjects{
    // Colored primitives
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(-2.6f, 0.6f, 1.2f), glm::vec3(1.2f), 0.0f,
                    glm::vec3(0.20f, 0.70f, 0.25f), 0.3f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CONE, glm::vec3(-1.6f, 0.75f, -2.6f), glm::vec3(1.0f, 1.5f, 1.0f),
                    0.0f, glm::vec3(0.90f, 0.45f, 0.10f), 0.5f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(2.2f, 0.5f, -2.2f), glm::vec3(1.0f), -20.0f,
                    glm::vec3(0.15f, 0.35f, 0.80f), 0.6f},
    // Gate at the back: two pillars and a lintel
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(-1.8f, 2.0f, -6.0f),
                    glm::vec3(0.6f, 4.0f, 0.6f), 0.0f, kStoneAlbedo, 0.8f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(1.8f, 2.0f, -6.0f), glm::vec3(0.6f, 4.0f, 0.6f),
                    0.0f, kStoneAlbedo, 0.8f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(0.0f, 4.2f, -6.0f), glm::vec3(4.6f, 0.4f, 0.8f),
                    0.0f, kStoneAlbedo, 0.8f},
    // Row of thin poles in the front
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(-4.0f, 1.5f, 4.0f),
                    glm::vec3(0.15f, 3.0f, 0.15f), 0.0f, glm::vec3(0.6f), 0.5f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(-2.0f, 1.5f, 4.0f),
                    glm::vec3(0.15f, 3.0f, 0.15f), 0.0f, glm::vec3(0.6f), 0.5f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(0.0f, 1.5f, 4.0f),
                    glm::vec3(0.15f, 3.0f, 0.15f), 0.0f, glm::vec3(0.6f), 0.5f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(2.0f, 1.5f, 4.0f),
                    glm::vec3(0.15f, 3.0f, 0.15f), 0.0f, glm::vec3(0.6f), 0.5f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(4.0f, 1.5f, 4.0f),
                    glm::vec3(0.15f, 3.0f, 0.15f), 0.0f, glm::vec3(0.6f), 0.5f}};

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::soft_sun_shadows
