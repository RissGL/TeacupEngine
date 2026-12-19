#include "VulkanGBuffer.h"

#include <stdexcept>
#include <vector>

namespace Teacup
{
    VulkanGBuffer::VulkanGBuffer(
        VulkanDevice& device,
        uint32_t width,
        uint32_t height)
        : m_Device(device)
        , m_Extent{width, height}
    {
        if (width == 0 || height == 0)
            throw std::runtime_error("VulkanGBuffer: invalid extent");

        const VkFormatFeatureFlags features =
            VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT |
            VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;

        m_Formats[0] = m_Device.FindSupportedFormat(
            {
                VK_FORMAT_R8G8B8A8_UNORM,
                VK_FORMAT_B8G8R8A8_UNORM,
                VK_FORMAT_R16G16B16A16_SFLOAT
            },
            VK_IMAGE_TILING_OPTIMAL,
            features);

        m_Formats[1] = m_Device.FindSupportedFormat(
            {
                VK_FORMAT_R16G16_SFLOAT,
                VK_FORMAT_R16G16_UNORM,
                VK_FORMAT_R16G16B16A16_SFLOAT
            },
            VK_IMAGE_TILING_OPTIMAL,
            features);

        m_Formats[2] = m_Device.FindSupportedFormat(
            {
                VK_FORMAT_R32G32_SFLOAT,
                VK_FORMAT_R16G16_SFLOAT,
                VK_FORMAT_R16G16B16A16_SFLOAT
            },
            VK_IMAGE_TILING_OPTIMAL,
            features);

        for (VkFormat format : m_Formats)
        {
            if (format == VK_FORMAT_UNDEFINED)
            {
                throw std::runtime_error(
                    "VulkanGBuffer: no supported attachment format");
            }
        }

        CreateRenderPass();
        CreateSampler();
        CreateResources();
    }

    VulkanGBuffer::~VulkanGBuffer()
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

    void VulkanGBuffer::Resize(uint32_t width, uint32_t height)
    {
        if (width == 0 || height == 0)
            return;

        if (m_Extent.width == width && m_Extent.height == height)
            return;

        vkDeviceWaitIdle(m_Device.GetVulkanDevice());

        DestroyResources();

        m_Extent = {width, height};
        CreateResources();
    }

    void VulkanGBuffer::CreateRenderPass()
    {
        std::array<VkAttachmentDescription, AttachmentCount> attachments{};

        for (uint32_t i = 0; i < AttachmentCount; ++i)
        {
            attachments[i].format = m_Formats[i];
            attachments[i].samples = VK_SAMPLE_COUNT_1_BIT;
            attachments[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            attachments[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            attachments[i].stencilLoadOp =
                VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            attachments[i].stencilStoreOp =
                VK_ATTACHMENT_STORE_OP_DONT_CARE;
            attachments[i].initialLayout =
                VK_IMAGE_LAYOUT_UNDEFINED;
            attachments[i].finalLayout =
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        }

        std::array<VkAttachmentReference, AttachmentCount> colorRefs{};

        for (uint32_t i = 0; i < AttachmentCount; ++i)
        {
            colorRefs[i].attachment = i;
            colorRefs[i].layout =
                VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        }

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint =
            VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = AttachmentCount;
        subpass.pColorAttachments = colorRefs.data();

        VkSubpassDependency dependency{};
        dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        dependency.dstSubpass = 0;
        dependency.srcStageMask =
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependency.srcAccessMask = 0;
        dependency.dstStageMask =
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependency.dstAccessMask =
            VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

        VkRenderPassCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        info.attachmentCount = AttachmentCount;
        info.pAttachments = attachments.data();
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
                "VulkanGBuffer: failed to create render pass");
        }
    }

    void VulkanGBuffer::CreateSampler()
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
                "VulkanGBuffer: failed to create sampler");
        }
    }

    void VulkanGBuffer::CreateResources()
    {
        for (uint32_t i = 0; i < AttachmentCount; ++i)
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
            imageInfo.format = m_Formats[i];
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
                m_Images[i],
                m_Memories[i]);

            VkImageViewCreateInfo viewInfo{};
            viewInfo.sType =
                VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            viewInfo.image = m_Images[i];
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            viewInfo.format = m_Formats[i];
            viewInfo.subresourceRange.aspectMask =
                VK_IMAGE_ASPECT_COLOR_BIT;
            viewInfo.subresourceRange.levelCount = 1;
            viewInfo.subresourceRange.layerCount = 1;

            if (vkCreateImageView(
                    m_Device.GetVulkanDevice(),
                    &viewInfo,
                    nullptr,
                    &m_ImageViews[i]) != VK_SUCCESS)
            {
                throw std::runtime_error(
                    "VulkanGBuffer: failed to create image view");
            }
        }

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType =
            VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = m_RenderPass;
        framebufferInfo.attachmentCount = AttachmentCount;
        framebufferInfo.pAttachments = m_ImageViews.data();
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
                "VulkanGBuffer: failed to create framebuffer");
        }
    }

    void VulkanGBuffer::DestroyResources()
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

        for (uint32_t i = 0; i < AttachmentCount; ++i)
        {
            if (m_ImageViews[i] != VK_NULL_HANDLE)
            {
                vkDestroyImageView(
                    m_Device.GetVulkanDevice(),
                    m_ImageViews[i],
                    nullptr);
                m_ImageViews[i] = VK_NULL_HANDLE;
            }

            if (m_Images[i] != VK_NULL_HANDLE)
            {
                vkDestroyImage(
                    m_Device.GetVulkanDevice(),
                    m_Images[i],
                    nullptr);
                m_Images[i] = VK_NULL_HANDLE;
            }

            if (m_Memories[i] != VK_NULL_HANDLE)
            {
                vkFreeMemory(
                    m_Device.GetVulkanDevice(),
                    m_Memories[i],
                    nullptr);
                m_Memories[i] = VK_NULL_HANDLE;
            }
        }
    }

    void VulkanGBuffer::BeginPass(
        VkCommandBuffer commandBuffer,
        const std::array<VkClearValue, AttachmentCount>& clearValues)
    {
        VkRenderPassBeginInfo info{};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        info.renderPass = m_RenderPass;
        info.framebuffer = m_Framebuffer;
        info.renderArea = {{0, 0}, m_Extent};
        info.clearValueCount = AttachmentCount;
        info.pClearValues = clearValues.data();

        vkCmdBeginRenderPass(
            commandBuffer,
            &info,
            VK_SUBPASS_CONTENTS_INLINE);
    }

    void VulkanGBuffer::EndPass(VkCommandBuffer commandBuffer)
    {
        vkCmdEndRenderPass(commandBuffer);
    }

    void VulkanGBuffer::TransitionToShaderRead(
        VkCommandBuffer commandBuffer)
    {
        std::array<VkImageMemoryBarrier, AttachmentCount> barriers{};

        for (uint32_t i = 0; i < AttachmentCount; ++i)
        {
            barriers[i].sType =
                VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            barriers[i].oldLayout =
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barriers[i].newLayout =
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barriers[i].srcQueueFamilyIndex =
                VK_QUEUE_FAMILY_IGNORED;
            barriers[i].dstQueueFamilyIndex =
                VK_QUEUE_FAMILY_IGNORED;
            barriers[i].image = m_Images[i];
            barriers[i].subresourceRange.aspectMask =
                VK_IMAGE_ASPECT_COLOR_BIT;
            barriers[i].subresourceRange.levelCount = 1;
            barriers[i].subresourceRange.layerCount = 1;
            barriers[i].srcAccessMask =
                VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            barriers[i].dstAccessMask =
                VK_ACCESS_SHADER_READ_BIT;
        }

        vkCmdPipelineBarrier(
            commandBuffer,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            0,
            0,
            nullptr,
            0,
            nullptr,
            AttachmentCount,
            barriers.data());
    }
}
