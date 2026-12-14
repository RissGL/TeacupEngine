//
// Created by 30205 on 2026/12/6.
//

#ifndef TEACUPENGINE_VULKAN_DEVICE_H
#define TEACUPENGINE_VULKAN_DEVICE_H

#include <complex.h>
#include <vulkan/vulkan.h>

#include "Tcpch.h"
#include "VulkanContext.h"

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

    class VulkanDevice
    {
    public:
        explicit VulkanDevice(VulkanContext& context);
        ~VulkanDevice();

        VulkanDevice(const VulkanDevice&) = delete;
        VulkanDevice& operator=(const VulkanDevice&) = delete;

        void Init();
        void Shutdown();

        VkInstance GetVulkanInstance() const
        {
            return m_Context.GetInstance();
        }

        VkSurfaceKHR GetSurface() const
        {
            return m_Context.GetSurface();
        }

        VkPhysicalDevice GetVulkanPhysicalDevice() const
        {
            return m_PhysicalDevice;
        }

        VkDevice GetVulkanDevice() const
        {
            return m_Device;
        }

        VkQueue GetGraphicsQueue() const
        {
            return m_GraphicsQueue;
        }

        VkQueue GetPresentQueue() const
        {
            return m_PresentQueue;
        }

        VkCommandPool GetCommandPool() const
        {
            return m_CommandPool;
        }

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

        void CreateBuffer(
            VkDeviceSize size,
            VkBufferUsageFlags usage,
            VkMemoryPropertyFlags properties,
            VkBuffer &buffer,
            VkDeviceMemory &bufferMemory);

        VkCommandBuffer BeginSingleTimeCommands();
        void EndSingleTimeCommands(VkCommandBuffer commandBuffer);

        void TransitionImageLayout(
            VkImage image,
            VkFormat format,
            VkImageLayout oldLayout,
            VkImageLayout newLayout);

        void CopyBufferToImage(
            VkBuffer buffer,
            VkImage image,
            uint32_t width,
            uint32_t height);
    private:
        void PickPhysicalDevice();
        void CreateLogicalDevice();
        void CreateCommandPool();

        bool IsExtensionAvailable(
            const std::vector<VkExtensionProperties>& properties,
            const char* extension) const;

    private:
        VulkanContext& m_Context;

        VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
        VkDevice m_Device = VK_NULL_HANDLE;

        uint32_t m_GraphicsQueueFamily = UINT32_MAX;
        uint32_t m_PresentQueueFamily = UINT32_MAX;

        VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
        VkQueue m_PresentQueue = VK_NULL_HANDLE;

        VkCommandPool m_CommandPool = VK_NULL_HANDLE;
        VkAllocationCallbacks* m_Allocator = nullptr;
    };
}

#endif // TEACUPENGINE_VULKAN_DEVICE_H
