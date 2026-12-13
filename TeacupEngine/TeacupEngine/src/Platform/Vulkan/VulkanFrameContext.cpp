//
// Created by 30205 on 2026/12/11.
//

#include "VulkanFrameContext.h"
#include "Base/VulkanDevice.h"

namespace Teacup
{
    VulkanFrameContext::VulkanFrameContext(VulkanDevice &device,uint32_t imageCount)
    :m_Device(device)
    {
        Init(imageCount);
    }

    VulkanFrameContext::~VulkanFrameContext()
    {
        Destroy();
    }

    void VulkanFrameContext::Destroy()
    {
        for (auto semaphore : m_ImageAvailableSemaphores)
        {
            if (semaphore != VK_NULL_HANDLE)
                vkDestroySemaphore(
                    m_Device.GetVulkanDevice(), semaphore, nullptr);
        }
        m_ImageAvailableSemaphores.clear();

        for (auto semaphore : m_RenderFinishedSemaphores)
        {
            if (semaphore != VK_NULL_HANDLE)
                vkDestroySemaphore(
                    m_Device.GetVulkanDevice(), semaphore, nullptr);
        }
        m_RenderFinishedSemaphores.clear();

        for (auto fence : m_InFlightFences)
        {
            if (fence != VK_NULL_HANDLE)
                vkDestroyFence(
                    m_Device.GetVulkanDevice(), fence, nullptr);
        }
        m_InFlightFences.clear();

        m_ImagesInFlight.clear();
        m_CurrentFrame = 0;

        vkFreeCommandBuffers(
            m_Device.GetVulkanDevice(),
            m_Device.GetCommandPool(),
            static_cast<uint32_t>(m_CommandBuffers.size()),
            m_CommandBuffers.data());

        m_CommandBuffers.clear();

    }

    VkResult VulkanFrameContext::SubmitCommandBuffers(const VkCommandBuffer *buffers, uint32_t *imageIndex,VulkanSwapChain& swapChain)
    {
        if (m_ImagesInFlight[*imageIndex] != VK_NULL_HANDLE) {
            vkWaitForFences(m_Device.GetVulkanDevice(), 1, &m_ImagesInFlight[*imageIndex], VK_TRUE, UINT64_MAX);
        }
        m_ImagesInFlight[*imageIndex] = m_InFlightFences[m_CurrentFrame];

        VkSubmitInfo submitInfo = {};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

        VkSemaphore waitSemaphores[] = {m_ImageAvailableSemaphores[m_CurrentFrame]};
        VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSemaphores;
        submitInfo.pWaitDstStageMask = waitStages;

        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = buffers;

        VkSemaphore signalSemaphores[] = {
            m_RenderFinishedSemaphores[*imageIndex]
        };
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSemaphores;

        vkResetFences(m_Device.GetVulkanDevice(), 1, &m_InFlightFences[m_CurrentFrame]);
        if (vkQueueSubmit(m_Device.GetGraphicsQueue(), 1, &submitInfo, m_InFlightFences[m_CurrentFrame]) !=
            VK_SUCCESS) {
            throw std::runtime_error("failed to submit draw command buffer!");
            }

        VkPresentInfoKHR presentInfo = {};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = signalSemaphores;

        VkSwapchainKHR swapChains[] = {swapChain.GetSwapChain()};
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = swapChains;

        presentInfo.pImageIndices = imageIndex;

        const VkResult result =
            vkQueuePresentKHR(
                m_Device.GetPresentQueue(),
                &presentInfo);

        m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;

        // OUT_OF_DATE and SUBOPTIMAL are normal swapchain states.
        // VulkanRender handles them by recreating the swapchain.
        return result;
    }

    VkResult VulkanFrameContext::AcquireNextImage(uint32_t *imageIndex,VulkanSwapChain& swapChain)
    {
        vkWaitForFences(
            m_Device.GetVulkanDevice(),
            1,
            &m_InFlightFences[m_CurrentFrame],
            VK_TRUE,
            std::numeric_limits<uint64_t>::max());

        VkResult result = vkAcquireNextImageKHR(
            m_Device.GetVulkanDevice(),
            swapChain.GetSwapChain(),
            std::numeric_limits<uint64_t>::max(),
            m_ImageAvailableSemaphores[m_CurrentFrame], // must be a not signaled semaphore
            VK_NULL_HANDLE,
            imageIndex);

        return result;
    }

    void VulkanFrameContext::CreateCommandBuffers()
    {
        m_CommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);
        VkCommandBufferAllocateInfo cmdBufAllocInfo = {};
        cmdBufAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cmdBufAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cmdBufAllocInfo.commandPool = m_Device.GetCommandPool();

        cmdBufAllocInfo.commandBufferCount =
                static_cast<uint32_t>(m_CommandBuffers.size());
        if (IsVkError(vkAllocateCommandBuffers
                (m_Device.GetVulkanDevice(), &cmdBufAllocInfo, m_CommandBuffers.data())) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate command buffers");
        }
    }

    void VulkanFrameContext::Init(uint32_t imageCount)
    {
        m_ImageAvailableSemaphores.assign(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
        m_InFlightFences.assign(MAX_FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
        m_RenderFinishedSemaphores.assign(imageCount, VK_NULL_HANDLE);
        m_ImagesInFlight.assign(imageCount, VK_NULL_HANDLE);

        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
        {
            vkCreateSemaphore(
                m_Device.GetVulkanDevice(),
                &semaphoreInfo,
                nullptr,
                &m_ImageAvailableSemaphores[i]);

            vkCreateFence(
                m_Device.GetVulkanDevice(),
                &fenceInfo,
                nullptr,
                &m_InFlightFences[i]);
        }

        for (size_t i = 0; i <imageCount; ++i)
        {
            vkCreateSemaphore(
                m_Device.GetVulkanDevice(),
                &semaphoreInfo,
                nullptr,
                &m_RenderFinishedSemaphores[i]);
        }

        m_ImagesInFlight.assign(imageCount, VK_NULL_HANDLE);
        m_CurrentFrame = 0;

        CreateCommandBuffers();
    }

} // Teacup