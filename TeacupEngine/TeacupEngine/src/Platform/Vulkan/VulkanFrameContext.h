//
// Created by 30205 on 2026/12/11.
//

#ifndef TEACUPENGINE_VULKANFRAMECONTEXT_H
#define TEACUPENGINE_VULKANFRAMECONTEXT_H
#include "Tcpch.h"
#include "Base/VulkanDevice.h"
#include "VulkanSwapChain.h"
#include "glm/ext/scalar_uint_sized.hpp"

namespace Teacup
{
    class VulkanFrameContext
    {
    public:
        static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

        VulkanFrameContext(VulkanDevice& device,uint32_t imageCount);
        ~VulkanFrameContext();

        VkResult SubmitCommandBuffers(const VkCommandBuffer *buffers, uint32_t *imageIndex,VulkanSwapChain& swapChain);
        VkResult AcquireNextImage(uint32_t *imageIndex,VulkanSwapChain& swapChain);

        void CreateCommandBuffers();

        VkCommandBuffer GetCommandBuffer(){return m_CommandBuffers[m_CurrentFrame];};
        uint32_t GetCurrentFrameIndex() const
        {
            return static_cast<uint32_t>(m_CurrentFrame);
        }



        private:
        void Init(uint32_t imageCount);
        void Destroy();

        VulkanDevice& m_Device;
        uint32_t m_ImageCount;

        std::vector<VkSemaphore> m_ImageAvailableSemaphores;
        std::vector<VkSemaphore> m_RenderFinishedSemaphores;
        std::vector<VkFence> m_InFlightFences;
        std::vector<VkFence> m_ImagesInFlight;
        size_t m_CurrentFrame = 0;

        std::vector<VkCommandBuffer> m_CommandBuffers;
    };
} // Teacup

#endif //TEACUPENGINE_VULKANFRAMECONTEXT_H
