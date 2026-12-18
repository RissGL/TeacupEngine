#ifndef TEACUPENGINE_VULKANRENDER_H
#define TEACUPENGINE_VULKANRENDER_H

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include "Base/VulkanDevice.h"
#include "VulkanSwapChain.h"
#include "Tcpch.h"
#include "VulkanFrameBufferSet.h"
#include "VulkanFrameContext.h"
#include "VulkanRenderPass.h"

namespace Teacup
{
    class VulkanRender
    {
    public:
        VulkanRender(VulkanDevice& device, VkExtent2D extent);
        ~VulkanRender();

        VulkanRender(const VulkanRender&) = delete;
        VulkanRender& operator=(const VulkanRender&) = delete;

        void Init();
        void Shutdown();

        bool BeginFrame();          // acquire + begin command buffer

        void BeginSwapChainPass();  // begin swapchain render pass
        void EndSwapChainPass();

        void EndFrame();            // end command buffer + submit + present

        VkCommandBuffer GetCommandBuffer() const
        {
            return m_CommandBuffer;
        }

        uint32_t GetFrameIndex() const
        {
            return m_FrameContext
                ? m_FrameContext->GetCurrentFrameIndex()
                : 0;
        }

        void OnWindowResized(uint32_t width, uint32_t height);

        VkRenderPass GetRenderPass() const
        {
            return m_RenderPass ? m_RenderPass->GetRenderPass()
                                : VK_NULL_HANDLE;
        }

        VkExtent2D GetExtent() const
        {
            return m_Extent;
        }

        uint32_t GetImageCount() const
        {
            return m_SwapChain
                ? static_cast<uint32_t>(m_SwapChain->GetImageCount())
                : 0;
        }

        using OverlayCallback = std::function<void(VkCommandBuffer)>;

        void SetOverlayCallback(OverlayCallback callback)
        {
            m_OverlayCallback = std::move(callback);
        }

        void ClearOverlayCallback()
        {
            m_OverlayCallback = nullptr;
        }

    private:
        void CreateRenderPass();
        void CreateFramebuffers();
        void RecreateSwapChain(VkExtent2D extent);
        void CreateFrameContext();

        VulkanDevice& m_Device;

        VkExtent2D m_Extent{};
        VkExtent2D m_PendingExtent{};
        bool m_ResizePending = false;
        bool m_FrameActive = false;
        bool m_SwapChainPassActive = false;

        uint32_t m_ImageIndex = 0;
        VkCommandBuffer m_CommandBuffer = VK_NULL_HANDLE;

        UniPtr<VulkanSwapChain> m_SwapChain;
        UniPtr<VulkanFrameBufferSet> m_FrameBufferSet;
        UniPtr<VulkanRenderPass> m_RenderPass;
        UniPtr<VulkanFrameContext> m_FrameContext;

        OverlayCallback m_OverlayCallback;
    };
}

#endif // TEACUPENGINE_VULKANRENDER_H
