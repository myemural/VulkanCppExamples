/**
 * @file    VulkanCommandBuffer.h
 * @brief   This file contains wrapper class implementation for VkCommandBuffer.
 * @author  Mustafa Yemural (myemural)
 * @date    16.08.2025
 *
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include <vulkan/vulkan_core.h>

#include "CoreDefines.h"
#include "VulkanObject.h"

namespace common::vulkan_wrapper
{
class VulkanImage;
class VulkanBuffer;
class VulkanCommandPool;
class VulkanDescriptorSet;
class VulkanPipeline;
class VulkanPipelineLayout;
class VulkanQueryPool;

class VulkanCommandBuffer final : public VulkanObject<VulkanCommandPool, VkCommandBuffer>
{
public:
    COMMON_API VulkanCommandBuffer(std::shared_ptr<VulkanCommandPool> cmdPool, VkCommandBuffer cmdBuffer);

    COMMON_API ~VulkanCommandBuffer() override;

    COMMON_API bool BeginCommandBuffer(const std::function<void(VkCommandBufferBeginInfo&)>& beginInfoCallback) const;

    [[nodiscard]] COMMON_API bool EndCommandBuffer() const;

    [[nodiscard]] COMMON_API bool ResetCommandBuffer(const VkCommandBufferResetFlags& resetFlags = 0) const;

    COMMON_API void BeginRenderPass(const std::function<void(VkRenderPassBeginInfo&)>& beginInfoCallback,
                                    const VkSubpassContents& subpassContents) const;

    COMMON_API void EndRenderPass() const;

    COMMON_API void NextSubpass(const VkSubpassContents& subpassContents) const;

    COMMON_API void BindDescriptorSets(const VkPipelineBindPoint& pipelineBindPoint,
                                       const std::shared_ptr<VulkanPipelineLayout>& pipelineLayout,
                                       std::uint32_t firstSet,
                                       const std::vector<std::shared_ptr<VulkanDescriptorSet>>& descriptorSets = {},
                                       const std::vector<std::uint32_t>& dynamicOffsets = {}) const;

    COMMON_API void BindIndexBuffer(const std::shared_ptr<VulkanBuffer>& indexBuffer,
                                    const VkDeviceSize& offset = 0,
                                    const VkIndexType& indexType = VK_INDEX_TYPE_UINT16) const;

    COMMON_API void BindPipeline(const std::shared_ptr<VulkanPipeline>& pipeline,
                                 const VkPipelineBindPoint& bindPoint) const;

    COMMON_API void BindVertexBuffers(const std::vector<std::shared_ptr<VulkanBuffer>>& vertexBuffers,
                                      std::uint32_t firstBinding,
                                      std::uint32_t bindingCount,
                                      const std::vector<VkDeviceSize>& offsets) const;

    COMMON_API void CopyBuffer(const std::shared_ptr<VulkanBuffer>& srcBuffer,
                               const std::shared_ptr<VulkanBuffer>& dstBuffer,
                               const std::vector<VkBufferCopy>& regions) const;

    COMMON_API void CopyBufferToImage(const std::shared_ptr<VulkanBuffer>& srcBuffer,
                                      const std::shared_ptr<VulkanImage>& dstImage,
                                      const VkImageLayout& imageLayout,
                                      const std::vector<VkBufferImageCopy>& regions) const;

    COMMON_API void CopyImage(const std::shared_ptr<VulkanImage>& srcImage,
                              const VkImageLayout& srcImageLayout,
                              const std::shared_ptr<VulkanImage>& dstImage,
                              const VkImageLayout& dstImageLayout,
                              const std::vector<VkImageCopy>& regions) const;

    COMMON_API void UpdateBuffer(const std::shared_ptr<VulkanBuffer>& dstBuffer,
                                 VkDeviceSize dstOffset,
                                 VkDeviceSize dataSize,
                                 const void* data) const;

    COMMON_API void Draw(std::uint32_t vertexCount,
                         std::uint32_t instanceCount,
                         std::uint32_t firstVertex,
                         std::uint32_t firstInstance) const;

    COMMON_API void DrawIndexed(std::uint32_t indexCount,
                                std::uint32_t instanceCount,
                                std::uint32_t firstIndex,
                                std::int32_t vertexOffset,
                                std::uint32_t firstInstance) const;

    COMMON_API void
    DrawMeshTasksEXT(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) const;

    COMMON_API void TraceRaysKHR(const VkStridedDeviceAddressRegionKHR& rayGenRegion,
                                 const VkStridedDeviceAddressRegionKHR& missRegion,
                                 const VkStridedDeviceAddressRegionKHR& hitRegion,
                                 const VkStridedDeviceAddressRegionKHR& callableRegion,
                                 std::uint32_t width,
                                 std::uint32_t height,
                                 std::uint32_t depth = 1) const;

    COMMON_API void BuildAccelerationStructuresKHR(
            const std::vector<VkAccelerationStructureBuildGeometryInfoKHR>& buildGeometryInfos,
            const std::vector<const VkAccelerationStructureBuildRangeInfoKHR*>& buildRangeInfos) const;

    COMMON_API void PipelineBarrier(const VkPipelineStageFlags& srcStage,
                                    const VkPipelineStageFlags& dstStage,
                                    const std::vector<VkImageMemoryBarrier>& imageMemoryBarrier,
                                    const std::vector<VkBufferMemoryBarrier>& bufferMemoryBarriers = {},
                                    const std::vector<VkMemoryBarrier>& memoryBarriers = {},
                                    const VkDependencyFlags& dependencyFlags = 0) const;

    COMMON_API void PushConstants(const std::shared_ptr<VulkanPipelineLayout>& pipelineLayout,
                                  const VkShaderStageFlags& stageFlags,
                                  std::uint32_t offset,
                                  std::uint32_t size,
                                  const void* values) const;

    COMMON_API void SetBlendConstants(float r, float g, float b, float a) const;

    COMMON_API void SetLineWidth(float lineWidth) const;

    COMMON_API void ClearAttachments(const std::vector<VkClearAttachment>& attachments,
                                     const std::vector<VkClearRect>& rects) const;

    COMMON_API void SetViewports(std::uint32_t firstViewport, const std::vector<VkViewport>& viewports) const;

    COMMON_API void SetScissors(std::uint32_t firstScissor, const std::vector<VkRect2D>& scissors) const;

    COMMON_API void ResolveImage(const std::shared_ptr<VulkanImage>& srcImage,
                                 const VkImageLayout& srcImageLayout,
                                 const std::shared_ptr<VulkanImage>& dstImage,
                                 const VkImageLayout& dstImageLayout,
                                 const std::vector<VkImageResolve>& regions) const;

    COMMON_API void Dispatch(std::uint32_t groupCountX, std::uint32_t groupCountY, std::uint32_t groupCountZ) const;

    COMMON_API void ResetQueryPool(const std::shared_ptr<VulkanQueryPool>& queryPool,
                                   std::uint32_t firstQuery,
                                   std::uint32_t queryCount) const;

    COMMON_API void BeginQuery(const std::shared_ptr<VulkanQueryPool>& queryPool,
                               std::uint32_t query,
                               const VkQueryControlFlags& flags = 0) const;

    COMMON_API void EndQuery(const std::shared_ptr<VulkanQueryPool>& queryPool, std::uint32_t query) const;

    COMMON_API void WriteTimestamp(const VkPipelineStageFlagBits& pipelineStage,
                                   const std::shared_ptr<VulkanQueryPool>& queryPool,
                                   std::uint32_t query) const;

    COMMON_API void DrawIndirect(const std::shared_ptr<VulkanBuffer>& buffer,
                                 VkDeviceSize offset,
                                 std::uint32_t drawCount,
                                 std::uint32_t stride) const;

    COMMON_API void DrawIndexedIndirect(const std::shared_ptr<VulkanBuffer>& buffer,
                                        VkDeviceSize offset,
                                        std::uint32_t drawCount,
                                        std::uint32_t stride) const;

    COMMON_API void BlitImage(const std::shared_ptr<VulkanImage>& srcImage,
                              const VkImageLayout& srcImageLayout,
                              const std::shared_ptr<VulkanImage>& dstImage,
                              const VkImageLayout& dstImageLayout,
                              const std::vector<VkImageBlit>& imageBlits,
                              const VkFilter& filter = VK_FILTER_LINEAR) const;

    COMMON_API void FillBuffer(const std::shared_ptr<VulkanBuffer>& dstBuffer,
                               VkDeviceSize dstOffset,
                               VkDeviceSize size,
                               std::uint32_t data) const;

private:
    PFN_vkCmdDrawMeshTasksEXT vkCmdDrawMeshTasksEXT_;
    PFN_vkCmdTraceRaysKHR vkCmdTraceRaysKHR_;
    PFN_vkCmdBuildAccelerationStructuresKHR vkCmdBuildAccelerationStructuresKHR_;
};
} // namespace common::vulkan_wrapper
