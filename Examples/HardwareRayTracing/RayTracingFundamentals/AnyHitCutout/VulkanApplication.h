/**
 * @file    VulkanApplication.h
 * @brief   This file contains VulkanApplication class declaration.
 * @author  Mustafa Yemural (myemural)
 * @date    09.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */

#pragma once

#include <memory>

#include "ApplicationRayTracingFundamentals.h"
#include "AssetManager.h"
#include "PerspectiveCamera.h"
#include "ShaderBindingTable.h"
#include "VulkanCommandBuffer.h"
#include "VulkanPipeline.h"
#include "VulkanPipelineLayout.h"
#include "Window.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::any_hit_cutout
{
class VulkanApplication final : public base::ApplicationRayTracingFundamentals
{
public:
    explicit VulkanApplication(common::utility::ParameterServer&& params);

    ~VulkanApplication() override = default;

protected:
    bool Init() override;

    void DrawFrame() override;

    void PreUpdate() override;

private:
    void InitAssetManager();

    void CreateInitialResources() const;

    void CreateAccelerationStructures() const;

    void CreateAndUpdateDescriptorSets() const;

    void InitInputSystem();

    void CreateRenderPass();

    void CreatePipelines();

    void CreateShaderBindingTable();

    void CreateFramebuffers();

    void CreateCommandBuffers();

    void RecordCommandBuffers(std::uint32_t currentImageIndex) const;

    void UpdateSceneUniforms() const;

    void ProcessInput() const;

    // Pipelines
    std::shared_ptr<common::vulkan_wrapper::VulkanPipelineLayout> rayTracingPipelineLayout_;
    std::shared_ptr<common::vulkan_wrapper::VulkanPipelineLayout> presentPipelineLayout_;
    std::shared_ptr<common::vulkan_wrapper::VulkanPipeline> rayTracingPipeline_;
    std::shared_ptr<common::vulkan_wrapper::VulkanPipeline> presentPipeline_;

    // Shader binding table of the ray tracing pipeline
    std::unique_ptr<common::vulkan_framework::ShaderBindingTable> shaderBindingTable_;

    // Framebuffers
    std::vector<std::shared_ptr<common::vulkan_wrapper::VulkanFramebuffer>> presentFramebuffers_;

    // Command buffers
    std::vector<std::shared_ptr<common::vulkan_wrapper::VulkanCommandBuffer>> cmdBuffers_;

    // Mouse related values
    bool firstMouseTriggered_ = true;
    float lastX_ = 0.0f;
    float lastY_ = 0.0f;

    // Camera
    std::shared_ptr<common::camera::PerspectiveCamera> camera_ = nullptr;

    // Asset manager
    std::unique_ptr<common::asset_manager::AssetManager> assetManager_;

    // Control values
    bool isAnyHitEnabled_ = true;
};
} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::any_hit_cutout
