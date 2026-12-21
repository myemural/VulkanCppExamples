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

namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_area_lights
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
        CreateEmissiveObjectBuffer();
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
                                  {kEmissiveObjectStorageBuffer, sizeof(std::uint32_t) * kEmissiveObjectCount,
                                   VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                   VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT}};

    // Fill shader module create infos
    const auto rayGenShaderAsset = assetManager_->Load<ShaderAsset>(kRayGenShaderFile);
    const auto missShaderAsset = assetManager_->Load<ShaderAsset>(kMissShaderFile);
    const auto closestHitShaderAsset = assetManager_->Load<ShaderAsset>(kClosestHitShaderFile);
    const auto presentVertexShaderAsset = assetManager_->Load<ShaderAsset>(kPresentVertexShaderFile);
    const auto presentFragmentShaderAsset = assetManager_->Load<ShaderAsset>(kPresentFragmentShaderFile);

    resourceCreateInfo.shaders = {
        .modules = {{.name = kRayGenShaderKey, .asset = assetManager_->Get(rayGenShaderAsset)},
                    {.name = kMissShaderKey, .asset = assetManager_->Get(missShaderAsset)},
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
    floorMaterial.uvScale = 5.0f;

    Material metalMaterial;
    metalMaterial.albedoMap = storeTexture(kMetalAlbedoTexture, kMetalAlbedoTexturePath, VK_FORMAT_R8G8B8A8_SRGB);
    metalMaterial.normalMap = storeTexture(kMetalNormalTexture, kMetalNormalTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.roughnessMap =
            storeTexture(kMetalRoughnessTexture, kMetalRoughnessTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.metallicMap =
            storeTexture(kMetalMetallicTexture, kMetalMetallicTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    metalMaterial.uvScale = 2.0f;

    Material rockOreMaterial;
    rockOreMaterial.albedoMap = storeTexture(kRockOreAlbedoTexture, kRockOreAlbedoTexturePath, VK_FORMAT_R8G8B8A8_SRGB);
    rockOreMaterial.normalMap =
            storeTexture(kRockOreNormalTexture, kRockOreNormalTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    rockOreMaterial.roughnessMap =
            storeTexture(kRockOreRoughnessTexture, kRockOreRoughnessTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    rockOreMaterial.metallicMap =
            storeTexture(kRockOreMetallicTexture, kRockOreMetallicTexturePath, VK_FORMAT_R8G8B8A8_UNORM);
    rockOreMaterial.uvScale = 2.0f;

    // Blue noise texture is not used by a material, the closest hit shader reads it with its texture ID
    blueNoiseTextureId_ = storeTexture(kBlueNoiseTexture, kBlueNoiseTexturePath, VK_FORMAT_R8G8B8A8_UNORM);

    auto rootBuilder = SceneObjectBuilder(*scene_, kRootObject);

    // Closed room: Six planes, normals look into the room
    for (std::size_t surfaceIndex = 0; surfaceIndex < kRoomSurfaces.size(); ++surfaceIndex) {
        const auto& surfaceInfo = kRoomSurfaces[surfaceIndex];

        Material material = surfaceIndex == 0 ? floorMaterial : Material{};
        if (surfaceIndex != 0) {
            material.albedoColor = glm::vec4(surfaceInfo.albedo, 1.0f);
            material.roughness = 0.9f;
            material.metallic = 0.0f;
        }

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
                              .WithPosition(glm::vec3(0.0f, 0.8f, -1.5f))
                              .WithScale(glm::vec3{1.6f}))
            .AddChild(SceneObjectBuilder(*scene_, kRockOreCubeObject)
                              .WithBuiltinMesh(BuiltinMeshType::CUBE)
                              .WithMaterial(rockOreMaterial)
                              .WithPosition(glm::vec3(-2.2f, 0.6f, -0.5f))
                              .WithEulerAngles(glm::vec3{0.0f, 20.0f, 0.0f})
                              .WithScale(glm::vec3{1.2f}));

    // Colored objects
    for (std::size_t objectIndex = 0; objectIndex < kSceneObjects.size(); ++objectIndex) {
        const auto& objectInfo = kSceneObjects[objectIndex];

        Material material;
        material.albedoColor = glm::vec4(objectInfo.albedo, 1.0f);
        material.roughness = objectInfo.roughness;
        material.metallic = objectInfo.metallic;

        rootBuilder.AddChild(SceneObjectBuilder(*scene_, kSceneObjectPrefix + std::to_string(objectIndex))
                                     .WithBuiltinMesh(objectInfo.meshType)
                                     .WithMaterial(material)
                                     .WithPosition(objectInfo.position)
                                     .WithEulerAngles(glm::vec3{0.0f, objectInfo.yaw, 0.0f})
                                     .WithScale(objectInfo.scale));
    }

    // Area lights are ordinary scene objects, only their material is emissive
    const auto createLightMaterial = [](const glm::vec3& color, const float strength) {
        Material material;
        material.albedoColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        material.emissiveColor = glm::vec4(color, 1.0f);
        material.emissiveStrength = strength;
        material.roughness = 1.0f;
        material.metallic = 0.0f;
        return material;
    };

    // Plane normal (+Y) is rotated to -Y, so the rectangle light faces the floor
    rootBuilder.AddChild(SceneObjectBuilder(*scene_, kAreaLightObjectPrefix + std::to_string(0))
                                 .WithBuiltinMesh(BuiltinMeshType::PLANE)
                                 .WithMaterial(createLightMaterial(kCeilingLightColor, kCeilingLightIntensity))
                                 .WithPosition(kCeilingLightPosition)
                                 .WithEulerAngles(glm::vec3{180.0f, 0.0f, 0.0f})
                                 .WithScale(glm::vec3{kCeilingLightSize.x, 1.0f, kCeilingLightSize.y}));

    // Builtin sphere has a diameter of 1
    for (std::size_t sphereIndex = 0; sphereIndex < kSphereLightPositions.size(); ++sphereIndex) {
        rootBuilder.AddChild(
                SceneObjectBuilder(*scene_, kAreaLightObjectPrefix + std::to_string(1 + sphereIndex))
                        .WithBuiltinMesh(BuiltinMeshType::SPHERE)
                        .WithMaterial(createLightMaterial(kSphereLightColors[sphereIndex], kSphereLightIntensity))
                        .WithPosition(kSphereLightPositions[sphereIndex])
                        .WithScale(glm::vec3{kSphereLightRadius * 2.0f}));
    }

    scene_->AddRootObject(rootBuilder.Build());
}

void VulkanApplication::CreateAccelerationStructures() const
{
    // Scene creates one BLAS for each unique mesh (directly from its geometry buffer) and one TLAS instance for each
    // renderable object with its world matrix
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
                      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 5},
                      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 + sceneTextureCount}},
        .layouts = {{.name = kRayTraceDescSetLayout,
                     .bindings =
                             {{0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR,
                               nullptr},
                              {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                              {2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
                               VK_SHADER_STAGE_MISS_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {6, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sceneTextureCount,
                               VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {7, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr},
                              {8, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, nullptr}}},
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

    std::vector<VkDescriptorBufferInfo> emissiveObjectBufferInfos;
    emissiveObjectBufferInfos.emplace_back(resources_->GetBuffer(kEmissiveObjectStorageBuffer)->GetHandle(), 0,
                                           VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> transformBufferInfos;
    transformBufferInfos.emplace_back(scene_->GetTransformStorageBuffer()->GetHandle(), 0, VK_WHOLE_SIZE);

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

    BufferWriteRequest emissiveObjectBufferRequest;
    emissiveObjectBufferRequest.descriptorSetName = kRayTraceDescSet;
    emissiveObjectBufferRequest.bindingIndex = 7;
    emissiveObjectBufferRequest.buffers = emissiveObjectBufferInfos;
    emissiveObjectBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest transformBufferRequest;
    transformBufferRequest.descriptorSetName = kRayTraceDescSet;
    transformBufferRequest.bindingIndex = 8;
    transformBufferRequest.buffers = transformBufferInfos;
    transformBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    ImageWriteRequest radianceImagePresentRequest;
    radianceImagePresentRequest.descriptorSetName = kPresentDescSet;
    radianceImagePresentRequest.bindingIndex = 0;
    radianceImagePresentRequest.images = radianceImageSamplerInfos;
    radianceImagePresentRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    const DescriptorUpdateInfo descriptorSetUpdateInfo = {
        .bufferWriteRequests = {sceneUboRequest, geometryBufferRequest, geometryInfoBufferRequest,
                                materialBufferRequest, emissiveObjectBufferRequest, transformBufferRequest},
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

    window_->OnKey([&](const KeyEvent& event) {
        if (event.action != GLFW_PRESS) {
            return;
        }

        switch (event.key) {
            case GLFW_KEY_1:
                samplingTechnique_ = SamplingTechnique::WHITE_NOISE;
                break;
            case GLFW_KEY_2:
                samplingTechnique_ = SamplingTechnique::LOW_DISCREPANCY;
                break;
            case GLFW_KEY_3:
                samplingTechnique_ = SamplingTechnique::BLUE_NOISE;
                break;
            case GLFW_KEY_R:
                samplesPerPixel_ = std::min(samplesPerPixel_ * 2U, kMaxSamplesPerPixel);
                break;
            case GLFW_KEY_F:
                samplesPerPixel_ = std::max(samplesPerPixel_ / 2U, kMinSamplesPerPixel);
                break;
            default:
                return;
        }

        device_->WaitIdle();
        UpdateSceneUniforms();

        constexpr std::array techniqueNames{"White noise", "Low-discrepancy (R2)", "Blue noise"};
        std::cout << "Sampling: " << techniqueNames[static_cast<std::uint32_t>(samplingTechnique_)]
                  << ", samples per pixel (each light): " << samplesPerPixel_ << std::endl;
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

    rayTracingPipeline_ = device_->CreateRayTracingPipeline(rayTracingPipelineLayout_, [&](auto& builder) {
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_RAYGEN_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kRayGenShaderKey)->GetHandle();
        });
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_MISS_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kMissShaderKey)->GetHandle();
        });
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kClosestHitShaderKey)->GetHandle();
        });

        builder.AddGeneralShaderGroup(kRayGenShaderIndex);
        builder.AddGeneralShaderGroup(kMissShaderIndex);
        builder.AddTrianglesHitShaderGroup(kClosestHitShaderIndex);

        // Closest hit shader doesn't trace new rays, so only the rays of the ray generation shader exist
        builder.SetMaxRecursionDepth(1);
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
    // One record for each region, the instance uses SBT record offset 0, so its rays invoke the first hit group
    shaderBindingTable_ = std::make_unique<ShaderBindingTable>(physicalDevice_, device_);
    shaderBindingTable_->Create(rayTracingPipeline_, kShaderGroupCount,
                                ShaderBindingTableCreateInfo{.rayGenGroupIndex = kRayGenGroupIndex,
                                                             .missGroupIndices = {kMissGroupIndex},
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
    sceneUbo.lightInfo =
            glm::uvec4(kEmissiveObjectCount, samplesPerPixel_, static_cast<std::uint32_t>(samplingTechnique_),
                       static_cast<std::uint32_t>(blueNoiseTextureId_));
    resources_->SetBuffer(kSceneUniformBuffer, &sceneUbo, sizeof(sceneUbo));
}

void VulkanApplication::CreateEmissiveObjectBuffer() const
{
    // Shader finds the mesh (geometry info), the transform and the emitted radiance (material) of an area light with
    // its object ID, so no light shape parameters are needed
    std::array<std::uint32_t, kEmissiveObjectCount> emissiveObjectIds{};
    for (std::uint32_t lightIndex = 0; lightIndex < kEmissiveObjectCount; ++lightIndex) {
        const auto lightObject = scene_->FindObjectByName(kAreaLightObjectPrefix + std::to_string(lightIndex));
        emissiveObjectIds[lightIndex] = lightObject->GetObjectId();
    }

    resources_->SetBuffer(kEmissiveObjectStorageBuffer, emissiveObjectIds.data(), sizeof(emissiveObjectIds));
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

} // namespace examples::hardware_ray_tracing::ray_traced_lighting_shadows::ray_traced_area_lights
