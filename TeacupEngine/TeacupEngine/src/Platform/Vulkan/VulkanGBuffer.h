#pragma once

#include "Base/VulkanDevice.h"

#include <array>

namespace Teacup
{
    class VulkanGBuffer final
    {
    public:
        static constexpr uint32_t AttachmentCount = 3;

        VulkanGBuffer(
            VulkanDevice& device,
            uint32_t width,
            uint32_t height);

        ~VulkanGBuffer();

        VulkanGBuffer(const VulkanGBuffer&) = delete;
        VulkanGBuffer& operator=(const VulkanGBuffer&) = delete;

        void Resize(uint32_t width, uint32_t height);

        VkRenderPass GetRenderPass() const { return m_RenderPass; }
        VkFramebuffer GetFramebuffer() const { return m_Framebuffer; }
        VkSampler GetSampler() const { return m_Sampler; }
        VkExtent2D GetExtent() const { return m_Extent; }

        VkImageView GetAlbedoView() const { return m_ImageViews[0]; }
        VkImageView GetNormalView() const { return m_ImageViews[1]; }
        VkImageView GetWorldPositionView() const { return m_ImageViews[2]; }

        void BeginPass(
            VkCommandBuffer commandBuffer,
            const std::array<VkClearValue, AttachmentCount>& clearValues);

        void EndPass(VkCommandBuffer commandBuffer);

        void TransitionToShaderRead(VkCommandBuffer commandBuffer);

    private:
        void CreateRenderPass();
        void CreateSampler();
        void CreateResources();
        void DestroyResources();

        VulkanDevice& m_Device;

        std::array<VkFormat, AttachmentCount> m_Formats{};
        VkExtent2D m_Extent{};

        std::array<VkImage, AttachmentCount> m_Images{};
        std::array<VkDeviceMemory, AttachmentCount> m_Memories{};
        std::array<VkImageView, AttachmentCount> m_ImageViews{};

        VkSampler m_Sampler = VK_NULL_HANDLE;
        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
        VkFramebuffer m_Framebuffer = VK_NULL_HANDLE;
    };
}
