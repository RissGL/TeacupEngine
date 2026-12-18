#include "VulkanRender.h"

#include "VulkanFrameBufferSet.h"
#include "VulkanRenderPass.h"

#include <array>
#include <stdexcept>

namespace Teacup
{
    VulkanRender::VulkanRender(VulkanDevice& device, VkExtent2D extent)
        : m_Device(device)
        , m_Extent(extent)
    {
    }

    VulkanRender::~VulkanRender()
    {
        Shutdown();
    }

    void VulkanRender::CreateRenderPass()
    {
        m_RenderPass = CreateUniPtr<VulkanRenderPass>(
            m_Device,
            m_SwapChain->GetSwapChainImageFormat(),
            m_SwapChain->FindDepthFormat());
    }

    void VulkanRender::CreateFramebuffers()
    {
        m_FrameBufferSet = CreateUniPtr<VulkanFrameBufferSet>(
            *m_SwapChain,
            m_Device,
            *m_RenderPass);

        m_FrameBufferSet->Create();
    }

    void VulkanRender::CreateFrameContext()
    {
        m_FrameContext = CreateUniPtr<VulkanFrameContext>(
            m_Device,
            static_cast<uint32_t>(m_SwapChain->GetImageCount()));
    }

    void VulkanRender::RecreateSwapChain(VkExtent2D extent)
    {
        if (!m_SwapChain)
            return;

        vkDeviceWaitIdle(m_Device.GetVulkanDevice());

        const VkFormat oldFormat =
            m_SwapChain->GetSwapChainImageFormat();

        if (m_FrameBufferSet)
            m_FrameBufferSet->Destroy();

        m_SwapChain->RecreateSwapChain(extent);

        if (m_SwapChain->GetSwapChainImageFormat() != oldFormat)
        {
            // FrameBufferSet 持有 RenderPass 的引用，render pass 重建后
            // 不能继续复用旧的 framebuffer set。
            m_FrameBufferSet.reset();
            m_RenderPass.reset();
            CreateRenderPass();
            CreateFramebuffers();
        }
        else
        {
            m_FrameBufferSet->Create();
        }

        m_FrameContext.reset();
        CreateFrameContext();

        m_Extent = m_SwapChain->GetSwapChainExtent();
    }

    void VulkanRender::Init()
    {
        m_SwapChain = CreateUniPtr<VulkanSwapChain>(
            m_Device,
            m_Extent);

        CreateFrameContext();
        CreateRenderPass();
        CreateFramebuffers();

        m_Extent = m_SwapChain->GetSwapChainExtent();
    }

    void VulkanRender::Shutdown()
    {
        if (m_Device.GetVulkanDevice() != VK_NULL_HANDLE)
            vkDeviceWaitIdle(m_Device.GetVulkanDevice());

        m_FrameBufferSet.reset();
        m_FrameContext.reset();
        m_RenderPass.reset();
        m_SwapChain.reset();

        m_CommandBuffer = VK_NULL_HANDLE;
        m_FrameActive = false;
        m_SwapChainPassActive = false;
    }

    bool VulkanRender::BeginFrame()
    {
        if (!m_SwapChain || !m_FrameContext ||
            !m_RenderPass || !m_FrameBufferSet)
        {
            return false;
        }

        if (m_ResizePending)
        {
            m_ResizePending = false;
            RecreateSwapChain(m_PendingExtent);
        }

        const VkResult acquire =
            m_FrameContext->AcquireNextImage(
                &m_ImageIndex,
                *m_SwapChain);

        if (acquire == VK_ERROR_OUT_OF_DATE_KHR ||
            acquire == VK_SUBOPTIMAL_KHR)
        {
            m_ResizePending = true;
            m_PendingExtent = m_Extent;
            return false;
        }

        if (acquire != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanRender::BeginFrame: acquire failed");
        }

        m_CommandBuffer =
            m_FrameContext->GetCommandBuffer();

        vkResetCommandBuffer(m_CommandBuffer, 0);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType =
            VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        if (vkBeginCommandBuffer(
                m_CommandBuffer,
                &beginInfo) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanRender::BeginFrame: begin command buffer failed");
        }

        m_FrameActive = true;
        m_SwapChainPassActive = false;
        return true;
    }

    void VulkanRender::BeginSwapChainPass()
    {
        if (!m_FrameActive || m_SwapChainPassActive)
            return;

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType =
            VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass =
            m_RenderPass->GetRenderPass();
        renderPassInfo.framebuffer =
            m_FrameBufferSet->GetFramebuffer(m_ImageIndex);
        renderPassInfo.renderArea.extent =
            m_SwapChain->GetSwapChainExtent();

        std::array<VkClearValue, 2> clearValues{};
        clearValues[0].color = {0.1f, 0.1f, 0.2f, 1.0f};
        clearValues[1].depthStencil = {1.0f, 0};

        renderPassInfo.clearValueCount =
            static_cast<uint32_t>(clearValues.size());
        renderPassInfo.pClearValues =
            clearValues.data();

        vkCmdBeginRenderPass(
            m_CommandBuffer,
            &renderPassInfo,
            VK_SUBPASS_CONTENTS_INLINE);

        m_SwapChainPassActive = true;
    }

    void VulkanRender::EndSwapChainPass()
    {
        if (!m_SwapChainPassActive)
            return;

        vkCmdEndRenderPass(m_CommandBuffer);
        m_SwapChainPassActive = false;
    }

    void VulkanRender::EndFrame()
    {
        if (!m_FrameActive)
            return;

        if (m_OverlayCallback && m_SwapChainPassActive)
            m_OverlayCallback(m_CommandBuffer);

        EndSwapChainPass();
        vkEndCommandBuffer(m_CommandBuffer);

        const VkResult present =
            m_FrameContext->SubmitCommandBuffers(
                &m_CommandBuffer,
                &m_ImageIndex,
                *m_SwapChain);

        m_FrameActive = false;
        m_SwapChainPassActive = false;
        m_CommandBuffer = VK_NULL_HANDLE;

        if (present == VK_ERROR_OUT_OF_DATE_KHR ||
            present == VK_SUBOPTIMAL_KHR)
        {
            m_ResizePending = true;
            m_PendingExtent = m_Extent;
        }
        else if (present != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanRender::EndFrame: present failed");
        }
    }

    void VulkanRender::OnWindowResized(uint32_t width, uint32_t height)
    {
        if (width == 0 || height == 0)
            return;

        m_PendingExtent = { width, height };
        m_ResizePending = true;
    }
}
