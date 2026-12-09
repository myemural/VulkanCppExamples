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
#include "ShaderLoader.h"
#include "TextureLoader.h"
#include "VulkanAccelerationStructure.h"
#include "VulkanShaderModule.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::any_hit_cutout
{
using namespace constants;
using namespace common::asset_manager;
using namespace common::camera;
using namespace common::utility;
using namespace common::vulkan_wrapper;
using namespace common::vulkan_framework;
using namespace common::window_wrapper;

namespace
{
    // Usage flags of the buffers which are read while building the acceleration structures
    constexpr VkBufferUsageFlags kAccelerationStructureInputUsage =
            VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

    /**
     * @brief Location of a mesh inside the shared vertex and index buffers.
     */
    struct MeshRange
    {
        std::uint32_t firstIndex;
        std::uint32_t indexCount;
        std::uint32_t vertexOffset;
        std::uint32_t vertexCount;
    };

    /**
     * @brief Converts a glm model matrix (column-major 4x4) into the transform of an acceleration structure instance
     *        (row-major 3x4). The last row of the model matrix is always (0, 0, 0, 1), so it is dropped.
     */
    VkTransformMatrixKHR ToTransformMatrix(const glm::mat4& modelMatrix)
    {
        VkTransformMatrixKHR transform{};
        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 4; ++column) {
                transform.matrix[row][column] = modelMatrix[column][row];
            }
        }
        return transform;
    }

    /**
     * @brief Returns the ranges of the meshes. Plane data is written first and cube data follows it.
     */
    std::array<MeshRange, kMeshCount> GetMeshRanges()
    {
        std::array<MeshRange, kMeshCount> ranges{};
        ranges[kPlaneMeshIndex] = {0, static_cast<std::uint32_t>(planeIndices.size()), 0,
                                   static_cast<std::uint32_t>(planeVertices.size())};
        ranges[kCubeMeshIndex] = {ranges[kPlaneMeshIndex].indexCount, static_cast<std::uint32_t>(cubeIndices.size()),
                                  ranges[kPlaneMeshIndex].vertexCount, static_cast<std::uint32_t>(cubeVertices.size())};
        return ranges;
    }

    /**
     * @brief Creates the model matrix of a scene object (translation * rotation X * rotation Y * rotation Z * scale).
     */
    glm::mat4 CreateModelMatrix(const SceneObjectDesc& object)
    {
        glm::mat4 modelMatrix{1.0f};
        modelMatrix = glm::translate(modelMatrix, object.position);
        modelMatrix = glm::rotate(modelMatrix, glm::radians(object.eulerAngles.x), glm::vec3(1.0f, 0.0f, 0.0f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(object.eulerAngles.y), glm::vec3(0.0f, 1.0f, 0.0f));
        modelMatrix = glm::rotate(modelMatrix, glm::radians(object.eulerAngles.z), glm::vec3(0.0f, 0.0f, 1.0f));
        modelMatrix = glm::scale(modelMatrix, object.scale);
        return modelMatrix;
    }
} // namespace

VulkanApplication::VulkanApplication(ParameterServer&& params) : ApplicationRayTracingFundamentals(std::move(params)) {}

bool VulkanApplication::Init()
{
    if (!ApplicationRayTracingFundamentals::Init()) {
        std::cerr << "Application pre-init failed!" << '\n';
        return false;
    }

    try {
        InitAssetManager();
        CreateInitialResources();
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
    ApplicationRayTracingFundamentals::PreUpdate();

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

    const auto planeVertexDataSize = static_cast<VkDeviceSize>(planeVertices.size() * sizeof(MeshVertex));
    const auto cubeVertexDataSize = static_cast<VkDeviceSize>(cubeVertices.size() * sizeof(MeshVertex));
    const auto planeIndexDataSize = static_cast<VkDeviceSize>(planeIndices.size() * sizeof(std::uint32_t));
    const auto cubeIndexDataSize = static_cast<VkDeviceSize>(cubeIndices.size() * sizeof(std::uint32_t));
    const VkDeviceSize vertexBufferSize = planeVertexDataSize + cubeVertexDataSize;
    const VkDeviceSize indexBufferSize = planeIndexDataSize + cubeIndexDataSize;
    const VkDeviceSize materialBufferSize = materials.size() * sizeof(BlinnPhongMaterial);
    const VkDeviceSize instanceCount = sceneObjects.size();

    resourceCreateInfo.buffers = {
        {kVertexBuffer, vertexBufferSize, kAccelerationStructureInputUsage | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kIndexBuffer, indexBufferSize, kAccelerationStructureInputUsage | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kMeshInfoBuffer, sizeof(MeshInfo) * kMeshCount, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kInstanceInfoBuffer, sizeof(std::uint32_t) * instanceCount, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kMaterialBuffer, materialBufferSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kInstanceBuffer, sizeof(VkAccelerationStructureInstanceKHR) * instanceCount, kAccelerationStructureInputUsage,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kSceneUniformBuffer, sizeof(SceneUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT}};

    // Fill shader module create infos
    const auto rayGenShaderAsset = assetManager_->Load<ShaderAsset>(kRayGenShaderFile);
    const auto missShaderAsset = assetManager_->Load<ShaderAsset>(kMissShaderFile);
    const auto closestHitShaderAsset = assetManager_->Load<ShaderAsset>(kClosestHitShaderFile);
    const auto anyHitShaderAsset = assetManager_->Load<ShaderAsset>(kAnyHitShaderFile);
    const auto presentVertexShaderAsset = assetManager_->Load<ShaderAsset>(kPresentVertexShaderFile);
    const auto presentFragmentShaderAsset = assetManager_->Load<ShaderAsset>(kPresentFragmentShaderFile);

    resourceCreateInfo.shaders = {
        .modules = {{.name = kRayGenShaderKey, .asset = assetManager_->Get(rayGenShaderAsset)},
                    {.name = kMissShaderKey, .asset = assetManager_->Get(missShaderAsset)},
                    {.name = kClosestHitShaderKey, .asset = assetManager_->Get(closestHitShaderAsset)},
                    {.name = kAnyHitShaderKey, .asset = assetManager_->Get(anyHitShaderAsset)},
                    {.name = kPresentVertexShaderKey, .asset = assetManager_->Get(presentVertexShaderAsset)},
                    {.name = kPresentFragmentShaderKey, .asset = assetManager_->Get(presentFragmentShaderAsset)}}};

    // Diffuse textures
    const auto wallStoneTextureAsset = assetManager_->Get(assetManager_->Load<TextureAsset>(kWallStoneTexturePath));
    const auto chainlinkTextureAsset = assetManager_->Get(assetManager_->Load<TextureAsset>(kChainlinkTexturePath));
    const auto chainlinkOpacityTextureAsset =
            assetManager_->Get(assetManager_->Load<TextureAsset>(kChainlinkOpacityTexturePath));

    // Ray generation shader writes into this storage image, then the present pass samples it
    resourceCreateInfo.images = {
        ImageResourceCreateInfo{
            .name = kRadianceImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = kRadianceImageFormat,
            .dimensions = {currentWindowWidth_, currentWindowHeight_, 1},
            .usageFlags = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            .views = {ImageViewCreateInfo{.viewName = kRadianceImageView, .format = kRadianceImageFormat}}},
        ImageResourceCreateInfo{
            .name = kWallStoneImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = VK_FORMAT_R8G8B8A8_SRGB,
            .dimensions = {wallStoneTextureAsset.width, wallStoneTextureAsset.height, 1},
            .views = {ImageViewCreateInfo{.viewName = kWallStoneImageView, .format = VK_FORMAT_R8G8B8A8_SRGB}}},
        ImageResourceCreateInfo{
            .name = kChainlinkImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = VK_FORMAT_R8G8B8A8_SRGB,
            .dimensions = {chainlinkTextureAsset.width, chainlinkTextureAsset.height, 1},
            .views = {ImageViewCreateInfo{.viewName = kChainlinkImageView, .format = VK_FORMAT_R8G8B8A8_SRGB}}},
        ImageResourceCreateInfo{
            .name = kChainlinkOpacityImage,
            .memProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            .format = VK_FORMAT_R8G8B8A8_UNORM,
            .dimensions = {chainlinkOpacityTextureAsset.width, chainlinkOpacityTextureAsset.height, 1},
            .views = {
                ImageViewCreateInfo{.viewName = kChainlinkOpacityImageView, .format = VK_FORMAT_R8G8B8A8_UNORM}}}};

    resourceCreateInfo.samplers = {
        SamplerResourceCreateInfo{.name = kPresentSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}},
        SamplerResourceCreateInfo{.name = kTextureSampler,
                                  .filtering = {.magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR}}};

    CreateVulkanResources(resourceCreateInfo);

    // Plane data is written to the start of the buffers, cube data is written right after it
    resources_->SetBuffer(kVertexBuffer, planeVertices.data(), planeVertexDataSize);
    resources_->SetBuffer(kVertexBuffer, cubeVertices.data(), cubeVertexDataSize, planeVertexDataSize);
    resources_->SetBuffer(kIndexBuffer, planeIndices.data(), planeIndexDataSize);
    resources_->SetBuffer(kIndexBuffer, cubeIndices.data(), cubeIndexDataSize, planeIndexDataSize);

    // Mesh info table tells the closest hit shader where the data of each mesh starts in the shared buffers
    const auto meshRanges = GetMeshRanges();
    std::array<MeshInfo, kMeshCount> meshInfos{};
    for (std::uint32_t meshIndex = 0; meshIndex < kMeshCount; ++meshIndex) {
        meshInfos[meshIndex].firstIndex = meshRanges[meshIndex].firstIndex;
        meshInfos[meshIndex].vertexOffset = meshRanges[meshIndex].vertexOffset;
    }
    resources_->SetBuffer(kMeshInfoBuffer, meshInfos.data(), sizeof(MeshInfo) * kMeshCount);

    // Materials are written once, they are shared by the instances with the same material index
    resources_->SetBuffer(kMaterialBuffer, materials.data(), materialBufferSize);

    // Fill texture data on GPU
    resources_->SetImageFromTexture(cmdPool_, queue_, kWallStoneImage, wallStoneTextureAsset);
    resources_->SetImageFromTexture(cmdPool_, queue_, kChainlinkImage, chainlinkTextureAsset);
    resources_->SetImageFromTexture(cmdPool_, queue_, kChainlinkOpacityImage, chainlinkOpacityTextureAsset);
}

void VulkanApplication::CreateAccelerationStructures() const
{
    // One bottom-level acceleration structure (BLAS) is built for each mesh, in its own (object) space, both BLASes
    // read the shared buffers "primitiveOffset" is the byte offset of the first index of the mesh and "firstVertex" is
    // added to each index value, so the indices of a mesh stay relative to its own first vertex
    const auto meshRanges = GetMeshRanges();
    const auto createMeshGeometry = [&](const MeshRange& range, const VkGeometryFlagsKHR flags) {
        AccelerationStructureTriangleGeometry triangleGeometry;
        triangleGeometry.flags = flags;
        triangleGeometry.vertexBufferAddress = resources_->GetBufferDeviceAddress(kVertexBuffer);
        triangleGeometry.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        triangleGeometry.vertexStride = sizeof(MeshVertex);
        triangleGeometry.maxVertex = range.vertexOffset + range.vertexCount - 1; // Highest addressed vertex index
        triangleGeometry.indexBufferAddress = resources_->GetBufferDeviceAddress(kIndexBuffer);
        triangleGeometry.indexType = VK_INDEX_TYPE_UINT32;
        triangleGeometry.primitiveCount = range.indexCount / 3;
        triangleGeometry.primitiveOffset = range.firstIndex * static_cast<std::uint32_t>(sizeof(std::uint32_t));
        triangleGeometry.firstVertex = range.vertexOffset;
        return triangleGeometry;
    };

    resources_->CreateAccelerationStructures(
            {AccelerationStructureResourceCreateInfo{
                 .name = kPlaneBlas,
                 .type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
                 .buildFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
                 .triangleGeometries = {createMeshGeometry(meshRanges[kPlaneMeshIndex],
                                                           VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR)}},
             AccelerationStructureResourceCreateInfo{
                 .name = kCubeBlas,
                 .type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
                 .buildFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
                 .triangleGeometries = {createMeshGeometry(meshRanges[kCubeMeshIndex], VK_GEOMETRY_OPAQUE_BIT_KHR)}}});

    // Top-level acceleration structure (TLAS) places the BLASes into the world with instances
    // The plane BLAS is used once, the cube BLAS is used by every cube instance with a different transform
    // Geometry is stored only once
    const auto createInstance = [&](const glm::mat4& modelMatrix, const std::uint32_t materialIndex,
                                    const std::string& blasName) {
        VkAccelerationStructureInstanceKHR instance{};
        instance.transform = ToTransformMatrix(modelMatrix);
        instance.instanceCustomIndex = materialIndex;        // 24-bit user value, read with gl_InstanceCustomIndexEXT
        instance.mask = 0xFF;
        instance.instanceShaderBindingTableRecordOffset = 0; // All instances use the first hit group record
        instance.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
        instance.accelerationStructureReference = resources_->GetAccelerationStructure(blasName)->GetDeviceAddress();
        return instance;
    };

    std::vector<VkAccelerationStructureInstanceKHR> instances;
    std::vector<std::uint32_t> instanceMeshIndices; // Instance info buffer data, indexed with gl_InstanceID
    instances.reserve(sceneObjects.size());
    instanceMeshIndices.reserve(sceneObjects.size());

    for (const auto& object: sceneObjects) {
        const auto* blasName = object.meshIndex == kPlaneMeshIndex ? kPlaneBlas : kCubeBlas;
        instances.push_back(createInstance(CreateModelMatrix(object), object.materialIndex, blasName));
        instanceMeshIndices.push_back(object.meshIndex);
    }

    resources_->SetBuffer(kInstanceBuffer, instances.data(),
                          instances.size() * sizeof(VkAccelerationStructureInstanceKHR));
    resources_->SetBuffer(kInstanceInfoBuffer, instanceMeshIndices.data(),
                          instanceMeshIndices.size() * sizeof(std::uint32_t));

    AccelerationStructureInstanceGeometry instanceGeometry;
    instanceGeometry.instanceBufferAddress = resources_->GetBufferDeviceAddress(kInstanceBuffer);
    instanceGeometry.instanceCount = static_cast<std::uint32_t>(instances.size());

    resources_->CreateAccelerationStructures({AccelerationStructureResourceCreateInfo{
        .name = kSceneTlas,
        .type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,
        .buildFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
        .instanceGeometry = instanceGeometry}});

    // Build both acceleration structures once, the scene is static
    ExecuteOneTimeCommands([&](const std::shared_ptr<VulkanCommandBuffer>& cmdBuffer) {
        VkMemoryBarrier asBuildBarrier{};
        asBuildBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        asBuildBarrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
        asBuildBarrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;

        resources_->BuildAccelerationStructure(cmdBuffer, kPlaneBlas);
        resources_->BuildAccelerationStructure(cmdBuffer, kCubeBlas);

        // TLAS build reads the BLAS, so the BLAS build must be finished before
        cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                   VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, {}, {}, {asBuildBarrier});

        resources_->BuildAccelerationStructure(cmdBuffer, kSceneTlas);

        // Make the TLAS visible to the ray tracing shaders of the following submissions
        cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                   VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, {}, {}, {asBuildBarrier});
    });
}

void VulkanApplication::CreateAndUpdateDescriptorSets() const
{
    // Create descriptor sets
    const DescriptorResourceCreateInfo descriptorResourceCreateInfo = {
        .maxSets = 2,
        .poolSizes = {{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
                      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 5},
                      {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 + kTextureCount}},
        .layouts = {{.name = kRayTraceDescSetLayout,
                     .bindings = {{0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR,
                                   nullptr},
                                  {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_RAYGEN_BIT_KHR, nullptr},
                                  {2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
                                   VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_MISS_BIT_KHR |
                                           VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},
                                  {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
                                   VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_ANY_HIT_BIT_KHR, nullptr},
                                  {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
                                   VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_ANY_HIT_BIT_KHR, nullptr},
                                  {5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
                                   VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_ANY_HIT_BIT_KHR, nullptr},
                                  {6, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
                                   VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_ANY_HIT_BIT_KHR, nullptr},
                                  {7, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
                                   VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_ANY_HIT_BIT_KHR, nullptr},
                                  {8, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kTextureCount,
                                   VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_ANY_HIT_BIT_KHR, nullptr}}},
                    {.name = kPresentDescSetLayout,
                     .bindings = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                   nullptr}}}},
        .descriptorSets = {{.name = kRayTraceDescSet, .layoutName = kRayTraceDescSetLayout},
                           {.name = kPresentDescSet, .layoutName = kPresentDescSetLayout}}};

    resources_->CreateDescriptorSets(descriptorResourceCreateInfo);

    std::vector<VkDescriptorImageInfo> radianceImageStorageImageInfos;
    radianceImageStorageImageInfos.emplace_back(
            VK_NULL_HANDLE, resources_->GetImageView(kRadianceImage, kRadianceImageView)->GetHandle(),
            VK_IMAGE_LAYOUT_GENERAL);

    std::vector<VkDescriptorBufferInfo> sceneUboInfos;
    sceneUboInfos.emplace_back(resources_->GetBuffer(kSceneUniformBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> vertexBufferInfos;
    vertexBufferInfos.emplace_back(resources_->GetBuffer(kVertexBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> indexBufferInfos;
    indexBufferInfos.emplace_back(resources_->GetBuffer(kIndexBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorImageInfo> radianceImageSamplerInfos;
    radianceImageSamplerInfos.emplace_back(resources_->GetSampler(kPresentSampler)->GetHandle(),
                                           resources_->GetImageView(kRadianceImage, kRadianceImageView)->GetHandle(),
                                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    std::vector<VkDescriptorBufferInfo> meshInfoBufferInfos;
    meshInfoBufferInfos.emplace_back(resources_->GetBuffer(kMeshInfoBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> instanceInfoBufferInfos;
    instanceInfoBufferInfos.emplace_back(resources_->GetBuffer(kInstanceInfoBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> materialBufferInfos;
    materialBufferInfos.emplace_back(resources_->GetBuffer(kMaterialBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorImageInfo> textureSamplerInfos;
    textureSamplerInfos.emplace_back(resources_->GetSampler(kTextureSampler)->GetHandle(),
                                     resources_->GetImageView(kWallStoneImage, kWallStoneImageView)->GetHandle(),
                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    textureSamplerInfos.emplace_back(resources_->GetSampler(kTextureSampler)->GetHandle(),
                                     resources_->GetImageView(kChainlinkImage, kChainlinkImageView)->GetHandle(),
                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    textureSamplerInfos.emplace_back(
            resources_->GetSampler(kTextureSampler)->GetHandle(),
            resources_->GetImageView(kChainlinkOpacityImage, kChainlinkOpacityImageView)->GetHandle(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    AccelerationStructureWriteRequest tlasRequest;
    tlasRequest.descriptorSetName = kRayTraceDescSet;
    tlasRequest.bindingIndex = 0;
    tlasRequest.accelerationStructures = {resources_->GetAccelerationStructure(kSceneTlas)->GetHandle()};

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

    BufferWriteRequest vertexBufferRequest;
    vertexBufferRequest.descriptorSetName = kRayTraceDescSet;
    vertexBufferRequest.bindingIndex = 3;
    vertexBufferRequest.buffers = vertexBufferInfos;
    vertexBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest indexBufferRequest;
    indexBufferRequest.descriptorSetName = kRayTraceDescSet;
    indexBufferRequest.bindingIndex = 4;
    indexBufferRequest.buffers = indexBufferInfos;
    indexBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest meshInfoBufferRequest;
    meshInfoBufferRequest.descriptorSetName = kRayTraceDescSet;
    meshInfoBufferRequest.bindingIndex = 5;
    meshInfoBufferRequest.buffers = meshInfoBufferInfos;
    meshInfoBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest instanceInfoBufferRequest;
    instanceInfoBufferRequest.descriptorSetName = kRayTraceDescSet;
    instanceInfoBufferRequest.bindingIndex = 6;
    instanceInfoBufferRequest.buffers = instanceInfoBufferInfos;
    instanceInfoBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest materialBufferRequest;
    materialBufferRequest.descriptorSetName = kRayTraceDescSet;
    materialBufferRequest.bindingIndex = 7;
    materialBufferRequest.buffers = materialBufferInfos;
    materialBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    ImageWriteRequest textureRequest;
    textureRequest.descriptorSetName = kRayTraceDescSet;
    textureRequest.bindingIndex = 8;
    textureRequest.images = textureSamplerInfos;
    textureRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    ImageWriteRequest radianceImagePresentRequest;
    radianceImagePresentRequest.descriptorSetName = kPresentDescSet;
    radianceImagePresentRequest.bindingIndex = 0;
    radianceImagePresentRequest.images = radianceImageSamplerInfos;
    radianceImagePresentRequest.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    const DescriptorUpdateInfo descriptorSetUpdateInfo = {
        .bufferWriteRequests = {sceneUboRequest, vertexBufferRequest, indexBufferRequest, meshInfoBufferRequest,
                                instanceInfoBufferRequest, materialBufferRequest},
        .imageWriteRequests = {radianceImageRayTraceRequest, textureRequest, radianceImagePresentRequest},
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
            case GLFW_KEY_SPACE:
                isAnyHitEnabled_ = !isAnyHitEnabled_;
                device_->WaitIdle();
                UpdateSceneUniforms();
                std::cout << "Any-hit shader: " << (isAnyHitEnabled_ ? "ON" : "OFF") << std::endl;
                break;
            default:
                break;
        }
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
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_ANY_HIT_BIT_KHR;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kAnyHitShaderKey)->GetHandle();
        });

        builder.AddGeneralShaderGroup(kRayGenShaderIndex);
        builder.AddGeneralShaderGroup(kMissShaderIndex);
        builder.AddTrianglesHitShaderGroup(kClosestHitShaderIndex, kAnyHitShaderIndex);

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
    sceneUbo.lightDirection = glm::vec4(glm::normalize(kLightDirection), kAmbientIntensity);
    sceneUbo.traceOptions = glm::uvec4(isAnyHitEnabled_ ? kRayFlagsNone : kRayFlagsOpaque, 0, 0, 0);
    resources_->SetBuffer(kSceneUniformBuffer, &sceneUbo, sizeof(sceneUbo));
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

} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::any_hit_cutout
