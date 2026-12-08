//
// Created by 30205 on 2026/12/7.
//

#ifndef TEACUPENGINE_VULKANRENDER_H
#define TEACUPENGINE_VULKANRENDER_H
#include "VulkanDevice.h"
#include "VulkanPipeline.h"
#include "VulkanSwapChain.h"
#include "Tcpch.h"

namespace Teacup
{
    class VulkanRender
    {
        public:
        VulkanRender(VulkanDevice& device,VkExtent2D extent2D);
        VulkanRender(const VulkanRender&)=delete;
        VulkanRender& operator=(const VulkanRender&) = delete;

        void Init();
        void Shutdown();

        void BeginFrame();
        void EndFrame();

        void Draw();
        private:

        void CreateRenderPass();
        void CreateCommandBuffers();
        void CreatePipelineLayout();
        void CreatePipeline();

        VkExtent2D m_Extent2D;
        VulkanDevice& m_device;
        VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
        VkRenderPass m_renderPass=VK_NULL_HANDLE;

        UniPtr<VulkanSwapChain> m_SwapChain;
        UniPtr<VulkanPipeline> m_Pipeline;
        std::vector<VkCommandBuffer> m_CommandBuffers;
    };
}
#endif //TEACUPENGINE_VULKANRENDER_H
