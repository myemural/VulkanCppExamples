/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    02.01.2027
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

namespace examples::hardware_ray_tracing::ray_traced_reflections_transparency::ray_traced_mirror_reflections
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
inline constexpr auto kGroundUvScale = 10.0f;

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 2.2f, 9.0f);
inline constexpr auto kCameraStartPitch = -8.0f;                                // In degree
inline constexpr auto kAccumulationImageFormat = VK_FORMAT_R32G32B32A32_SFLOAT; // Many frames are averaged
inline constexpr auto kGBufferImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kFilteredImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kLightDirection = glm::vec3(0.53f, 0.57f, 0.62f);         // Towards the light
inline constexpr auto kLightIrradiance = glm::vec3(1.0f, 0.85f, 0.7f) * 2.5f;
inline constexpr auto kAmbientColor = glm::vec3(0.17f, 0.21f, 0.28f);

// Samples per pixel for each light
inline constexpr std::uint32_t kInitialSamplesPerPixel = 4U;
inline constexpr std::uint32_t kMinSamplesPerPixel = 1U;
inline constexpr std::uint32_t kMaxSamplesPerPixel = 64U;

// Reflection count of a path (0 = only primary rays, mirrors stay black)
inline constexpr std::uint32_t kInitialBounceCount = 4U;
inline constexpr std::uint32_t kMaxBounceCount = 16U;

// History length is limited, after that the accumulation becomes an exponential moving average
inline constexpr std::uint32_t kMaxAccumulatedFrameCount = 4096U;

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kEnvironmentMissShaderIndex = 1;
inline constexpr std::uint32_t kClosestHitShaderIndex = 2;

// Shader group indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenGroupIndex = 0;
inline constexpr std::uint32_t kEnvironmentMissGroupIndex = 1;
inline constexpr std::uint32_t kHitGroupIndex = 2;
inline constexpr std::uint32_t kShaderGroupCount = 3;

// Reflections are traced in a loop of the ray generation shader, hit shaders don't trace rays
inline constexpr std::uint32_t kMaxRayRecursionDepth = 1;

// Compute shader work group size of the a-trous filter
inline constexpr std::uint32_t kFilterWorkGroupSize = 8;

inline constexpr std::uint32_t kAtrousMaxIterationCount = 5U;
inline constexpr float kAtrousBaseRadius = 32.0f;

struct FrameDataGpu
{
    glm::uvec4 frameInfo; // x = Frame number (changes the jitter), y = Accumulated frame count in the history
};

struct CameraPushConstants
{
    glm::mat4 viewInverse; // Transforms camera-space to world-space
    glm::mat4 projInverse; // Transforms clip-space to camera-space
};

struct FilterPushConstants
{
    std::uint32_t stepSize;    // Distance between the kernel taps in pixels (1, 2, 4, 8, 16)
    std::uint32_t inputImage;  // 0 = Accumulation image, 1 = Ping image, 2 = Pong image
    std::uint32_t outputImage; // 0 = Filtered image (last iteration), 1 = Ping image, 2 = Pong image
};

struct alignas(16) SceneUbo
{
    glm::vec4 lightDirection;  // xyz = Direction towards the directional light
    glm::vec4 lightIrradiance; // rgb = Irradiance of the light on a surface facing it
    glm::vec4 ambientColor;    // rgb = Constant ambient light
    glm::uvec4 renderInfo;     // x = Samples per pixel, y = Blue noise texture ID, z = Bounce count, w = HDR texture ID
};

struct SceneObjectInfo
{
    common::scene::BuiltinMeshType meshType;
    glm::vec3 position; // Center of the object
    glm::vec3 scale;
    float yaw;
    glm::vec3 albedo;
    float roughness;
    float metallic; // 1 = Mirror (roughness is not used), 0 = Diffuse
};

inline constexpr std::array kSceneObjects{
    // Two mirrors facing each other: Their reflections repeat as long as the bounce count allows
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(-4.5f, 1.75f, 0.0f), glm::vec3(0.1f, 3.5f, 9.0f),
                    0.0f, glm::vec3(0.95f), 0.0f, 1.0f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(4.5f, 1.75f, 0.0f), glm::vec3(0.1f, 3.5f, 9.0f),
                    0.0f, glm::vec3(0.95f), 0.0f, 1.0f},
    // Chrome, gold and copper spheres
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(-1.7f, 0.7f, 0.5f), glm::vec3(1.4f), 0.0f,
                    glm::vec3(0.95f, 0.93f, 0.88f), 0.0f, 1.0f},
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(0.0f, 0.9f, -1.6f), glm::vec3(1.8f), 0.0f,
                    glm::vec3(1.0f, 0.78f, 0.34f), 0.0f, 1.0f},
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(1.7f, 0.7f, 0.5f), glm::vec3(1.4f), 0.0f,
                    glm::vec3(0.95f, 0.64f, 0.54f), 0.0f, 1.0f},
    // Colored diffuse objects
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(-2.4f, 0.45f, -3.2f), glm::vec3(0.9f), 25.0f,
                    glm::vec3(0.80f, 0.15f, 0.10f), 0.5f, 0.0f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CONE, glm::vec3(2.4f, 0.6f, -3.0f), glm::vec3(0.9f, 1.2f, 0.9f),
                    0.0f, glm::vec3(0.20f, 0.70f, 0.25f), 0.5f, 0.0f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CYLINDER, glm::vec3(0.0f, 0.4f, 2.4f), glm::vec3(0.6f, 0.8f, 0.6f),
                    0.0f, glm::vec3(0.15f, 0.35f, 0.80f), 0.5f, 0.0f}};

} // namespace examples::hardware_ray_tracing::ray_traced_reflections_transparency::ray_traced_mirror_reflections
