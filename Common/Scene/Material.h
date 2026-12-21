/**
 * @file    Material.h
 * @brief   Contains generic material data structure and its helpers.
 * @author  Mustafa Yemural (myemural)
 * @date    15.03.2026
 *
 * Copyright (c) 2026 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "CoreDefines.h"
#include "MemoryUtils.h"

namespace common::scene
{

enum class MaterialComponent : std::uint8_t
{
    DIFFUSE_COLOR_VEC4 = 0,
    ALBEDO_COLOR_VEC4,
    SPECULAR_COLOR_VEC4,
    TRANSMITTANCE_COLOR_VEC4,
    SCATTER_DISTANCE_VEC4,
    EMISSIVE_COLOR_VEC4,

    AMBIENT_STRENGTH_FLOAT,
    SHININESS_FLOAT,
    ROUGHNESS_FLOAT,
    METALLIC_FLOAT,
    SUBSURFACE_FLOAT,
    SPECULAR_STRENGTH_FLOAT,
    SPECULAR_TINT_FLOAT,
    ANISOTROPIC_FLOAT,
    SHEEN_FLOAT,
    SHEEN_TINT_FLOAT,
    CLEARCOAT_FLOAT,
    CLEARCOAT_GLOSS_FLOAT,
    IOR_FLOAT,
    SPEC_TRANS_FLOAT,
    AT_DISTANCE_FLOAT,
    THICKNESS_FLOAT,
    DIFF_TRANS_FLOAT,
    FLATNESS_FLOAT,
    REFLECTIVITY_FLOAT,
    OPACITY_FLOAT,
    UV_SCALE_FLOAT,
    EMISSIVE_STRENGTH_FLOAT,

    DIFFUSE_MAP_TEXTURE,
    ALBEDO_MAP_TEXTURE,
    SPECULAR_MAP_TEXTURE,
    NORMAL_MAP_TEXTURE,
    HEIGHT_MAP_TEXTURE,
    ROUGHNESS_MAP_TEXTURE,
    METALLIC_MAP_TEXTURE,
    METALLIC_ROUGHNESS_MAP_TEXTURE, // G Channel: Roughness, B Channel: Metallic
    OPACITY_MAP_TEXTURE,
    EMISSIVE_MAP_TEXTURE,
    AMBIENT_OCCLUSION_MAP_TEXTURE,

    FLIP_NORMALS_INT,
    THIN_SURFACE_INT,
};

struct COMMON_API Material
{
    // VEC4 values
    glm::vec4 diffuseColor = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 albedoColor = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 specularColor = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 transmittanceColor = glm::vec4{1.0f, 1.0f, 1.0f, 1.0f};
    glm::vec4 scatterDistance = glm::vec4{0.0f};
    glm::vec4 emissiveColor = glm::vec4{0.0f};

    // Float values
    float ambientStrength = 0.05f;
    float shininess = 128.0f;
    float roughness = 0.5f;
    float metallic = 0.5f;
    float subsurface = 0.0f;
    float specularStrength = 0.5f;
    float specularTint = 0.0f;
    float anisotropic = 0.0f;
    float sheen = 0.0f;
    float sheenTint = 0.0f;
    float clearcoat = 0.0f;
    float clearcoatGloss = 1.0f;
    float ior = 1.5f;
    float specTrans = 0.0f;
    float atDistance = 0.0f;
    float thickness = 0.0f;
    float diffTrans = 0.0f; // Thin surface parameter, range: [0, 2]
    float flatness = 0.0f;  // Thin surface parameter, range: [0, 1]
    float reflectivity = 0.0f;
    float opacity = 1.0f;
    float uvScale = 1.0f;
    float emissiveStrength = 1.0f;

    // Mapping values
    int diffuseMap = -1;
    int albedoMap = -1;
    int specularMap = -1;
    int normalMap = -1;
    int heightMap = -1;
    int roughnessMap = -1;
    int metallicMap = -1;
    int metallicRoughnessMap = -1;
    int opacityMap = -1;
    int emissiveMap = -1;
    int ambientOcclusionMap = -1;

    // Flag values
    int flipNormals = 0; // 0: False, 1: True
    int thinSurface = 0; // 0: Solid, 1: Thin Surface
};

inline std::vector<std::uint8_t> SerializeMaterial(const Material& material,
                                                   const std::vector<MaterialComponent>& enabledMaterialComponents)
{
    std::vector<std::uint8_t> buffer;

    for (const MaterialComponent comp: enabledMaterialComponents) {
        switch (comp) {
            case MaterialComponent::DIFFUSE_COLOR_VEC4:
                utility::AppendBytes(buffer, material.diffuseColor);
                break;

            case MaterialComponent::ALBEDO_COLOR_VEC4:
                utility::AppendBytes(buffer, material.albedoColor);
                break;

            case MaterialComponent::SPECULAR_COLOR_VEC4:
                utility::AppendBytes(buffer, material.specularColor);
                break;

            case MaterialComponent::TRANSMITTANCE_COLOR_VEC4:
                utility::AppendBytes(buffer, material.transmittanceColor);
                break;

            case MaterialComponent::SCATTER_DISTANCE_VEC4:
                utility::AppendBytes(buffer, material.scatterDistance);
                break;

            case MaterialComponent::EMISSIVE_COLOR_VEC4:
                utility::AppendBytes(buffer, material.emissiveColor);
                break;

            case MaterialComponent::AMBIENT_STRENGTH_FLOAT:
                utility::AppendBytes(buffer, material.ambientStrength);
                break;

            case MaterialComponent::SHININESS_FLOAT:
                utility::AppendBytes(buffer, material.shininess);
                break;

            case MaterialComponent::ROUGHNESS_FLOAT:
                utility::AppendBytes(buffer, material.roughness);
                break;

            case MaterialComponent::METALLIC_FLOAT:
                utility::AppendBytes(buffer, material.metallic);
                break;

            case MaterialComponent::SUBSURFACE_FLOAT:
                utility::AppendBytes(buffer, material.subsurface);
                break;

            case MaterialComponent::SPECULAR_STRENGTH_FLOAT:
                utility::AppendBytes(buffer, material.specularStrength);
                break;

            case MaterialComponent::SPECULAR_TINT_FLOAT:
                utility::AppendBytes(buffer, material.specularTint);
                break;

            case MaterialComponent::ANISOTROPIC_FLOAT:
                utility::AppendBytes(buffer, material.anisotropic);
                break;

            case MaterialComponent::SHEEN_FLOAT:
                utility::AppendBytes(buffer, material.sheen);
                break;

            case MaterialComponent::SHEEN_TINT_FLOAT:
                utility::AppendBytes(buffer, material.sheenTint);
                break;

            case MaterialComponent::CLEARCOAT_FLOAT:
                utility::AppendBytes(buffer, material.clearcoat);
                break;

            case MaterialComponent::CLEARCOAT_GLOSS_FLOAT:
                utility::AppendBytes(buffer, material.clearcoatGloss);
                break;

            case MaterialComponent::IOR_FLOAT:
                utility::AppendBytes(buffer, material.ior);
                break;

            case MaterialComponent::SPEC_TRANS_FLOAT:
                utility::AppendBytes(buffer, material.specTrans);
                break;

            case MaterialComponent::AT_DISTANCE_FLOAT:
                utility::AppendBytes(buffer, material.atDistance);
                break;

            case MaterialComponent::THICKNESS_FLOAT:
                utility::AppendBytes(buffer, material.thickness);
                break;

            case MaterialComponent::DIFF_TRANS_FLOAT:
                utility::AppendBytes(buffer, material.diffTrans);
                break;

            case MaterialComponent::FLATNESS_FLOAT:
                utility::AppendBytes(buffer, material.flatness);
                break;

            case MaterialComponent::REFLECTIVITY_FLOAT:
                utility::AppendBytes(buffer, material.reflectivity);
                break;

            case MaterialComponent::OPACITY_FLOAT:
                utility::AppendBytes(buffer, material.opacity);
                break;

            case MaterialComponent::UV_SCALE_FLOAT:
                utility::AppendBytes(buffer, material.uvScale);
                break;

            case MaterialComponent::EMISSIVE_STRENGTH_FLOAT:
                utility::AppendBytes(buffer, material.emissiveStrength);
                break;

            case MaterialComponent::DIFFUSE_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.diffuseMap);
                break;

            case MaterialComponent::ALBEDO_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.albedoMap);
                break;

            case MaterialComponent::SPECULAR_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.specularMap);
                break;

            case MaterialComponent::NORMAL_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.normalMap);
                break;

            case MaterialComponent::HEIGHT_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.heightMap);
                break;

            case MaterialComponent::ROUGHNESS_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.roughnessMap);
                break;

            case MaterialComponent::METALLIC_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.metallicMap);
                break;

            case MaterialComponent::METALLIC_ROUGHNESS_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.metallicRoughnessMap);
                break;

            case MaterialComponent::OPACITY_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.opacityMap);
                break;

            case MaterialComponent::EMISSIVE_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.emissiveMap);
                break;

            case MaterialComponent::AMBIENT_OCCLUSION_MAP_TEXTURE:
                utility::AppendBytes(buffer, material.ambientOcclusionMap);
                break;

            case MaterialComponent::FLIP_NORMALS_INT:
                utility::AppendBytes(buffer, material.flipNormals);
                break;
            case MaterialComponent::THIN_SURFACE_INT:
                utility::AppendBytes(buffer, material.thinSurface);
                break;
        }
    }

    // 16-byte alignment
    constexpr std::size_t alignment = 16UL;
    if (const std::size_t remainder = buffer.size() % alignment; remainder != 0UL) {
        const std::size_t padding = alignment - remainder;
        buffer.insert(buffer.end(), padding, 0UL);
    }

    return buffer;
}

} // namespace common::scene
