#pragma once

#include "Base/VulkanDevice.h"

#include <glm/glm.hpp>
#include <vector>

namespace Teacup
{
    class VulkanGIProbePass final
    {
    public:
        VulkanGIProbePass(
            VulkanDevice& device,
            VkRenderPass giRenderPass,
            VkExtent2D extent);

        ~VulkanGIProbePass();

        VulkanGIProbePass(const VulkanGIProbePass&) = delete;
        VulkanGIProbePass& operator=(const VulkanGIProbePass&) = delete;

        void SetSource(
            VkImageView directProbeView,
            VkSampler directProbeSampler,
            VkBuffer occluderBuffer,
            uint32_t occluderCount,
            const glm::mat4& inverseViewProjection,
            uint32_t frameIndex);

        void Render(
            VkCommandBuffer commandBuffer,
            VkExtent2D extent,
            uint32_t frameIndex);

        void OnResize(VkExtent2D extent);

        void OnRenderPassRecreated(VkRenderPass renderPass);

    private:
        struct PushConstants
        {
            glm::mat4 InverseViewProjection{1.0f};
            int OccluderCount = 0;
            int RayCount = 16;
            float MaxDistance = 10.0f;
            float Padding = 0.0f;
        };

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

        std::vector<PushConstants> m_PushConstants;
    };
}
