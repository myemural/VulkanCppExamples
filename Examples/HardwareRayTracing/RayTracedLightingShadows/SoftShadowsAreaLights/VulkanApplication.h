/**
 * @file    VulkanApplication.h
 * @brief   This file contains VulkanApplication class declaration.
 * @author  Mustafa Yemural (myemural)
 * @date    22.12.2026
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */

#pragma once

#include <memory>

#include "ApplicationData.h"
#include "ApplicationRayTracedLightingShadows.h"
#include "AssetManager.h"
#include "PerspectiveCamera.h"
#include "Scene.h"
#include "ShaderBindingTable.h"
#include "VulkanCommandBuffer.h"
#include "VulkanPipeline.h"
#include "VulkanPipelineLayout.h"
#include "Window.h"

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::soft_shadows_area_lights
{
class VulkanApplication final : public base::ApplicationRayTracedLightingShadows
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

    void InitImageLayouts() const;

    void BuildScene();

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

    void UpdateAnimation();

    void UpdateFrameData();

    void ProcessInput() const;

    // Pipelines
    std::shared_ptr<common::vulkan_wrapper::VulkanPipelineLayout> rayTracingPipelineLayout_;
    std::shared_ptr<common::vulkan_wrapper::VulkanPipelineLayout> filterPipelineLayout_;
    std::shared_ptr<common::vulkan_wrapper::VulkanPipelineLayout> presentPipelineLayout_;
    std::shared_ptr<common::vulkan_wrapper::VulkanPipeline> rayTracingPipeline_;
    std::shared_ptr<common::vulkan_wrapper::VulkanPipeline> filterPipeline_;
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

    // Scene manager
    std::unique_ptr<common::scene::Scene> scene_;

    // Asset manager
    std::unique_ptr<common::asset_manager::AssetManager> assetManager_;

    // Moving objects
    std::vector<std::shared_ptr<common::scene::SceneObject>> areaLightObjects_;
    std::shared_ptr<common::scene::SceneObject> movingObject_;

    // Animation related values
    bool animationPaused_ = false;
    float animationTime_ = 0.0f;

    // Frame data related values
    FrameDataGpu frameData_{};
    std::uint32_t frameNumber_ = 0;
    std::uint32_t accumulatedFrameCount_ = 0;
    bool accumulationResetRequested_ = true;
    glm::mat4 previousViewMatrix_{1.0f};

    // Light sampling and denoising settings
    std::uint32_t samplesPerPixel_ = kInitialSamplesPerPixel;
    common::scene::TextureId blueNoiseTextureId_ = -1;
    bool bilateralFilterEnabled_ = true;
};
} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::soft_shadows_area_lights
