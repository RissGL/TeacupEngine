#pragma once

#include "Base/VulkanDevice.h"

namespace Teacup
{
    class VulkanRenderTarget final
    {
    public:
        VulkanRenderTarget(
            VulkanDevice& device,
            uint32_t width,
            uint32_t height,
            VkFormat format = VK_FORMAT_R16G16B16A16_SFLOAT);

        ~VulkanRenderTarget();

        VulkanRenderTarget(const VulkanRenderTarget&) = delete;
        VulkanRenderTarget& operator=(const VulkanRenderTarget&) = delete;

        void Resize(uint32_t width, uint32_t height);

        VkRenderPass GetRenderPass() const
        {
            return m_RenderPass;
        }

        VkFramebuffer GetFramebuffer() const
        {
            return m_Framebuffer;
        }

        VkImageView GetImageView() const
        {
            return m_ImageView;
        }

        VkSampler GetSampler() const
        {
            return m_Sampler;
        }

        VkExtent2D GetExtent() const
        {
            return m_Extent;
        }

        VkFormat GetFormat() const
        {
            return m_Format;
        }

        void BeginPass(
            VkCommandBuffer commandBuffer,
            const VkClearValue& clearValue);

        void EndPass(VkCommandBuffer commandBuffer);

        // RenderPass 结束后保证后续 fragment shader 能读取这张图。
        void TransitionToShaderRead(VkCommandBuffer commandBuffer);

    private:
        void CreateRenderPass();
        void CreateSampler();
        void CreateResources();
        void DestroyResources();

        VulkanDevice& m_Device;

        VkFormat m_Format = VK_FORMAT_R16G16B16A16_SFLOAT;
        VkExtent2D m_Extent{};

        VkImage m_Image = VK_NULL_HANDLE;
        VkDeviceMemory m_Memory = VK_NULL_HANDLE;
        VkImageView m_ImageView = VK_NULL_HANDLE;
        VkSampler m_Sampler = VK_NULL_HANDLE;

        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
        VkFramebuffer m_Framebuffer = VK_NULL_HANDLE;
    };
}
