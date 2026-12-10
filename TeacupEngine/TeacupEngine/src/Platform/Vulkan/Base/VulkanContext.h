//
// Created by 30205 on 2026/12/8.
//

#ifndef TEACUPENGINE_VULKANCONTEXT_H
#define TEACUPENGINE_VULKANCONTEXT_H

#include <vulkan/vulkan.h>
#include "Tcpch.h"
#include "SDL3/SDL_video.h"

namespace Teacup
{
    bool CheckVkSuccess(VkResult result);

    class VulkanContext
    {
    public:
        VulkanContext();
        ~VulkanContext();

        void Init(SDL_Window* window);
        void Shutdown();

        VkInstance GetInstance() const { return m_Instance; }
        VkSurfaceKHR GetSurface() const { return m_Surface; }

    private:
        void BuildInstanceCreateInfo(
            VkInstanceCreateInfo& createInfo,
            VkApplicationInfo& appInfo);

        void CreateInstance();
        void CreateSurface(SDL_Window* window);
        void SetupDebugMessenger();
        void DestroyDebugMessenger();

        bool IsInstanceExtensionAvailable(
            const std::vector<VkExtensionProperties>& properties,
            const char* extension) const;

        bool IsLayerAvailable(const char* layerName) const;

        static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
            VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
            VkDebugUtilsMessageTypeFlagsEXT messageType,
            const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
            void* userData);

        void PopulateDebugMessengerCreateInfo(
            VkDebugUtilsMessengerCreateInfoEXT& createInfo) const;

    private:
#ifdef TC_DEBUG
        const bool m_EnableValidationLayers = true;
#else
        const bool m_EnableValidationLayers = false;
#endif

        std::vector<const char*> m_InstanceExtensions;
        VkDebugUtilsMessengerEXT m_DebugMessenger = VK_NULL_HANDLE;
        VkInstance m_Instance = VK_NULL_HANDLE;
        VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
    };
}

#endif // TEACUPENGINE_VULKANCONTEXT_H
