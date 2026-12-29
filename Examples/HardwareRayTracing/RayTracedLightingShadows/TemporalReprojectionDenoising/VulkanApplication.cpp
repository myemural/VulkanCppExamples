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
#include "GltfToSceneObjectConverter.h"
#include "ModelLoader.h"
#include "SceneObjectBuilder.h"
#include "ShaderLoader.h"
#include "TextureLoader.h"
#include "VulkanAccelerationStructure.h"
#include "VulkanShaderModule.h"

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::temporal_reprojection_denoising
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

    // Move the objects, then prepare the frame data and the the reprojection data of this frame
    UpdateAnimation();
    UpdateFrameData();
}

void VulkanApplication::InitAssetManager()
{
    assetManager_ = std::make_unique<AssetManager>();
    assetManager_->RegisterLoader<ShaderAsset>(std::make_unique<ShaderLoader>(SHADERS_DIR, SHADER_TYPE));
    assetManager_->RegisterLoader<TextureAsset>(std::make_unique<TextureLoader>(ASSETS_DIR));
    assetManager_->RegisterLoader<GltfModelAsset>(std::make_unique<ModelLoader>(ASSETS_DIR));
}

void VulkanApplication::CreateInitialResources() const
{
    ResourceDescriptor resourceCreateInfo;

    resourceCreateInfo.buffers = {
        {kSceneUniformBuffer, sizeof(SceneUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kFrameDataStorageBuffer, sizeof(FrameDataGpu),
         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT},
        {kReprojectionDataStorageBuffer, sizeof(ReprojectionDataGpu),
         VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT}};

    // Fill shader module create infos
    const auto rayGenShaderAsset = assetManager_->Load<ShaderAsset>(kRayGenShaderFile);
    const auto skyMissShaderAsset = assetManager_->Load<ShaderAsset>(kSkyMissShaderFile);
    const auto shadowMissShaderAsset = assetManager_->Load<ShaderAsset>(kShadowMissShaderFile);
    const auto closestHitShaderAsset = assetManager_->Load<ShaderAsset>(kClosestHitShaderFile);
    const auto temporalAccumulationShaderAsset =
            assetManager_->Load<ShaderAsset>(kTemporalAccumulationComputeShaderFile);
    const auto atrousFilterShaderAsset = assetManager_->Load<ShaderAsset>(kAtrousFilterComputeShaderFile);
    const auto presentVertexShaderAsset = assetManager_->Load<ShaderAsset>(kPresentVertexShaderFile);
    const auto presentFragmentShaderAsset = assetManager_->Load<ShaderAsset>(kPresentFragmentShaderFile);

    resourceCreateInfo.shaders = {
        .modules = {{.name = kRayGenShaderKey, .asset = assetManager_->Get(rayGenShaderAsset)},
                    {.name = kSkyMissShaderKey, .asset = assetManager_->Get(skyMissShaderAsset)},
                    {.name = kShadowMissShaderKey, .asset = assetManager_->Get(shadowMissShaderAsset)},
                    {.name = kClosestHitShaderKey, .asset = assetManager_->Get(closestHitShaderAsset)},
                    {.name = kTemporalAccumulationComputeShaderKey,
                     .asset = assetManager_->Get(temporalAccumulationShaderAsset)},
                    {.name = kAtrousFilterComputeShaderKey, .asset = assetManager_->Get(atrousFilterShaderAsset)},
                    {.name = kPresentVertexShaderKey, .asset = assetManager_->Get(presentVertexShaderAsset)},
                    {.name = kPresentFragmentShaderKey, .asset = assetManager_->Get(presentFragmentShaderAsset)}}};

    const auto createImageInfo = [&](const char* imageName, const char* viewName, const VkFormat format,
                                     const VkImageUsageFlags usageFlags) {
        return ImageResourceCreateInfo{.name = imageName,
                                       .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                                       .format = format,
                                       .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
                                       .usageFlags = usageFlags,
                                       .views = {ImageViewCreateInfo{.viewName = viewName, .format = format}}};
    };

    constexpr VkImageUsageFlags kStorage = VK_IMAGE_USAGE_STORAGE_BIT;
    constexpr VkImageUsageFlags kCopySource = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    constexpr VkImageUsageFlags kCopyTarget = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

    resourceCreateInfo.images = {
        // Ray tracing outputs: Samples of this frame, G-buffer and motion
        createImageInfo(kNoisyImage, kNoisyImageView, kNoisyImageFormat, kStorage),
        createImageInfo(kNormalDepthImage, kNormalDepthImageView, kGBufferImageFormat, kCopySource),
        createImageInfo(kAlbedoImage, kAlbedoImageView, kGBufferImageFormat, kStorage),
        createImageInfo(kMotionImage, kMotionImageView, kMotionImageFormat, kStorage),
        // Temporal accumulation outputs and the copies of them from the previous frame
        createImageInfo(kTemporalImage, kTemporalImageView, kFilteredImageFormat, kCopySource),
        createImageInfo(kTemporalLengthImage, kTemporalLengthImageView, kHistoryLengthImageFormat, kCopySource),
        createImageInfo(kHistoryImage, kHistoryImageView, kFilteredImageFormat, kCopyTarget),
        createImageInfo(kHistoryLengthImage, kHistoryLengthImageView, kHistoryLengthImageFormat, kCopyTarget),
        createImageInfo(kPreviousNormalDepthImage, kPreviousNormalDepthImageView, kGBufferImageFormat, kCopyTarget),
        // A-trous iterations write into ping-pong images, only the last one writes the filtered image
        createImageInfo(kAtrousPingImage, kAtrousPingImageView, kFilteredImageFormat, kStorage),
        createImageInfo(kAtrousPongImage, kAtrousPongImageView, kFilteredImageFormat, kStorage),
        createImageInfo(kFilteredImage, kFilteredImageView, kFilteredImageFormat,
                        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)};

    resourceCreateInfo.samplers = {
        SamplerResourceCreateInfo{.name = kPresentSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}},
        SamplerResourceCreateInfo{.name = kTextureSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}}};

    CreateVulkanResources(resourceCreateInfo);
}

void VulkanApplication::InitImageLayouts() const
{
    // All images except the filtered image stay in the general layout for their whole lifetime (storage images and
    // copies both work in it), their contents are undefined at the start, but the first frame doesn't read the history
    ExecuteOneTimeCommands([&](const std::shared_ptr<VulkanCommandBuffer>& cmdBuffer) {
        std::vector<VkImageMemoryBarrier> barriers;
        for (const auto* imageName:
             {kNoisyImage, kNormalDepthImage, kAlbedoImage, kMotionImage, kTemporalImage, kTemporalLengthImage,
              kHistoryImage, kHistoryLengthImage, kPreviousNormalDepthImage, kAtrousPingImage, kAtrousPongImage}) {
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

    Material movingObjectMaterial;
    movingObjectMaterial.albedoColor = glm::vec4(kMovingObjectAlbedo, 1.0f);
    movingObjectMaterial.roughness = 0.5f;
    movingObjectMaterial.metallic = 0.0f;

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

    // Moving pillar between the models
    rootBuilder.AddChild(SceneObjectBuilder(*scene_, kMovingObject)
                                 .WithBuiltinMesh(BuiltinMeshType::CUBE)
                                 .WithMaterial(movingObjectMaterial)
                                 .WithPosition(kMovingObjectCenter)
                                 .WithScale(kMovingObjectScale));

    // Suzanne models
    const auto& suzanneModel = assetManager_->Get(assetManager_->Load<GltfModelAsset>(kSuzanneModelPath));
    GltfToSceneObjectConverter converter{*scene_, kTextureSampler};
    for (std::size_t suzanneIndex = 0; suzanneIndex < kSuzannes.size(); ++suzanneIndex) {
        const auto& suzanneInfo = kSuzannes[suzanneIndex];
        const glm::vec3 position{suzanneInfo.floorPosition.x, kSuzanneFloorOffset * suzanneInfo.scale,
                                 suzanneInfo.floorPosition.y};

        rootBuilder.AddChild(converter.ConvertToBuilder(kSuzannePrefix + std::to_string(suzanneIndex), suzanneModel)
                                     .WithPosition(position)
                                     .WithEulerAngles(glm::vec3{0.0f, suzanneInfo.yaw, 0.0f})
                                     .WithScale(glm::vec3{suzanneInfo.scale}));
    }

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

    for (std::size_t lightIndex = 0; lightIndex < kAreaLights.size(); ++lightIndex) {
        areaLightObjects_.push_back(scene_->FindObjectByName(kAreaLightObjectPrefix + std::to_string(lightIndex)));
    }

    movingObject_ = scene_->FindObjectByName(kMovingObject);

    // All objects of the scene tree are kept, their transforms are written into the reprojection data every frame,
    // previous transforms are indexed by the object ID, so every ID must fit into the reprojection data
    std::vector pendingObjects{scene_->FindObjectByName(kRootObject)};
    while (!pendingObjects.empty()) {
        const auto object = pendingObjects.back();
        pendingObjects.pop_back();
        if (object->GetObjectId() >= kMaxSceneObjectCount) {
            throw std::runtime_error("Scene has more objects than kMaxSceneObjectCount!");
        }
        sceneObjects_.push_back(object);
        pendingObjects.insert(pendingObjects.end(), object->GetChildren().begin(), object->GetChildren().end());
    }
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

    constexpr auto kStorageImage = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    constexpr auto kStorageBuffer = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    constexpr auto kRayGenAndHit = VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;

    const DescriptorResourceCreateInfo descriptorResourceCreateInfo = {
        .maxSets = 4,
        .poolSizes = {{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1},
                      {kStorageImage, 20},
                      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1},
                      {kStorageBuffer, 5},
                      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 + sceneTextureCount}},
        .layouts = {{.name = kRayTraceDescSetLayout,
                     .bindings = {{0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, kRayGenAndHit, nullptr},
                                  {1, kStorageImage, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                                  {2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
                                   VK_SHADER_STAGE_MISS_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                                  {3, kStorageBuffer, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                                  {4, kStorageBuffer, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                                  {5, kStorageBuffer, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                                  {6, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sceneTextureCount,
                                   VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                                  {7, kStorageBuffer, 1, kRayGenAndHit, nullptr},
                                  {8, kStorageImage, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                                  {9, kStorageImage, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                                  {10, kStorageBuffer, 1, kRayGenAndHit, nullptr},
                                  {11, kStorageImage, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr}}},
                    {.name = kTemporalDescSetLayout,
                     .bindings = {{0, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {1, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {2, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {3, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {4, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {5, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {6, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {7, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {8, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}}},
                    {.name = kFilterDescSetLayout,
                     .bindings = {{0, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {1, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {2, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {3, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {4, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {5, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                  {6, kStorageImage, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}}},
                    {.name = kPresentDescSetLayout,
                     .bindings = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                   nullptr}}}},
        .descriptorSets = {{.name = kRayTraceDescSet, .layoutName = kRayTraceDescSetLayout},
                           {.name = kTemporalDescSet, .layoutName = kTemporalDescSetLayout},
                           {.name = kFilterDescSet, .layoutName = kFilterDescSetLayout},
                           {.name = kPresentDescSet, .layoutName = kPresentDescSetLayout}}};

    resources_->CreateDescriptorSets(descriptorResourceCreateInfo);

    const auto bufferRequest = [&](const char* setName, const std::uint32_t bindingIndex, const VkBuffer buffer,
                                   const VkDescriptorType type) {
        BufferWriteRequest request;
        request.descriptorSetName = setName;
        request.bindingIndex = bindingIndex;
        request.buffers = {VkDescriptorBufferInfo{buffer, 0, VK_WHOLE_SIZE}};
        request.type = type;
        return request;
    };

    const auto storageImageRequest = [&](const char* setName, const std::uint32_t bindingIndex, const char* imageName,
                                         const char* viewName) {
        ImageWriteRequest request;
        request.descriptorSetName = setName;
        request.bindingIndex = bindingIndex;
        request.images = {VkDescriptorImageInfo{
            VK_NULL_HANDLE, resources_->GetImageView(imageName, viewName)->GetHandle(), VK_IMAGE_LAYOUT_GENERAL}};
        request.type = kStorageImage;
        return request;
    };

    AccelerationStructureWriteRequest tlasRequest;
    tlasRequest.descriptorSetName = kRayTraceDescSet;
    tlasRequest.bindingIndex = 0;
    tlasRequest.accelerationStructures = {scene_->GetTopLevelAccelerationStructure()->GetHandle()};

    ImageWriteRequest materialImageInfoRequest;
    materialImageInfoRequest.descriptorSetName = kRayTraceDescSet;
    materialImageInfoRequest.bindingIndex = 6;
    materialImageInfoRequest.images = scene_->GetGpuImageStorage().GetDescriptorImageInfos();
    materialImageInfoRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    ImageWriteRequest filteredImagePresentRequest;
    filteredImagePresentRequest.descriptorSetName = kPresentDescSet;
    filteredImagePresentRequest.bindingIndex = 0;
    filteredImagePresentRequest.images = {
        VkDescriptorImageInfo{resources_->GetSampler(kPresentSampler)->GetHandle(),
                              resources_->GetImageView(kFilteredImage, kFilteredImageView)->GetHandle(),
                              VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
    filteredImagePresentRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    const DescriptorUpdateInfo descriptorSetUpdateInfo = {
        .bufferWriteRequests =
                {bufferRequest(kRayTraceDescSet, 2, resources_->GetBuffer(kSceneUniformBuffer)->GetHandle(),
                               VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
                 bufferRequest(kRayTraceDescSet, 3, scene_->GetGeometryBuffer()->GetHandle(), kStorageBuffer),
                 bufferRequest(kRayTraceDescSet, 4, scene_->GetGeometryInfoStorageBuffer()->GetHandle(),
                               kStorageBuffer),
                 bufferRequest(kRayTraceDescSet, 5, scene_->GetMaterialStorageBuffer()->GetHandle(), kStorageBuffer),
                 bufferRequest(kRayTraceDescSet, 7, resources_->GetBuffer(kFrameDataStorageBuffer)->GetHandle(),
                               kStorageBuffer),
                 bufferRequest(kRayTraceDescSet, 10, resources_->GetBuffer(kReprojectionDataStorageBuffer)->GetHandle(),
                               kStorageBuffer)},
        .imageWriteRequests =
                {// Ray tracing: samples of this frame, G-buffer and motion
                 storageImageRequest(kRayTraceDescSet, 1, kNoisyImage, kNoisyImageView), materialImageInfoRequest,
                 storageImageRequest(kRayTraceDescSet, 8, kNormalDepthImage, kNormalDepthImageView),
                 storageImageRequest(kRayTraceDescSet, 9, kAlbedoImage, kAlbedoImageView),
                 storageImageRequest(kRayTraceDescSet, 11, kMotionImage, kMotionImageView),
                 // Temporal accumulation: inputs of this frame, history of the previous frame and the outputs
                 storageImageRequest(kTemporalDescSet, 0, kNoisyImage, kNoisyImageView),
                 storageImageRequest(kTemporalDescSet, 1, kNormalDepthImage, kNormalDepthImageView),
                 storageImageRequest(kTemporalDescSet, 2, kAlbedoImage, kAlbedoImageView),
                 storageImageRequest(kTemporalDescSet, 3, kMotionImage, kMotionImageView),
                 storageImageRequest(kTemporalDescSet, 4, kPreviousNormalDepthImage, kPreviousNormalDepthImageView),
                 storageImageRequest(kTemporalDescSet, 5, kHistoryImage, kHistoryImageView),
                 storageImageRequest(kTemporalDescSet, 6, kHistoryLengthImage, kHistoryLengthImageView),
                 storageImageRequest(kTemporalDescSet, 7, kTemporalImage, kTemporalImageView),
                 storageImageRequest(kTemporalDescSet, 8, kTemporalLengthImage, kTemporalLengthImageView),
                 // A-trous filter: temporal output, G-buffer, filtered and ping-pong images
                 storageImageRequest(kFilterDescSet, 0, kTemporalImage, kTemporalImageView),
                 storageImageRequest(kFilterDescSet, 1, kNormalDepthImage, kNormalDepthImageView),
                 storageImageRequest(kFilterDescSet, 2, kAlbedoImage, kAlbedoImageView),
                 storageImageRequest(kFilterDescSet, 3, kFilteredImage, kFilteredImageView),
                 storageImageRequest(kFilterDescSet, 4, kAtrousPingImage, kAtrousPingImageView),
                 storageImageRequest(kFilterDescSet, 5, kAtrousPongImage, kAtrousPongImageView),
                 storageImageRequest(kFilterDescSet, 6, kTemporalLengthImage, kTemporalLengthImageView),
                 filteredImagePresentRequest},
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
            case GLFW_KEY_T:
                temporalEnabled_ = !temporalEnabled_;
                std::cout << "Temporal reprojection: " << (temporalEnabled_ ? "Enabled" : "Disabled") << std::endl;
                return;
            case GLFW_KEY_V:
                showAmbientOcclusion_ = !showAmbientOcclusion_;
                std::cout << "View: " << (showAmbientOcclusion_ ? "Ambient occlusion" : "Final image") << std::endl;
                return;
            case GLFW_KEY_R:
                samplesPerPixel_ = std::min(samplesPerPixel_ * 2U, kMaxSamplesPerPixel);
                std::cout << "Samples per pixel (each light): " << samplesPerPixel_ << std::endl;
                break;
            case GLFW_KEY_F:
                samplesPerPixel_ = std::max(samplesPerPixel_ / 2U, kMinSamplesPerPixel);
                std::cout << "Samples per pixel (each light and AO): " << samplesPerPixel_ << std::endl;
                break;
            default:
                return;
        }

        device_->WaitIdle();
        UpdateSceneUniforms();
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

    VkPushConstantRange temporalPushConstant;
    temporalPushConstant.offset = 0;
    temporalPushConstant.size = sizeof(TemporalPushConstants);
    temporalPushConstant.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

    temporalPipelineLayout_ = device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kTemporalDescSetLayout)},
                                                            {temporalPushConstant});

    if (!temporalPipelineLayout_) {
        throw std::runtime_error("Failed to create pipeline layout!");
    }

    temporalPipeline_ = device_->CreateComputePipeline(temporalPipelineLayout_, [&](auto& builder) {
        builder.SetShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
            shaderStageCreateInfo.module =
                    resources_->GetShaderModule(kTemporalAccumulationComputeShaderKey)->GetHandle();
        });
    });

    if (!temporalPipeline_) {
        throw std::runtime_error("Failed to create compute pipeline (for temporal accumulation)!");
    }

    VkPushConstantRange filterPushConstant;
    filterPushConstant.offset = 0;
    filterPushConstant.size = sizeof(FilterPushConstants);
    filterPushConstant.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

    filterPipelineLayout_ = device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kFilterDescSetLayout)},
                                                          {filterPushConstant});

    if (!filterPipelineLayout_) {
        throw std::runtime_error("Failed to create pipeline layout!");
    }

    atrousFilterPipeline_ = device_->CreateComputePipeline(filterPipelineLayout_, [&](auto& builder) {
        builder.SetShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kAtrousFilterComputeShaderKey)->GetHandle();
        });
    });

    if (!atrousFilterPipeline_) {
        throw std::runtime_error("Failed to create compute pipeline (for a-trous filter)!");
    }

    VkViewport viewport{0,    0,   static_cast<float>(currentWindowWidth_), static_cast<float>(currentWindowHeight_),
                        0.0f, 1.0f};
    VkRect2D scissor{0, 0, currentWindowWidth_, currentWindowHeight_};

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.blendEnable = VK_FALSE;
    colorBlendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPushConstantRange presentPushConstant;
    presentPushConstant.offset = 0;
    presentPushConstant.size = sizeof(PresentPushConstants);
    presentPushConstant.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    presentPipelineLayout_ = device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kPresentDescSetLayout)},
                                                           {presentPushConstant});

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
    const std::uint32_t groupCountX = (currentWindowWidth_ + kFilterWorkGroupSize - 1) / kFilterWorkGroupSize;
    const std::uint32_t groupCountY = (currentWindowHeight_ + kFilterWorkGroupSize - 1) / kFilterWorkGroupSize;

    // Frame Data Update Phase: Write the frame data and the reprojection data of this frame in the GPU timeline
    {
        // Ray tracing shaders of the previous frames may still read the buffers
        VkMemoryBarrier frameDataReadBarrier{};
        frameDataReadBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        frameDataReadBarrier.srcAccessMask = 0;
        frameDataReadBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                          {}, {}, {frameDataReadBarrier});

        currentCmdBuffer->UpdateBuffer(resources_->GetBuffer(kFrameDataStorageBuffer), 0, sizeof(frameData_),
                                       &frameData_);
        currentCmdBuffer->UpdateBuffer(resources_->GetBuffer(kReprojectionDataStorageBuffer), 0,
                                       sizeof(reprojectionData_), &reprojectionData_);

        // Ray tracing shaders of this frame must see the new data
        VkMemoryBarrier frameDataWriteBarrier{};
        frameDataWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        frameDataWriteBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        frameDataWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR,
                                          {}, {}, {frameDataWriteBarrier});
    }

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

    // Ray Tracing Phase: Trace one primary ray for each pixel
    {
        // Images written here are still used by the ray tracing shaders, the compute passes and the copies of the
        // previous frame
        VkMemoryBarrier previousFrameBarrier{};
        previousFrameBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        previousFrameBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        previousFrameBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR |
                                                  VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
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

    // Temporal Accumulation Phase: Find every pixel in the history with its motion, check the history with depth and
    // normal, clamp it to the neighborhood of this frame and blend it with the new samples
    {
        // Ray tracing outputs are read here
        VkMemoryBarrier rayTracingWriteBarrier{};
        rayTracingWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        rayTracingWriteBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        rayTracingWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR,
                                          VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, {}, {}, {rayTracingWriteBarrier});

        currentCmdBuffer->BindPipeline(temporalPipeline_, VK_PIPELINE_BIND_POINT_COMPUTE);
        currentCmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_COMPUTE, temporalPipelineLayout_, 0,
                                             {resources_->GetDescriptorSet(kTemporalDescSet)});

        TemporalPushConstants temporalPushConstants{};
        temporalPushConstants.temporalEnabled = temporalEnabled_ ? 1U : 0U;
        temporalPushConstants.historyValid = frameData_.frameInfo.x > 0U ? 1U : 0U; // History is written after frame 0
        temporalPushConstants.maxHistoryLength = kMaxHistoryLength;
        currentCmdBuffer->PushConstants(temporalPipelineLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0,
                                        sizeof(TemporalPushConstants), &temporalPushConstants);
        currentCmdBuffer->Dispatch(groupCountX, groupCountY, 1);
    }

    // Denoising Phase: A-trous filter reads the temporal image and the G-buffer, filters the direct light and the
    // ambient occlusion separately and composites them into the filtered image
    {
        VkMemoryBarrier temporalWriteBarrier{};
        temporalWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        temporalWriteBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        temporalWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;

        // Previous frame may still be sampling the filtered image in its present pass, so wait for its fragment shader
        // stage, old contents are not needed, so the layout is transitioned from undefined
        const auto filteredImageBarrier = filteredImage->CreateImageMemoryBarrier(
                0, VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                          VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, {filteredImageBarrier}, {},
                                          {temporalWriteBarrier});

        currentCmdBuffer->BindPipeline(atrousFilterPipeline_, VK_PIPELINE_BIND_POINT_COMPUTE);
        currentCmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_COMPUTE, filterPipelineLayout_, 0,
                                             {resources_->GetDescriptorSet(kFilterDescSet)});

        FilterPushConstants filterPushConstants{};
        filterPushConstants.ambientColor = glm::vec4(kAmbientColor, 1.0f);
        filterPushConstants.samplesPerPixel = samplesPerPixel_;

        // Iteration "i" uses the step size "2^i", reads the output of the previous iteration (the temporal image in the
        // first one) and writes into the other ping-pong image (the filtered image in the last one)
        std::uint32_t inputImage = 0U;
        for (std::uint32_t iteration = 0; iteration < kAtrousIterationCount; ++iteration) {
            const bool isLastIteration = iteration + 1U == kAtrousIterationCount;
            const std::uint32_t outputImage = isLastIteration ? 0U : (iteration % 2U == 0U ? 1U : 2U);

            filterPushConstants.iteration = iteration;
            filterPushConstants.inputImage = inputImage;
            filterPushConstants.outputImage = outputImage;
            currentCmdBuffer->PushConstants(filterPipelineLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0,
                                            sizeof(FilterPushConstants), &filterPushConstants);
            currentCmdBuffer->Dispatch(groupCountX, groupCountY, 1);

            // Next iteration reads what this iteration has written
            if (!isLastIteration) {
                VkMemoryBarrier iterationBarrier{};
                iterationBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
                iterationBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
                iterationBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
                currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                                  VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, {}, {}, {iterationBarrier});
            }
            inputImage = outputImage;
        }
    }

    // History Copy Phase: Temporal outputs and the G-buffer of this frame become the history of the next frame
    {
        // Copies read what the compute passes and the ray tracing shaders have written, history images are no longer
        // read by the temporal pass of this frame
        VkMemoryBarrier copyReadBarrier{};
        copyReadBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        copyReadBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        copyReadBarrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR |
                                                  VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                          VK_PIPELINE_STAGE_TRANSFER_BIT, {}, {}, {copyReadBarrier});

        VkImageCopy copyRegion{};
        copyRegion.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copyRegion.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copyRegion.extent = {currentWindowWidth_, currentWindowHeight_, 1};

        for (const auto& [sourceImage, targetImage]:
             {std::pair{kTemporalImage, kHistoryImage}, std::pair{kTemporalLengthImage, kHistoryLengthImage},
              std::pair{kNormalDepthImage, kPreviousNormalDepthImage}}) {
            currentCmdBuffer->CopyImage(resources_->GetImage(sourceImage), VK_IMAGE_LAYOUT_GENERAL,
                                        resources_->GetImage(targetImage), VK_IMAGE_LAYOUT_GENERAL, {copyRegion});
        }

        // Temporal pass of the next frame reads the history images
        VkMemoryBarrier copyWriteBarrier{};
        copyWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        copyWriteBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        copyWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        currentCmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, {}, {},
                                          {copyWriteBarrier});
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

        PresentPushConstants presentPushConstants{};
        presentPushConstants.showAmbientOcclusion = showAmbientOcclusion_ ? 1U : 0U;
        currentCmdBuffer->PushConstants(presentPipelineLayout_, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                                        sizeof(PresentPushConstants), &presentPushConstants);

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
    sceneUbo.ambientColor = glm::vec4(kAmbientColor, kAoRadius);
    sceneUbo.lightInfo =
            glm::uvec4(kEmissiveObjectCount, samplesPerPixel_, static_cast<std::uint32_t>(blueNoiseTextureId_), 0U);
    resources_->SetBuffer(kSceneUniformBuffer, &sceneUbo, sizeof(sceneUbo));
}

void VulkanApplication::UpdateAnimation()
{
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

    // Pillar moves left and right between the models
    const float offset = kMovingObjectAmplitude * std::sin(kMovingObjectAngularSpeed * animationTime_);
    movingObject_->SetPosition(kMovingObjectCenter + glm::vec3{offset, 0.0f, 0.0f});
}

void VulkanApplication::UpdateFrameData()
{
    // Frame number changes the random numbers of the samples in every frame
    frameData_.frameInfo = glm::uvec4(frameNumber_, 0U, 0U, 0U);

    // Transforms of the emissive objects (normal matrix is the inverse transpose of the model matrix)
    for (std::size_t lightIndex = 0; lightIndex < areaLightObjects_.size(); ++lightIndex) {
        auto& emissiveObject = frameData_.emissiveObjects[lightIndex];
        const glm::mat4& modelMatrix = areaLightObjects_[lightIndex]->GetWorldMatrix();
        emissiveObject.modelMatrix = modelMatrix;
        emissiveObject.normalMatrix = glm::mat4(glm::transpose(glm::inverse(glm::mat3(modelMatrix))));
        emissiveObject.objectInfo = glm::uvec4(areaLightObjects_[lightIndex]->GetObjectId(), 0U, 0U, 0U);
    }

    // Camera and object transforms of this frame (same matrices as the camera push constants and the TLAS)
    const glm::mat4 viewProjection = camera_->GetProjectionMatrix() * camera_->GetViewMatrix();
    const glm::vec3 cameraPosition = glm::vec3(glm::inverse(camera_->GetViewMatrix())[3]);
    std::array<glm::mat4, kMaxSceneObjectCount> modelMatrices{};
    for (const auto& object: sceneObjects_) {
        modelMatrices[object->GetObjectId()] = object->GetWorldMatrix();
    }

    // There is no previous frame in the first frame, its own values are used
    if (frameNumber_ == 0) {
        lastViewProjection_ = viewProjection;
        lastCameraPosition_ = cameraPosition;
        lastModelMatrices_ = modelMatrices;
    }

    // Values of the last frame are the previous values of this frame
    reprojectionData_.previousViewProjection = lastViewProjection_;
    reprojectionData_.previousCameraPosition = glm::vec4(lastCameraPosition_, 1.0f);
    reprojectionData_.previousModelMatrices = lastModelMatrices_;

    lastViewProjection_ = viewProjection;
    lastCameraPosition_ = cameraPosition;
    lastModelMatrices_ = modelMatrices;

    ++frameNumber_;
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

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::temporal_reprojection_denoising
