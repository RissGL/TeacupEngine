//
// Created by 30205 on 2026/12/6.
//

#ifndef TEACUPENGINE_VULKANCONTEXT_H
#define TEACUPENGINE_VULKANCONTEXT_H
#include <SDL3/SDL.h>
#include <vulkan/vulkan.h>
#include "Tcpch.h"

namespace Teacup
{
    class VulkanContext
    {
    public:
        VulkanContext()=default;
        ~VulkanContext();

        void Init(SDL_Window* window);
        void Shutdown();

        void CreateVulkanInstance(VkInstanceCreateInfo& create_info );
        void CreateVulkanSurface(SDL_Window *window, VkSurfaceKHR &surface);
        void PickPhysicalDevice();
        void CreateLogicalDevice();


        VkInstance GetVulkanInstance() const;

        VkPhysicalDevice GetVulkanPhysicalDevice() const;

        void VKExtensionInitialize(VkResult& err, VkInstanceCreateInfo &create_info, VkApplicationInfo &app_info);
        bool IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension);

    private:
        std::vector<const char*> m_InstanceExtensions;
        VkInstance m_Instance = VK_NULL_HANDLE;
        VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
        VkDevice m_Device = VK_NULL_HANDLE;
        uint32_t m_QueueFamily = (uint32_t)-1;

        VkQueue m_Queue = VK_NULL_HANDLE;
        VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
        VkAllocationCallbacks* m_Allocator = nullptr;

        void CheckVkResult(VkResult result);
    };
}

#endif //TEACUPENGINE_VULKANCONTEXT_H
