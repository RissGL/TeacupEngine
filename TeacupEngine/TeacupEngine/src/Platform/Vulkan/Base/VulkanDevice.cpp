//
// Created by 30205 on 2026/12/6.
//

#include "VulkanDevice.h"

#include <cstring>
#include <set>
#include <stdexcept>

namespace Teacup
{
    VulkanDevice::VulkanDevice(VulkanContext& context)
        : m_Context(context)
    {
    }

    VulkanDevice::~VulkanDevice()
    {
        Shutdown();
    }

    void VulkanDevice::Init()
    {
        if (m_Device != VK_NULL_HANDLE)
            return;

        PickPhysicalDevice();
        CreateLogicalDevice();
        CreateCommandPool();
    }

    void VulkanDevice::Shutdown()
    {
        if (m_Device != VK_NULL_HANDLE)
            vkDeviceWaitIdle(m_Device);

        if (m_CommandPool != VK_NULL_HANDLE)
        {
            vkDestroyCommandPool(m_Device, m_CommandPool, m_Allocator);
            m_CommandPool = VK_NULL_HANDLE;
        }

        if (m_Device != VK_NULL_HANDLE)
        {
            vkDestroyDevice(m_Device, m_Allocator);
            m_Device = VK_NULL_HANDLE;
        }

        m_GraphicsQueue = VK_NULL_HANDLE;
        m_PresentQueue = VK_NULL_HANDLE;
        m_PhysicalDevice = VK_NULL_HANDLE;
        m_GraphicsQueueFamily = UINT32_MAX;
        m_PresentQueueFamily = UINT32_MAX;
    }

    void VulkanDevice::CreateLogicalDevice()
    {
        if (m_PhysicalDevice == VK_NULL_HANDLE)
            throw std::runtime_error("CreateLogicalDevice: physical device is null");

        if (m_GraphicsQueueFamily == UINT32_MAX ||
            m_PresentQueueFamily == UINT32_MAX)
        {
            throw std::runtime_error("CreateLogicalDevice: queue family is invalid");
        }

        std::vector<const char*> deviceExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };

        uint32_t propertyCount = 0;
        vkEnumerateDeviceExtensionProperties(
            m_PhysicalDevice, nullptr, &propertyCount, nullptr);

        std::vector<VkExtensionProperties> properties(propertyCount);
        vkEnumerateDeviceExtensionProperties(
            m_PhysicalDevice, nullptr, &propertyCount, properties.data());

#ifdef VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME
        if (IsExtensionAvailable(
                properties, VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME))
        {
            deviceExtensions.push_back(
                VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
        }
#endif

        std::set<uint32_t> uniqueQueueFamilies = {
            m_GraphicsQueueFamily,
            m_PresentQueueFamily
        };

        const float queuePriority = 1.0f;
        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

        for (uint32_t family : uniqueQueueFamilies)
        {
            VkDeviceQueueCreateInfo queueInfo{};
            queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueInfo.queueFamilyIndex = family;
            queueInfo.queueCount = 1;
            queueInfo.pQueuePriorities = &queuePriority;
            queueCreateInfos.push_back(queueInfo);
        }

        VkDeviceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        createInfo.queueCreateInfoCount =
            static_cast<uint32_t>(queueCreateInfos.size());
        createInfo.pQueueCreateInfos = queueCreateInfos.data();
        createInfo.enabledExtensionCount =
            static_cast<uint32_t>(deviceExtensions.size());
        createInfo.ppEnabledExtensionNames = deviceExtensions.data();

        const VkResult result = vkCreateDevice(
            m_PhysicalDevice, &createInfo, m_Allocator, &m_Device);

        if (!CheckVkSuccess(result))
            throw std::runtime_error("Failed to create Vulkan device");

        vkGetDeviceQueue(
            m_Device, m_GraphicsQueueFamily, 0, &m_GraphicsQueue);
        vkGetDeviceQueue(
            m_Device, m_PresentQueueFamily, 0, &m_PresentQueue);
    }

    bool VulkanDevice::IsExtensionAvailable(
        const std::vector<VkExtensionProperties>& properties,
        const char* extension) const
    {
        for (const VkExtensionProperties& property : properties)
        {
            if (std::strcmp(property.extensionName, extension) == 0)
                return true;
        }
        return false;
    }

    QueueFamilyIndices VulkanDevice::FindPhysicalQueueFamilies() const
    {
        if (m_PhysicalDevice == VK_NULL_HANDLE)
            throw std::runtime_error("FindPhysicalQueueFamilies: physical device is null");

        if (m_Context.GetSurface() == VK_NULL_HANDLE)
            throw std::runtime_error("FindPhysicalQueueFamilies: surface is null");

        QueueFamilyIndices indices;

        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(
            m_PhysicalDevice, &queueFamilyCount, nullptr);

        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(
            m_PhysicalDevice, &queueFamilyCount, queueFamilies.data());

        for (uint32_t i = 0; i < queueFamilyCount; ++i)
        {
            if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                indices.graphicsFamily = i;

            VkBool32 presentSupport = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(
                m_PhysicalDevice,
                i,
                m_Context.GetSurface(),
                &presentSupport);

            if (presentSupport)
                indices.presentFamily = i;

            if (indices.isComplete())
                break;
        }

        return indices;
    }

    SwapChainSupportDetails VulkanDevice::GetSwapChainSupport() const
    {
        if (m_PhysicalDevice == VK_NULL_HANDLE)
            throw std::runtime_error("GetSwapChainSupport: physical device is null");

        if (m_Context.GetSurface() == VK_NULL_HANDLE)
            throw std::runtime_error("GetSwapChainSupport: surface is null");

        SwapChainSupportDetails details;

        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
            m_PhysicalDevice,
            m_Context.GetSurface(),
            &details.capabilities);

        uint32_t formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            m_PhysicalDevice,
            m_Context.GetSurface(),
            &formatCount,
            nullptr);

        if (formatCount > 0)
        {
            details.formats.resize(formatCount);
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                m_PhysicalDevice,
                m_Context.GetSurface(),
                &formatCount,
                details.formats.data());
        }

        uint32_t presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(
            m_PhysicalDevice,
            m_Context.GetSurface(),
            &presentModeCount,
            nullptr);

        if (presentModeCount > 0)
        {
            details.presentModes.resize(presentModeCount);
            vkGetPhysicalDeviceSurfacePresentModesKHR(
                m_PhysicalDevice,
                m_Context.GetSurface(),
                &presentModeCount,
                details.presentModes.data());
        }

        return details;
    }

    VkFormat VulkanDevice::FindSupportedFormat(
        const std::vector<VkFormat>& candidates,
        VkImageTiling tiling,
        VkFormatFeatureFlags features) const
    {
        for (VkFormat format : candidates)
        {
            VkFormatProperties properties;
            vkGetPhysicalDeviceFormatProperties(
                m_PhysicalDevice, format, &properties);

            if (tiling == VK_IMAGE_TILING_LINEAR &&
                (properties.linearTilingFeatures & features) == features)
            {
                return format;
            }

            if (tiling == VK_IMAGE_TILING_OPTIMAL &&
                (properties.optimalTilingFeatures & features) == features)
            {
                return format;
            }
        }

        throw std::runtime_error("Failed to find supported format");
    }

    uint32_t VulkanDevice::FindMemoryType(
        uint32_t typeFilter,
        VkMemoryPropertyFlags properties) const
    {
        VkPhysicalDeviceMemoryProperties memoryProperties;
        vkGetPhysicalDeviceMemoryProperties(
            m_PhysicalDevice, &memoryProperties);

        for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i)
        {
            if ((typeFilter & (1u << i)) &&
                (memoryProperties.memoryTypes[i].propertyFlags & properties) ==
                    properties)
            {
                return i;
            }
        }

        throw std::runtime_error("Failed to find suitable memory type");
    }

    void VulkanDevice::CreateImageWithInfo(
        const VkImageCreateInfo& imageInfo,
        VkMemoryPropertyFlags properties,
        VkImage& image,
        VkDeviceMemory& imageMemory) const
    {
        if (!CheckVkSuccess(vkCreateImage(
                m_Device, &imageInfo, nullptr, &image)))
        {
            throw std::runtime_error("Failed to create image");
        }

        VkMemoryRequirements memoryRequirements;
        vkGetImageMemoryRequirements(
            m_Device, image, &memoryRequirements);

        VkMemoryAllocateInfo allocateInfo{};
        allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocateInfo.allocationSize = memoryRequirements.size;
        allocateInfo.memoryTypeIndex = FindMemoryType(
            memoryRequirements.memoryTypeBits, properties);

        if (!CheckVkSuccess(vkAllocateMemory(
                m_Device, &allocateInfo, nullptr, &imageMemory)))
        {
            vkDestroyImage(m_Device, image, nullptr);
            image = VK_NULL_HANDLE;
            throw std::runtime_error("Failed to allocate image memory");
        }

        vkBindImageMemory(m_Device, image, imageMemory, 0);
    }

    void VulkanDevice::CreateBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties,
        VkBuffer&buffer, VkDeviceMemory&bufferMemory)
    {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (!CheckVkSuccess(vkCreateBuffer(m_Device, &bufferInfo, nullptr, &buffer))) {
            throw std::runtime_error("Failed to create buffer");
        }

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(m_Device, buffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, properties);

        if (!CheckVkSuccess(vkAllocateMemory(m_Device, &allocInfo, nullptr, &bufferMemory))) {
            std::runtime_error("Failed to allocate buffer memory");
        }

        vkBindBufferMemory(m_Device, buffer, bufferMemory, 0);
    }

    void VulkanDevice::CreateCommandPool()
    {
        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.queueFamilyIndex = m_GraphicsQueueFamily;
        poolInfo.flags =
            VK_COMMAND_POOL_CREATE_TRANSIENT_BIT |
            VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

        if (!CheckVkSuccess(vkCreateCommandPool(
                m_Device, &poolInfo, nullptr, &m_CommandPool)))
        {
            throw std::runtime_error("Failed to create command pool");
        }
    }

    void VulkanDevice::PickPhysicalDevice()
    {
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(
            m_Context.GetInstance(), &deviceCount, nullptr);

        if (deviceCount == 0)
            throw std::runtime_error("No Vulkan GPU found");

        std::vector<VkPhysicalDevice> devices(deviceCount);
        vkEnumeratePhysicalDevices(
            m_Context.GetInstance(), &deviceCount, devices.data());

        for (VkPhysicalDevice device : devices)
        {
            uint32_t extensionCount = 0;
            vkEnumerateDeviceExtensionProperties(
                device, nullptr, &extensionCount, nullptr);

            std::vector<VkExtensionProperties> extensions(extensionCount);
            vkEnumerateDeviceExtensionProperties(
                device, nullptr, &extensionCount, extensions.data());

            if (!IsExtensionAvailable(
                    extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME))
            {
                continue;
            }

            m_PhysicalDevice = device;

            QueueFamilyIndices indices = FindPhysicalQueueFamilies();
            if (!indices.isComplete())
            {
                m_PhysicalDevice = VK_NULL_HANDLE;
                continue;
            }

            m_GraphicsQueueFamily = indices.graphicsFamily;
            m_PresentQueueFamily = indices.presentFamily;
            return;
        }

        throw std::runtime_error(
            "No Vulkan device supports graphics, present, and VK_KHR_swapchain");
    }
}
