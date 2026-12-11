//
// Created by 30205 on 2026/12/7.
//

#include "VulkanRender.h"

namespace Teacup
{
    void VulkanRender::CreateRenderPass()
    {
        m_RenderPass=CreateUniPtr<VulkanRenderPass>(m_Device,m_SwapChain->GetSwapChainImageFormat(),m_SwapChain->FindDepthFormat());
    }

    VulkanRender::VulkanRender(VulkanDevice &device, VkExtent2D extent2D):m_Device(device),m_Extent2D(extent2D)
    {
    }

    VulkanRender::~VulkanRender()
    {
        Shutdown();
    }

    void VulkanRender::CreateCommandBuffers()
    {
        m_CommandBuffers.resize(m_SwapChain->imageCount());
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

        for (int i = 0; i < m_CommandBuffers.size(); i++)
        {
            VkCommandBufferBeginInfo cmdBufBeginInfo = {};
            cmdBufBeginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            if (IsVkError(vkBeginCommandBuffer(m_CommandBuffers[i], &cmdBufBeginInfo)))
            {
                throw std::runtime_error("failed to begin recording command buffer");
            }
            VkRenderPassBeginInfo renderPassBeginInfo = {};
            renderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            renderPassBeginInfo.renderPass = m_RenderPass->GetRenderPass();
            renderPassBeginInfo.framebuffer = m_FrameBufferSet->GetFramebuffer(i);

            renderPassBeginInfo.renderArea.offset = { 0, 0 };
            renderPassBeginInfo.renderArea.extent = m_SwapChain->GetSwapChainExtent();

            std::array<VkClearValue,2> clearValues = {};
            clearValues[0].color = {0.1f, 0.1f, 0.2f, 1.0f};
            clearValues[1].depthStencil = {1.0f, 0};

            renderPassBeginInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
            renderPassBeginInfo.pClearValues = clearValues.data();

            vkCmdBeginRenderPass(m_CommandBuffers[i], &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
            m_Pipeline->Bind(m_CommandBuffers[i]);
            m_Mesh->Bind(m_CommandBuffers[i]);
            m_Mesh->Draw(m_CommandBuffers[i]);
            vkCmdEndRenderPass(m_CommandBuffers[i]);

            if (IsVkError(vkEndCommandBuffer(m_CommandBuffers[i])))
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
        if (IsVkError(vkCreatePipelineLayout(m_Device.GetVulkanDevice(),&pif,nullptr,&m_PipelineLayout))!=VK_SUCCESS)
            TC_CORE_ERROR("vkCreatePipelineLayout failed");
    }

    void VulkanRender::CreatePipeline()
    {
        auto pipelineConfig=VulkanPipeline::DefaultPipelineConfigInfo(m_SwapChain->width(),m_SwapChain->height());
        pipelineConfig.renderPass = m_RenderPass->GetRenderPass();
        pipelineConfig.pipelineLayout =m_PipelineLayout;
        pipelineConfig.subpass = 0;
        m_Pipeline=CreateUniPtr<VulkanPipeline>(m_Device,"shaders/simple.vert.spv",
            "shaders/simple.frag.spv",pipelineConfig);
    }

    void VulkanRender::CreateFramebuffers()
    {
        m_FrameBufferSet=CreateUniPtr<VulkanFrameBufferSet>(*m_SwapChain,m_Device,*m_RenderPass);
        m_FrameBufferSet->Create();
    }

    void VulkanRender::RecreateSwapChain(VkExtent2D extent)
    {
        vkDeviceWaitIdle(m_Device.GetVulkanDevice());

        vkFreeCommandBuffers(
            m_Device.GetVulkanDevice(),
            m_Device.GetCommandPool(),
            static_cast<uint32_t>(m_CommandBuffers.size()),
            m_CommandBuffers.data());

        m_CommandBuffers.clear();

        m_FrameBufferSet->Destroy();
        m_SwapChain->RecreateSwapChain(extent);

        m_FrameBufferSet->Create();
        m_Pipeline.reset();
        //CreatePipelineLayout();
        CreatePipeline();
        CreateCommandBuffers();
    }

    void VulkanRender::Init()
    {
        m_SwapChain=CreateUniPtr<VulkanSwapChain>(m_Device,m_Extent2D);
        CreateRenderPass();
        CreatePipelineLayout();
        CreatePipeline();
        CreateFramebuffers();

        std::vector<VulkanMesh::Vertex> vertices =
        {
            {{0.0f, -0.5}, {0.0f, 0.0f, 1.0f}},
            {{-0.5f, 0.5f}, {1.0f, 0.0f, 0.0f}},
            {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}}
        };

        LoadMesh(vertices);

        CreateCommandBuffers();
    }

    void VulkanRender::Shutdown()
    {
        if (m_Device.GetVulkanDevice()!=VK_NULL_HANDLE) {
            vkDeviceWaitIdle(m_Device.GetVulkanDevice());
        }

        m_FrameBufferSet.reset();
        m_Mesh.reset();
        m_Pipeline.reset();

        if (!m_CommandBuffers.empty())
        {
            vkFreeCommandBuffers(
             m_Device.GetVulkanDevice()
             ,m_Device.GetCommandPool(),
             static_cast<uint32_t>(m_CommandBuffers.size()),
             m_CommandBuffers.data());

            m_CommandBuffers.clear();
        }

        m_RenderPass.reset();
        if (m_PipelineLayout!=VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(m_Device.GetVulkanDevice(),m_PipelineLayout,nullptr);
            m_PipelineLayout=VK_NULL_HANDLE;
        }

        m_SwapChain.reset();
    }

    void VulkanRender::BeginFrame()
    {
    }

    void VulkanRender::EndFrame()
    {
    }

    void VulkanRender::Draw()
    {
        uint32_t imageIndex = 0;

        VkResult result = m_SwapChain->AcquireNextImage(&imageIndex);

        if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
            throw std::runtime_error("failed to acquire swapchain image");

        VkCommandBuffer commandBuffer = m_CommandBuffers[imageIndex];

        result = m_SwapChain->SubmitCommandBuffers(
            &commandBuffer,
            &imageIndex);

        if (result != VK_SUCCESS)
        {
            if (result == VK_ERROR_OUT_OF_DATE_KHR)
            {
                RecreateSwapChain(m_SwapChain->GetSwapChainExtent());
                return;
            }
            throw std::runtime_error("failed to submit command buffers");
        }
    }

    void VulkanRender::OnWindowResized(uint32_t width, uint32_t height)
    {
        VkExtent2D actualExtent{width,height};
        RecreateSwapChain(actualExtent);
    }

    void VulkanRender::LoadMesh(std::vector<VulkanMesh::Vertex>& vertices)
    {
        m_Mesh=CreateUniPtr<VulkanMesh>(m_Device,vertices);
    }
}
