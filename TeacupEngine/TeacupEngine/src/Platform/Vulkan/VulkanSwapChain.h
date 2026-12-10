//
// Created by 30205 on 2026/12/7.
//

#ifndef TEACUPENGINE_VULKANSWAPCHAIN_H
#define TEACUPENGINE_VULKANSWAPCHAIN_H

#include "Base/VulkanDevice.h"
#include <vulkan/vulkan.h>

#include "Tcpch.h"
#include "VulkanRenderPass.h"

namespace Teacup
{

    class VulkanSwapChain
    {
    public:
        static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

        VulkanSwapChain(VulkanDevice &deviceRef, VkExtent2D windowExtent);

        ~VulkanSwapChain();

        void RecreateSwapChain(VkExtent2D newExtent);

        VulkanSwapChain(const VulkanSwapChain &) = delete;

        VulkanSwapChain& operator=(const VulkanSwapChain &) = delete;

        VkFramebuffer getFrameBuffer(int index) { return swapChainFramebuffers[index]; }
        VkRenderPass GetRenderPass() { return m_RenderPass->GetRenderPass(); }
        VkImageView getImageView(int index) { return swapChainImageViews[index]; }
        size_t imageCount() { return swapChainImages.size(); }
        VkFormat GetSwapChainImageFormat() { return swapChainImageFormat; }
        VkExtent2D getSwapChainExtent() { return swapChainExtent; }
        uint32_t width() { return swapChainExtent.width; }
        uint32_t height() { return swapChainExtent.height; }

        float ExtentAspectRatio()
        {
            return static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height);
        }

        VkFormat FindDepthFormat();

        VkResult AcquireNextImage(uint32_t *imageIndex);

        VkResult SubmitCommandBuffers(const VkCommandBuffer *buffers, uint32_t *imageIndex);


    private:
        void CreateSwapChain();

        void CreateImageViews();

        void CreateDepthResources();

        //void CreateRenderPass();

        void CreateFramebuffers();

        void CreateSyncObjects();

        void DestroySwapAndDepends();
        void CreateSwapAndDepends();

        // Helper functions
        VkSurfaceFormatKHR ChooseSwapSurfaceFormat(
            const std::vector<VkSurfaceFormatKHR> &availableFormats);

        VkPresentModeKHR ChooseSwapPresentMode(
            const std::vector<VkPresentModeKHR> &availablePresentModes);


        VkExtent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR &capabilities);

        VkFormat swapChainImageFormat;
        VkExtent2D swapChainExtent;

        std::vector<VkFramebuffer> swapChainFramebuffers;
        UniPtr<VulkanRenderPass> m_RenderPass;

        std::vector<VkImage> depthImages;
        std::vector<VkDeviceMemory> depthImageMemorys;
        std::vector<VkImageView> depthImageViews;
        std::vector<VkImage> swapChainImages;
        std::vector<VkImageView> swapChainImageViews;

        VulkanDevice &device;
        VkExtent2D m_WindowExtent;

        VkSwapchainKHR swapChain;

        std::vector<VkSemaphore> imageAvailableSemaphores;
        std::vector<VkSemaphore> renderFinishedSemaphores;
        std::vector<VkFence> inFlightFences;
        std::vector<VkFence> imagesInFlight;
        size_t currentFrame = 0;
    };
}


#endif //TEACUPENGINE_VULKANSWAPCHAIN_H
