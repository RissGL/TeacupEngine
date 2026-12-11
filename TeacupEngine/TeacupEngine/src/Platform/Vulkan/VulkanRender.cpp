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

        m_FrameBufferSet->Destroy();

        m_SwapChain->RecreateSwapChain(extent);

        m_FrameBufferSet->Create();
        m_FrameContext.reset();
        CreateFrameContext();
        m_Pipeline.reset();
        CreatePipeline();
    }

    void VulkanRender::CreateFrameContext()
    {
        m_FrameContext=CreateUniPtr<VulkanFrameContext>(m_Device,*m_SwapChain);
    }

    void VulkanRender::Init()
    {
        m_SwapChain=CreateUniPtr<VulkanSwapChain>(m_Device,m_Extent2D);
        CreateFrameContext();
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
    }

    void VulkanRender::Shutdown()
    {
        if (m_Device.GetVulkanDevice()!=VK_NULL_HANDLE) {
            vkDeviceWaitIdle(m_Device.GetVulkanDevice());
        }

        m_FrameBufferSet.reset();
        m_Mesh.reset();
        m_Pipeline.reset();

        m_FrameContext.reset();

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

        VkResult result = m_FrameContext->AcquireNextImage(&imageIndex);

        VkCommandBuffer cmd =
            m_FrameContext->GetCommandBuffer();

        vkResetCommandBuffer(cmd, 0);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cmd, &beginInfo);

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = m_RenderPass->GetRenderPass();
        renderPassInfo.framebuffer = m_FrameBufferSet->GetFramebuffer(imageIndex);
        renderPassInfo.renderArea.extent = m_SwapChain->GetSwapChainExtent();

        std::array<VkClearValue, 2> clearValues{};
        clearValues[0].color = {0.1f, 0.1f, 0.2f, 1.0f};
        clearValues[1].depthStencil = {1.0f, 0};

        renderPassInfo.clearValueCount =
            static_cast<uint32_t>(clearValues.size());
        renderPassInfo.pClearValues = clearValues.data();

        vkCmdBeginRenderPass(cmd, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

        m_Pipeline->Bind(cmd);
        m_Mesh->Bind(cmd);
        m_Mesh->Draw(cmd);

        vkCmdEndRenderPass(cmd);
        vkEndCommandBuffer(cmd);

        m_FrameContext->SubmitCommandBuffers(&cmd, &imageIndex);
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
