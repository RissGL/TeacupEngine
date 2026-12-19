#pragma once

#include "Base/VulkanDevice.h"

#include <vector>

namespace Teacup
{
    class VulkanRenderTarget;

    class VulkanFullscreenPass final
    {
    public:
        VulkanFullscreenPass(
            VulkanDevice& device,
            VkRenderPass swapChainRenderPass,
            VkExtent2D extent);

        ~VulkanFullscreenPass();

        VulkanFullscreenPass(const VulkanFullscreenPass&) = delete;
        VulkanFullscreenPass& operator=(const VulkanFullscreenPass&) = delete;

        void SetSource(
            const VulkanRenderTarget& target,
            uint32_t frameIndex);

        void SetSource(
            VkImageView imageView,
            VkSampler sampler,
            uint32_t frameIndex);

        void Render(
            VkCommandBuffer commandBuffer,
            VkExtent2D extent,
            uint32_t frameIndex);

        void OnResize(VkExtent2D extent);

        void OnRenderPassRecreated(VkRenderPass swapChainRenderPass);

    private:
        void CreateDescriptorSetLayout();
        void CreateDescriptorSet();
        void CreatePipeline();
        void DestroyPipeline();

        VulkanDevice& m_Device;

        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
        VkExtent2D m_Extent{};

        VkDescriptorSetLayout m_DescriptorSetLayout =
            VK_NULL_HANDLE;
    VkDescriptorPool m_DescriptorPool =
        VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> m_DescriptorSets;

        VkPipelineLayout m_PipelineLayout =
            VK_NULL_HANDLE;
        VkPipeline m_Pipeline =
            VK_NULL_HANDLE;
    };
}
