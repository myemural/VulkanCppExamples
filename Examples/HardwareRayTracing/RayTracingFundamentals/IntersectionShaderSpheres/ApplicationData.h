/**
 * @file    ApplicationData.h
 * @brief   This header file keeps user-provided application data (vertices, indices etc.).
 * @author  Mustafa Yemural (myemural)
 * @date    11.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <glm/glm.hpp>

#include "MathUtils.h"
#include "Vertex.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::intersection_shader_sphere
{

struct Sphere
{
    glm::vec4 centerRadius; // xyz = Object-space center, w = Radius
    glm::vec4 color;        // rgb = Diffuse color
};

// Constants
inline constexpr int kSphereGridSize = 5;
inline constexpr float kSphereGridSpacing = 2.5f; // Distance between the centers of two neighbor grid cells
inline constexpr float kSphereMinRadius = 0.4f;   // Smallest sphere radius
inline constexpr float kSphereRadiusStep = 0.15f; // Radius difference between sphere sizes
inline constexpr int kSphereRadiusVariations = 5; // Number of different sphere sizes
inline constexpr std::uint32_t kSphereCount = kSphereGridSize * kSphereGridSize;

inline constexpr auto kCameraStartPosition = glm::vec3(0.0f, 5.0f, 12.0f);
inline constexpr auto kCameraStartPitch = -20.0f;
inline constexpr auto kRadianceImageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
inline constexpr auto kLightDirection = glm::vec3(0.4f, 1.0f, 0.6f); // Direction towards the light (world space)
inline constexpr float kAmbientIntensity = 0.15f;
inline constexpr auto kSpecularColor = glm::vec3(0.6f, 0.6f, 0.6f);
inline constexpr auto kShininess = 64.0f;
inline constexpr auto kSkyTopColor = glm::vec3(0.20f, 0.40f, 0.75f); // Bottom color of the sky comes from ClearColor

// Shader stage indices in the ray tracing pipeline (in the order they are added)
inline constexpr std::uint32_t kRayGenShaderIndex = 0;
inline constexpr std::uint32_t kMissShaderIndex = 1;
inline constexpr std::uint32_t kClosestHitShaderIndex = 2;
inline constexpr std::uint32_t kIntersectionShaderIndex = 3;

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
    glm::vec4 specular;       // rgb = Specular color, w = Shininess
};

} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::intersection_shader_sphere
