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
#include "VulkanAccelerationStructure.h"
#include "VulkanShaderModule.h"

namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_query_basics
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
     * @brief Creates the model matrices of the cubes. Cubes are placed on a grid on the plane, each one has a different
     *        rotation around Y and a different size. Every kPillarFrequency-th cube is stretched along Y, so a
     *        non-uniform scaled instance is also tested (normals are transformed with gl_WorldToObjectEXT).
     */
    std::vector<glm::mat4> CreateCubeModelMatrices()
    {
        std::vector<glm::mat4> modelMatrices;
        modelMatrices.reserve(kCubeGridSize * kCubeGridSize);

        const float gridHalfExtent = static_cast<float>(kCubeGridSize - 1) * kCubeGridSpacing * 0.5f;

        for (int row = 0; row < kCubeGridSize; ++row) {
            for (int column = 0; column < kCubeGridSize; ++column) {
                const int cubeIndex = row * kCubeGridSize + column;

                const float size =
                        kCubeMinScale + kCubeScaleStep * static_cast<float>((row + column * 2) % kCubeScaleVariations);
                const bool isPillar = cubeIndex % kPillarFrequency == 0;
                const glm::vec3 scale{size, isPillar ? size * kPillarHeightScale : size, size};

                // Unit cube is centered at the origin, so it is lifted by half of its height to stand on the plane
                const glm::vec3 position{static_cast<float>(column) * kCubeGridSpacing - gridHalfExtent, scale.y * 0.5f,
                                         static_cast<float>(row) * kCubeGridSpacing - gridHalfExtent};
                const float yaw = glm::radians(kCubeYawStepDegrees * static_cast<float>(cubeIndex));

                glm::mat4 modelMatrix{1.0f};
                modelMatrix = glm::translate(modelMatrix, position);
                modelMatrix = glm::rotate(modelMatrix, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
                modelMatrix = glm::scale(modelMatrix, scale);
                modelMatrices.push_back(modelMatrix);
            }
        }

        return modelMatrices;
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

    resourceCreateInfo.buffers = {
        {kVertexBuffer, vertexBufferSize, kAccelerationStructureInputUsage | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kIndexBuffer, indexBufferSize, kAccelerationStructureInputUsage | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kMeshInfoBuffer, sizeof(MeshInfo) * kMeshCount, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kInstanceBuffer, sizeof(VkAccelerationStructureInstanceKHR) * kInstanceCount, kAccelerationStructureInputUsage,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT},
        {kSceneUniformBuffer, sizeof(SceneUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT}};

    // Fill shader module create infos
    const auto vertexShaderAsset = assetManager_->Load<ShaderAsset>(kVertexShaderFile);
    const auto fragmentShaderAsset = assetManager_->Load<ShaderAsset>(kFragmentShaderFile);

    resourceCreateInfo.shaders = {
        .modules = {{.name = kVertexShaderKey, .asset = assetManager_->Get(vertexShaderAsset)},
                    {.name = kFragmentShaderKey, .asset = assetManager_->Get(fragmentShaderAsset)}}};

    CreateVulkanResources(resourceCreateInfo);

    // Plane data is written to the start of the buffers, cube data is written right after it
    resources_->SetBuffer(kVertexBuffer, planeVertices.data(), planeVertexDataSize);
    resources_->SetBuffer(kVertexBuffer, cubeVertices.data(), cubeVertexDataSize, planeVertexDataSize);
    resources_->SetBuffer(kIndexBuffer, planeIndices.data(), planeIndexDataSize);
    resources_->SetBuffer(kIndexBuffer, cubeIndices.data(), cubeIndexDataSize, planeIndexDataSize);

    // Mesh info table tells the closest hit shader where the data of each mesh starts in the shared buffers
    const auto meshRanges = GetMeshRanges();
    std::array<MeshInfo, kMeshCount> meshInfos{};
    meshInfos[kPlaneMeshIndex].baseColor = glm::vec4(kPlaneColor, 1.0f);
    meshInfos[kCubeMeshIndex].baseColor = glm::vec4(kCubeColor, 1.0f);
    for (std::uint32_t meshIndex = 0; meshIndex < kMeshCount; ++meshIndex) {
        meshInfos[meshIndex].firstIndex = meshRanges[meshIndex].firstIndex;
        meshInfos[meshIndex].vertexOffset = meshRanges[meshIndex].vertexOffset;
    }
    resources_->SetBuffer(kMeshInfoBuffer, meshInfos.data(), sizeof(MeshInfo) * kMeshCount);
}

void VulkanApplication::CreateAccelerationStructures() const
{
    // One bottom-level acceleration structure (BLAS) is built for each mesh, in its own (object) space, both BLASes
    // read the shared buffers "primitiveOffset" is the byte offset of the first index of the mesh and "firstVertex" is
    // added to each index value, so the indices of a mesh stay relative to its own first vertex
    const auto meshRanges = GetMeshRanges();
    const auto createMeshGeometry = [&](const MeshRange& range) {
        AccelerationStructureTriangleGeometry triangleGeometry;
        triangleGeometry.vertexBufferAddress = resources_->GetBufferDeviceAddress(kVertexBuffer);
        triangleGeometry.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        triangleGeometry.vertexStride = sizeof(MeshVertex);
        triangleGeometry.maxVertex = range.vertexOffset + range.vertexCount - 1; // Highest addressed vertex index
        triangleGeometry.indexBufferAddress = resources_->GetBufferDeviceAddress(kIndexBuffer);
        triangleGeometry.indexType = VK_INDEX_TYPE_UINT32;
        triangleGeometry.primitiveCount = range.indexCount / 3;
        triangleGeometry.primitiveOffset = range.firstIndex * static_cast<std::uint32_t>(sizeof(std::uint32_t));
        triangleGeometry.firstVertex = range.vertexOffset;
        triangleGeometry.flags = VK_GEOMETRY_OPAQUE_BIT_KHR; // Any-hit shaders will not be invoked
        return triangleGeometry;
    };

    resources_->CreateAccelerationStructures(
            {AccelerationStructureResourceCreateInfo{
                 .name = kPlaneBlas,
                 .type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
                 .buildFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
                 .triangleGeometries = {createMeshGeometry(meshRanges[kPlaneMeshIndex])}},
             AccelerationStructureResourceCreateInfo{
                 .name = kCubeBlas,
                 .type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
                 .buildFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR,
                 .triangleGeometries = {createMeshGeometry(meshRanges[kCubeMeshIndex])}}});

    // Top-level acceleration structure (TLAS) places the BLASes into the world with instances
    // The plane BLAS is used once, the cube BLAS is used by every cube instance with a different transform
    // Geometry is stored only once
    const auto createInstance = [&](const glm::mat4& modelMatrix, const std::uint32_t meshIndex,
                                    const std::string& blasName) {
        VkAccelerationStructureInstanceKHR instance{};
        instance.transform = ToTransformMatrix(modelMatrix);
        instance.instanceCustomIndex = meshIndex;            // 24-bit user value, read with gl_InstanceCustomIndexEXT
        instance.mask = 0xFF;
        instance.instanceShaderBindingTableRecordOffset = 0; // Not used by ray queries (there is no SBT)
        instance.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
        instance.accelerationStructureReference = resources_->GetAccelerationStructure(blasName)->GetDeviceAddress();
        return instance;
    };

    std::vector<VkAccelerationStructureInstanceKHR> instances;
    instances.reserve(kInstanceCount);

    const glm::mat4 planeModelMatrix = glm::scale(glm::mat4{1.0f}, glm::vec3(kPlaneSize, 1.0f, kPlaneSize));
    instances.push_back(createInstance(planeModelMatrix, kPlaneMeshIndex, kPlaneBlas));

    for (const auto& cubeModelMatrix: CreateCubeModelMatrices()) {
        instances.push_back(createInstance(cubeModelMatrix, kCubeMeshIndex, kCubeBlas));
    }

    resources_->SetBuffer(kInstanceBuffer, instances.data(),
                          instances.size() * sizeof(VkAccelerationStructureInstanceKHR));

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
        .maxSets = 1,
        .poolSizes = {{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1},
                      {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1},
                      {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3}},
        .layouts = {{.name = kSceneDescSetLayout,
                     .bindings = {{0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                   nullptr},
                                  {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
                                  {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
                                  {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
                                  {4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}}}},
        .descriptorSets = {{.name = kSceneDescSet, .layoutName = kSceneDescSetLayout}}};

    resources_->CreateDescriptorSets(descriptorResourceCreateInfo);

    std::vector<VkDescriptorBufferInfo> sceneUboInfos;
    sceneUboInfos.emplace_back(resources_->GetBuffer(kSceneUniformBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> vertexBufferInfos;
    vertexBufferInfos.emplace_back(resources_->GetBuffer(kVertexBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> indexBufferInfos;
    indexBufferInfos.emplace_back(resources_->GetBuffer(kIndexBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    std::vector<VkDescriptorBufferInfo> meshInfoBufferInfos;
    meshInfoBufferInfos.emplace_back(resources_->GetBuffer(kMeshInfoBuffer)->GetHandle(), 0, VK_WHOLE_SIZE);

    AccelerationStructureWriteRequest tlasRequest;
    tlasRequest.descriptorSetName = kSceneDescSet;
    tlasRequest.bindingIndex = 0;
    tlasRequest.accelerationStructures = {resources_->GetAccelerationStructure(kSceneTlas)->GetHandle()};

    BufferWriteRequest sceneUboRequest;
    sceneUboRequest.descriptorSetName = kSceneDescSet;
    sceneUboRequest.bindingIndex = 1;
    sceneUboRequest.buffers = sceneUboInfos;
    sceneUboRequest.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    BufferWriteRequest vertexBufferRequest;
    vertexBufferRequest.descriptorSetName = kSceneDescSet;
    vertexBufferRequest.bindingIndex = 2;
    vertexBufferRequest.buffers = vertexBufferInfos;
    vertexBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest indexBufferRequest;
    indexBufferRequest.descriptorSetName = kSceneDescSet;
    indexBufferRequest.bindingIndex = 3;
    indexBufferRequest.buffers = indexBufferInfos;
    indexBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    BufferWriteRequest meshInfoBufferRequest;
    meshInfoBufferRequest.descriptorSetName = kSceneDescSet;
    meshInfoBufferRequest.bindingIndex = 4;
    meshInfoBufferRequest.buffers = meshInfoBufferInfos;
    meshInfoBufferRequest.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    const DescriptorUpdateInfo descriptorSetUpdateInfo = {
        .bufferWriteRequests = {sceneUboRequest, vertexBufferRequest, indexBufferRequest, meshInfoBufferRequest},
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
    cameraPushConstant.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    scenePipelineLayout_ =
            device_->CreatePipelineLayout({resources_->GetDescriptorLayout(kSceneDescSetLayout)}, {cameraPushConstant});

    if (!scenePipelineLayout_) {
        throw std::runtime_error("Failed to create pipeline layout!");
    }

    VkViewport viewport{0,    0,   static_cast<float>(currentWindowWidth_), static_cast<float>(currentWindowHeight_),
                        0.0f, 1.0f};
    VkRect2D scissor{0, 0, currentWindowWidth_, currentWindowHeight_};

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.blendEnable = VK_FALSE;
    colorBlendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    scenePipeline_ = device_->CreateGraphicsPipeline(scenePipelineLayout_, renderPass_, [&](auto& builder) {
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kVertexShaderKey)->GetHandle();
        });
        builder.AddShaderStage([&](auto& shaderStageCreateInfo) {
            shaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
            shaderStageCreateInfo.module = resources_->GetShaderModule(kFragmentShaderKey)->GetHandle();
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

    if (!scenePipeline_) {
        throw std::runtime_error("Failed to create graphics pipeline (for ray query scene)!");
    }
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

    // Single render pass: The fullscreen triangle covers every pixel, and the fragment shader of each pixel traces its
    // primary ray against the TLAS with a ray query and shades the hit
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

    currentCmdBuffer->BindPipeline(scenePipeline_, VK_PIPELINE_BIND_POINT_GRAPHICS);
    currentCmdBuffer->BindDescriptorSets(VK_PIPELINE_BIND_POINT_GRAPHICS, scenePipelineLayout_, 0,
                                         {resources_->GetDescriptorSet(kSceneDescSet)});

    CameraPushConstants cameraPushConstants{};
    cameraPushConstants.viewInverse = glm::inverse(camera_->GetViewMatrix());
    cameraPushConstants.projInverse = glm::inverse(camera_->GetProjectionMatrix());
    currentCmdBuffer->PushConstants(scenePipelineLayout_, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(CameraPushConstants),
                                    &cameraPushConstants);

    // Fullscreen triangle is generated in the vertex shader
    currentCmdBuffer->Draw(3, 1, 0, 0);

    currentCmdBuffer->EndRenderPass();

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
    sceneUbo.specular = glm::vec4(kSpecularColor, kShininess);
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

} // namespace examples::hardware_ray_tracing::ray_tracing_fundamentals::ray_query_basics
