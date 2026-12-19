/**
 * @file    Scene.h
 * @brief   Contains scene hierarchy management.
 * @author  Mustafa Yemural (myemural)
 * @date    07.02.2026
 *
 * Copyright (c) 2026 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "CoreDefines.h"
#include "ResourceManager.h"
#include "SceneAccelerationStructureStorage.h"
#include "SceneConfig.h"
#include "SceneGpuImageStorage.h"
#include "SceneObject.h"

namespace common::scene
{

class SceneGpuBufferStorage;

using TraverseFunc = std::function<void(const SceneObject&)>;

class COMMON_API Scene
{
public:
    /**
     * @param resourceManager Reference to Vulkan resource manager.
     * @param config Scene configuration (attribute layout, primitive counts etc.).
     */
    Scene(vulkan_framework::ResourceManager& resourceManager, const SceneConfig& config);

    ~Scene() = default;

    /**
     * @brief Creates a scene object.
     * @param objectName Unique name for the object.
     * @return Shared pointer to newly created SceneObject.
     */
    std::shared_ptr<SceneObject> CreateObject(const std::string& objectName);

    /**
     * @brief Adds a root object to the scene.
     * @param rootObject Root object.
     */
    void AddRootObject(const std::shared_ptr<SceneObject>& rootObject);

    /**
     * @brief Traverse (depth-first) entire scene tree and apply function to each object.
     * @param func Function/lambda to apply to each object.
     */
    void Traverse(const TraverseFunc& func) const;

    /**
     * @brief Traverse the entire scene tree, arranging it according to the camera position.
     * @param cameraPosition Camera world position.
     * @param func Function/lambda to apply to each object.
     * @param backToFront Chooses between back-to-front sorting or front-to-back sorting.
     */
    void TraverseOrdered(const glm::vec3& cameraPosition, const TraverseFunc& func, bool backToFront = true) const;

    /**
     * Searches and returns scene object by name in the scene.
     * @param name Name of the scene object.
     * @return Returns related scene objects, otherwise nullptr.
     */
    [[nodiscard]] std::shared_ptr<SceneObject> FindObjectByName(const std::string& name) const;

    /**
     * @brief Records the build commands of the scene acceleration structures (one BLAS for each unique mesh and one
     *        TLAS for all renderable objects). It must be called once, after the scene is built. Requires
     *        enableRayTracingSupport in the scene config. A barrier is needed before the commands that read the TLAS.
     * @param cmdBuffer Command buffer that the build commands will be recorded.
     */
    void BuildAccelerationStructures(const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer) const;

    /**
     * @brief Records the build commands that rebuild the TLAS with the current world matrices of the objects (BLASes
     *        are not changed). It can be called every frame after BuildAccelerationStructures, in the same command
     *        buffer before the commands that read the TLAS. Barriers against the previous frames are recorded by the
     *        scene, so a single instance buffer and TLAS are enough with multiple frames in flight.
     * @param cmdBuffer Command buffer that the update commands will be recorded.
     */
    void
    UpdateTopLevelAccelerationStructure(const std::shared_ptr<vulkan_wrapper::VulkanCommandBuffer>& cmdBuffer) const;

    /**
     * @brief Sets the instance mask of an object (0xFF by default). A ray hits the object only when the mask and the
     *        cull mask of the ray share a bit. Should be called before BuildAccelerationStructures, otherwise it is
     *        used with the next TLAS update.
     * @param object Scene object.
     * @param mask Instance mask (8 bits).
     */
    void SetInstanceMask(const SceneObject& object, std::uint8_t mask) const;

    /**
     * @brief Get the top-level acceleration structure of the scene. Instance custom index of each instance is the
     *        object ID of the object, so it can be used to index the transform, material and geometry info buffers.
     * @return Shared pointer to the top-level acceleration structure.
     */
    [[nodiscard]] std::shared_ptr<vulkan_wrapper::VulkanAccelerationStructure> GetTopLevelAccelerationStructure() const;

    /**
     * @brief Get the geometry info storage buffer (SceneGeometryInfoGpu array, indexed by object ID).
     * @return Shared pointer to the geometry info storage buffer.
     */
    [[nodiscard]] std::shared_ptr<vulkan_wrapper::VulkanBuffer> GetGeometryInfoStorageBuffer() const;

    [[nodiscard]] std::uint32_t GetAttributeCount() const;

    [[nodiscard]] std::vector<VkVertexInputBindingDescription> GetBindingDescriptions() const;

    [[nodiscard]] std::vector<VkVertexInputAttributeDescription> GetAttributeDescriptions() const;

    [[nodiscard]] std::vector<MaterialComponent> GetEnabledMaterialComponents() const;

    [[nodiscard]] std::shared_ptr<vulkan_wrapper::VulkanBuffer> GetGeometryBuffer() const;

    [[nodiscard]] std::shared_ptr<vulkan_wrapper::VulkanBuffer> GetTransformStorageBuffer() const;

    [[nodiscard]] std::shared_ptr<vulkan_wrapper::VulkanBuffer> GetMaterialStorageBuffer() const;

    [[nodiscard]] SceneGpuBufferStorage& GetGpuBufferStorage() const;

    [[nodiscard]] SceneGpuImageStorage& GetGpuImageStorage() const;

private:
    static void TraverseRecursive(const SceneObject& object, const TraverseFunc& func);

    static std::shared_ptr<SceneObject> FindRecursive(const std::shared_ptr<SceneObject>& object,
                                                      const std::string& name);

    static void CollectObjects(const std::shared_ptr<SceneObject>& object,
                               std::vector<std::shared_ptr<SceneObject>>& orderedObjects);

    std::uint32_t GenerateObjectId();

    std::uint32_t currentObjectId_ = 0;
    std::vector<std::shared_ptr<SceneObject>> rootObjects_;
    std::unique_ptr<SceneGpuBufferStorage> gpuBufferStorage_;
    std::unique_ptr<SceneGpuImageStorage> gpuImageStorage_;
    std::unique_ptr<SceneAccelerationStructureStorage> accelerationStructureStorage_;
};

} // namespace common::scene
