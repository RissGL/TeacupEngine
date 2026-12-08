//
// Created by 30205 on 2026/12/7.
//

#include "VulkanRender.h"

namespace Teacup
{
    void VulkanRender::CreateRenderPass()
    {
    }

    VulkanRender::VulkanRender(VulkanDevice &device, VkExtent2D extent2D):m_device(device),m_Extent2D(extent2D)
    {
    }

    void VulkanRender::CreateCommandBuffers()
    {
        m_CommandBuffers.resize(m_SwapChain->imageCount());
        VkCommandBufferAllocateInfo cmdBufAllocInfo = {};
        cmdBufAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cmdBufAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cmdBufAllocInfo.commandPool = m_device.GetCommandPool();

        cmdBufAllocInfo.commandBufferCount =
                static_cast<uint32_t>(m_CommandBuffers.size());
        if (!CheckVkSuccese(vkAllocateCommandBuffers
                (m_device.GetVulkanDevice(), &cmdBufAllocInfo, m_CommandBuffers.data())) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate command buffers");
        }

        for (int i = 0; i < m_CommandBuffers.size(); i++)
        {
            VkCommandBufferBeginInfo cmdBufBeginInfo = {};
            cmdBufBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            if (!CheckVkSuccese(vkBeginCommandBuffer(m_CommandBuffers[i], &cmdBufBeginInfo)))
            {
                throw std::runtime_error("failed to begin recording command buffer");
            }
            VkRenderPassBeginInfo renderPassBeginInfo = {};
            renderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            renderPassBeginInfo.renderPass = m_SwapChain->getRenderPass();
            renderPassBeginInfo.framebuffer = m_SwapChain->getFrameBuffer(i);

            renderPassBeginInfo.renderArea.offset = { 0, 0 };
            renderPassBeginInfo.renderArea.extent = m_SwapChain->getSwapChainExtent();

            std::array<VkClearValue,2> clearValues = {};
            clearValues[0].color = {0.1f, 0.1f, 0.2f, 1.0f};
            clearValues[1].depthStencil = {1.0f, 0};

            renderPassBeginInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
            renderPassBeginInfo.pClearValues = clearValues.data();

            vkCmdBeginRenderPass(m_CommandBuffers[i], &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
            m_Pipeline->Bind(m_CommandBuffers[i]);
            vkCmdDraw(m_CommandBuffers[i], 3, 1, 0, 0);
            vkCmdEndRenderPass(m_CommandBuffers[i]);

            if (!CheckVkSuccese(vkEndCommandBuffer(m_CommandBuffers[i])))
            {
                throw std::runtime_error("failed to record command buffer");
            }
        }

    }

    void VulkanRender::CreatePipelineLayout()
    {
        VkPipelineLayoutCreateInfo pif = {};
        pif.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pif.setLayoutCount = 0;
        pif.pSetLayouts = nullptr;
        pif.pushConstantRangeCount=0;
        pif.pPushConstantRanges = nullptr;
        if (!CheckVkSuccese(vkCreatePipelineLayout(m_device.GetVulkanDevice(),&pif,nullptr,&m_PipelineLayout))!=VK_SUCCESS)
            TC_CORE_ERROR("vkCreatePipelineLayout failed");
    }

    void VulkanRender::CreatePipeline()
    {
        auto pipelineConfig=VulkanPipeline::DefaultPipelineConfigInfo(m_SwapChain->width(),m_SwapChain->height());
        pipelineConfig.renderPass = m_SwapChain->getRenderPass();
        pipelineConfig.pipelineLayout =m_PipelineLayout;
        pipelineConfig.subpass = 0;
        m_Pipeline=CreateUniPtr<VulkanPipeline>(m_device,"shaders/simple.vert.spv",
            "shaders/simple.frag.spv",pipelineConfig);
    }

    void VulkanRender::Init()
    {
        m_SwapChain=CreateUniPtr<VulkanSwapChain>(m_device,m_Extent2D);
        CreateRenderPass();
        CreatePipelineLayout();
        CreatePipeline();
        CreateCommandBuffers();
    }

    void VulkanRender::Shutdown()
    {
    }

    void VulkanRender::BeginFrame()
    {
    }

    void VulkanRender::EndFrame()
    {
    }

    void VulkanRender::Draw()
    {
        uint32_t imageIndex;
        auto result=m_SwapChain->AcquireNextImage(&imageIndex);
        if (!CheckVkSuccese(result)&&result!=VK_SUBOPTIMAL_KHR)
        {
            throw std::runtime_error("failed to acquire swapchain image");
        }
        VkCommandBuffer commandBuffer = m_CommandBuffers[imageIndex];

        result = m_SwapChain->SubmitCommandBuffers(
            &commandBuffer,
            &imageIndex);
        if (!CheckVkSuccese(result))
        {
            throw std::runtime_error("failed to submit command buffers");
        }
    }
}
