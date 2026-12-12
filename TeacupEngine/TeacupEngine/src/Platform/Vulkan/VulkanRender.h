//
// Created by 30205 on 2026/12/7.
//

#ifndef TEACUPENGINE_VULKANRENDER_H
#define TEACUPENGINE_VULKANRENDER_H

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include "Base/VulkanDevice.h"
#include "VulkanPipeline.h"
#include "VulkanSwapChain.h"
#include "Tcpch.h"
#include "VulkanFrameBufferSet.h"
#include "VulkanFrameContext.h"
#include "VulkanMesh.h"
#include "PushConstants.h"

namespace Teacup
{
    class VulkanRender
    {
        public:
        VulkanRender(VulkanDevice& device,VkExtent2D extent2D);
        ~VulkanRender();
        VulkanRender(const VulkanRender&)=delete;
        VulkanRender& operator=(const VulkanRender&) = delete;

        void Init();
        void Shutdown();

        void BeginFrame();
        void EndFrame();

        void Draw();

        void OnWindowResized(uint32_t width, uint32_t height);

        //测试占位
        void LoadMesh(std::vector<VulkanMesh::Vertex>& vertices);
    private:

        void CreateRenderPass();
        void CreatePipelineLayout();
        void CreatePipeline();
        void CreateFramebuffers();
        void RecreateSwapChain(VkExtent2D extent);
        void CreateFrameContext();


        VkExtent2D m_Extent2D;
        VulkanDevice& m_Device;
        VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;

        UniPtr<VulkanSwapChain> m_SwapChain;
        UniPtr<VulkanFrameBufferSet> m_FrameBufferSet;
        UniPtr<VulkanRenderPass> m_RenderPass;
        UniPtr<VulkanPipeline> m_Pipeline;
        UniPtr<VulkanMesh> m_Mesh;
        UniPtr<VulkanFrameContext> m_FrameContext;

    };
}
#endif //TEACUPENGINE_VULKANRENDER_H
