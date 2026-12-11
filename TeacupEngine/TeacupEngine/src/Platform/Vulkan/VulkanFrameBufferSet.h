//
// Created by 30205 on 2026/12/11.
//

#ifndef TEACUPENGINE_VULKANFRAMEBUFFER_H
#define TEACUPENGINE_VULKANFRAMEBUFFER_H
#include "Base/VulkanDevice.h"
#include "Tcpch.h"

namespace Teacup
{
    class VulkanRenderPass;
    class VulkanSwapChain;
    class VulkanFrameBufferSet
    {
    public:
        VulkanFrameBufferSet(VulkanSwapChain& swapChain,VulkanDevice& device,VulkanRenderPass& renderPass);
        ~VulkanFrameBufferSet();

        VkFramebuffer GetFramebuffer(int index){return m_FrameBuffers[index];};
        void Create();
        void Destroy();

        std::vector<VkFramebuffer>& GetFrameBuffers(){return m_FrameBuffers;}
    private:
        void CreateDepthResources();
        void CreateFrameBuffers();

        VulkanDevice& m_Device;
        VulkanRenderPass& m_RenderPass;
        VulkanSwapChain& m_SwapChain;

        std::vector<VkFramebuffer> m_FrameBuffers;
        std::vector<VkImage> depthImages;
        std::vector<VkImageView> depthImageViews;
        std::vector<VkDeviceMemory> depthImageMemorys;
    };
}

#endif //TEACUPENGINE_VULKANFRAMEBUFFER_H
