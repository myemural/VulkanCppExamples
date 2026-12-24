/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    24.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <array>

#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include "BuiltinPrimitives.h"
#include "Material.h"
#include "SceneConfig.h"

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::mesh_lights_emissive_textures
{

inline const std::vector enabledMaterialComponents{common::scene::MaterialComponent::ALBEDO_COLOR_VEC4,
                                                   common::scene::MaterialComponent::EMISSIVE_COLOR_VEC4,
                                                   common::scene::MaterialComponent::ROUGHNESS_FLOAT,
                                                   common::scene::MaterialComponent::METALLIC_FLOAT,
                                                   common::scene::MaterialComponent::UV_SCALE_FLOAT,
                                                   common::scene::MaterialComponent::EMISSIVE_STRENGTH_FLOAT,
                                                   common::scene::MaterialComponent::ALBEDO_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::ROUGHNESS_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::METALLIC_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::METALLIC_ROUGHNESS_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::NORMAL_MAP_TEXTURE,
                                                   common::scene::MaterialComponent::EMISSIVE_MAP_TEXTURE};

inline const std::vector attributeLayouts{
    std::pair(common::scene::AttributeType::POSITION, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TEXCOORD, common::scene::AccessorType::VEC2),
    std::pair(common::scene::AttributeType::NORMAL, common::scene::AccessorType::VEC3),
    std::pair(common::scene::AttributeType::TANGENT, common::scene::AccessorType::VEC4)};

enum class EmitterSamplingMode : std::uint32_t
{
    UNIFORM_TRIANGLE = 0,  // Triangle with equal probability (1 / triangle count), uniform point on it
    FLUX_TRIANGLE = 1,     // Triangle with probability flux / total flux (alias table), uniform point on it
    TEXTURE_IMPORTANCE = 2 // Like FLUX_TRIANGLE, but on the TV screen the point follows the brightness of the image
};

// Constants
inline constexpr float kRoomHalfWidth = 5.0f;
inline constexpr float kRoomHeight = 6.0f;
inline constexpr float kRoomHalfDepth = 10.0f;

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 2.2f, 5.0f);
inline constexpr float kCameraStartPitch = -8.0f;                               // In degree
inline constexpr auto kAccumulationImageFormat = VK_FORMAT_R32G32B32A32_SFLOAT; // Many frames are averaged
inline constexpr auto kGBufferImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kFilteredImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kAmbientColor = glm::vec3(0.01f);
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f);

inline constexpr auto kTvScreenPosition = glm::vec3(0.0f, 2.5f, -kRoomHalfDepth + 0.11f);
inline constexpr auto kTvScreenSize = glm::vec2(3.2f, 1.6f); // Width (x) and height (y)
inline constexpr auto kTvScreenStrength = 2.0f;             // Emissive strength of the screen material
inline constexpr auto kTvFramePosition = glm::vec3(0.0f, 2.5f, -kRoomHalfDepth + 0.05f);
inline constexpr auto kTvFrameScale = glm::vec3(3.4f, 1.8f, 0.1f);

inline constexpr std::array kLeftLanternPositions{glm::vec3(-3.8f, 0.0f, -4.8f), glm::vec3(-3.8f, 0.0f, 0.0f)};
inline constexpr std::array kRightLanternPositions{glm::vec3(3.8f, 0.0f, -4.8f), glm::vec3(3.8f, 0.0f, 0.0f)};

inline constexpr auto kEmissiveScale = 6.0f;
inline constexpr std::uint32_t kEmitterFlagTextureQuad = 1U;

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

// Compute shader work group sizes
inline constexpr std::uint32_t kFilterWorkGroupSize = 8;
inline constexpr std::uint32_t kFluxWorkGroupSize = 64;

struct ObjectTriangleRange
{
    std::uint32_t objectId;
    std::uint32_t firstTriangle;
    std::uint32_t triangleCount;
};

struct EmitterGpu
{
    std::uint32_t objectId;      // Geometry info, transform and material index
    std::uint32_t aliasOffset;   // First entry of its triangles in the alias table buffer
    std::uint32_t triangleCount; // All triangles of the mesh (zero flux ones too)
    std::uint32_t flags;         // kEmitterFlagTextureQuad: planar quad with UVs in [0, 1] and a power of two texture
};

struct AliasEntryGpu
{
    float threshold;     // Probability of keeping this entry
    std::uint32_t alias; // Triangle (inside the emitter) taken otherwise
    float probability;   // Selection probability of this triangle: flux / total flux of the emitter
    float padding = 0.0f;
};

struct FrameDataGpu
{
    glm::uvec4 frameInfo; // x = Frame number, y = Accumulated frame count in the history, z = Emitter sampling mode
};

struct CameraPushConstants
{
    glm::mat4 viewInverse; // Transforms camera-space to world-space
    glm::mat4 projInverse; // Transforms clip-space to camera-space
};

struct FilterPushConstants
{
    std::uint32_t filterEnabled;   // 0 = Accumulated image is copied without filtering
    std::uint32_t samplesPerPixel; // Samples of each light in one frame, filter radius shrinks with the sample count
};

struct FluxPushConstants
{
    std::uint32_t objectId;
    std::uint32_t outputOffset; // First triangle of the object in the flux buffer
    std::uint32_t triangleCount;
};

struct alignas(16) SceneUbo
{
    glm::vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    glm::vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    glm::vec4 ambientColor;   // rgb = Constant ambient light, w = Emissive scale
    glm::uvec4 lightInfo;     // x = Emitter count, y = Samples per pixel, z = Blue noise texture ID
};

struct RoomSurfaceInfo
{
    glm::vec3 position;
    glm::vec3 eulerAngles;
    glm::vec3 scale;
    glm::vec3 albedo;
    float roughness;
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

// Floor, ceiling, back, front, left and right surfaces of the room
inline constexpr std::array kRoomSurfaces{
    RoomSurfaceInfo{glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(10.0f, 1.0f, 20.0f), glm::vec3(0.35f),
                    0.2f},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight, 0.0f), glm::vec3(180.0f, 0.0f, 0.0f), glm::vec3(10.0f, 1.0f, 20.0f),
                    glm::vec3(0.8f), 0.2f},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight * 0.5f, -kRoomHalfDepth), glm::vec3(90.0f, 0.0f, 0.0f),
                    glm::vec3(10.0f, 1.0f, 6.0f), glm::vec3(0.7f), 0.2f},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight * 0.5f, kRoomHalfDepth), glm::vec3(-90.0f, 0.0f, 0.0f),
                    glm::vec3(10.0f, 1.0f, 6.0f), glm::vec3(0.7f), 0.2f},
    RoomSurfaceInfo{glm::vec3(-kRoomHalfWidth, kRoomHeight * 0.5f, 0.0f), glm::vec3(0.0f, 0.0f, -90.0f),
                    glm::vec3(6.0f, 1.0f, 20.0f), glm::vec3(0.7f), 0.2f},
    RoomSurfaceInfo{glm::vec3(kRoomHalfWidth, kRoomHeight * 0.5f, 0.0f), glm::vec3(0.0f, 0.0f, 90.0f),
                    glm::vec3(6.0f, 1.0f, 20.0f), glm::vec3(0.7f), 0.2f}};

inline constexpr std::array kSceneObjects{
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(0.5f, 0.4f, 0.7f), glm::vec3(0.8f), 0.0f,
                    glm::vec3(0.20f, 0.70f, 0.25f), 0.3f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(-0.9f, 0.3f, 1.3f), glm::vec3(0.6f), -30.0f,
                    glm::vec3(0.90f, 0.45f, 0.10f), 0.6f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CONE, glm::vec3(1.6f, 0.5f, 1.2f), glm::vec3(0.8f, 1.0f, 0.8f),
                    0.0f, glm::vec3(0.80f, 0.15f, 0.15f), 0.5f}};

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::mesh_lights_emissive_textures
