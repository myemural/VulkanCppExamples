/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    29.12.2026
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

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::temporal_reprojection_denoising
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

// Constants
inline constexpr float kRoomHalfWidth = 5.0f;
inline constexpr float kRoomHeight = 6.0f;
inline constexpr float kRoomHalfDepth = 10.0f;

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 2.2f, 5.0f);
inline constexpr auto kCameraStartPitch = -8.0f; // In degree
inline constexpr auto kNoisyImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kMotionImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kHistoryLengthImageFormat = VK_FORMAT_R32_SFLOAT;
inline constexpr auto kGBufferImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kFilteredImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kAmbientColor = glm::vec3(0.012f); // Stands for the indirect light, ambient occlusion darkens it
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Room is closed, the sky is never visible

inline constexpr std::uint32_t kEmissiveObjectCount = 3U;

// Ambient occlusion rays only look for the occluders closer than this distance (in meters)
inline constexpr float kAoRadius = 1.0f;

inline constexpr auto kSuzanneFloorOffset = 0.97f;
inline constexpr auto kMovingObjectCenter = glm::vec3(0.0f, 1.1f, -3.2f);
inline constexpr auto kMovingObjectScale = glm::vec3(0.6f, 2.2f, 0.6f);
inline constexpr auto kMovingObjectAlbedo = glm::vec3(0.7f, 0.7f, 0.75f);
inline constexpr auto kMovingObjectAmplitude = 2.6f;    // Distance from the center to the left and right ends
inline constexpr auto kMovingObjectAngularSpeed = 0.6f; // In radian per second

// Samples per pixel for each light
inline constexpr std::uint32_t kInitialSamplesPerPixel = 4U;
inline constexpr std::uint32_t kMinSamplesPerPixel = 1U;
inline constexpr std::uint32_t kMaxSamplesPerPixel = 64U;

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

// Compute shader work group size of the temporal accumulation and a-trous filter
inline constexpr std::uint32_t kFilterWorkGroupSize = 8;

// History length is limited, after that the temporal accumulation becomes an exponential moving average, a short
// history follows the changes (moving lights and shadows) faster
inline constexpr std::uint32_t kMaxHistoryLength = 32U;

// Previous transforms are kept for this many scene objects (object IDs must be smaller)
inline constexpr std::uint32_t kMaxSceneObjectCount = 64U;

// A-trous filter always runs five iterations (step sizes 1, 2, 4, 8 and 16), the shader skips the larger steps for the
// pixels with a long history
inline constexpr std::uint32_t kAtrousIterationCount = 5U;

struct EmissiveObjectGpu
{
    glm::mat4 modelMatrix;
    glm::mat4 normalMatrix;
    glm::uvec4 objectInfo; // x = Object ID (geometry info and material index)
};

struct FrameDataGpu
{
    glm::uvec4 frameInfo; // x = Frame number
    std::array<EmissiveObjectGpu, kEmissiveObjectCount> emissiveObjects;
};

struct ReprojectionDataGpu
{
    glm::mat4 previousViewProjection;                                  // Projection x view matrix of the previous frame
    glm::vec4 previousCameraPosition;                                  // xyz = Camera position in the previous frame
    std::array<glm::mat4, kMaxSceneObjectCount> previousModelMatrices; // Indexed by the object ID
};

struct CameraPushConstants
{
    glm::mat4 viewInverse; // Transforms camera-space to world-space
    glm::mat4 projInverse; // Transforms clip-space to camera-space
};

struct TemporalPushConstants
{
    std::uint32_t temporalEnabled;  // 0 = History is not used, only the samples of this frame are filtered
    std::uint32_t historyValid;     // 0 = History images are not written yet (first frame)
    std::uint32_t maxHistoryLength; // Upper limit of the history length
    std::uint32_t _padding;
};

struct FilterPushConstants
{
    glm::vec4 ambientColor;        // rgb = Constant ambient light, multiplied with the ambient occlusion in composite
    std::uint32_t samplesPerPixel; // Samples of this frame, with the history length gives the sample count of a pixel
    std::uint32_t iteration;       // Step size between the kernel taps is "2^iteration" pixels
    std::uint32_t inputImage;      // 0 = Temporal image, 1 = Ping image, 2 = Pong image
    std::uint32_t outputImage;     // 0 = Filtered image (last iteration), 1 = Ping image, 2 = Pong image
};

struct PresentPushConstants
{
    std::uint32_t showAmbientOcclusion; // 1 = Only the filtered ambient occlusion is shown
};

struct alignas(16) SceneUbo
{
    glm::vec4 skyBottomColor; // rgb = Sky color for the rays looking down
    glm::vec4 skyTopColor;    // rgb = Sky color for the rays looking up
    glm::vec4 ambientColor;   // rgb = Constant ambient light (not used by the shaders), a = Ambient occlusion radius
    glm::uvec4 lightInfo;     // x = Emissive object count, y = Samples per pixel, z = Blue noise texture ID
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

struct SuzanneInfo
{
    glm::vec2 floorPosition; // x and z position on the floor
    float yaw;               // In degree, the model looks to +Z with zero yaw
    float scale;
};

struct AreaLightInfo
{
    glm::vec3 position; // Center of the rectangle
    glm::vec2 size;     // Width (x) and height (y)
    glm::vec3 color;
    float intensity;    // Emissive strength
    float amplitude;    // Distance from the center to the top and bottom ends of the movement
    float angularSpeed; // In radian per second
    float phase;        // In radian
};

// Floor, ceiling, back, front, left and right surfaces of the room
inline constexpr std::array kRoomSurfaces{
    RoomSurfaceInfo{glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(10.0f, 1.0f, 20.0f), glm::vec3(0.35f),
                    0.2f},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight, 0.0f), glm::vec3(180.0f, 0.0f, 0.0f), glm::vec3(10.0f, 1.0f, 20.0f),
                    glm::vec3(0.8f), 0.9f},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight * 0.5f, -kRoomHalfDepth), glm::vec3(90.0f, 0.0f, 0.0f),
                    glm::vec3(10.0f, 1.0f, 6.0f), glm::vec3(0.7f), 0.9f},
    RoomSurfaceInfo{glm::vec3(0.0f, kRoomHeight * 0.5f, kRoomHalfDepth), glm::vec3(-90.0f, 0.0f, 0.0f),
                    glm::vec3(10.0f, 1.0f, 6.0f), glm::vec3(0.7f), 0.9f},
    RoomSurfaceInfo{glm::vec3(-kRoomHalfWidth, kRoomHeight * 0.5f, 0.0f), glm::vec3(0.0f, 0.0f, -90.0f),
                    glm::vec3(6.0f, 1.0f, 20.0f), glm::vec3(0.7f), 0.9f},
    RoomSurfaceInfo{glm::vec3(kRoomHalfWidth, kRoomHeight * 0.5f, 0.0f), glm::vec3(0.0f, 0.0f, 90.0f),
                    glm::vec3(6.0f, 1.0f, 20.0f), glm::vec3(0.7f), 0.9f}};

inline constexpr std::array kSceneObjects{
    SceneObjectInfo{common::scene::BuiltinMeshType::SPHERE, glm::vec3(0.5f, 0.4f, 0.7f), glm::vec3(0.8f), 0.0f,
                    glm::vec3(0.20f, 0.70f, 0.25f), 0.3f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CUBE, glm::vec3(-0.9f, 0.3f, 1.3f), glm::vec3(0.6f), -30.0f,
                    glm::vec3(0.90f, 0.45f, 0.10f), 0.6f},
    SceneObjectInfo{common::scene::BuiltinMeshType::CONE, glm::vec3(1.6f, 0.5f, 1.2f), glm::vec3(0.8f, 1.0f, 0.8f),
                    0.0f, glm::vec3(0.80f, 0.15f, 0.15f), 0.5f}};

inline constexpr std::array kSuzannes{
    SuzanneInfo{glm::vec2(0.0f, -1.5f), 0.0f, 1.0f}, SuzanneInfo{glm::vec2(-2.6f, 0.4f), 35.0f, 0.8f},
    SuzanneInfo{glm::vec2(2.6f, 0.2f), -35.0f, 0.8f}, SuzanneInfo{glm::vec2(-1.2f, -5.0f), 150.0f, 0.9f},
    SuzanneInfo{glm::vec2(3.9f, -4.6f), -90.0f, 0.9f}};

inline constexpr std::array kAreaLights{
    AreaLightInfo{glm::vec3(0.0f, 3.2f, -kRoomHalfDepth + 0.01f), glm::vec2(2.0f, 1.2f), glm::vec3(1.0f, 0.95f, 0.88f),
                  14.0f, 0.0f, 0.0f, 0.0f},
    AreaLightInfo{glm::vec3(-3.2f, 3.0f, -kRoomHalfDepth + 0.01f), glm::vec2(1.2f, 1.6f), glm::vec3(0.15f, 0.4f, 1.0f),
                  16.0f, 1.3f, 0.8f, 0.0f},
    AreaLightInfo{glm::vec3(3.2f, 3.0f, -kRoomHalfDepth + 0.01f), glm::vec2(1.2f, 1.6f), glm::vec3(1.0f, 0.4f, 0.1f),
                  16.0f, 1.3f, 0.8f, glm::pi<float>()}};

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::temporal_reprojection_denoising
