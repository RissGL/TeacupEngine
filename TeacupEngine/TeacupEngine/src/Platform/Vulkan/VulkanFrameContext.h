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
        static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

        public:
        VulkanFrameContext(VulkanDevice& device,VulkanSwapChain& swapChain);
        ~VulkanFrameContext();

        VkResult SubmitCommandBuffers(const VkCommandBuffer *buffers, uint32_t *imageIndex);
        VkResult AcquireNextImage(uint32_t *imageIndex);

        void CreateCommandBuffers();

        VkCommandBuffer GetCommandBuffer(){return m_CommandBuffers[m_CurrentFrame];};

        private:
        void Init();
        void Destroy();

        VulkanSwapChain& m_SwapChain;
        VulkanDevice& m_Device;

        std::vector<VkSemaphore> m_ImageAvailableSemaphores;
        std::vector<VkSemaphore> m_RenderFinishedSemaphores;
        std::vector<VkFence> m_InFlightFences;
        std::vector<VkFence> m_ImagesInFlight;
        size_t m_CurrentFrame = 0;

        std::vector<VkCommandBuffer> m_CommandBuffers;
    };
} // Teacup

#endif //TEACUPENGINE_VULKANFRAMECONTEXT_H
