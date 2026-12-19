#include "VulkanRenderTarget.h"

#include <array>
#include <stdexcept>
#include <vector>

namespace Teacup
{
    VulkanRenderTarget::VulkanRenderTarget(
        VulkanDevice& device,
        uint32_t width,
        uint32_t height,
        VkFormat format)
        : m_Device(device)
        , m_Extent{width, height}
    {
        if (width == 0 || height == 0)
            throw std::runtime_error("VulkanRenderTarget: invalid extent");

        const std::vector<VkFormat> candidates = {
            format,
            VK_FORMAT_R8G8B8A8_UNORM,
            VK_FORMAT_B8G8R8A8_UNORM
        };

        m_Format = m_Device.FindSupportedFormat(
            candidates,
            VK_IMAGE_TILING_OPTIMAL,
            VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT |
            VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);

        if (m_Format == VK_FORMAT_UNDEFINED)
        {
            throw std::runtime_error(
                "VulkanRenderTarget: no supported color format");
        }

        CreateRenderPass();
        CreateSampler();
        CreateResources();
    }

    VulkanRenderTarget::~VulkanRenderTarget()
    {
        if (m_Device.GetVulkanDevice() != VK_NULL_HANDLE)
            vkDeviceWaitIdle(m_Device.GetVulkanDevice());

        DestroyResources();

        if (m_Sampler != VK_NULL_HANDLE)
        {
            vkDestroySampler(
                m_Device.GetVulkanDevice(),
                m_Sampler,
                nullptr);
            m_Sampler = VK_NULL_HANDLE;
        }

        if (m_RenderPass != VK_NULL_HANDLE)
        {
            vkDestroyRenderPass(
                m_Device.GetVulkanDevice(),
                m_RenderPass,
                nullptr);
            m_RenderPass = VK_NULL_HANDLE;
        }
    }

    void VulkanRenderTarget::Resize(uint32_t width, uint32_t height)
    {
        if (width == 0 || height == 0)
            return;

        if (m_Extent.width == width && m_Extent.height == height)
            return;

        vkDeviceWaitIdle(m_Device.GetVulkanDevice());

        DestroyResources();

        m_Extent = { width, height };
        CreateResources();
    }

    void VulkanRenderTarget::CreateRenderPass()
    {
        VkAttachmentDescription colorAttachment{};
        colorAttachment.format = m_Format;
        colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colorAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkAttachmentReference colorReference{};
        colorReference.attachment = 0;
        colorReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colorReference;

        VkSubpassDependency dependency{};
        dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        dependency.dstSubpass = 0;
        dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependency.srcAccessMask = 0;
        dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

        VkRenderPassCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        info.attachmentCount = 1;
        info.pAttachments = &colorAttachment;
        info.subpassCount = 1;
        info.pSubpasses = &subpass;
        info.dependencyCount = 1;
        info.pDependencies = &dependency;

        if (vkCreateRenderPass(
                m_Device.GetVulkanDevice(),
                &info,
                nullptr,
                &m_RenderPass) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanRenderTarget: failed to create render pass");
        }
    }

    void VulkanRenderTarget::CreateSampler()
    {
        VkSamplerCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        info.magFilter = VK_FILTER_LINEAR;
        info.minFilter = VK_FILTER_LINEAR;
        info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.maxLod = 0.0f;

        if (vkCreateSampler(
                m_Device.GetVulkanDevice(),
                &info,
                nullptr,
                &m_Sampler) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanRenderTarget: failed to create sampler");
        }
    }

    void VulkanRenderTarget::CreateResources()
    {
        VkImageCreateInfo imageInfo{};
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent = {
            m_Extent.width,
            m_Extent.height,
            1
        };
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.format = m_Format;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageInfo.usage =
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
            VK_IMAGE_USAGE_SAMPLED_BIT;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        m_Device.CreateImageWithInfo(
            imageInfo,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            m_Image,
            m_Memory);

        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = m_Image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = m_Format;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;

        if (vkCreateImageView(
                m_Device.GetVulkanDevice(),
                &viewInfo,
                nullptr,
                &m_ImageView) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanRenderTarget: failed to create image view");
        }

        std::array<VkImageView, 1> attachments = {
            m_ImageView
        };

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = m_RenderPass;
        framebufferInfo.attachmentCount =
            static_cast<uint32_t>(attachments.size());
        framebufferInfo.pAttachments = attachments.data();
        framebufferInfo.width = m_Extent.width;
        framebufferInfo.height = m_Extent.height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(
                m_Device.GetVulkanDevice(),
                &framebufferInfo,
                nullptr,
                &m_Framebuffer) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanRenderTarget: failed to create framebuffer");
        }
    }

    void VulkanRenderTarget::DestroyResources()
    {
        if (m_Device.GetVulkanDevice() == VK_NULL_HANDLE)
            return;

        if (m_Framebuffer != VK_NULL_HANDLE)
        {
            vkDestroyFramebuffer(
                m_Device.GetVulkanDevice(),
                m_Framebuffer,
                nullptr);
            m_Framebuffer = VK_NULL_HANDLE;
        }

        if (m_ImageView != VK_NULL_HANDLE)
        {
            vkDestroyImageView(
                m_Device.GetVulkanDevice(),
                m_ImageView,
                nullptr);
            m_ImageView = VK_NULL_HANDLE;
        }

        if (m_Image != VK_NULL_HANDLE)
        {
            vkDestroyImage(
                m_Device.GetVulkanDevice(),
                m_Image,
                nullptr);
            m_Image = VK_NULL_HANDLE;
        }

        if (m_Memory != VK_NULL_HANDLE)
        {
            vkFreeMemory(
                m_Device.GetVulkanDevice(),
                m_Memory,
                nullptr);
            m_Memory = VK_NULL_HANDLE;
        }
    }

    void VulkanRenderTarget::BeginPass(
        VkCommandBuffer commandBuffer,
        const VkClearValue& clearValue)
    {
        VkRenderPassBeginInfo info{};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        info.renderPass = m_RenderPass;
        info.framebuffer = m_Framebuffer;
        info.renderArea = { {0, 0}, m_Extent };
        info.clearValueCount = 1;
        info.pClearValues = &clearValue;

        vkCmdBeginRenderPass(
            commandBuffer,
            &info,
            VK_SUBPASS_CONTENTS_INLINE);
    }

    void VulkanRenderTarget::EndPass(VkCommandBuffer commandBuffer)
    {
        vkCmdEndRenderPass(commandBuffer);
    }

    void VulkanRenderTarget::TransitionToShaderRead(
        VkCommandBuffer commandBuffer)
    {
        VkImageMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = m_Image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.layerCount = 1;
        barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        vkCmdPipelineBarrier(
            commandBuffer,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            0,
            0,
            nullptr,
            0,
            nullptr,
            1,
            &barrier);
    }
}
