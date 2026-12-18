//
// Created by 30205 on 2026/12/12.
//

#ifndef TEACUPENGINE_IMGUILAYER_H
#define TEACUPENGINE_IMGUILAYER_H

#include <vulkan/vulkan.h>

#include "Platform/Vulkan/VulkanRenderPass.h"
#include "imgui.h"

struct SDL_Window;
union SDL_Event;

namespace Teacup
{
    class VulkanDevice;

    class ImGuiLayer
    {
    public:
        ImGuiLayer(
            SDL_Window *window,
            VulkanDevice& device,
            VkRenderPass renderPass,
            uint32_t imageCount);
        ~ImGuiLayer();

        void BeginFrame();
        void EndFrame();

        void Render(VkCommandBuffer commandBuffer);

        void ProcessEvent(const SDL_Event &event);
        void OnSwapChainRecreated(uint32_t imageCount);

        ImTextureID AddTexture(VkImageView imageView);
        void RemoveTexture(ImTextureID texture);
    private:
        void CreateDescriptorPool();
        void Init();
        void Shutdown();

        SDL_Window *m_Window=nullptr;
        VulkanDevice &m_Device;

        VkRenderPass m_RenderPass=VK_NULL_HANDLE;
        uint32_t m_ImageCount = 0;

        VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
        bool m_Initialized = false;
    };
} // Teacup

#endif //TEACUPENGINE_IMGUILAYER_H
