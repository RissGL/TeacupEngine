//
// Created by 30205 on 2026/12/7.
//

#ifndef TEACUPENGINE_VULKANRENDER_H
#define TEACUPENGINE_VULKANRENDER_H
#include "VulkanDevice.h"
#include "VulkanPipeline.h"
#include "VulkanSwapChain.h"

namespace Teacup
{
    class VulkanRender
    {
        public:
        void CreateRenderPass();

        void Init();
        void Shutdown();

        void BeginFrame();
        void EndFrame();

        void Render();
        private:
        VkExtent2D m_Extent2D;
        VulkanDevice& m_device;
        VkRenderPass m_renderPass=VK_NULL_HANDLE;

        VulkanSwapChain m_swapChain{m_device,m_Extent2D};
        UniPtr<VulkanPipeline> m_pipeline;
    };
}
#endif //TEACUPENGINE_VULKANRENDER_H
