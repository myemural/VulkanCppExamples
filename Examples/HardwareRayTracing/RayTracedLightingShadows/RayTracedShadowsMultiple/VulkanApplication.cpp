/**
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */

#include "VulkanApplication.h"

#include <array>

#include <glm/gtc/matrix_transform.hpp>

#include "AppCommonConfig.h"
#include "AppConfig.h"
#include "ApplicationData.h"
#include "SceneObjectBuilder.h"
#include "ShaderLoader.h"
#include "TextureLoader.h"
#include "TimeUtils.h"
#include "VulkanAccelerationStructure.h"
#include "VulkanShaderModule.h"

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_shadows_multiple
{
using namespace constants;
using namespace common::asset_manager;
using namespace common::camera;
using namespace common::utility;
using namespace common::scene;
using namespace common::vulkan_wrapper;
using namespace common::vulkan_framework;
using namespace common::window_wrapper;

VulkanApplication::VulkanApplication(ParameterServer&& params) : ApplicationRayTracedLightingShadows(std::move(params))
{
}

bool VulkanApplication::Init()
{
    if (!ApplicationRayTracedLightingShadows::Init()) {
        std::cerr << "Application pre-init failed!" << '\n';
        return false;
    }

    try {
        InitAssetManager();
        CreateInitialResources();
        BuildScene();
        InitLights();
        CreateAccelerationStructures();
        CreateAndUpdateDescriptorSets();
        UpdateSceneUniforms();

        InitInputSystem();

        CreateRenderPass();
        CreatePipelines();
        CreateShaderBindingTable();
        CreateFramebuffers();
        CreateCommandBuffers();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return false;
    }

    return true;
}

void VulkanApplication::DrawFrame()
{
    inFlightFences_[currentFrameIndex_]->WaitForFence(true, UINT64_MAX);

    uint32_t imageIndex = swapChain_->AcquireNextImage(imageAvailableSemaphores_[currentFrameIndex_], nullptr);

    if (swapImagesFences_[imageIndex] != nullptr) {
        swapImagesFences_[imageIndex]->WaitForFence(true, UINT64_MAX);
    }

    inFlightFences_[currentFrameIndex_]->ResetFence();
    swapImagesFences_[imageIndex] = inFlightFences_[currentFrameIndex_];

    RecordCommandBuffers(imageIndex);

    queue_->Submit({cmdBuffers_[imageIndex]}, {imageAvailableSemaphores_[currentFrameIndex_]},
                   {renderFinishedSemaphores_[imageIndex]}, inFlightFences_[currentFrameIndex_],
                   {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT});

    queue_->Present({swapChain_}, {imageIndex}, {renderFinishedSemaphores_[imageIndex]});

    currentFrameIndex_ = (currentFrameIndex_ + 1) % MAX_FRAMES_IN_FLIGHT;
}

void VulkanApplication::PreUpdate()
{
    // Poll events
    ApplicationRayTracedLightingShadows::PreUpdate();

    // Process continuous inputs
    ProcessInput();

    // Move the objects and the spotlights, TLAS and the light buffer are updated while recording the command buffer
    UpdateAnimation();
}

void VulkanApplication::InitAssetManager()
{
    assetManager_ = std::make_unique<AssetManager>();
    assetManager_->RegisterLoader<ShaderAsset>(std::make_unique<ShaderLoader>(SHADERS_DIR, SHADER_TYPE));
    assetManager_->RegisterLoader<TextureAsset>(std::make_unique<TextureLoader>(ASSETS_DIR));
}

void VulkanApplication::CreateInitialResources() const
{
    ResourceDescriptor resourceCreateInfo;

    resourceCreateInfo.buffers = {{kSceneUniformBuffer, sizeof(SceneUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
                                  {kLightStorageBuffer, sizeof(LightGpu) * kLightCount,
                                   VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                   VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT}};

    // Fill shader module create infos
    const auto rayGenShaderAsset = assetManager_->Load<ShaderAsset>(kRayGenShaderFile);
    const auto skyMissShaderAsset = assetManager_->Load<ShaderAsset>(kSkyMissShaderFile);
    const auto shadowMissShaderAsset = assetManager_->Load<ShaderAsset>(kShadowMissShaderFile);
    const auto closestHitShaderAsset = assetManager_->Load<ShaderAsset>(kClosestHitShaderFile);
    const auto presentVertexShaderAsset = assetManager_->Load<ShaderAsset>(kPresentVertexShaderFile);
    const auto presentFragmentShaderAsset = assetManager_->Load<ShaderAsset>(kPresentFragmentShaderFile);

    resourceCreateInfo.shaders = {
        .modules = {{.name = kRayGenShaderKey, .asset = assetManager_->Get(rayGenShaderAsset)},
                    {.name = kSkyMissShaderKey, .asset = assetManager_->Get(skyMissShaderAsset)},
                    {.name = kShadowMissShaderKey, .asset = assetManager_->Get(shadowMissShaderAsset)},
                    {.name = kClosestHitShaderKey, .asset = assetManager_->Get(closestHitShaderAsset)},
                    {.name = kPresentVertexShaderKey, .asset = assetManager_->Get(presentVertexShaderAsset)},
                    {.name = kPresentFragmentShaderKey, .asset = assetManager_->Get(presentFragmentShaderAsset)}}};

    // Ray generation shader writes into this storage image, then the present pass samples it
    resourceCreateInfo.images = {ImageResourceCreateInfo{
        .name = kRadianceImage,
        .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        .format = kRadianceImageFormat,
        .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
        .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .views = {ImageViewCreateInfo{.viewName = kRadianceImageView, .format = kRadianceImageFormat}}}};

    resourceCreateInfo.samplers = {
        SamplerResourceCreateInfo{.name = kPresentSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}},
        SamplerResourceCreateInfo{.name = kTextureSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}}};

    CreateVulkanResources(resourceCreateInfo);
}

void VulkanApplication::BuildScene()
{
    // Ray tracing support makes the scene geometry readable by the acceleration structure builds and the shaders
    SceneConfig sceneConfig;
    sceneConfig.attributeLayout = attributeLayouts;
    sceneConfig.enabledMaterialComponents = enabledMaterialComponents;
    sceneConfig.imageTransferCmdPool = cmdPool_;
    sceneConfig.imageTransferQueue = queue_;
    sceneConfig.primitiveStackCount = 48U;
    sceneConfig.primitiveSectorCount = 48U;
    sceneConfig.enableRayTracingSupport = true;

    scene_ = std::make_unique<Scene>(*resources_, sceneConfig);

    const auto storeTexture = [&](const std::string& textureName, const std::string& texturePath,
                                  const VkFormat format) {
        const auto textureAsset = assetManager_->Get(assetManager_->Load<TextureAsset>(texturePath));
        return scene_->GetGpuImageStorage().StoreTexture(textureName, kTextureSampler, textureAsset, format);
    };

    Material floorMaterial;
    floorMaterial.albedoMap = storeTexture(kFloorAlbedoTexture, kFloorAlbedoTexturePath, VK_FORMAT_R8G8B8A8_SRGB);
    floorMaterial.normalMap = storeTexture(kFloorNormalTexture, kFloorNormalTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    floorMaterial.roughnessMap =
            storeTexture(kFloorRoughnessTexture, kFloorRoughnessTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    floorMaterial.metallic = 0.0f;
    floorMaterial.uvScale = kFloorUvScale;

    Material metalMaterial;
    metalMaterial.albedoMap = storeTexture(kMetalAlbedoTexture, kMetalAlbedoTexturePath, VK_FORMAT_R8G8B8A8_SRGB);
    metalMaterial.normalMap = storeTexture(kMetalNormalTexture, kMetalNormalTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.roughnessMap =
            storeTexture(kMetalRoughnessTexture, kMetalRoughnessTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.metallicMap =
            storeTexture(kMetalMetallicTexture, kMetalMetallicTexturePath, VK_FORMAT_R8G8B8A8_UNORM);

    // Cubes are children of the orbit group, so rotating only the group moves all of them
    auto orbitBuilder = SceneObjectBuilder(*scene_, kOrbitObject).WithPosition(glm::vec3{0.0f, kOrbitHeight, 0.0f});
    for (std::uint32_t cubeIndex = 0; cubeIndex < kOrbitCubeCount; ++cubeIndex) {
        const float angle = glm::two_pi<float>() * static_cast<float>(cubeIndex) / static_cast<float>(kOrbitCubeCount);
        orbitBuilder.AddChild(
                SceneObjectBuilder(*scene_, kOrbitCubeObject + std::to_string(cubeIndex))
                        .WithBuiltinMesh(BuiltinMeshType::CUBE)
                        .WithMaterial(metalMaterial)
                        .WithPosition(glm::vec3{kOrbitRadius * std::cos(angle), 0.0f, kOrbitRadius * std::sin(angle)})
                        .WithScale(glm::vec3{kOrbitCubeScale}));
    }

    auto rootBuilder = SceneObjectBuilder(*scene_, kRootObject);
    rootBuilder
            .AddChild(SceneObjectBuilder(*scene_, kFloorObject)
                              .WithBuiltinMesh(BuiltinMeshType::PLANE)
                              .WithMaterial(floorMaterial)
                              .WithScale(glm::vec3{kFloorSize, 1.0f, kFloorSize}))
            .AddChild(SceneObjectBuilder(*scene_, kCenterSphereObject)
                              .WithBuiltinMesh(BuiltinMeshType::SPHERE)
                              .WithMaterial(metalMaterial)
                              .WithPosition(glm::vec3{0.0f, kCenterSphereScale * 0.5f, 0.0f})
                              .WithScale(glm::vec3{kCenterSphereScale}))
            .AddChild(orbitBuilder);

    // Bouncing spheres have colored materials, they start on the floor and their heights are set every frame
    for (std::uint32_t sphereIndex = 0; sphereIndex < kBouncingSphereColors.size(); ++sphereIndex) {
        Material sphereMaterial;
        sphereMaterial.albedoColor = glm::vec4(kBouncingSphereColors[sphereIndex], 1.0f);
        sphereMaterial.roughness = kBouncingSphereRoughness;
        sphereMaterial.metallic = 0.0f;

        const float angle = glm::two_pi<float>() * (static_cast<float>(sphereIndex) + 0.5f) /
                            static_cast<float>(kBouncingSphereColors.size());
        rootBuilder.AddChild(
                SceneObjectBuilder(*scene_, kBouncingSphereObject + std::to_string(sphereIndex))
                        .WithBuiltinMesh(BuiltinMeshType::SPHERE)
                        .WithMaterial(sphereMaterial)
                        .WithPosition(glm::vec3{kBouncingRingRadius * std::cos(angle), kBouncingSphereScale * 0.5f,
                                                kBouncingRingRadius * std::sin(angle)})
                        .WithScale(glm::vec3{kBouncingSphereScale}));
    }

    // Static tall pillars around the scene, their long shadows show the direction of the light
    Material pillarMaterial;
    pillarMaterial.albedoColor = glm::vec4(kPillarColor, 1.0f);
    pillarMaterial.roughness = 0.7f;
    pillarMaterial.metallic = 0.0f;

    for (std::uint32_t pillarIndex = 0; pillarIndex < kPillarCount; ++pillarIndex) {
        const float angle =
                glm::two_pi<float>() * (static_cast<float>(pillarIndex) + 0.5f) / static_cast<float>(kPillarCount);
        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kPillarObject + std::to_string(pillarIndex))
                                     .WithBuiltinMesh(BuiltinMeshType::CYLINDER)
                                     .WithMaterial(pillarMaterial)
                                     .WithPosition(glm::vec3{kPillarRingRadius * std::cos(angle), kPillarScale.y * 0.5f,
                                                             kPillarRingRadius * std::sin(angle)})
                                     .WithScale(kPillarScale));
    }

    // Light indicators only emit their light color, they are not lit by the other lights (black albedo)
    const auto createIndicatorMaterial = [](const glm::vec3& color) {
        Material material;
        material.albedoColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        material.emissiveColor = glm::vec4(color, 1.0f);
        material.roughness = 1.0f;
        material.metallic = 0.0f;
        return material;
    };

    for (std::size_t lightIndex = 0; lightIndex < kPointLightPositions.size(); ++lightIndex) {
        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kPointLightObjectPrefix + std::to_string(lightIndex))
                                     .WithBuiltinMesh(BuiltinMeshType::SPHERE)
                                     .WithMaterial(createIndicatorMaterial(kPointLightColors[lightIndex]))
                                     .WithPosition(kPointLightPositions[lightIndex])
                                     .WithScale(glm::vec3{kPointLightIndicatorScale}));
    }

    // Transforms of the spot light cones are set every frame
    for (std::size_t lightIndex = 0; lightIndex < kSpotLightColors.size(); ++lightIndex) {
        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kSpotlightObjectPrefix + std::to_string(lightIndex))
                                     .WithBuiltinMesh(BuiltinMeshType::CONE)
                                     .WithMaterial(createIndicatorMaterial(kSpotLightColors[lightIndex]))
                                     .WithScale(kSpotLightIndicatorScale));
    }

    scene_->AddRootObject(rootBuilder.Build());

    // Lights are inside their indicators, so indicators get a mask which is culled by the shadow rays
    for (std::size_t lightIndex = 0; lightIndex < kPointLightPositions.size(); ++lightIndex) {
        const auto pointLightObject = scene_->FindObjectByName(kPointLightObjectPrefix + std::to_string(lightIndex));
        scene_->SetInstanceMask(*pointLightObject, kLightIndicatorMask);
    }

    for (std::size_t lightIndex = 0; lightIndex < kSpotLightColors.size(); ++lightIndex) {
        spotLightObjects_.push_back(scene_->FindObjectByName(kSpotlightObjectPrefix + std::to_string(lightIndex)));
        scene_->SetInstanceMask(*spotLightObjects_.back(), kLightIndicatorMask);
    }

    // Keep the moving objects to change their transforms every frame
    orbitObject_ = scene_->FindObjectByName(kOrbitObject);
    for (std::uint32_t cubeIndex = 0; cubeIndex < kOrbitCubeCount; ++cubeIndex) {
        orbitCubeObjects_.push_back(scene_->FindObjectByName(kOrbitCubeObject + std::to_string(cubeIndex)));
    }

    for (std::uint32_t sphereIndex = 0; sphereIndex < kBouncingSphereColors.size(); ++sphereIndex) {
        bouncingSphereObjects_.push_back(scene_->FindObjectByName(kBouncingSphereObject + std::to_string(sphereIndex)));
    }
}

void VulkanApplication::CreateAccelerationStructures() const
{
    // Scene creates one BLAS for each unique mesh (directly from its geometry buffer) and one TLAS instance for each
    // renderable object with its world matrix, object ID is written into instanceCustomIndex, so the closest hit
    // shader can index the transform, material and geometry info buffers of the scene with it
    ExecuteOneTimeCommands([&](const std::shared_ptr<VulkanCommandBuffer>& cmdBuffer) {
        scene_->BuildAccelerationStructures(cmdBuffer);

        // Make the TLAS visible to the ray tracing shaders of the following submissions
        VkMemoryBarrier asBuildBarrier{};
        asBuildBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        asBuildBarrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
        asBuildBarrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
        cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                   VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, {}, {}, {asBuildBarrier});
    });
}


void VulkanApplication::CreateAndUpdateDescriptorSets() const
{
    const auto sceneTextureCount = scene_->GetGpuImageStorage().GetTextureCount();

    const DescriptorResourceCreateInfo descriptorResourceCreateInfo = {
        .maxSets = 2,
        .poolSizes = {{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
                      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4},
                      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 + sceneTextureCount}},
        .layouts = {{.name = kRayTraceDescSetLayout,
                     .bindings =
                             {{0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1,
                               VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                              {2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
                               VK_SHADER_STAGE_MISS_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {6, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sceneTextureCount,
                               VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {7, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr}}},
                    {.name = kPresentDescSetLayout,
                     .bindings = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                   nullptr}}}},
        .descriptorSets = {{.name = kRayTraceDescSet, .layoutName = kRayTraceDescSetLayout},
                           {.name = kPresentDescSet, .layoutName = kPresentDescSetLayout}}};

    resources_->CreateDescriptorSets(descriptorResourceCreateInfo);

    std::vector<VkDescriptorBufferInfo> geometryBufferInfos;
    geometryBufferInfos.emplace_back(scene_->GetGeometryBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> geometryInfoBufferInfos;
    geometryInfoBufferInfos.emplace_back(scene_->GetGeometryInfoStorageBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> materialBufferInfos;
    materialBufferInfos.emplace_back(scene_->GetMaterialStorageBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorImageInfo> radianceImageStorageImageInfos;
    radianceImageStorageImageInfos.emplace_back(
            VK_NULL_HANDLE, resources_->GetImageView(kRadianceImage, kRadianceImageView)->GetHandle(),
            VK_IMAGE_LAYOUT_GENERAL);

    std::vector<VkDescriptorBufferInfo> sceneUboInfos;
    sceneUboInfos.emplace_back(resources_->GetBuffer(kSceneUniformBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    const auto materialImageInfos = scene_->GetGpuImageStorage().GetDescriptorImageInfos();

    std::vector<VkDescriptorBufferInfo> lightBufferInfos;
    lightBufferInfos.emplace_back(resources_->GetBuffer(kLightStorageBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorImageInfo> radianceImageSamplerInfos;
    radianceImageSamplerInfos.emplace_back(resources_->GetSampler(kPresentSampler)->GetHandle(),
                                           resources_->GetImageView(kRadianceImage, kRadianceImageView)->GetHandle(),
                                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    AccelerationStructureWriteRequest tlasRequest;
    tlasRequest.descriptorSetName = kRayTraceDescSet;
    tlasRequest.bindingIndex = 0;
    tlasRequest.accelerationStructures = {scene_->GetTopLevelAccelerationStructure()->GetHandle()};

    ImageWriteRequest radianceImageRayTraceRequest;
    radianceImageRayTraceRequest.descriptorSetName = kRayTraceDescSet;
    radianceImageRayTraceRequest.bindingIndex = 1;
    radianceImageRayTraceRequest.images = radianceImageStorageImageInfos;
    radianceImageRayTraceRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    BufferWriteRequest sceneUboRequest;
    sceneUboRequest.descriptorSetName = kRayTraceDescSet;
    sceneUboRequest.bindingIndex = 2;
    sceneUboRequest.buffers = sceneUboInfos;
    sceneUboRequest.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    BufferWriteRequest geometryBufferRequest;
    geometryBufferRequest.descriptorSetName = kRayTraceDescSet;
    geometryBufferRequest.bindingIndex = 3;
    geometryBufferRequest.buffers = geometryBufferInfos;
    geometryBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest geometryInfoBufferRequest;
    geometryInfoBufferRequest.descriptorSetName = kRayTraceDescSet;
    geometryInfoBufferRequest.bindingIndex = 4;
    geometryInfoBufferRequest.buffers = geometryInfoBufferInfos;
    geometryInfoBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest materialBufferRequest;
    materialBufferRequest.descriptorSetName = kRayTraceDescSet;
    materialBufferRequest.bindingIndex = 5;
    materialBufferRequest.buffers = materialBufferInfos;
    materialBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    ImageWriteRequest materialImageInfoRequest;
    materialImageInfoRequest.descriptorSetName = kRayTraceDescSet;
    materialImageInfoRequest.bindingIndex = 6;
    materialImageInfoRequest.images = materialImageInfos;
    materialImageInfoRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    BufferWriteRequest lightBufferRequest;
    lightBufferRequest.descriptorSetName = kRayTraceDescSet;
    lightBufferRequest.bindingIndex = 7;
    lightBufferRequest.buffers = lightBufferInfos;
    lightBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    ImageWriteRequest radianceImagePresentRequest;
    radianceImagePresentRequest.descriptorSetName = kPresentDescSet;
    radianceImagePresentRequest.bindingIndex = 0;
    radianceImagePresentRequest.images = radianceImageSamplerInfos;
    radianceImagePresentRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    const DescriptorUpdateInfo descriptorSetUpdateInfo = {
        .bufferWriteRequests = {sceneUboRequest, geometryBufferRequest, geometryInfoBufferRequest,
                                materialBufferRequest, lightBufferRequest},
        .imageWriteRequests = {radianceImageRayTraceRequest, materialImageInfoRequest, radianceImagePresentRequest},
        .accelerationStructureWriteRequests = {tlasRequest}};

    resources_->UpdateDescriptorSet(descriptorSetUpdateInfo);
}

void VulkanApplication::InitInputSystem()
{
    const float aspectRatio = static_cast<float>(currentWindowWidth_) / static_cast<float>(currentWindowHeight_);
    camera_ = std::make_shared<PerspectiveCamera>(kCameraStartPosition, aspectRatio);
    camera_->Rotate(0.0f, kCameraStartPitch); // First rotation of the camera

    lastX_ = static_cast<float>(currentWindowWidth_) / 2.0f;
    lastY_ = static_cast<float>(currentWindowHeight_) / 2.0f;

    window_->DisableCursor();

    window_->OnMouseMove([&](const MouseMoveEvent& event) {
        const auto xPos = static_cast<float>(event.x);
        const auto yPos = static_cast<float>(event.y);

        if (firstMouseTriggered_) {
            lastX_ = xPos;
            lastY_ = yPos;
            firstMouseTriggered_ = false;
        }

        float xOffset = xPos - lastX_;
        float yOffset = lastY_ - yPos;
        lastX_ = xPos;
        lastY_ = yPos;

        const float sensitivity = GetParamFloat(AppSettings::MouseSensitivity) * static_cast<float>(deltaTime_);
        xOffset *= sensitivity;
        yOffset *= sensitivity;

        camera_->Rotate(xOffset, yOffset);
    });
}

void VulkanApplication::CreateRenderPass()
{
    VkAttachmentReference colorAttachmentRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};

    renderPass_ = device_->CreateRenderPass([&](auto& builder) {
        builder.AddAttachment([](auto& attachmentCreateInfo) {
                   attachmentCreateInfo.format = VK_FORMAT_B8G8R8A8_SRGB;
                   attachmentCreateInfo.samples = VK_SAMPLE_COUNT_1_BIT;
                   attachmentCreateInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
                   attachmentCreateInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                   attachmentCreateInfo.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                   attachmentCreateInfo.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                   attachmentCreateInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                   attachmentCreateInfo.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
               })
                .AddSubpass([&](auto& subpassCreateInfo) {
                    subpassCreateInfo.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
                    subpassCreateInfo.colorAttachmentCount = 1;
                    subpassCreateInfo.pColorAttachments = &colorAttachmentRef;
                })
                // Wait for the swap chain image to be acquired before writing to it
                .AddDependency([](auto& dependency) {
                    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
                    dependency.dstSubpass = 0;
                    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
                    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
                    dependency.srcAccessMask = 0;
                    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
                    dependency.dependencyFlags = 0;
                });
    });

    if (!renderPass_) {
        throw std::runtime_error("Failed to create render pass!");
    }
}

void VulkanApplication::CreatePipelines()
{
    VkPushConstantRange cameraPushConstant;
    cameraPushConstant.offset = 0;
    cameraPushConstant.size = sizeof(CameraPushConstants);
    cameraPushConstant.stageFlags = VK_SHADER_STAGE_RAYGEN_BIT_KHR;

    rayTracingPipelineLayout_ = device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kRayTraceDescSetLayout)},
                                                              {cameraPushConstant});

    if (!rayTracingPipelineLayout_) {
        throw std::runtime_error("Failed to create ray tracing pipeline layout!");
    }

    // Device must support at least required recursion level
    if (rayTracingPipelineProperties_.maxRayRecursionDepth < kMaxRayRecursionDepth) {
        throw std::runtime_error("Selected GPU doesn't support ray recursion depth needed for shadow rays!");
    }

    rayTracingPipeline_ = device_->CreateRayTracingPipeline(rayTracingPipelineLayout_, [&](auto& builder) {
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_RAYGEN_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kRayGenShaderKey)->GetHandle();
        });
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_MISS_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kSkyMissShaderKey)->GetHandle();
        });
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_MISS_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kShadowMissShaderKey)->GetHandle();
        });
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kClosestHitShaderKey)->GetHandle();
        });

        builder.AddGeneralShaderGroup(kRayGenShaderIndex);
        builder.AddGeneralShaderGroup(kSkyMissShaderIndex);
        builder.AddGeneralShaderGroup(kShadowMissShaderIndex);
        builder.AddTrianglesHitShaderGroup(kClosestHitShaderIndex);

        // Closest hit shader traces shadow rays, so rays of the ray generation shader can trace one more level
        builder.SetMaxRecursionDepth(kMaxRayRecursionDepth);
    });

    if (!rayTracingPipeline_) {
        throw std::runtime_error("Failed to create ray tracing pipeline!");
    }

    VkViewport viewport{0,    0,   static_cast<float>(currentWindowWidth_), static_cast<float>(currentWindowHeight_),
                        0.0f, 1.0f};
    VkRect2D scissor{0, 0, currentWindowWidth_, currentWindowHeight_};

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.blendEnable = VK_FALSE;
    colorBlendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    presentPipelineLayout_ = device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kPresentDescSetLayout)});

    if (!presentPipelineLayout_) {
        throw std::runtime_error("Failed to create present graphics pipeline layout!");
    }

    presentPipeline_ = device_->CreateGraphicsPipeline(presentPipelineLayout_, renderPass_, [&](auto& builder) {
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kPresentVertexShaderKey)->GetHandle();
        });
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kPresentFragmentShaderKey)->GetHandle();
        });
        builder.SetVertexInputState([&](auto& vertexInputStateCreateInfo) {
            vertexInputStateCreateInfo.vertexBindingDescriptionCount = 0;
            vertexInputStateCreateInfo.vertexAttributeDescriptionCount = 0;
        });
        builder.SetViewportState([&](auto& viewportStateCreateInfo) {
            viewportStateCreateInfo.viewportCount = 1;
            viewportStateCreateInfo.pViewports = &viewport;
            viewportStateCreateInfo.scissorCount = 1;
            viewportStateCreateInfo.pScissors = &scissor;
        });
        builder.SetColorBlendState([&](auto& blendStateCreateInfo) {
            blendStateCreateInfo.attachmentCount = 1;
            blendStateCreateInfo.pAttachments = &colorBlendAttachment;
        });
    });

    if (!presentPipeline_) {
        throw std::runtime_error("Failed to create graphics pipeline (for present)!");
    }
}

void VulkanApplication::CreateShaderBindingTable()
{
    shaderBindingTable_ = std::make_unique<ShaderBindingTable>(physicalDevice_, device_);
    shaderBindingTable_->Create(
            rayTracingPipeline_, kShaderGroupCount,
            ShaderBindingTableCreateInfo{.rayGenGroupIndex = kRayGenGroupIndex,
                                         .missGroupIndices = {kSkyMissGroupIndex, kShadowMissGroupIndex},
                                         .hitGroupIndices = {kHitGroupIndex}});
}

void VulkanApplication::CreateFramebuffers()
{
    // Present framebuffers
    for (const auto& swapImage: swapChainImageViews_) {
        auto framebuffer = device_->CreateFramebuffer(renderPass_, {swapImage}, [&](auto& builder) {
            builder.SetDimensions(currentWindowWidth_, currentWindowHeight_);
        });

        if (!framebuffer) {
            throw std::runtime_error("Failed to create framebuffer (for present)!");
        }

        presentFramebuffers_.push_back(framebuffer);
    }
}

void VulkanApplication::CreateCommandBuffers()
{
    cmdBuffers_ = cmdPool_->CreateCommandBuffers(presentFramebuffers_.size(), VK_COMMAND_BUFFER_LEVEL_PRIMARY);

    if (cmdBuffers_.empty()) {
        throw std::runtime_error("Failed to create command buffers!");
    }
}

void VulkanApplication::RecordCommandBuffers(const std::uint32_t currentImageIndex) const
{
    std::array<VkClearValue, 1> clearValues{};
    clearValues[0].color = params_.Get<VkClearColorValue>(AppSettings::ClearColor);

    const auto& currentCmdBuffer = cmdBuffers_[currentImageIndex];

    if (!currentCmdBuffer->BeginCommandBuffer(nullptr)) {
        throw std::runtime_error("Failed to begin recording command buffer!");
    }

    const auto radianceImage = resources_->GetImage(kRadianceImage);

    // Light Update Phase: Write the lights of this frame into the light buffer in the GPU timeline
    {
        // Ray tracing shaders of the previous frames may still read the light buffer
        VkMemoryBarrier lightReadBarrier{};
        lightReadBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        lightReadBarrier.srcAccessMask = 0;
        lightReadBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          {}, {}, {lightReadBarrier});

        currentCmdBuffer->UpdateBuffer(resources_->GetBuffer(kLightStorageBuffer), 0, sizeof(lights_), lights_.data());

        // Ray tracing shaders of this frame must see the new lights
        VkMemoryBarrier lightWriteBarrier{};
        lightWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        lightWriteBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        lightWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR,
                                          {}, {}, {lightWriteBarrier});
    }

    // Ray Tracing Phase: Trace one primary ray for each pixel
    {
        // Previous frame may still be sampling the image in its present pass, so wait for its fragment shader stage
        const auto barrierUndefinedToGeneral = radianceImage->CreateImageMemoryBarrier(
                0, VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                          VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, {barrierUndefinedToGeneral});

        currentCmdBuffer->BindPipeline(rayTracingPipeline_, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR);
        currentCmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, rayTracingPipelineLayout_, 0,
                                             {resources_->GetDescriptorSet(kRayTraceDescSet)});

        CameraPushConstants cameraPushConstants{};
        cameraPushConstants.viewInverse = glm::inverse(camera_->GetViewMatrix());
        cameraPushConstants.projInverse = glm::inverse(camera_->GetProjectionMatrix());
        currentCmdBuffer->PushConstants(rayTracingPipelineLayout_, VK_SHADER_STAGE_RAYGEN_BIT_KHR, 0,
                                        sizeof(CameraPushConstants), &cameraPushConstants);

        currentCmdBuffer->TraceRaysKHR(shaderBindingTable_->GetRayGenRegion(), shaderBindingTable_->GetMissRegion(),
                                       shaderBindingTable_->GetHitRegion(), shaderBindingTable_->GetCallableRegion(),
                                       currentWindowWidth_, currentWindowHeight_, 1);
    }

    // TLAS Update Phase: Write the new transforms into the instance buffer and rebuild the TLAS
    {
        // Scene records the instance buffer upload and the TLAS rebuild with the barriers against the previous
        // frames, so one instance buffer and one TLAS are enough for all frames in flight
        scene_->UpdateTopLevelAccelerationStructure(currentCmdBuffer);

        // Ray tracing shaders of this frame must see the updated TLAS
        VkMemoryBarrier tlasUpdateBarrier{};
        tlasUpdateBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        tlasUpdateBarrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
        tlasUpdateBarrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                          VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, {}, {}, {tlasUpdateBarrier});
    }

    // Present Phase: Present the result
    {
        const auto barrierGeneralToShaderRead = radianceImage->CreateImageMemoryBarrier(
                VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR,
                                          VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, {barrierGeneralToShaderRead});

        currentCmdBuffer->BeginRenderPass(
                [&](auto& beginInfo) {
                    beginInfo.renderPass = renderPass_->GetHandle();
                    beginInfo.framebuffer = presentFramebuffers_[currentImageIndex]->GetHandle();
                    beginInfo.renderArea.offset = {0, 0};
                    beginInfo.renderArea.extent = VkExtent2D(currentWindowWidth_, currentWindowHeight_);
                    beginInfo.clearValueCount = clearValues.size();
                    beginInfo.pClearValues = clearValues.data();
                },
                VK_SUBPASS_CONTENTS_INLINE);

        const std::vector descSets{resources_->GetDescriptorSet(kPresentDescSet)};
        currentCmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_GRAPHICS, presentPipelineLayout_, 0, descSets);
        currentCmdBuffer->BindPipeline(presentPipeline_, VK_PIPELINE_BIND_POINT_GRAPHICS);

        // Fullscreen triangle is generated in the vertex shader
        currentCmdBuffer->Draw(3, 1, 0, 0);

        currentCmdBuffer->EndRenderPass();
    }

    if (!currentCmdBuffer->EndCommandBuffer()) {
        throw std::runtime_error("Failed to end recording command buffer!");
    }
}

void VulkanApplication::UpdateSceneUniforms() const
{
    const auto clearColor = params_.Get<VkClearColorValue>(AppSettings::ClearColor);

    SceneUbo sceneUbo{};
    sceneUbo.skyBottomColor = glm::vec4(clearColor.float32[0], clearColor.float32[1], clearColor.float32[2], 1.0f);
    sceneUbo.skyTopColor = glm::vec4(kSkyTopColor, 1.0f);
    sceneUbo.ambientColor = glm::vec4(kAmbientColor, 1.0f);
    sceneUbo.lightInfo = glm::uvec4(kLightCount, 0U, 0U, 0U);
    resources_->SetBuffer(kSceneUniformBuffer, &sceneUbo, sizeof(sceneUbo));
}

void VulkanApplication::InitLights()
{
    // Directional light: Only a direction and a color, no position and no distance attenuation
    auto& directionalLight = lights_[0];
    directionalLight.type = static_cast<std::int32_t>(LightType::DIRECTIONAL);
    directionalLight.color = kDirectionalLightColor;
    directionalLight.intensity = kDirectionalLightIntensity;
    directionalLight.direction = glm::normalize(kDirectionalLightDirection);

    // Point lights: Emit in all directions from a position, attenuated with distance until their range
    for (std::size_t lightIndex = 0; lightIndex < kPointLightPositions.size(); ++lightIndex) {
        auto& pointLight = lights_[kFirstPointLightIndex + lightIndex];
        pointLight.type = static_cast<std::int32_t>(LightType::POINT);
        pointLight.color = kPointLightColors[lightIndex];
        pointLight.intensity = kPointLightIntensity;
        pointLight.position = kPointLightPositions[lightIndex];
        pointLight.range = kPointLightRange;
    }

    // Spot lights: Point lights limited with a cone, positions and directions are set every frame
    for (std::size_t lightIndex = 0; lightIndex < kSpotLightColors.size(); ++lightIndex) {
        auto& spotLight = lights_[kFirstSpotLightIndex + lightIndex];
        spotLight.type = static_cast<std::int32_t>(LightType::SPOT);
        spotLight.color = kSpotLightColors[lightIndex];
        spotLight.intensity = kSpotLightIntensity;
        spotLight.range = kSpotLightRange;
        spotLight.cosInnerConeAngle = std::cos(glm::radians(kSpotLightInnerConeAngle));
        spotLight.cosOuterConeAngle = std::cos(glm::radians(kSpotLightOuterConeAngle));
    }

    UpdateAnimation();
}

void VulkanApplication::UpdateAnimation()
{
    const auto time = static_cast<float>(GetCurrentTime());

    // Rotating the parent changes the world matrices of all cubes, each cube also spins around itself
    orbitObject_->SetEulerAngles(glm::vec3{0.0f, kOrbitSpeed * time, 0.0f});
    for (const auto& cubeObject: orbitCubeObjects_) {
        cubeObject->SetEulerAngles(glm::vec3{kCubeSpinSpeed * time, kCubeSpinSpeed * time, 0.0f});
    }

    // Spheres bounce on the floor with different phases (absolute value of sine)
    for (std::size_t sphereIndex = 0; sphereIndex < bouncingSphereObjects_.size(); ++sphereIndex) {
        const auto& sphereObject = bouncingSphereObjects_[sphereIndex];
        const float phase = kBounceSpeed * time + kBouncePhaseOffset * static_cast<float>(sphereIndex);
        auto position = sphereObject->GetPosition();
        position.y = kBouncingSphereScale * 0.5f + kBounceHeight * std::abs(std::sin(phase));
        sphereObject->SetPosition(position);
    }

    // Spot lights move on a circle with opposite phases and always look at a point near the center of the floor
    for (std::size_t lightIndex = 0; lightIndex < kSpotLightColors.size(); ++lightIndex) {
        const float angle = kSpotLightAngularSpeed * time + glm::pi<float>() * static_cast<float>(lightIndex);
        const glm::vec3 position{kSpotLightCircleRadius * std::cos(angle), kSpotLightHeight,
                                 kSpotLightCircleRadius * std::sin(angle)};
        const glm::vec3 target{kSpotLightTargetRadius * std::cos(angle), 0.0f,
                               kSpotLightTargetRadius * std::sin(angle)};
        const glm::vec3 direction = glm::normalize(target - position);

        auto& spotLight = lights_[kFirstSpotLightIndex + lightIndex];
        spotLight.position = position;
        spotLight.direction = direction;

        // Cone mesh has its apex at +Y and opens to -Y, rotate -Y onto the light direction, then move the cone so its
        // apex is at the light position
        const glm::quat rotation{glm::vec3{0.0f, -1.0f, 0.0f}, direction}; // Shortest rotation between two vectors
        constexpr float apexOffset = kSpotLightIndicatorScale.y * 0.5f;
        spotLightObjects_[lightIndex]->SetQuaternion(glm::vec4{rotation.x, rotation.y, rotation.z, rotation.w});
        spotLightObjects_[lightIndex]->SetPosition(position + direction * apexOffset);
    }
}

void VulkanApplication::ProcessInput() const
{
    const float cameraSpeed = GetParamFloat(AppSettings::CameraSpeed) * static_cast<float>(deltaTime_);
    if (window_->IsKeyPressed(GLFW_KEY_W)) {
        camera_->Move(camera_->GetFrontVector() * cameraSpeed);
    }
    if (window_->IsKeyPressed(GLFW_KEY_S)) {
        camera_->Move(-camera_->GetFrontVector() * cameraSpeed);
    }
    if (window_->IsKeyPressed(GLFW_KEY_A)) {
        camera_->Move(-camera_->GetRightVector() * cameraSpeed);
    }
    if (window_->IsKeyPressed(GLFW_KEY_D)) {
        camera_->Move(camera_->GetRightVector() * cameraSpeed);
    }
}

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_shadows_multiple
