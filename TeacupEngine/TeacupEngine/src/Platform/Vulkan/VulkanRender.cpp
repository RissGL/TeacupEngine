//
// Created by 30205 on 2026/12/7.
//

#include "VulkanRender.h"

#include "VulkanFrameBufferSet.h"
#include "VulkanRenderPass.h"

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
        VkPushConstantRange pCon{};
        pCon.stageFlags = VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT;
        pCon.offset = 0;
        pCon.size = sizeof(PushConstants);

        VkPipelineLayoutCreateInfo pif = {};
        pif.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pif.setLayoutCount = 0;
        pif.pSetLayouts = nullptr;
        pif.pushConstantRangeCount=1;
        pif.pPushConstantRanges = &pCon;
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

        VkFormat oldFormat = m_SwapChain->GetSwapChainImageFormat();
        m_FrameBufferSet->Destroy();
        m_SwapChain->RecreateSwapChain(extent);

        if (m_SwapChain->GetSwapChainImageFormat() != oldFormat)
        {
            m_RenderPass.reset();
            CreateRenderPass();

            m_Pipeline.reset();
            CreatePipeline();
        }
        m_FrameBufferSet->Create();
        m_FrameContext.reset();
        CreateFrameContext();
        m_Pipeline.reset();
        CreatePipeline();
    }

    void VulkanRender::CreateFrameContext()
    {
        m_FrameContext=CreateUniPtr<VulkanFrameContext>(m_Device,m_SwapChain->GetImageCount());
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

        VkResult result = m_FrameContext->AcquireNextImage(&imageIndex,*m_SwapChain);

        if (result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            RecreateSwapChain(m_Extent2D);
            return;
        }
        if (IsVkError(result))
        {
            throw std::runtime_error("VulkanRender::Draw(): vkAcquireNextImage() failed");
        }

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

        //------------Test------------------------

        float t= (TeaTime::GetDeltaTime()/10.0f);
        float v=0.1f;
        for (int i = 0; i < 6; i++)
        {
            PushConstants pushConstants{};
            pushConstants.transform=glm::mat2(1.5,-2,1.6,1.7);
            pushConstants.offset={t*v,0.1*i};
            pushConstants.color={0.15*i,0.1+i*0.04,0.1*i+0.2};

            vkCmdPushConstants(
                cmd,
                m_PipelineLayout,
                VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT
                , 0, sizeof(PushConstants), &pushConstants);

            m_Mesh->Draw(cmd);
        }


        if (m_OverlayCallback)
            m_OverlayCallback(cmd);

        //------------Test------------------------

        vkCmdEndRenderPass(cmd);
        vkEndCommandBuffer(cmd);

        m_FrameContext->SubmitCommandBuffers(&cmd, &imageIndex,*m_SwapChain);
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
