/**
 * Copyright (c) 2026 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */

#include "SceneAccelerationStructureStorage.h"

#include <ranges>
#include <stdexcept>

#include "SceneObject.h"

namespace common::scene
{

namespace
{
    // Instance buffer is read while building the TLAS and written with transfer commands
    constexpr VkBufferUsageFlags kInstanceBufferUsage =
            VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

    // Instance custom index is a 24-bit value
    constexpr std::uint32_t kMaxInstanceCustomIndex = (1U << 24U) - 1U;

    // vkCmdUpdateBuffer can write at most 65536 bytes with one command
    constexpr VkDeviceSize kMaxUpdateBufferSize = 65'536;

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
} // namespace

SceneAccelerationStructureStorage::SceneAccelerationStructureStorage(vulkan_framework::ResourceManager& resourceManager,
                                                                     const SceneConfig& sceneConfig,
                                                                     const SceneGpuBufferStorage& gpuBufferStorage)
    : resourceManager_{resourceManager}, sceneConfig_(sceneConfig), gpuBufferStorage_{gpuBufferStorage}
{
    if (sceneConfig_.attributeLayout.size() > kMaxSceneAttributeCount) {
        throw std::runtime_error("Attribute count of the scene exceeds the maximum attribute count for ray tracing!");
    }

    // Position attribute is needed for building the bottom-level acceleration structures
    for (std::uint32_t attributeIndex = 0; attributeIndex < sceneConfig_.attributeLayout.size(); ++attributeIndex) {
        if (sceneConfig_.attributeLayout[attributeIndex].first == AttributeType::POSITION) {
            positionAttributeIndex_ = attributeIndex;
            break;
        }
    }

    if (positionAttributeIndex_ == UINT32_MAX) {
        throw std::runtime_error("Position attribute must be in the attribute layout for ray tracing support!");
    }

    resourceManager_.CreateBuffers({{kGeometryInfoStorageBufferName, kMaxObjectCount * sizeof(SceneGeometryInfoGpu),
                                     VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT}});
}

void SceneAccelerationStructureStorage::Build(const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer,
                                              const std::vector<std::shared_ptr<SceneObject>>& objects)
{
    if (isBuilt_) {
        throw std::runtime_error("Scene acceleration structures are already built!");
    }

    for (const auto& object: objects) {
        // Only objects with triangle geometry can be placed into the acceleration structures
        if (!object->HasRenderable() || object->GetMeshGpu()->indexCount < 3) {
            continue;
        }

        const auto objectId = object->GetObjectId();
        if (objectId >= kMaxObjectCount || objectId > kMaxInstanceCustomIndex) {
            throw std::runtime_error("Object ID exceeds the maximum object count for ray tracing!");
        }

        const auto meshGpu = object->GetMeshGpu().value();

        // Geometry info lets the shaders find the vertex attributes and indices of the object (indexed by object ID)
        SceneGeometryInfoGpu geometryInfo{};
        geometryInfo.indexOffset = meshGpu.indexOffset;
        geometryInfo.indexCount = meshGpu.indexCount;
        geometryInfo.vertexCount = gpuBufferStorage_.GetMeshVertexCount(meshGpu);
        geometryInfo.attributeCount = static_cast<std::uint32_t>(meshGpu.vertexOffsets.size());
        for (std::uint32_t attributeIndex = 0; attributeIndex < geometryInfo.attributeCount; ++attributeIndex) {
            geometryInfo.attributeOffsets[attributeIndex] =
                    static_cast<std::uint32_t>(meshGpu.vertexOffsets[attributeIndex]);
        }
        resourceManager_.SetBuffer(kGeometryInfoStorageBufferName, &geometryInfo, sizeof(SceneGeometryInfoGpu),
                                   objectId * sizeof(SceneGeometryInfoGpu), false);

        // One BLAS for each unique mesh, objects with the same mesh share it
        if (!blasNames_.contains(meshGpu.indexOffset)) {
            blasNames_[meshGpu.indexOffset] = CreateBottomLevelAccelerationStructure(meshGpu);
        }

        // Object ID is kept in the instance custom index, so shaders can access the scene data of the object
        VkAccelerationStructureInstanceKHR instance{};
        instance.transform = ToTransformMatrix(object->GetWorldMatrix());
        instance.instanceCustomIndex = objectId; // Read with gl_InstanceCustomIndexEXT
        instance.mask = instanceMasks_.contains(objectId) ? instanceMasks_.at(objectId) : 0xFF;
        instance.instanceShaderBindingTableRecordOffset = 0;
        instance.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
        instance.accelerationStructureReference =
                resourceManager_.GetAccelerationStructure(blasNames_.at(meshGpu.indexOffset))->GetDeviceAddress();
        instances_.push_back(instance);
        instanceObjects_.push_back(object);
    }

    if (instances_.empty()) {
        throw std::runtime_error("Scene doesn't have any renderable object for acceleration structures!");
    }

    const auto instanceBufferSize = instances_.size() * sizeof(VkAccelerationStructureInstanceKHR);
    resourceManager_.CreateBuffers(
            {{kInstanceBufferName, instanceBufferSize, kInstanceBufferUsage, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT}});

    vulkan_framework::AccelerationStructureInstanceGeometry instanceGeometry;
    instanceGeometry.instanceBufferAddress = resourceManager_.GetBufferDeviceAddress(kInstanceBufferName);
    instanceGeometry.instanceCount = static_cast<std::uint32_t>(instances_.size());

    vulkan_framework::AccelerationStructureResourceCreateInfo tlasCreateInfo;
    tlasCreateInfo.name = kTopLevelAccelerationStructureName;
    tlasCreateInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    tlasCreateInfo.buildFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    tlasCreateInfo.instanceGeometry = instanceGeometry;
    resourceManager_.CreateAccelerationStructures({tlasCreateInfo});
    RecordInstanceBufferUpload(cmdBuffer);

    // BLAS builds don't depend on each other (each one has its own scratch buffer), so no barrier between them
    for (const auto& blasName: blasNames_ | std::views::values) {
        resourceManager_.BuildAccelerationStructure(cmdBuffer, blasName);
    }

    // TLAS build reads the BLASes, so the BLAS builds must be finished before
    VkMemoryBarrier asBuildBarrier{};
    asBuildBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    asBuildBarrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
    asBuildBarrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
    cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                               VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, {}, {}, {asBuildBarrier});

    resourceManager_.BuildAccelerationStructure(cmdBuffer, kTopLevelAccelerationStructureName);

    isBuilt_ = true;
}

void
SceneAccelerationStructureStorage::UpdateTopLevel(const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer)
{
    if (!isBuilt_) {
        throw std::runtime_error("Scene acceleration structures must be built before updating the TLAS!");
    }

    // Only the transforms change, BLAS references and object IDs of the instances stay same
    for (std::size_t instanceIndex = 0; instanceIndex < instances_.size(); ++instanceIndex) {
        instances_[instanceIndex].transform = ToTransformMatrix(instanceObjects_[instanceIndex]->GetWorldMatrix());
    }

    // Previous TLAS builds/updates (they read the instance buffer and write the TLAS and the scratch buffer) and the
    // commands that read the TLAS (ray tracing shaders, ray queries) of the previous frames must be finished before
    // the instance buffer and the TLAS are written again
    VkMemoryBarrier previousAccessBarrier{};
    previousAccessBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    previousAccessBarrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
    previousAccessBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR |
                                          VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
    cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                               VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                               {}, {}, {previousAccessBarrier});

    RecordInstanceBufferUpload(cmdBuffer);

    // TLAS is rebuilt from the instances (it is cheap for a few instances and keeps the TLAS quality, unlike refitting)
    resourceManager_.BuildAccelerationStructure(cmdBuffer, kTopLevelAccelerationStructureName);
}

void SceneAccelerationStructureStorage::SetInstanceMask(const std::uint32_t objectId, const std::uint8_t mask)
{
    instanceMasks_[objectId] = mask;

    // Instances are already created, the mask is written into the instance buffer with the next TLAS update
    for (auto& instance: instances_) {
        if (instance.instanceCustomIndex == objectId) {
            instance.mask = mask;
        }
    }
}

std::shared_ptr<vulkan_wrapper::VulkanAccelerationStructure>
SceneAccelerationStructureStorage::GetTopLevelAccelerationStructure() const
{
    if (!isBuilt_) {
        throw std::runtime_error("Scene acceleration structures are not built yet!");
    }

    return resourceManager_.GetAccelerationStructure(kTopLevelAccelerationStructureName);
}

std::shared_ptr<vulkan_wrapper::VulkanBuffer> SceneAccelerationStructureStorage::GetGeometryInfoStorageBuffer() const
{
    return resourceManager_.GetBuffer(kGeometryInfoStorageBufferName);
}

std::string SceneAccelerationStructureStorage::CreateBottomLevelAccelerationStructure(const MeshGpu& meshGpu) const
{
    // Geometry is read directly from the scene geometry buffer, only the first three floats of the position attribute
    // are read (stride skips the rest) and indices are always 16-bit
    const auto geometryBufferAddress = gpuBufferStorage_.GetGeometryBuffer()->GetDeviceAddress();
    const auto positionAccessorType = sceneConfig_.attributeLayout[positionAttributeIndex_].second;

    vulkan_framework::AccelerationStructureTriangleGeometry triangleGeometry;
    triangleGeometry.vertexBufferAddress = geometryBufferAddress + meshGpu.vertexOffsets[positionAttributeIndex_];
    triangleGeometry.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
    triangleGeometry.vertexStride = GetAccessorSize(positionAccessorType);
    triangleGeometry.maxVertex = gpuBufferStorage_.GetMeshVertexCount(meshGpu) - 1;
    triangleGeometry.indexBufferAddress = geometryBufferAddress + meshGpu.indexOffset;
    triangleGeometry.indexType = VK_INDEX_TYPE_UINT16;
    triangleGeometry.primitiveCount = meshGpu.indexCount / 3;
    triangleGeometry.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;

    const auto blasName = kBottomLevelAccelerationStructurePrefix + std::to_string(meshGpu.indexOffset);
    vulkan_framework::AccelerationStructureResourceCreateInfo blasCreateInfo;
    blasCreateInfo.name = blasName;
    blasCreateInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    blasCreateInfo.buildFlags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    blasCreateInfo.triangleGeometries = {triangleGeometry};

    if (sceneConfig_.enableRayTracingPositionFetch) {
        blasCreateInfo.buildFlags |= VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_DATA_ACCESS_BIT_KHR;
    }

    resourceManager_.CreateAccelerationStructures({blasCreateInfo});

    return blasName;
}

void SceneAccelerationStructureStorage::RecordInstanceBufferUpload(
        const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer) const
{
    // Instance data is copied into the command buffer while recording, then written into the instance buffer in the
    // GPU timeline (in chunks, because of the size limit of vkCmdUpdateBuffer)
    const auto instanceBuffer = resourceManager_.GetBuffer(kInstanceBufferName);
    const auto* instanceData = reinterpret_cast<const std::uint8_t*>(instances_.data());
    const VkDeviceSize instanceBufferSize = instances_.size() * sizeof(VkAccelerationStructureInstanceKHR);

    for (VkDeviceSize offset = 0; offset < instanceBufferSize; offset += kMaxUpdateBufferSize) {
        const VkDeviceSize chunkSize = std::min(kMaxUpdateBufferSize, instanceBufferSize - offset);
        cmdBuffer->UpdateBuffer(instanceBuffer, offset, chunkSize, instanceData + offset);
    }

    // TLAS build reads the instances as a shader read in the acceleration structure build stage
    VkMemoryBarrier instanceUploadBarrier{};
    instanceUploadBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
    instanceUploadBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    instanceUploadBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    cmdBuffer->PipelineBarrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                               {}, {}, {instanceUploadBarrier});
}

} // namespace common::scene
