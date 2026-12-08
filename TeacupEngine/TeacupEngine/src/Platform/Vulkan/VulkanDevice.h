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
    struct QueueFamilyIndices
    {
        uint32_t graphicsFamily = UINT32_MAX;
        uint32_t presentFamily = UINT32_MAX;

        bool isComplete() const
        {
            return graphicsFamily != UINT32_MAX &&
                   presentFamily != UINT32_MAX;
        }
    };

    struct SwapChainSupportDetails
    {
        VkSurfaceCapabilitiesKHR capabilities{};
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    static bool CheckVkSuccese(VkResult result)
    {
        if (result == VK_SUCCESS)
            return true;

        if (result == VK_ERROR_OUT_OF_DATE_KHR ||
        result == VK_SUBOPTIMAL_KHR)
        {
            TC_CORE_WARN(
                "[vulkan] Swapchain out of date/suboptimal: {0}",
                static_cast<int>(result));
            return false;
        }

        TC_CORE_WARN("[vulkan] Error: VkResult = {}", static_cast<int>(result));

        TC_ASSERT(result < 0);
        return false;
    }

    class VulkanDevice
    {
    public:
#ifdef TC_DEBUG
        const bool enableValidationLayers = true;
#else
        const bool enableValidationLayers = false;
#endif


        VulkanDevice() = default;

        ~VulkanDevice();

        void Init(SDL_Window *window);

        void Shutdown();

        VkInstance GetVulkanInstance() const{return m_Instance;};
        VkPhysicalDevice GetVulkanPhysicalDevice() const{return m_PhysicalDevice;};
        VkDevice GetVulkanDevice() const{return m_Device;};
        VkSurfaceKHR GetSurface() const { return m_Surface; }
        VkQueue GetGraphicsQueue() const { return m_GraphicsQueue; }
        VkQueue GetPresentQueue() const { return m_PresentQueue; }
        VkCommandPool GetCommandPool() const{return m_CommandPool;};
        SwapChainSupportDetails GetSwapChainSupport() const;
        QueueFamilyIndices FindPhysicalQueueFamilies() const;


        VkFormat FindSupportedFormat(
            const std::vector<VkFormat>& candidates,
            VkImageTiling tiling,
            VkFormatFeatureFlags features) const;

        uint32_t FindMemoryType(
            uint32_t typeFilter,
            VkMemoryPropertyFlags properties) const;

        void CreateImageWithInfo(
            const VkImageCreateInfo& imageInfo,
            VkMemoryPropertyFlags properties,
            VkImage& image,
            VkDeviceMemory& imageMemory) const;

    private:
        void CreateVulkanInstance(VkInstanceCreateInfo &create_info);

        void CreateVulkanSurface(SDL_Window *window, VkSurfaceKHR &surface);

        void PickPhysicalDevice();

        void CreateLogicalDevice();

        void SetUpDebugMessenger();

        void PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT &create_info);

        void VKExtensionInitialize(VkResult &err, VkInstanceCreateInfo &create_info, VkApplicationInfo &app_info);

        bool IsExtensionAvailable(const std::vector<VkExtensionProperties> &properties, const char *extension);

        void CreateCommandPool();

        VkDebugUtilsMessengerEXT m_DebugMessenger=VK_NULL_HANDLE;
        std::vector<const char *> m_InstanceExtensions;
        VkInstance m_Instance = VK_NULL_HANDLE;
        VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
        VkDevice m_Device = VK_NULL_HANDLE;
        uint32_t m_GraphicsQueueFamily = UINT32_MAX;
        uint32_t m_PresentQueueFamily = UINT32_MAX;

        VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
        VkQueue m_PresentQueue = VK_NULL_HANDLE;
        VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
        VkCommandPool m_CommandPool=VK_NULL_HANDLE;
        VkAllocationCallbacks *m_Allocator = nullptr;
    };
}


#endif //TEACUPENGINE_VULKANCONTEXT_H
