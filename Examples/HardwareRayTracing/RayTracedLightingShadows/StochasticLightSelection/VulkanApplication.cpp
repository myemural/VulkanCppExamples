/**
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */

#include "VulkanApplication.h"

#include <array>
#include <numeric>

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

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::stochastic_light_selection
{
using namespace constants;
using namespace common::asset_manager;
using namespace common::camera;
using namespace common::utility;
using namespace common::scene;
using namespace common::vulkan_wrapper;
using namespace common::vulkan_framework;
using namespace common::window_wrapper;

namespace
{
    /**
     * @brief Builds the alias table of one emitter from the fluxes of its triangles (Vose's method). Every entry gets
     *        the probability of its own triangle; entries below the average are filled up with a triangle above the
     *        average (alias), so every entry has the same total probability 1 / count.
     */
    void BuildAliasTable(const float* fluxes, const std::uint32_t count, AliasEntryGpu* entries)
    {
        double totalFlux = 0.0;
        for (std::uint32_t i = 0; i < count; ++i) {
            totalFlux += fluxes[i];
        }

        std::vector<double> scaledProbabilities(count);
        std::vector<std::uint32_t> smallEntries;
        std::vector<std::uint32_t> largeEntries;
        for (std::uint32_t i = 0; i < count; ++i) {
            const double probability = fluxes[i] / totalFlux;
            entries[i].probability = static_cast<float>(probability);
            scaledProbabilities[i] = probability * count;
            (scaledProbabilities[i] < 1.0 ? smallEntries : largeEntries).push_back(i);
        }

        while (!smallEntries.empty() && !largeEntries.empty()) {
            const std::uint32_t small = smallEntries.back();
            const std::uint32_t large = largeEntries.back();
            smallEntries.pop_back();
            largeEntries.pop_back();

            entries[small].threshold = static_cast<float>(scaledProbabilities[small]);
            entries[small].alias = large;

            scaledProbabilities[large] += scaledProbabilities[small] - 1.0;
            (scaledProbabilities[large] < 1.0 ? smallEntries : largeEntries).push_back(large);
        }

        // Remaining entries are (numerically) full, they always keep themselves
        for (const auto i: smallEntries) {
            entries[i].threshold = 1.0f;
            entries[i].alias = i;
        }
        for (const auto i: largeEntries) {
            entries[i].threshold = 1.0f;
            entries[i].alias = i;
        }
    }
} // namespace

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
        CreateEmitterBuffers();
        CreateAndUpdateDescriptorSets();

        InitInputSystem();

        CreateRenderPass();
        CreatePipelines();
        CreateShaderBindingTable();
        CreateFramebuffers();
        CreateCommandBuffers();

        BuildEmitters();
        UpdateSceneUniforms();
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

    // Prepare the accumulation state of this frame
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
    const auto atrousFilterShaderAsset = assetManager_->Load<ShaderAsset>(kAtrousFilterComputeShaderFile);
    const auto emissiveFluxShaderAsset = assetManager_->Load<ShaderAsset>(kEmissiveFluxComputeShaderFile);
    const auto presentVertexShaderAsset = assetManager_->Load<ShaderAsset>(kPresentVertexShaderFile);
    const auto presentFragmentShaderAsset = assetManager_->Load<ShaderAsset>(kPresentFragmentShaderFile);

    resourceCreateInfo.shaders = {
        .modules = {{.name = kRayGenShaderKey, .asset = assetManager_->Get(rayGenShaderAsset)},
                    {.name = kSkyMissShaderKey, .asset = assetManager_->Get(skyMissShaderAsset)},
                    {.name = kShadowMissShaderKey, .asset = assetManager_->Get(shadowMissShaderAsset)},
                    {.name = kClosestHitShaderKey, .asset = assetManager_->Get(closestHitShaderAsset)},
                    {.name = kAtrousFilterComputeShaderKey, .asset = assetManager_->Get(atrousFilterShaderAsset)},
                    {.name = kEmissiveFluxComputeShaderKey, .asset = assetManager_->Get(emissiveFluxShaderAsset)},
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
            .views = {ImageViewCreateInfo{.viewName = kFilteredImageView, .format = kFilteredImageFormat}}},
        ImageResourceCreateInfo{
            .name = kAtrousPingImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = kFilteredImageFormat,
            .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
            .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT,
            .views = {ImageViewCreateInfo{.viewName = kAtrousPingImageView, .format = kFilteredImageFormat}}},
        ImageResourceCreateInfo{
            .name = kAtrousPongImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = kFilteredImageFormat,
            .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
            .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT,
            .views = {ImageViewCreateInfo{.viewName = kAtrousPongImageView, .format = kFilteredImageFormat}}}};

    resourceCreateInfo.samplers = {
        SamplerResourceCreateInfo{.name = kPresentSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}},
        SamplerResourceCreateInfo{.name = kTextureSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}}};

    CreateVulkanResources(resourceCreateInfo);
}

void VulkanApplication::InitImageLayouts() const
{
    // Accumulation, G-buffer and a-trous images stay in the general layout for their whole lifetime, so the history
    // in the accumulation image is kept between the frames, their contents are undefined at the start, but the first
    // frame doesn't read the history (accumulated frame count is 0)
    ExecuteOneTimeCommands([&](const std::shared_ptr<VulkanCommandBuffer>& cmdBuffer) {
        std::vector<VkImageMemoryBarrier> barriers;
        for (const auto* imageName:
             {kAccumulationImage, kNormalDepthImage, kAlbedoImage, kAtrousPingImage, kAtrousPongImage}) {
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

    const auto storeTexture = [&](const std::string& textureName, const std::string& texturePath, const VkFormat format,
                                  const bool isMipmapped = false) {
        const auto textureAsset = assetManager_->Get(assetManager_->Load<TextureAsset>(texturePath));
        return scene_->GetGpuImageStorage().StoreTexture(textureName, kTextureSampler, textureAsset, format,
                                                         isMipmapped);
    };

    Material metalMaterial;
    metalMaterial.albedoMap = storeTexture(kMetalAlbedoTexture, kMetalAlbedoTexturePath, VK_FORMAT_R8G8B8A8_SRGB);
    metalMaterial.normalMap = storeTexture(kMetalNormalTexture, kMetalNormalTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.roughnessMap =
            storeTexture(kMetalRoughnessTexture, kMetalRoughnessTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.metallicMap =
            storeTexture(kMetalMetallicTexture, kMetalMetallicTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.uvScale = 2.0f;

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
                              .WithPosition(glm::vec3(-2.6f, 0.7f, -6.0f))
                              .WithScale(glm::vec3{1.4f}))
            .AddChild(SceneObjectBuilder(*scene_, kMetalCubeObject)
                              .WithBuiltinMesh(BuiltinMeshType::CUBE)
                              .WithMaterial(metalMaterial)
                              .WithPosition(glm::vec3(2.6f, 0.5f, -6.0f))
                              .WithEulerAngles(glm::vec3{0.0f, 25.0f, 0.0f})
                              .WithScale(glm::vec3{1.0f}));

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

    // glTF models: Converter keeps the meshes of a model, so all instances share them (and their BLASes)
    GltfToSceneObjectConverter converter{*scene_, kTextureSampler};

    // Lanterns: Only the glass of the lantern emits light, the lanterns on the right side are turned to the room
    const auto& lanternModel = assetManager_->Get(assetManager_->Load<GltfModelAsset>(kLanternModelPath));
    for (std::size_t lanternIndex = 0; lanternIndex < kLanternPositions.size(); ++lanternIndex) {
        const glm::vec3& position = kLanternPositions[lanternIndex];
        const float yaw = position.x > 0.0f ? 180.0f : 0.0f;
        rootBuilder.AddChild(converter.ConvertToBuilder(kLanternPrefix + std::to_string(lanternIndex), lanternModel)
                                     .WithPosition(position)
                                     .WithEulerAngles(glm::vec3{0.0f, yaw, 0.0f})
                                     .WithScale(glm::vec3{kLanternScale}));
    }

    // Suzanne models in the middle of the room
    const auto& suzanneModel = assetManager_->Get(assetManager_->Load<GltfModelAsset>(kSuzanneModelPath));
    for (std::size_t suzanneIndex = 0; suzanneIndex < kSuzannes.size(); ++suzanneIndex) {
        const auto& suzanneInfo = kSuzannes[suzanneIndex];
        const glm::vec3 position{suzanneInfo.floorPosition.x, kSuzanneFloorOffset * suzanneInfo.scale,
                                 suzanneInfo.floorPosition.y};
        rootBuilder.AddChild(converter.ConvertToBuilder(kSuzannePrefix + std::to_string(suzanneIndex), suzanneModel)
                                     .WithPosition(position)
                                     .WithEulerAngles(glm::vec3{0.0f, suzanneInfo.yaw, 0.0f})
                                     .WithScale(glm::vec3{suzanneInfo.scale}));
    }

    // Area lights on the walls
    for (std::size_t lightIndex = 0; lightIndex < kAreaLights.size(); ++lightIndex) {
        const auto& lightInfo = kAreaLights[lightIndex];

        Material material;
        material.albedoColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        material.emissiveColor = glm::vec4(lightInfo.color, 1.0f);
        material.emissiveStrength = lightInfo.intensity / kEmissiveScale;
        material.roughness = 1.0f;
        material.metallic = 0.0f;

        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kAreaLightPrefix + std::to_string(lightIndex))
                                     .WithBuiltinMesh(BuiltinMeshType::PLANE)
                                     .WithMaterial(material)
                                     .WithPosition(lightInfo.position)
                                     .WithEulerAngles(lightInfo.eulerAngles)
                                     .WithScale(lightInfo.scale));
    }

    scene_->AddRootObject(rootBuilder.Build());
}

void VulkanApplication::CreateAccelerationStructures() const
{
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

void VulkanApplication::CreateEmitterBuffers()
{
    // Every renderable object gets a range in the flux buffer, emitters are not known yet (the flux pass finds them),
    // so the emitter and alias table buffers are created with the sizes for all objects and triangles
    scene_->Traverse([&](const SceneObject& object) {
        if (!object.HasRenderable()) {
            return;
        }
        const std::uint32_t triangleCount = object.GetMeshGpu()->indexCount / 3;
        objectTriangleRanges_.push_back({object.GetObjectId(), totalTriangleCount_, triangleCount});
        totalTriangleCount_ += triangleCount;
    });

    // Flux buffer is read back by the CPU once, the other buffers are written once by the CPU
    resources_->CreateBuffers(
            {{kTriangleFluxStorageBuffer, sizeof(float) * totalTriangleCount_, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
             {kEmitterStorageBuffer, sizeof(EmitterGpu) * objectTriangleRanges_.size(),
              VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
             {kAliasTableStorageBuffer, sizeof(AliasEntryGpu) * totalTriangleCount_, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT}});
}

void VulkanApplication::CreateAndUpdateDescriptorSets() const
{
    const auto sceneTextureCount = scene_->GetGpuImageStorage().GetTextureCount();

    const DescriptorResourceCreateInfo descriptorResourceCreateInfo = {
        .maxSets = 4,
        .poolSizes = {{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 9},
                      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 12},
                      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 + 2 * sceneTextureCount}},
        .layouts =
                {{.name = kRayTraceDescSetLayout,
                  .bindings =
                          {
                              {0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1,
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
                              {9, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                              {10, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {11, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {12, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                          }},
                 {.name = kFilterDescSetLayout,
                  .bindings = {{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {5, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}}},
                 {.name = kFluxDescSetLayout,
                  .bindings = {{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {4, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sceneTextureCount,
                                VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                               {5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}}},
                 {.name = kPresentDescSetLayout,
                  .bindings = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                nullptr}}}},
        .descriptorSets = {{.name = kRayTraceDescSet, .layoutName = kRayTraceDescSetLayout},
                           {.name = kFilterDescSet, .layoutName = kFilterDescSetLayout},
                           {.name = kFluxDescSet, .layoutName = kFluxDescSetLayout},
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

    std::vector<VkDescriptorBufferInfo> transformBufferInfos;
    transformBufferInfos.emplace_back(scene_->GetTransformStorageBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> emitterBufferInfos;
    emitterBufferInfos.emplace_back(resources_->GetBuffer(kEmitterStorageBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> aliasTableBufferInfos;
    aliasTableBufferInfos.emplace_back(resources_->GetBuffer(kAliasTableStorageBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> triangleFluxBufferInfos;
    triangleFluxBufferInfos.emplace_back(resources_->GetBuffer(kTriangleFluxStorageBuffer)->GetHandle(), 0,
                                         VK_WHOLE_SIZE);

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

    std::vector<VkDescriptorImageInfo> atrousPingImageInfos;
    atrousPingImageInfos.emplace_back(VK_NULL_HANDLE,
                                      resources_->GetImageView(kAtrousPingImage, kAtrousPingImageView)->GetHandle(),
                                      VK_IMAGE_LAYOUT_GENERAL);

    std::vector<VkDescriptorImageInfo> atrousPongImageInfos;
    atrousPongImageInfos.emplace_back(VK_NULL_HANDLE,
                                      resources_->GetImageView(kAtrousPongImage, kAtrousPongImageView)->GetHandle(),
                                      VK_IMAGE_LAYOUT_GENERAL);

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

    BufferWriteRequest transformBufferRequest;
    transformBufferRequest.descriptorSetName = kRayTraceDescSet;
    transformBufferRequest.bindingIndex = 10;
    transformBufferRequest.buffers = transformBufferInfos;
    transformBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest emitterBufferRequest;
    emitterBufferRequest.descriptorSetName = kRayTraceDescSet;
    emitterBufferRequest.bindingIndex = 11;
    emitterBufferRequest.buffers = emitterBufferInfos;
    emitterBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest aliasTableBufferRequest;
    aliasTableBufferRequest.descriptorSetName = kRayTraceDescSet;
    aliasTableBufferRequest.bindingIndex = 12;
    aliasTableBufferRequest.buffers = aliasTableBufferInfos;
    aliasTableBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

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

    ImageWriteRequest atrousPingImageInfoComputeRequest;
    atrousPingImageInfoComputeRequest.descriptorSetName = kFilterDescSet;
    atrousPingImageInfoComputeRequest.bindingIndex = 4;
    atrousPingImageInfoComputeRequest.images = atrousPingImageInfos;
    atrousPingImageInfoComputeRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    ImageWriteRequest atrousPongImageInfoComputeRequest;
    atrousPongImageInfoComputeRequest.descriptorSetName = kFilterDescSet;
    atrousPongImageInfoComputeRequest.bindingIndex = 5;
    atrousPongImageInfoComputeRequest.images = atrousPongImageInfos;
    atrousPongImageInfoComputeRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    BufferWriteRequest geometryBufferFluxRequest;
    geometryBufferFluxRequest.descriptorSetName = kFluxDescSet;
    geometryBufferFluxRequest.bindingIndex = 0;
    geometryBufferFluxRequest.buffers = geometryBufferInfos;
    geometryBufferFluxRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest geometryInfoBufferFluxRequest;
    geometryInfoBufferFluxRequest.descriptorSetName = kFluxDescSet;
    geometryInfoBufferFluxRequest.bindingIndex = 1;
    geometryInfoBufferFluxRequest.buffers = geometryInfoBufferInfos;
    geometryInfoBufferFluxRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest materialBufferFluxRequest;
    materialBufferFluxRequest.descriptorSetName = kFluxDescSet;
    materialBufferFluxRequest.bindingIndex = 2;
    materialBufferFluxRequest.buffers = materialBufferInfos;
    materialBufferFluxRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest transformBufferFluxRequest;
    transformBufferFluxRequest.descriptorSetName = kFluxDescSet;
    transformBufferFluxRequest.bindingIndex = 3;
    transformBufferFluxRequest.buffers = transformBufferInfos;
    transformBufferFluxRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    ImageWriteRequest materialImageFluxRequest;
    materialImageFluxRequest.descriptorSetName = kFluxDescSet;
    materialImageFluxRequest.bindingIndex = 4;
    materialImageFluxRequest.images = materialImageInfos;
    materialImageFluxRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    BufferWriteRequest triangleFluxRequest;
    triangleFluxRequest.descriptorSetName = kFluxDescSet;
    triangleFluxRequest.bindingIndex = 5;
    triangleFluxRequest.buffers = triangleFluxBufferInfos;
    triangleFluxRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    ImageWriteRequest filteredImagePresentRequest;
    filteredImagePresentRequest.descriptorSetName = kPresentDescSet;
    filteredImagePresentRequest.bindingIndex = 0;
    filteredImagePresentRequest.images = filteredImageSamplerInfos;
    filteredImagePresentRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    const DescriptorUpdateInfo descriptorSetUpdateInfo = {
        .bufferWriteRequests = {sceneUboRequest, geometryBufferRequest, geometryInfoBufferRequest,
                                materialBufferRequest, frameDataBufferRequest, transformBufferRequest,
                                emitterBufferRequest, aliasTableBufferRequest, geometryBufferFluxRequest,
                                geometryInfoBufferFluxRequest, materialBufferFluxRequest, transformBufferFluxRequest,
                                triangleFluxRequest},
        .imageWriteRequests = {accumulationImageRayTraceRequest, materialImageInfoRequest, normalDepthImageInfoRequest,
                               albedoImageInfoRequest, accumulationImageInfoComputeRequest,
                               normalDepthImageInfoComputeRequest, albedoImageInfoComputeRequest,
                               filteredImageInfoComputeRequest, atrousPingImageInfoComputeRequest,
                               atrousPongImageInfoComputeRequest, materialImageFluxRequest,
                               filteredImagePresentRequest},
        .accelerationStructureWriteRequests = {tlasRequest}};

    resources_->UpdateDescriptorSet(descriptorSetUpdateInfo);
}

void VulkanApplication::InitInputSystem()
{
    const float aspectRatio = static_cast<float>(currentWindowWidth_) / static_cast<float>(currentWindowHeight_);
    camera_ = std::make_shared<PerspectiveCamera>(kCameraStartPosition, aspectRatio);
    camera_->Rotate(0.0f, kCameraStartPitch);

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
            case GLFW_KEY_R:
                samplesPerPixel_ = std::min(samplesPerPixel_ * 2U, kMaxSamplesPerPixel);
                std::cout << "Samples per pixel (one light for each sample): " << samplesPerPixel_ << std::endl;
                break;
            case GLFW_KEY_F:
                samplesPerPixel_ = std::max(samplesPerPixel_ / 2U, kMinSamplesPerPixel);
                std::cout << "Samples per pixel (one light for each sample): " << samplesPerPixel_ << std::endl;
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

    // A-trous filter pipeline (compute)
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

    // Flux pipeline
    VkPushConstantRange fluxPushConstant;
    fluxPushConstant.offset = 0;
    fluxPushConstant.size = sizeof(FluxPushConstants);
    fluxPushConstant.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

    fluxPipelineLayout_ =
            device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kFluxDescSetLayout)}, {fluxPushConstant});

    if (!fluxPipelineLayout_) {
        throw std::runtime_error("Failed to create pipeline layout!");
    }

    fluxPipeline_ = device_->CreateComputePipeline(fluxPipelineLayout_, [&](auto& builder) {
        builder.SetShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kEmissiveFluxComputeShaderKey)->GetHandle();
        });
    });

    if (!fluxPipeline_) {
        throw std::runtime_error("Failed to create compute pipeline (for emissive flux)!");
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

void VulkanApplication::BuildEmitters()
{
    // Flux pass: One dispatch for each renderable object, one invocation for each triangle
    ExecuteOneTimeCommands([&](const std::shared_ptr<VulkanCommandBuffer>& cmdBuffer) {
        cmdBuffer->BindPipeline(fluxPipeline_, VK_PIPELINE_BIND_POINT_COMPUTE);
        cmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_COMPUTE, fluxPipelineLayout_, 0,
                                      {resources_->GetDescriptorSet(kFluxDescSet)});

        for (const auto& range: objectTriangleRanges_) {
            FluxPushConstants pushConstants{};
            pushConstants.objectId = range.objectId;
            pushConstants.outputOffset = range.firstTriangle;
            pushConstants.triangleCount = range.triangleCount;
            cmdBuffer->PushConstants(fluxPipelineLayout_, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(FluxPushConstants),
                                     &pushConstants);
            cmdBuffer->Dispatch((range.triangleCount + kFluxWorkGroupSize - 1) / kFluxWorkGroupSize, 1, 1);
        }

        VkMemoryBarrier hostReadBarrier{};
        hostReadBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        hostReadBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        hostReadBarrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, {}, {},
                                   {hostReadBarrier});
    });

    // Objects with emitted light become emitters (lights), each emitter keeps all triangles of its mesh, the alias
    // table of its triangles never selects the zero flux triangles
    const auto* fluxes = static_cast<const float*>(resources_->MapAndGetBufferMemory(kTriangleFluxStorageBuffer));
    std::vector<EmitterGpu> emitters;
    std::vector<float> emitterFluxes;
    std::vector<AliasEntryGpu> aliasEntries;
    std::uint32_t emissiveTriangleCount = 0;
    for (const auto& range: objectTriangleRanges_) {
        const float* objectFluxes = fluxes + range.firstTriangle;
        const auto lightTriangleCount = static_cast<std::uint32_t>(std::count_if(
                objectFluxes, objectFluxes + range.triangleCount, [](const float flux) { return flux > 0.0f; }));
        if (lightTriangleCount == 0) {
            continue;
        }
        emissiveTriangleCount += lightTriangleCount;

        EmitterGpu emitter{};
        emitter.objectId = range.objectId;
        emitter.aliasOffset = static_cast<std::uint32_t>(aliasEntries.size());
        emitter.triangleCount = range.triangleCount;
        emitters.push_back(emitter);
        emitterFluxes.push_back(std::accumulate(objectFluxes, objectFluxes + range.triangleCount, 0.0f));

        aliasEntries.resize(aliasEntries.size() + range.triangleCount);
        BuildAliasTable(objectFluxes, range.triangleCount, &aliasEntries[emitter.aliasOffset]);
    }

    // Alias table of the lights: A light is selected with the probability "flux of the light / total flux", its entry
    // is kept in the emitter itself
    emitterCount_ = static_cast<std::uint32_t>(emitters.size());
    std::vector<AliasEntryGpu> lightAliasEntries(emitterCount_);
    BuildAliasTable(emitterFluxes.data(), emitterCount_, lightAliasEntries.data());
    for (std::uint32_t emitterIndex = 0; emitterIndex < emitterCount_; ++emitterIndex) {
        emitters[emitterIndex].alias = lightAliasEntries[emitterIndex].alias;
        emitters[emitterIndex].threshold = lightAliasEntries[emitterIndex].threshold;
        emitters[emitterIndex].probability = lightAliasEntries[emitterIndex].probability;
    }

    if (emitterCount_ > 0) {
        resources_->SetBuffer(kEmitterStorageBuffer, emitters.data(), sizeof(EmitterGpu) * emitters.size());
        resources_->SetBuffer(kAliasTableStorageBuffer, aliasEntries.data(),
                              sizeof(AliasEntryGpu) * aliasEntries.size());
    }

    std::cout << "Lights: " << emitterCount_ << ", emissive triangles: " << emissiveTriangleCount << " of "
              << totalTriangleCount_ << std::endl;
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
        // G-buffer images may still be read by their a-trous filters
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

    // Denoising Phase: A-trous filter reads the accumulated image and the G-buffer, writes the filtered image
    {
        // Accumulation and G-buffer images are written by the ray generation shader of this frame
        VkMemoryBarrier rayTracingWriteBarrier{};
        rayTracingWriteBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        rayTracingWriteBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        rayTracingWriteBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;

        // Previous frame may still be sampling the filtered image in its present pass, so wait for its fragment shader
        // stage, old contents are not needed, so the layout is transitioned from undefined
        const auto filteredImageBarrier = filteredImage->CreateImageMemoryBarrier(
                0, VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

        currentCmdBuffer->PipelineBarrier(
                VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, {filteredImageBarrier}, {}, {rayTracingWriteBarrier});

        currentCmdBuffer->BindPipeline(atrousFilterPipeline_, VK_PIPELINE_BIND_POINT_COMPUTE);
        currentCmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_COMPUTE, filterPipelineLayout_, 0,
                                             {resources_->GetDescriptorSet(kFilterDescSet)});

        // More samples mean less noise: The filter gets smaller with "1 / sqrt(sample count)", so the iteration count
        // decreases while the frames are accumulated, the last iteration (step size 1) is always done
        const std::uint32_t totalSampleCount = samplesPerPixel_ * (accumulatedFrameCount_ + 1U);
        const float atrousRadius = kAtrousBaseRadius / std::sqrt(static_cast<float>(totalSampleCount));
        const auto atrousIterationCount =
                static_cast<std::uint32_t>(std::clamp(std::round(std::log2(std::max(atrousRadius, 1.0f))), 1.0f,
                                                      static_cast<float>(kAtrousMaxIterationCount)));

        const std::uint32_t groupCountX = (currentWindowWidth_ + kFilterWorkGroupSize - 1) / kFilterWorkGroupSize;
        const std::uint32_t groupCountY = (currentWindowHeight_ + kFilterWorkGroupSize - 1) / kFilterWorkGroupSize;

        // Iteration "i" uses the step size "2^i", reads the output of the previous iteration (the accumulation image in
        // the first one) and writes into the other ping-pong image (the filtered image in the last one)
        FilterPushConstants filterPushConstants{};
        std::uint32_t inputImage = 0U;
        for (std::uint32_t iteration = 0; iteration < atrousIterationCount; ++iteration) {
            const bool isLastIteration = iteration + 1U == atrousIterationCount;
            const std::uint32_t outputImage = isLastIteration ? 0U : (iteration % 2U == 0U ? 1U : 2U);

            filterPushConstants.stepSize = 1U << iteration;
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
    sceneUbo.ambientColor = glm::vec4(kAmbientColor, kEmissiveScale);
    sceneUbo.lightInfo =
            glm::uvec4(emitterCount_, samplesPerPixel_, static_cast<std::uint32_t>(blueNoiseTextureId_), 0U);
    resources_->SetBuffer(kSceneUniformBuffer, &sceneUbo, sizeof(sceneUbo));
}

void VulkanApplication::UpdateFrameData()
{
    // History is only valid while nothing changes: A moving camera or new sampling settings reset the accumulation
    // Otherwise one more frame is added to the history (up to the limit)
    const glm::mat4 viewMatrix = camera_->GetViewMatrix();
    const bool sceneChanged = viewMatrix != previousViewMatrix_ || accumulationResetRequested_;
    accumulatedFrameCount_ = sceneChanged ? 0U : std::min(accumulatedFrameCount_ + 1U, kMaxAccumulatedFrameCount);
    previousViewMatrix_ = viewMatrix;
    accumulationResetRequested_ = false;

    // Frame number changes the random numbers of the samples in every frame
    frameData_.frameInfo = glm::uvec4(frameNumber_++, accumulatedFrameCount_, 0U, 0U);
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

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::stochastic_light_selection
