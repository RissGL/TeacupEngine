//
// Created by 30205 on 2026/12/20.
//

#ifndef TEACUPENGINE_RENDERPIPELINE2D_H
#define TEACUPENGINE_RENDERPIPELINE2D_H

#include "Platform/Vulkan/Base/VulkanDevice.h"

#include <vector>

namespace Teacup
{
    class VulkanBuffer;
    class Scene2D;
    class VulkanGBuffer;
    class VulkanRenderTarget;
    class VulkanFullscreenPass;
    class VulkanDirectProbePass;
    class VulkanDirectCompositePass;
    class VulkanGIProbePass;

    struct RenderPipeline2DConfig
    {
        VulkanDevice* Device = nullptr;
        VkRenderPass SwapChainRenderPass = VK_NULL_HANDLE;
        VkExtent2D Extent{};
    };
    class RenderPipeline2D final
    {
    public:
        RenderPipeline2D();
        ~RenderPipeline2D();

        RenderPipeline2D(const RenderPipeline2D&) = delete;
        RenderPipeline2D& operator=(const RenderPipeline2D&) = delete;

        void Init(const RenderPipeline2DConfig& config);
        void Shutdown();

        void OnResize(VkExtent2D extent);
        void OnSwapChainRenderPassRecreated(VkRenderPass renderPass);

        void RenderOffscreen(
            Scene2D &scene,
            VkCommandBuffer commandBuffer,
            uint32_t frameIndex);

        // 临时G-Buffer Albedo -> Swapchain
        // TODO: 改成 LitTarget -> Swapchain
        void CompositeToSwapChain(
            VkCommandBuffer commandBuffer,
            VkExtent2D extent,
            uint32_t frameIndex);

        VkExtent2D GetExtent() const { return m_Extent; }

        VkImageView GetSceneImageView(uint32_t frameIndex) const;

    private:
        VulkanDevice* m_Device = nullptr;
        VkRenderPass m_SwapChainRenderPass = VK_NULL_HANDLE;
        VkExtent2D m_Extent{};

        std::vector<UniPtr<VulkanGBuffer>> m_GBuffers;
        UniPtr<VulkanFullscreenPass> m_CompositePass;
        std::vector<UniPtr<VulkanBuffer>> m_LightBuffers;
        std::vector<UniPtr<VulkanBuffer>> m_OccluderBuffers;
        std::vector<UniPtr<VulkanRenderTarget>> m_DirectProbeTargets;
        UniPtr<VulkanDirectProbePass> m_DirectProbePass;
        std::vector<UniPtr<VulkanRenderTarget>> m_GIProbeTargets;
        UniPtr<VulkanGIProbePass> m_GIProbePass;
        std::vector<UniPtr<VulkanRenderTarget>> m_LitTargets;
        UniPtr<VulkanDirectCompositePass> m_DirectCompositePass;
        VkExtent2D m_DirectProbeExtent{};
        VkExtent2D m_GIProbeExtent{};
    };


} // Teacup

#endif //TEACUPENGINE_RENDERPIPELINE2D_H
