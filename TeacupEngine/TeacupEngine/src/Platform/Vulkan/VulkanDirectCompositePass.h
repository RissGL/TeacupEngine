 #pragma once

#include "Base/VulkanDevice.h"

#include <glm/glm.hpp>
#include <vector>

namespace Teacup
{
    class VulkanDirectCompositePass final
    {
    public:
        VulkanDirectCompositePass(
            VulkanDevice& device,
            VkRenderPass litRenderPass,
            VkExtent2D extent);

        ~VulkanDirectCompositePass();

        VulkanDirectCompositePass(
            const VulkanDirectCompositePass&) = delete;
        VulkanDirectCompositePass& operator=(
            const VulkanDirectCompositePass&) = delete;

        void SetSource(
            VkImageView albedoView,
            VkSampler albedoSampler,
            VkImageView directView,
            VkSampler directSampler,
            VkImageView indirectView,
            VkSampler indirectSampler,
            uint32_t frameIndex);

        void Render(
            VkCommandBuffer commandBuffer,
            VkExtent2D extent,
            const glm::vec4& ambient,
            uint32_t frameIndex);

        void OnResize(VkExtent2D extent);
        void OnRenderPassRecreated(VkRenderPass renderPass);

    private:
        void CreateDescriptorSetLayout();
        void CreateDescriptorSet();
        void CreatePipeline();
        void DestroyPipeline();

        VulkanDevice& m_Device;

        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
        VkExtent2D m_Extent{};

        VkDescriptorSetLayout m_DescriptorSetLayout = VK_NULL_HANDLE;
        VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
        std::vector<VkDescriptorSet> m_DescriptorSets;

        VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
        VkPipeline m_Pipeline = VK_NULL_HANDLE;
    };
}
