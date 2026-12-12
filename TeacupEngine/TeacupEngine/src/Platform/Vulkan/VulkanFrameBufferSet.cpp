//
// Created by 30205 on 2026/12/11.
//

#include "VulkanFrameBufferSet.h"

#include "VulkanRenderPass.h"
#include "VulkanSwapChain.h"

namespace Teacup
{
    VulkanFrameBufferSet::VulkanFrameBufferSet(VulkanSwapChain &swapChain, VulkanDevice &device,
        VulkanRenderPass &renderPass):m_Device(device),m_RenderPass(renderPass),m_SwapChain(swapChain)
    {
    }

    VulkanFrameBufferSet::~VulkanFrameBufferSet()
    {
        Destroy();
    }

    void VulkanFrameBufferSet::Create()
    {
        CreateDepthResources();
        CreateFrameBuffers();
    }
    void VulkanFrameBufferSet::Destroy()
    {
        vkDeviceWaitIdle(m_Device.GetVulkanDevice());
        for (auto buf:m_FrameBuffers)
        {
            if (buf != VK_NULL_HANDLE)
            {
                vkDestroyFramebuffer(m_Device.GetVulkanDevice(), buf, nullptr);
                buf = VK_NULL_HANDLE;
            }
        }
        m_FrameBuffers.clear();

        for (int i = 0; i < depthImages.size(); i++) {
            vkDestroyImageView(m_Device.GetVulkanDevice(), depthImageViews[i], nullptr);
            vkDestroyImage(m_Device.GetVulkanDevice(), depthImages[i], nullptr);
            vkFreeMemory(m_Device.GetVulkanDevice(), depthImageMemorys[i], nullptr);
        }

        depthImageViews.clear();
        depthImageMemorys.clear();
        depthImages.clear();
    }


    void VulkanFrameBufferSet::CreateFrameBuffers()
    {
        m_FrameBuffers.resize(m_SwapChain.GetImageCount());
        for (size_t i = 0; i < m_SwapChain.GetImageCount(); i++)
        {
            std::array<VkImageView, 2> attachments = {m_SwapChain.GetImageView(i), depthImageViews[i]};

            VkExtent2D swapChainExtent = m_SwapChain.GetSwapChainExtent();
            VkFramebufferCreateInfo framebufferInfo = {};
            framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            framebufferInfo.renderPass = m_RenderPass.GetRenderPass();
            framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
            framebufferInfo.pAttachments = attachments.data();
            framebufferInfo.width = swapChainExtent.width;
            framebufferInfo.height = swapChainExtent.height;
            framebufferInfo.layers = 1;

            if (IsVkError(vkCreateFramebuffer(
                m_Device.GetVulkanDevice(),
                &framebufferInfo,
                nullptr,
                &m_FrameBuffers[i])))
            {
                throw std::runtime_error("failed to create framebuffer!");
            }
        }
    }

    void VulkanFrameBufferSet::CreateDepthResources()
    {
        VkFormat depthFormat = m_SwapChain.FindDepthFormat();
        VkExtent2D swapChainExtent =m_SwapChain.GetSwapChainExtent();

        depthImages.resize(m_SwapChain.GetImageCount());
        depthImageMemorys.resize(m_SwapChain.GetImageCount());
        depthImageViews.resize(m_SwapChain.GetImageCount());

        for (int i = 0; i < depthImages.size(); i++) {
            VkImageCreateInfo imageInfo{};
            imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
            imageInfo.imageType = VK_IMAGE_TYPE_2D;
            imageInfo.extent.width = swapChainExtent.width;
            imageInfo.extent.height = swapChainExtent.height;
            imageInfo.extent.depth = 1;
            imageInfo.mipLevels = 1;
            imageInfo.arrayLayers = 1;
            imageInfo.format = depthFormat;
            imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
            imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
            imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
            imageInfo.flags = 0;

            m_Device.CreateImageWithInfo(
                imageInfo,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                depthImages[i],
                depthImageMemorys[i]);

            VkImageViewCreateInfo viewInfo{};
            viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            viewInfo.image = depthImages[i];
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            viewInfo.format = depthFormat;
            viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
            viewInfo.subresourceRange.baseMipLevel = 0;
            viewInfo.subresourceRange.levelCount = 1;
            viewInfo.subresourceRange.baseArrayLayer = 0;
            viewInfo.subresourceRange.layerCount = 1;

            if (vkCreateImageView(m_Device.GetVulkanDevice(), &viewInfo, nullptr, &depthImageViews[i]) != VK_SUCCESS) {
                throw std::runtime_error("failed to create texture image view!");
            }
        }
    }

}
