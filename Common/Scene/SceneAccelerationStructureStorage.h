/**
 * @file    SceneAccelerationStructureStorage.h
 * @brief   Acceleration structure management for scene data (used when ray tracing support is enabled).
 * @author  Mustafa Yemural (myemural)
 * @date    13.12.2026
 *
 * Copyright (c) 2026 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "CoreDefines.h"
#include "ResourceManager.h"
#include "SceneConfig.h"
#include "SceneGpuBufferStorage.h"
#include "VulkanAccelerationStructure.h"
#include "VulkanBuffer.h"
#include "VulkanCommandBuffer.h"

namespace common::scene
{

class SceneObject;

inline constexpr std::uint32_t kMaxSceneAttributeCount = 8U;

/**
 * @brief Location of the geometry of a scene object inside the scene geometry buffer. It is kept in a storage buffer
 *        indexed by object ID, so ray tracing shaders can fetch the vertex attributes of the hit triangle.
 */
struct COMMON_API SceneGeometryInfoGpu
{
    std::uint32_t indexOffset = 0;    // Byte offset of the first index (uint16) in the geometry buffer
    std::uint32_t indexCount = 0;     // Index count of the mesh
    std::uint32_t vertexCount = 0;    // Vertex count of the mesh
    std::uint32_t attributeCount = 0; // Vertex attribute count (same as the attribute layout of the scene config)
    std::array<std::uint32_t, kMaxSceneAttributeCount> attributeOffsets{}; // Byte offsets, in attribute layout order
};

class COMMON_API SceneAccelerationStructureStorage
{
public:
    SceneAccelerationStructureStorage(vulkan_framework::ResourceManager& resourceManager,
                                      const SceneConfig& sceneConfig,
                                      const SceneGpuBufferStorage& gpuBufferStorage);

    ~SceneAccelerationStructureStorage() = default;

    /**
     * @brief Creates one BLAS for each unique mesh and one TLAS with an instance for each renderable object, then
     *        records their build commands. Instance custom index of each instance is the object ID of the object.
     *        A barrier is needed between these commands and the commands that read the TLAS.
     * @param cmdBuffer Command buffer that the build commands will be recorded.
     * @param objects Objects of the scene.
     */
    void Build(const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer,
               const std::vector<std::shared_ptr<SceneObject>>& objects);

    /**
     * @brief Writes the current world matrices of the objects into the instances and records the TLAS rebuild commands
     *        (with the barriers against the previous TLAS builds and readers). Objects added after build are not
     *        included. A barrier is needed between these commands and the commands that read the TLAS.
     * @param cmdBuffer Command buffer that the update commands will be recorded.
     */
    void UpdateTopLevel(const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer);

    /**
     * @brief Sets the instance mask of an object (0xFF by default). A ray hits the instance only when the mask and the
     *        cull mask of the ray share a bit. After Build, the new mask is used with the next TLAS update.
     * @param objectId Object ID of the object.
     * @param mask Instance mask (8 bits).
     */
    void SetInstanceMask(std::uint32_t objectId, std::uint8_t mask);

    /**
     * @brief Get the top-level acceleration structure of the scene.
     * @return Shared pointer to the top-level acceleration structure.
     */
    [[nodiscard]] std::shared_ptr<vulkan_wrapper::VulkanAccelerationStructure> GetTopLevelAccelerationStructure() const;

    /**
     * @brief Get the geometry info storage buffer.
     * @return Shared pointer to the geometry info storage buffer.
     */
    [[nodiscard]] std::shared_ptr<vulkan_wrapper::VulkanBuffer> GetGeometryInfoStorageBuffer() const;

private:
    [[nodiscard]] std::string CreateBottomLevelAccelerationStructure(const MeshGpu& meshGpu) const;

    void RecordInstanceBufferUpload(const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer) const;

    static constexpr auto kGeometryInfoStorageBufferName = "SceneGeometryInfoStorageBuffer";
    static constexpr auto kInstanceBufferName = "SceneInstanceBuffer";
    static constexpr auto kTopLevelAccelerationStructureName = "SceneTlas";
    static constexpr auto kBottomLevelAccelerationStructurePrefix = "SceneBlas_";
    static constexpr auto kMaxObjectCount = 32'768U;

    vulkan_framework::ResourceManager& resourceManager_;
    SceneConfig sceneConfig_;
    const SceneGpuBufferStorage& gpuBufferStorage_;

    std::uint32_t positionAttributeIndex_ = UINT32_MAX;
    std::unordered_map<std::uint32_t, std::string> blasNames_;
    std::vector<VkAccelerationStructureInstanceKHR> instances_;
    std::vector<std::shared_ptr<SceneObject>> instanceObjects_;
    std::unordered_map<std::uint32_t, std::uint8_t> instanceMasks_;
    bool isBuilt_ = false;
};

} // namespace common::scene
