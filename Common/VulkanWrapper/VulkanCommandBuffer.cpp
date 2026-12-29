/**
 * Copyright (c) 2025 Mustafa Yemural - www.mustafayemural.com
 * Released under the MIT License
 * https://opensource.org/licenses/MIT
 */

#include "VulkanCommandBuffer.h"

#include <algorithm>

#include "VulkanBuffer.h"
#include "VulkanCommandPool.h"
#include "VulkanDescriptorSet.h"
#include "VulkanDevice.h"
#include "VulkanImage.h"
#include "VulkanPipeline.h"
#include "VulkanPipelineLayout.h"
#include "VulkanQueryPool.h"

namespace common::vulkan_wrapper
{
VulkanCommandBuffer::VulkanCommandBuffer(std::shared_ptr<VulkanCommandPool> cmdPool, VkCommandBuffer cmdBuffer)
    : VulkanObject(std::move(cmdPool), cmdBuffer)
{
    if (handle_ != VK_NULL_HANDLE) {
        if (const auto pool = GetParent()) {
            if (const auto device = pool->GetParent()) {
                vkCmdDrawMeshTasksEXT_ =
                        reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(device->GetDeviceProcAddr("vkCmdDrawMeshTasksEXT"));
                vkCmdTraceRaysKHR_ =
                        reinterpret_cast<PFN_vkCmdTraceRaysKHR>(device->GetDeviceProcAddr("vkCmdTraceRaysKHR"));
                vkCmdBuildAccelerationStructuresKHR_ = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(
                        device->GetDeviceProcAddr("vkCmdBuildAccelerationStructuresKHR"));
            }
        }
    }
}

VulkanCommandBuffer::~VulkanCommandBuffer()
{
    if (handle_ != VK_NULL_HANDLE) {
        if (const auto pool = GetParent()) {
            if (const auto device = pool->GetParent()) {
                vkDeviceWaitIdle(device->GetHandle());
                vkFreeCommandBuffers(device->GetHandle(), pool->GetHandle(), 1, &handle_);
                handle_ = VK_NULL_HANDLE;
            }
        }
    }
}

bool
VulkanCommandBuffer::BeginCommandBuffer(const std::function<void(VkCommandBufferBeginInfo&)>& beginInfoCallback) const
{
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.pNext = nullptr;
    beginInfo.flags = 0;
    if (beginInfoCallback) {
        beginInfoCallback(beginInfo);
    }

    if (vkBeginCommandBuffer(handle_, &beginInfo) != VK_SUCCESS) {
        std::cerr << "Failed to begin recording command buffer!" << std::endl;
        return false;
    }
    return true;
}

bool VulkanCommandBuffer::EndCommandBuffer() const
{
    if (vkEndCommandBuffer(handle_) != VK_SUCCESS) {
        std::cerr << "Failed to end recording command buffer!" << std::endl;
        return false;
    }
    return true;
}

bool VulkanCommandBuffer::ResetCommandBuffer(const VkCommandBufferResetFlags& resetFlags) const
{
    if (vkResetCommandBuffer(handle_, resetFlags)) {
        std::cerr << "Failed to reset command buffer!" << std::endl;
        return false;
    }
    return true;
}

void VulkanCommandBuffer::BeginRenderPass(const std::function<void(VkRenderPassBeginInfo&)>& beginInfoCallback,
                                          const VkSubpassContents& subpassContents) const
{
    VkRenderPassBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    beginInfoCallback(beginInfo);
    vkCmdBeginRenderPass(handle_, &beginInfo, subpassContents);
}

void VulkanCommandBuffer::EndRenderPass() const { vkCmdEndRenderPass(handle_); }

void VulkanCommandBuffer::NextSubpass(const VkSubpassContents& subpassContents) const
{
    vkCmdNextSubpass(handle_, subpassContents);
}

void VulkanCommandBuffer::BindDescriptorSets(const VkPipelineBindPoint& pipelineBindPoint,
                                             const std::shared_ptr<VulkanPipelineLayout>& pipelineLayout,
                                             const std::uint32_t firstSet,
                                             const std::vector<std::shared_ptr<VulkanDescriptorSet>>& descriptorSets,
                                             const std::vector<std::uint32_t>& dynamicOffsets) const
{
    std::vector<VkDescriptorSet> vkDescriptorSets(descriptorSets.size());
    for (std::size_t i = 0; i < descriptorSets.size(); ++i) {
        vkDescriptorSets[i] = descriptorSets[i]->GetHandle();
    }

    vkCmdBindDescriptorSets(handle_, pipelineBindPoint, pipelineLayout->GetHandle(), firstSet, descriptorSets.size(),
                            vkDescriptorSets.empty() ? nullptr : vkDescriptorSets.data(), dynamicOffsets.size(),
                            dynamicOffsets.empty() ? nullptr : dynamicOffsets.data());
}

void VulkanCommandBuffer::BindIndexBuffer(const std::shared_ptr<VulkanBuffer>& indexBuffer,
                                          const VkDeviceSize& offset,
                                          const VkIndexType& indexType) const
{
    vkCmdBindIndexBuffer(handle_, indexBuffer->GetHandle(), offset, indexType);
}

void VulkanCommandBuffer::BindPipeline(const std::shared_ptr<VulkanPipeline>& pipeline,
                                       const VkPipelineBindPoint& bindPoint) const
{
    vkCmdBindPipeline(handle_, bindPoint, pipeline->GetHandle());
}

void VulkanCommandBuffer::BindVertexBuffers(const std::vector<std::shared_ptr<VulkanBuffer>>& vertexBuffers,
                                            const std::uint32_t firstBinding,
                                            const std::uint32_t bindingCount,
                                            const std::vector<VkDeviceSize>& offsets) const
{
    std::vector<VkBuffer> vkVertexBuffers(vertexBuffers.size());
    std::ranges::transform(vertexBuffers, vkVertexBuffers.begin(),
                           [](const auto& buffer) { return buffer->GetHandle(); });

    vkCmdBindVertexBuffers(handle_, firstBinding, bindingCount, vkVertexBuffers.data(), offsets.data());
}

void VulkanCommandBuffer::CopyBuffer(const std::shared_ptr<VulkanBuffer>& srcBuffer,
                                     const std::shared_ptr<VulkanBuffer>& dstBuffer,
                                     const std::vector<VkBufferCopy>& regions) const
{
    vkCmdCopyBuffer(handle_, srcBuffer->GetHandle(), dstBuffer->GetHandle(), regions.size(),
                    regions.empty() ? nullptr : regions.data());
}

void VulkanCommandBuffer::CopyBufferToImage(const std::shared_ptr<VulkanBuffer>& srcBuffer,
                                            const std::shared_ptr<VulkanImage>& dstImage,
                                            const VkImageLayout& imageLayout,
                                            const std::vector<VkBufferImageCopy>& regions) const
{
    vkCmdCopyBufferToImage(handle_, srcBuffer->GetHandle(), dstImage->GetHandle(), imageLayout, regions.size(),
                           regions.empty() ? nullptr : regions.data());
}

void VulkanCommandBuffer::CopyImage(const std::shared_ptr<VulkanImage>& srcImage,
                                    const VkImageLayout& srcImageLayout,
                                    const std::shared_ptr<VulkanImage>& dstImage,
                                    const VkImageLayout& dstImageLayout,
                                    const std::vector<VkImageCopy>& regions) const
{
    vkCmdCopyImage(handle_, srcImage->GetHandle(), srcImageLayout, dstImage->GetHandle(), dstImageLayout,
                   regions.size(), regions.empty() ? nullptr : regions.data());
}

void VulkanCommandBuffer::UpdateBuffer(const std::shared_ptr<VulkanBuffer>& dstBuffer,
                                       VkDeviceSize dstOffset,
                                       VkDeviceSize dataSize,
                                       const void* data) const
{
    vkCmdUpdateBuffer(handle_, dstBuffer->GetHandle(), dstOffset, dataSize, data);
}

void VulkanCommandBuffer::Draw(const std::uint32_t vertexCount,
                               const std::uint32_t instanceCount,
                               const std::uint32_t firstVertex,
                               const std::uint32_t firstInstance) const
{
    vkCmdDraw(handle_, vertexCount, instanceCount, firstVertex, firstInstance);
}

void VulkanCommandBuffer::DrawIndexed(const std::uint32_t indexCount,
                                      const std::uint32_t instanceCount,
                                      const std::uint32_t firstIndex,
                                      const std::int32_t vertexOffset,
                                      const std::uint32_t firstInstance) const
{
    vkCmdDrawIndexed(handle_, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

void VulkanCommandBuffer::DrawMeshTasksEXT(const std::uint32_t groupCountX,
                                           const std::uint32_t groupCountY,
                                           const std::uint32_t groupCountZ) const
{
    if (vkCmdDrawMeshTasksEXT_ == nullptr) {
        throw std::runtime_error("vkCmdDrawMeshTasksEXT is not available!");
    }

    vkCmdDrawMeshTasksEXT_(handle_, groupCountX, groupCountY, groupCountZ);
}

void VulkanCommandBuffer::TraceRaysKHR(const VkStridedDeviceAddressRegionKHR& rayGenRegion,
                                       const VkStridedDeviceAddressRegionKHR& missRegion,
                                       const VkStridedDeviceAddressRegionKHR& hitRegion,
                                       const VkStridedDeviceAddressRegionKHR& callableRegion,
                                       std::uint32_t width,
                                       std::uint32_t height,
                                       std::uint32_t depth) const
{
    if (vkCmdTraceRaysKHR_ == nullptr) {
        throw std::runtime_error("vkCmdTraceRaysKHR is not available!");
    }

    vkCmdTraceRaysKHR_(handle_, &rayGenRegion, &missRegion, &hitRegion, &callableRegion, width, height, depth);
}

void VulkanCommandBuffer::BuildAccelerationStructuresKHR(
        const std::vector<VkAccelerationStructureBuildGeometryInfoKHR>& buildGeometryInfos,
        const std::vector<const VkAccelerationStructureBuildRangeInfoKHR*>& buildRangeInfos) const
{
    if (vkCmdBuildAccelerationStructuresKHR_ == nullptr) {
        throw std::runtime_error("vkCmdBuildAccelerationStructuresKHR is not available!");
    }

    if (buildGeometryInfos.size() != buildRangeInfos.size()) {
        throw std::runtime_error("Each acceleration structure build info must have its own build range infos!");
    }

    vkCmdBuildAccelerationStructuresKHR_(handle_, static_cast<std::uint32_t>(buildGeometryInfos.size()),
                                         buildGeometryInfos.empty() ? nullptr : buildGeometryInfos.data(),
                                         buildRangeInfos.empty() ? nullptr : buildRangeInfos.data());
}

void VulkanCommandBuffer::PipelineBarrier(const VkPipelineStageFlags& srcStage,
                                          const VkPipelineStageFlags& dstStage,
                                          const std::vector<VkImageMemoryBarrier>& imageMemoryBarrier,
                                          const std::vector<VkBufferMemoryBarrier>& bufferMemoryBarriers,
                                          const std::vector<VkMemoryBarrier>& memoryBarriers,
                                          const VkDependencyFlags& dependencyFlags) const
{
    vkCmdPipelineBarrier(handle_, srcStage, dstStage, dependencyFlags, memoryBarriers.size(),
                         memoryBarriers.empty() ? nullptr : memoryBarriers.data(), bufferMemoryBarriers.size(),
                         bufferMemoryBarriers.empty() ? nullptr : bufferMemoryBarriers.data(),
                         imageMemoryBarrier.size(), imageMemoryBarrier.empty() ? nullptr : imageMemoryBarrier.data());
}

void VulkanCommandBuffer::PushConstants(const std::shared_ptr<VulkanPipelineLayout>& pipelineLayout,
                                        const VkShaderStageFlags& stageFlags,
                                        const std::uint32_t offset,
                                        const std::uint32_t size,
                                        const void* values) const
{
    vkCmdPushConstants(handle_, pipelineLayout->GetHandle(), stageFlags, offset, size, values);
}

void VulkanCommandBuffer::SetBlendConstants(const float r, const float g, const float b, const float a) const
{
    const float blendConstants[4] = {r, g, b, a};
    vkCmdSetBlendConstants(handle_, blendConstants);
}

void VulkanCommandBuffer::SetLineWidth(const float lineWidth) const { vkCmdSetLineWidth(handle_, lineWidth); }

void VulkanCommandBuffer::ClearAttachments(const std::vector<VkClearAttachment>& attachments,
                                           const std::vector<VkClearRect>& rects) const
{
    vkCmdClearAttachments(handle_, attachments.size(), attachments.empty() ? nullptr : attachments.data(), rects.size(),
                          rects.empty() ? nullptr : rects.data());
}
void VulkanCommandBuffer::SetViewports(const std::uint32_t firstViewport,
                                       const std::vector<VkViewport>& viewports) const
{
    vkCmdSetViewport(handle_, firstViewport, viewports.size(), viewports.empty() ? nullptr : viewports.data());
}

void VulkanCommandBuffer::SetScissors(const std::uint32_t firstScissor, const std::vector<VkRect2D>& scissors) const
{
    vkCmdSetScissor(handle_, firstScissor, scissors.size(), scissors.empty() ? nullptr : scissors.data());
}

void VulkanCommandBuffer::ResolveImage(const std::shared_ptr<VulkanImage>& srcImage,
                                       const VkImageLayout& srcImageLayout,
                                       const std::shared_ptr<VulkanImage>& dstImage,
                                       const VkImageLayout& dstImageLayout,
                                       const std::vector<VkImageResolve>& regions) const
{
    vkCmdResolveImage(handle_, srcImage->GetHandle(), srcImageLayout, dstImage->GetHandle(), dstImageLayout,
                      regions.size(), regions.empty() ? nullptr : regions.data());
}

void VulkanCommandBuffer::Dispatch(const std::uint32_t groupCountX,
                                   const std::uint32_t groupCountY,
                                   const std::uint32_t groupCountZ) const
{
    vkCmdDispatch(handle_, groupCountX, groupCountY, groupCountZ);
}

void VulkanCommandBuffer::ResetQueryPool(const std::shared_ptr<VulkanQueryPool>& queryPool,
                                         const std::uint32_t firstQuery,
                                         const std::uint32_t queryCount) const
{
    vkCmdResetQueryPool(handle_, queryPool->GetHandle(), firstQuery, queryCount);
}

void VulkanCommandBuffer::BeginQuery(const std::shared_ptr<VulkanQueryPool>& queryPool,
                                     const std::uint32_t query,
                                     const VkQueryControlFlags& flags) const
{
    vkCmdBeginQuery(handle_, queryPool->GetHandle(), query, flags);
}

void VulkanCommandBuffer::EndQuery(const std::shared_ptr<VulkanQueryPool>& queryPool, const std::uint32_t query) const
{
    vkCmdEndQuery(handle_, queryPool->GetHandle(), query);
}

void VulkanCommandBuffer::WriteTimestamp(const VkPipelineStageFlagBits& pipelineStage,
                                         const std::shared_ptr<VulkanQueryPool>& queryPool,
                                         const std::uint32_t query) const
{
    vkCmdWriteTimestamp(handle_, pipelineStage, queryPool->GetHandle(), query);
}

void VulkanCommandBuffer::DrawIndirect(const std::shared_ptr<VulkanBuffer>& buffer,
                                       const VkDeviceSize offset,
                                       const std::uint32_t drawCount,
                                       const std::uint32_t stride) const
{
    vkCmdDrawIndirect(handle_, buffer->GetHandle(), offset, drawCount, stride);
}

void VulkanCommandBuffer::DrawIndexedIndirect(const std::shared_ptr<VulkanBuffer>& buffer,
                                              const VkDeviceSize offset,
                                              const std::uint32_t drawCount,
                                              const std::uint32_t stride) const
{
    vkCmdDrawIndexedIndirect(handle_, buffer->GetHandle(), offset, drawCount, stride);
}

void VulkanCommandBuffer::BlitImage(const std::shared_ptr<VulkanImage>& srcImage,
                                    const VkImageLayout& srcImageLayout,
                                    const std::shared_ptr<VulkanImage>& dstImage,
                                    const VkImageLayout& dstImageLayout,
                                    const std::vector<VkImageBlit>& imageBlits,
                                    const VkFilter& filter) const
{
    vkCmdBlitImage(handle_, srcImage->GetHandle(), srcImageLayout, dstImage->GetHandle(), dstImageLayout,
                   imageBlits.size(), imageBlits.empty() ? nullptr : imageBlits.data(), filter);
}

void VulkanCommandBuffer::FillBuffer(const std::shared_ptr<VulkanBuffer>& dstBuffer,
                                     const VkDeviceSize dstOffset,
                                     const VkDeviceSize size,
                                     const std::uint32_t data) const
{
    vkCmdFillBuffer(handle_, dstBuffer->GetHandle(), dstOffset, size, data);
}
} // namespace common::vulkan_wrapper
