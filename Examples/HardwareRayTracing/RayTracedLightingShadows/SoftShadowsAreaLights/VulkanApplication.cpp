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

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::soft_shadows_area_lights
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
        InitImageLayouts();
        BuildScene();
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

    // Move the objects, then prepare the transform of the emissive objects and the accumulation state of this frame
    UpdateAnimation();
    UpdateFrameData();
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
                                  {kFrameDataStorageBuffer, sizeof(FrameDataGpu),
                                   VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                   VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT}};

    // Fill shader module create infos
    const auto rayGenShaderAsset = assetManager_->Load<ShaderAsset>(kRayGenShaderFile);
    const auto skyMissShaderAsset = assetManager_->Load<ShaderAsset>(kSkyMissShaderFile);
    const auto shadowMissShaderAsset = assetManager_->Load<ShaderAsset>(kShadowMissShaderFile);
    const auto closestHitShaderAsset = assetManager_->Load<ShaderAsset>(kClosestHitShaderFile);
    const auto bilateralFilterShaderAsset = assetManager_->Load<ShaderAsset>(kBilateralFilterComputeShaderFile);
    const auto presentVertexShaderAsset = assetManager_->Load<ShaderAsset>(kPresentVertexShaderFile);
    const auto presentFragmentShaderAsset = assetManager_->Load<ShaderAsset>(kPresentFragmentShaderFile);

    resourceCreateInfo.shaders = {
        .modules = {{.name = kRayGenShaderKey, .asset = assetManager_->Get(rayGenShaderAsset)},
                    {.name = kSkyMissShaderKey, .asset = assetManager_->Get(skyMissShaderAsset)},
                    {.name = kShadowMissShaderKey, .asset = assetManager_->Get(shadowMissShaderAsset)},
                    {.name = kClosestHitShaderKey, .asset = assetManager_->Get(closestHitShaderAsset)},
                    {.name = kBilateralFilterComputeShaderKey, .asset = assetManager_->Get(bilateralFilterShaderAsset)},
                    {.name = kPresentVertexShaderKey, .asset = assetManager_->Get(presentVertexShaderAsset)},
                    {.name = kPresentFragmentShaderKey, .asset = assetManager_->Get(presentFragmentShaderAsset)}}};

    resourceCreateInfo.images = {
        ImageResourceCreateInfo{
            .name = kAccumulationImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = kAccumulationImageFormat,
            .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
            .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT,
            .views = {ImageViewCreateInfo{.viewName = kAccumulationImageView, .format = kAccumulationImageFormat}}},
        ImageResourceCreateInfo{
            .name = kNormalDepthImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = kGBufferImageFormat,
            .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
            .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT,
            .views = {ImageViewCreateInfo{.viewName = kNormalDepthImageView, .format = kGBufferImageFormat}}},
        ImageResourceCreateInfo{
            .name = kAlbedoImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = kGBufferImageFormat,
            .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
            .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT,
            .views = {ImageViewCreateInfo{.viewName = kAlbedoImageView, .format = kGBufferImageFormat}}},
        ImageResourceCreateInfo{
            .name = kFilteredImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = kFilteredImageFormat,
            .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
            .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            .views = {ImageViewCreateInfo{.viewName = kFilteredImageView, .format = kFilteredImageFormat}}}};

    resourceCreateInfo.samplers = {
        SamplerResourceCreateInfo{.name = kPresentSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}},
        SamplerResourceCreateInfo{.name = kTextureSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}}};

    CreateVulkanResources(resourceCreateInfo);
}

void VulkanApplication::InitImageLayouts() const
{
    // Accumulation and G-buffer images stay in the general layout for their whole lifetime, so the history in the
    // accumulation image is kept between the frames, their contents are undefined at the start, but the first frame
    // doesn't read the history (accumulated frame count is 0)
    ExecuteOneTimeCommands([&](const std::shared_ptr<VulkanCommandBuffer>& cmdBuffer) {
        std::vector<VkImageMemoryBarrier> barriers;
        for (const auto* imageName: {kAccumulationImage, kNormalDepthImage, kAlbedoImage}) {
            barriers.push_back(resources_->GetImage(imageName)->CreateImageMemoryBarrier(
                    0, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                    VK_IMAGE_LAYOUT_GENERAL));
        }
        cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                   VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                   barriers);
    });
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

    Material metalMaterial;
    metalMaterial.albedoMap = storeTexture(kMetalAlbedoTexture, kMetalAlbedoTexturePath, VK_FORMAT_R8G8B8A8_SRGB);
    metalMaterial.normalMap = storeTexture(kMetalNormalTexture, kMetalNormalTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.roughnessMap =
            storeTexture(kMetalRoughnessTexture, kMetalRoughnessTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.metallicMap =
            storeTexture(kMetalMetallicTexture, kMetalMetallicTexturePath, VK_FORMAT_R8G8B8A8_UNORM);

    // Blue noise texture is not used by a material, the closest hit shader reads it with its texture ID
    blueNoiseTextureId_ = storeTexture(kBlueNoiseTexture, kBlueNoiseTexturePath, VK_FORMAT_R8G8B8A8_UNORM);

    auto rootBuilder = SceneObjectBuilder(*scene_, kRootObject);

    // Closed room: Six planes, normals look into the room
    for (std::size_t surfaceIndex = 0; surfaceIndex < kRoomSurfaces.size(); ++surfaceIndex) {
        const auto& surfaceInfo = kRoomSurfaces[surfaceIndex];

        Material material;
        material.albedoColor = glm::vec4(surfaceInfo.albedo, 1.0f);
        material.roughness = surfaceInfo.roughness;
        material.metallic = 0.0f;

        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kRoomSurfacePrefix + std::to_string(surfaceIndex))
                                     .WithBuiltinMesh(BuiltinMeshType::PLANE)
                                     .WithMaterial(material)
                                     .WithPosition(surfaceInfo.position)
                                     .WithEulerAngles(surfaceInfo.eulerAngles)
                                     .WithScale(surfaceInfo.scale));
    }

    // Textured objects
    rootBuilder
            .AddChild(SceneObjectBuilder(*scene_, kMetalSphereObject)
                              .WithBuiltinMesh(BuiltinMeshType::SPHERE)
                              .WithMaterial(metalMaterial)
                              .WithPosition(glm::vec3(-1.8f, 0.7f, -1.2f))
                              .WithScale(glm::vec3{1.4f}))
            .AddChild(SceneObjectBuilder(*scene_, kMetalCubeObject)
                              .WithBuiltinMesh(BuiltinMeshType::CUBE)
                              .WithMaterial(metalMaterial)
                              .WithPosition(glm::vec3(1.9f, 0.5f, -0.8f))
                              .WithEulerAngles(glm::vec3{0.0f, 25.0f, 0.0f})
                              .WithScale(glm::vec3{1.0f}))
            .AddChild(SceneObjectBuilder(*scene_, kMetalCylinderObject)
                              .WithBuiltinMesh(BuiltinMeshType::CYLINDER)
                              .WithMaterial(metalMaterial)
                              .WithPosition(glm::vec3(0.0f, 0.9f, -2.2f))
                              .WithScale(glm::vec3(0.9f, 1.8f, 0.9f)));

    // Colored objects
    for (std::size_t objectIndex = 0; objectIndex < kSceneObjects.size(); ++objectIndex) {
        const auto& objectInfo = kSceneObjects[objectIndex];

        Material material;
        material.albedoColor = glm::vec4(objectInfo.albedo, 1.0f);
        material.roughness = objectInfo.roughness;
        material.metallic = 0.0f;

        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kSceneObjectPrefix + std::to_string(objectIndex))
                                     .WithBuiltinMesh(objectInfo.meshType)
                                     .WithMaterial(material)
                                     .WithPosition(objectInfo.position)
                                     .WithEulerAngles(glm::vec3{0.0f, objectInfo.yaw, 0.0f})
                                     .WithScale(objectInfo.scale));
    }

    // Moving pillar at the back of the room
    Material movingObjectMaterial;
    movingObjectMaterial.albedoColor = glm::vec4(kMovingObjectAlbedo, 1.0f);
    movingObjectMaterial.roughness = 0.5f;
    movingObjectMaterial.metallic = 0.0f;

    rootBuilder.AddChild(SceneObjectBuilder(*scene_, kMovingObject)
                                 .WithBuiltinMesh(BuiltinMeshType::CUBE)
                                 .WithMaterial(movingObjectMaterial)
                                 .WithPosition(kMovingObjectCenter)
                                 .WithScale(kMovingObjectScale));

    // Area lights are ordinary scene objects, only their material is emissive
    for (std::size_t lightIndex = 0; lightIndex < kAreaLights.size(); ++lightIndex) {
        const auto& lightInfo = kAreaLights[lightIndex];

        Material material;
        material.albedoColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        material.emissiveColor = glm::vec4(lightInfo.color, 1.0f);
        material.emissiveStrength = lightInfo.intensity;
        material.roughness = 1.0f;
        material.metallic = 0.0f;

        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kAreaLightObjectPrefix + std::to_string(lightIndex))
                                     .WithBuiltinMesh(BuiltinMeshType::PLANE)
                                     .WithMaterial(material)
                                     .WithPosition(lightInfo.position)
                                     .WithEulerAngles(glm::vec3{90.0f, 0.0f, 0.0f})
                                     .WithScale(glm::vec3{lightInfo.size.x, 1.0f, lightInfo.size.y}));
    }

    scene_->AddRootObject(rootBuilder.Build());

    // Objects which are moved every frame, their transforms are also written into the frame data buffer
    for (std::size_t lightIndex = 0; lightIndex < kAreaLights.size(); ++lightIndex) {
        areaLightObjects_.push_back(scene_->FindObjectByName(kAreaLightObjectPrefix + std::to_string(lightIndex)));
    }
    movingObject_ = scene_->FindObjectByName(kMovingObject);
}

void VulkanApplication::CreateAccelerationStructures() const
{
    // Scene creates one BLAS for each unique mesh and one TLAS instance for each renderable object, BLASes never
    // change, only the TLAS updated every frame while recording the command buffers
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
        .maxSets = 3,
        .poolSizes = {{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 7},
                      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4},
                      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 + sceneTextureCount}},
        .layouts =
                {{.name = kRayTraceDescSetLayout,
                  .bindings = {{0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1,
                                VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                               {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                               {2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
                                VK_SHADER_STAGE_MISS_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                               {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                               {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                               {5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                               {6, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sceneTextureCount,
                                VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                               {7, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
                                VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                               {8, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                               {9, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr}}},
                 {.name = kFilterDescSetLayout,
                  .bindings = {{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}}},
                 {.name = kPresentDescSetLayout,
                  .bindings = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                nullptr}}}},
        .descriptorSets = {{.name = kRayTraceDescSet, .layoutName = kRayTraceDescSetLayout},
                           {.name = kFilterDescSet, .layoutName = kFilterDescSetLayout},
                           {.name = kPresentDescSet, .layoutName = kPresentDescSetLayout}}};

    resources_->CreateDescriptorSets(descriptorResourceCreateInfo);

    std::vector<VkDescriptorBufferInfo> geometryBufferInfos;
    geometryBufferInfos.emplace_back(scene_->GetGeometryBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> geometryInfoBufferInfos;
    geometryInfoBufferInfos.emplace_back(scene_->GetGeometryInfoStorageBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> materialBufferInfos;
    materialBufferInfos.emplace_back(scene_->GetMaterialStorageBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> frameDataBufferInfos;
    frameDataBufferInfos.emplace_back(resources_->GetBuffer(kFrameDataStorageBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> sceneUboInfos;
    sceneUboInfos.emplace_back(resources_->GetBuffer(kSceneUniformBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    const auto materialImageInfos = scene_->GetGpuImageStorage().GetDescriptorImageInfos();

    std::vector<VkDescriptorImageInfo> accumulationImageInfos;
    accumulationImageInfos.emplace_back(
            VK_NULL_HANDLE, resources_->GetImageView(kAccumulationImage, kAccumulationImageView)->GetHandle(),
            VK_IMAGE_LAYOUT_GENERAL);

    std::vector<VkDescriptorImageInfo> normalDepthImageInfos;
    normalDepthImageInfos.emplace_back(VK_NULL_HANDLE,
                                       resources_->GetImageView(kNormalDepthImage, kNormalDepthImageView)->GetHandle(),
                                       VK_IMAGE_LAYOUT_GENERAL);

    std::vector<VkDescriptorImageInfo> albedoImageInfos;
    albedoImageInfos.emplace_back(VK_NULL_HANDLE, resources_->GetImageView(kAlbedoImage, kAlbedoImageView)->GetHandle(),
                                  VK_IMAGE_LAYOUT_GENERAL);

    std::vector<VkDescriptorImageInfo> filteredImageInfos;
    filteredImageInfos.emplace_back(VK_NULL_HANDLE,
                                    resources_->GetImageView(kFilteredImage, kFilteredImageView)->GetHandle(),
                                    VK_IMAGE_LAYOUT_GENERAL);

    std::vector<VkDescriptorImageInfo> filteredImageSamplerInfos;
    filteredImageSamplerInfos.emplace_back(resources_->GetSampler(kPresentSampler)->GetHandle(),
                                           resources_->GetImageView(kFilteredImage, kFilteredImageView)->GetHandle(),
                                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    AccelerationStructureWriteRequest tlasRequest;
    tlasRequest.descriptorSetName = kRayTraceDescSet;
    tlasRequest.bindingIndex = 0;
    tlasRequest.accelerationStructures = {scene_->GetTopLevelAccelerationStructure()->GetHandle()};

    ImageWriteRequest accumulationImageRayTraceRequest;
    accumulationImageRayTraceRequest.descriptorSetName = kRayTraceDescSet;
    accumulationImageRayTraceRequest.bindingIndex = 1;
    accumulationImageRayTraceRequest.images = accumulationImageInfos;
    accumulationImageRayTraceRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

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

    BufferWriteRequest frameDataBufferRequest;
    frameDataBufferRequest.descriptorSetName = kRayTraceDescSet;
    frameDataBufferRequest.bindingIndex = 7;
    frameDataBufferRequest.buffers = frameDataBufferInfos;
    frameDataBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    ImageWriteRequest normalDepthImageInfoRequest;
    normalDepthImageInfoRequest.descriptorSetName = kRayTraceDescSet;
    normalDepthImageInfoRequest.bindingIndex = 8;
    normalDepthImageInfoRequest.images = normalDepthImageInfos;
    normalDepthImageInfoRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    ImageWriteRequest albedoImageInfoRequest;
    albedoImageInfoRequest.descriptorSetName = kRayTraceDescSet;
    albedoImageInfoRequest.bindingIndex = 9;
    albedoImageInfoRequest.images = albedoImageInfos;
    albedoImageInfoRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    ImageWriteRequest accumulationImageInfoComputeRequest;
    accumulationImageInfoComputeRequest.descriptorSetName = kFilterDescSet;
    accumulationImageInfoComputeRequest.bindingIndex = 0;
    accumulationImageInfoComputeRequest.images = accumulationImageInfos;
    accumulationImageInfoComputeRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    ImageWriteRequest normalDepthImageInfoComputeRequest;
    normalDepthImageInfoComputeRequest.descriptorSetName = kFilterDescSet;
    normalDepthImageInfoComputeRequest.bindingIndex = 1;
    normalDepthImageInfoComputeRequest.images = normalDepthImageInfos;
    normalDepthImageInfoComputeRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    ImageWriteRequest albedoImageInfoComputeRequest;
    albedoImageInfoComputeRequest.descriptorSetName = kFilterDescSet;
    albedoImageInfoComputeRequest.bindingIndex = 2;
    albedoImageInfoComputeRequest.images = albedoImageInfos;
    albedoImageInfoComputeRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    ImageWriteRequest filteredImageInfoComputeRequest;
    filteredImageInfoComputeRequest.descriptorSetName = kFilterDescSet;
    filteredImageInfoComputeRequest.bindingIndex = 3;
    filteredImageInfoComputeRequest.images = filteredImageInfos;
    filteredImageInfoComputeRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    ImageWriteRequest filteredImagePresentRequest;
    filteredImagePresentRequest.descriptorSetName = kPresentDescSet;
    filteredImagePresentRequest.bindingIndex = 0;
    filteredImagePresentRequest.images = filteredImageSamplerInfos;
    filteredImagePresentRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    const DescriptorUpdateInfo descriptorSetUpdateInfo = {
        .bufferWriteRequests = {sceneUboRequest, geometryBufferRequest, geometryInfoBufferRequest,
                                materialBufferRequest, frameDataBufferRequest},
        .imageWriteRequests = {accumulationImageRayTraceRequest, materialImageInfoRequest, normalDepthImageInfoRequest,
                               albedoImageInfoRequest, accumulationImageInfoComputeRequest,
                               normalDepthImageInfoComputeRequest, albedoImageInfoComputeRequest,
                               filteredImageInfoComputeRequest, filteredImagePresentRequest},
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

    window_->OnKey([&](const KeyEvent& event) {
        if (event.action != GLFW_PRESS) {
            return;
        }

        switch (event.key) {
            case GLFW_KEY_B:
                bilateralFilterEnabled_ = !bilateralFilterEnabled_;
                std::cout << "Bilateral filter: " << (bilateralFilterEnabled_ ? "Enabled" : "Disabled") << std::endl;
                return;
            case GLFW_KEY_SPACE:
                animationPaused_ = !animationPaused_;
                std::cout << "Animation: " << (animationPaused_ ? "Paused" : "Running") << std::endl;
                return;
            case GLFW_KEY_R:
                samplesPerPixel_ = std::min(samplesPerPixel_ * 2U, kMaxSamplesPerPixel);
                std::cout << "Samples per pixel (each light): " << samplesPerPixel_ << std::endl;
                break;
            case GLFW_KEY_F:
                samplesPerPixel_ = std::max(samplesPerPixel_ / 2U, kMinSamplesPerPixel);
                std::cout << "Samples per pixel (each light): " << samplesPerPixel_ << std::endl;
                break;
            default:
                return;
        }

        device_->WaitIdle();
        UpdateSceneUniforms();
        accumulationResetRequested_ = true;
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

        builder.SetMaxRecursionDepth(kMaxRayRecursionDepth);
    });

    if (!rayTracingPipeline_) {
        throw std::runtime_error("Failed to create ray tracing pipeline!");
    }

    // Bilateral filter pipeline (compute)
    VkPushConstantRange filterPushConstant;
    filterPushConstant.offset = 0;
    filterPushConstant.size = sizeof(FilterPushConstants);
    filterPushConstant.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

    filterPipelineLayout_ = device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kFilterDescSetLayout)},
                                                          {filterPushConstant});

    if (!filterPipelineLayout_) {
        throw std::runtime_error("Failed to create pipeline layout!");
    }

    filterPipeline_ = device_->CreateComputePipeline(filterPipelineLayout_, [&](auto& builder) {
        builder.SetShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kBilateralFilterComputeShaderKey)->GetHandle();
        });
    });

    if (!filterPipeline_) {
        throw std::runtime_error("Failed to create compute pipeline (for bilateral filter)!");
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
    // One record for each region, the instance uses SBT record offset 0, so its rays invoke the first hit group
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

    const auto filteredImage = resources_->GetImage(kFilteredImage);

    // TLAS Update Phase: Write the new transforms into the instance buffer and rebuild the TLAS
    {
        scene_->UpdateTopLevelAccelerationStructure(currentCmdBuffer);

        // Ray tracing shaders of this frame must see the updated TLAS
        VkMemoryBarrier tlasUpdateBarrier{};
        tlasUpdateBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        tlasUpdateBarrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
        tlasUpdateBarrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                          VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, {}, {}, {tlasUpdateBarrier});
    }

    // Frame Data Update Phase: Write the frame data of this frame into the frame data buffer in the GPU timeline
    {
        // Ray tracing shaders of the previous frames may still read the frame data buffer
        VkMemoryBarrier frameDataReadBarrier{};
        frameDataReadBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        frameDataReadBarrier.srcAccessMask = 0;
        frameDataReadBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          {}, {}, {frameDataReadBarrier});

        currentCmdBuffer->UpdateBuffer(resources_->GetBuffer(kFrameDataStorageBuffer), 0, sizeof(frameData_),
                                       &frameData_);

        // Ray tracing shaders of this frame must see the new frame data
        VkMemoryBarrier frameDataWriteBarrier{};
        frameDataWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        frameDataWriteBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        frameDataWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR,
                                          {}, {}, {frameDataWriteBarrier});
    }

    // Ray Tracing Phase: Trace one primary ray for each pixel
    {
        // Accumulation image is read and written by the ray generation shaders of the previous frames, and the
        // G-buffer images may still be read by their bilateral filters
        VkMemoryBarrier previousFrameBarrier{};
        previousFrameBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        previousFrameBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        previousFrameBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR |
                                                  VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                          VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, {}, {}, {previousFrameBarrier});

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

    // Denoising Phase: Bilateral filter reads the accumulated image and the G-buffer, writes the filtered image
    {
        // Accumulation and G-buffer images are written by the ray generation shader of this frame
        VkMemoryBarrier rayTracingWriteBarrier{};
        rayTracingWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        rayTracingWriteBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        rayTracingWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        // Previous frame may still be sampling the filtered image in its present pass, so wait for its fragment shader
        // stage, old contents are not needed, so the layout is transitioned from undefined
        const auto filteredImageBarrier = filteredImage->CreateImageMemoryBarrier(
                0, VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

        currentCmdBuffer->PipelineBarrier(
                VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, {filteredImageBarrier}, {}, {rayTracingWriteBarrier});

        currentCmdBuffer->BindPipeline(filterPipeline_, VK_PIPELINE_BIND_POINT_COMPUTE);
        currentCmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_COMPUTE, filterPipelineLayout_, 0,
                                             {resources_->GetDescriptorSet(kFilterDescSet)});

        FilterPushConstants filterPushConstants{};
        filterPushConstants.filterEnabled = bilateralFilterEnabled_ ? 1U : 0U;
        filterPushConstants.samplesPerPixel = samplesPerPixel_;
        currentCmdBuffer->PushConstants(filterPipelineLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0,
                                        sizeof(FilterPushConstants), &filterPushConstants);

        const std::uint32_t groupCountX = (currentWindowWidth_ + kFilterWorkGroupSize - 1) / kFilterWorkGroupSize;
        const std::uint32_t groupCountY = (currentWindowHeight_ + kFilterWorkGroupSize - 1) / kFilterWorkGroupSize;
        currentCmdBuffer->Dispatch(groupCountX, groupCountY, 1);
    }

    // Present Phase: Present the result
    {
        const auto barrierGeneralToShaderRead = filteredImage->CreateImageMemoryBarrier(
                VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                          {barrierGeneralToShaderRead});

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
    sceneUbo.lightInfo =
            glm::uvec4(kEmissiveObjectCount, samplesPerPixel_, static_cast<std::uint32_t>(blueNoiseTextureId_), 0U);
    resources_->SetBuffer(kSceneUniformBuffer, &sceneUbo, sizeof(sceneUbo));
}

void VulkanApplication::UpdateAnimation()
{
    if (animationPaused_) {
        return;
    }
    animationTime_ += static_cast<float>(deltaTime_);

    // Left and right area lights move up and down (lights with zero amplitude stay at their place)
    for (std::size_t lightIndex = 0; lightIndex < kAreaLights.size(); ++lightIndex) {
        const auto& lightInfo = kAreaLights[lightIndex];
        if (lightInfo.amplitude == 0.0f) {
            continue;
        }

        const float offset = lightInfo.amplitude * std::sin(lightInfo.angularSpeed * animationTime_ + lightInfo.phase);
        areaLightObjects_[lightIndex]->SetPosition(lightInfo.position + glm::vec3{0.0f, offset, 0.0f});
    }

    // Pillar moves left and right in front of the lights
    const float offset = kMovingObjectAmplitude * std::sin(kMovingObjectAngularSpeed * animationTime_);
    movingObject_->SetPosition(kMovingObjectCenter + glm::vec3{offset, 0.0f, 0.0f});
}

void VulkanApplication::UpdateFrameData()
{
    // History is only valid while nothing changes: A moving object or light, a moving camera or new sampling settings
    // reset the accumulation, otherwise one more frame is added to the history (up to the limit)
    const glm::mat4 viewMatrix = camera_->GetViewMatrix();
    const bool sceneChanged = !animationPaused_ || viewMatrix != previousViewMatrix_ || accumulationResetRequested_;
    accumulatedFrameCount_ = sceneChanged ? 0U : std::min(accumulatedFrameCount_ + 1U, kMaxAccumulatedFrameCount);
    previousViewMatrix_ = viewMatrix;
    accumulationResetRequested_ = false;

    // Frame number changes the random numbers of the light samples in every frame
    frameData_.frameInfo = glm::uvec4(frameNumber_++, accumulatedFrameCount_, 0U, 0U);

    // Transforms of the emissive objects (normal matrix is the inverse transpose of the model matrix)
    for (std::size_t lightIndex = 0; lightIndex < areaLightObjects_.size(); ++lightIndex) {
        auto& emissiveObject = frameData_.emissiveObjects[lightIndex];
        const glm::mat4& modelMatrix = areaLightObjects_[lightIndex]->GetWorldMatrix();
        emissiveObject.modelMatrix = modelMatrix;
        emissiveObject.normalMatrix = glm::mat4(glm::transpose(glm::inverse(glm::mat3(modelMatrix))));
        emissiveObject.objectInfo = glm::uvec4(areaLightObjects_[lightIndex]->GetObjectId(), 0U, 0U, 0U);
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

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::soft_shadows_area_lights
