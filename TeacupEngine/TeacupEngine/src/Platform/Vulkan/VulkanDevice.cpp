//
// Created by 30205 on 2026/12/6.
//

#include "VulkanDevice.h"

#include "Tcpch.h"
#include <SDL3/SDL_vulkan.h>

namespace Teacup
{
    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT messageType,
        const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
        void *pUserData)
    {
        std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl;
        return VK_FALSE;
    }

    VkResult CreateDebugUtilsMessengerEXT(
        VkInstance instance,
        const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
        const VkAllocationCallbacks *pAllocator,
        VkDebugUtilsMessengerEXT *pDebugMessenger)
    {
        auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(
            instance,
            "vkCreateDebugUtilsMessengerEXT");
        if (func != nullptr) {
            return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
        } else {
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
    }

    VulkanDevice::~VulkanDevice()
    {
        Shutdown();
    }

    void VulkanDevice::Init(SDL_Window *window)
    {
        VkResult err;
        VkInstanceCreateInfo create_info = {};
        VkApplicationInfo app_info{};
        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;

        VKExtensionInitialize(err, create_info, app_info);
        CreateVulkanInstance(create_info);
        SetUpDebugMessenger();
        CreateVulkanSurface(window, m_Surface);
        PickPhysicalDevice();
        CreateLogicalDevice();
        CreateCommandPool();
    }

    void VulkanDevice::Shutdown()
    {
        if (m_CommandPool != VK_NULL_HANDLE) {
            vkDestroyCommandPool(m_Device, m_CommandPool, m_Allocator);
            m_CommandPool = VK_NULL_HANDLE;
        }
        if (m_Device != VK_NULL_HANDLE) {
            vkDeviceWaitIdle(m_Device);
            vkDestroyDevice(m_Device, m_Allocator);
            m_Device = VK_NULL_HANDLE;
        }
        if (m_Surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(m_Instance, m_Surface, m_Allocator);
            m_Surface = VK_NULL_HANDLE;
        }
        if (m_DebugMessenger != VK_NULL_HANDLE) {
            auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)
                    vkGetInstanceProcAddr(m_Instance, "vkDestroyDebugUtilsMessengerEXT");

            if (func)
                func(m_Instance, m_DebugMessenger, nullptr);

            m_DebugMessenger = VK_NULL_HANDLE;
        }
        if (m_Instance != VK_NULL_HANDLE) {
            vkDestroyInstance(m_Instance, m_Allocator);
            m_Instance = VK_NULL_HANDLE;
        }
    }

    void VulkanDevice::CreateVulkanInstance(VkInstanceCreateInfo &create_info)
    {
        VkResult result = vkCreateInstance(&create_info, nullptr, &m_Instance);
        CheckVkSuccese(result);
    }

    void VulkanDevice::CreateVulkanSurface(SDL_Window *window, VkSurfaceKHR &surface)
    {
        TC_ASSERT_MSG(SDL_Vulkan_CreateSurface(window,m_Instance,nullptr,&surface)==0, "Vulkan surface creation failed")
    }

    // Create Logical Device (with 1 queue)
    void VulkanDevice::CreateLogicalDevice()
    {
        TC_ASSERT_MSG(m_PhysicalDevice == VK_NULL_HANDLE, "CreateLogicalDevice: physical device is null")

        TC_ASSERT_MSG(
            m_GraphicsQueueFamily == UINT32_MAX ||
            m_PresentQueueFamily == UINT32_MAX,
            "CreateLogicalDevice: queue family is invalid")

        std::vector<const char *> device_extensions;
        device_extensions.push_back("VK_KHR_swapchain");

        // Enumerate physical device extension
        uint32_t properties_count;
        std::vector<VkExtensionProperties> properties;
        vkEnumerateDeviceExtensionProperties(m_PhysicalDevice, nullptr, &properties_count, nullptr);
        properties.resize(properties_count);
        vkEnumerateDeviceExtensionProperties(m_PhysicalDevice, nullptr, &properties_count, properties.data());
#ifdef VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME))
            device_extensions.push_back(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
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

        VkDeviceCreateInfo create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        create_info.queueCreateInfoCount =
            static_cast<uint32_t>(queueCreateInfos.size());
        create_info.pQueueCreateInfos = queueCreateInfos.data();
        create_info.enabledExtensionCount = (uint32_t) device_extensions.size();
        create_info.ppEnabledExtensionNames = device_extensions.data();
        auto err = vkCreateDevice(m_PhysicalDevice, &create_info, m_Allocator, &m_Device);
        CheckVkSuccese(err);
        vkGetDeviceQueue(
            m_Device,
            m_GraphicsQueueFamily,
            0,
            &m_GraphicsQueue);

        vkGetDeviceQueue(
            m_Device,
            m_PresentQueueFamily,
            0,
            &m_PresentQueue);    }

    void VulkanDevice::SetUpDebugMessenger()
    {
        if (!enableValidationLayers)
            return;

        VkDebugUtilsMessengerCreateInfoEXT createInfo{};
        PopulateDebugMessengerCreateInfo(createInfo);

        VkResult result = CreateDebugUtilsMessengerEXT(
            m_Instance, &createInfo, nullptr, &m_DebugMessenger);

        if (result != VK_SUCCESS)
        {
            TC_CORE_ERROR("Failed to set up debug messenger: {0}",
                          static_cast<int>(result));
            return;
        }
    }

    void VulkanDevice::PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT &create_info)
    {
        create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        create_info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                      VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        create_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                  VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                  VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        create_info.pfnUserCallback = debugCallback;
        create_info.pUserData = nullptr; // Optional
    }

    void VulkanDevice::VKExtensionInitialize
    (VkResult &err, VkInstanceCreateInfo &create_info,
     VkApplicationInfo &app_info)
    {
        uint32_t sdl_extensions_count = 0;
        const char *const*sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&sdl_extensions_count);
        for (uint32_t n = 0; n < sdl_extensions_count; n++)
            m_InstanceExtensions.push_back(sdl_extensions[n]);

        // Enumerate available extensions
        uint32_t properties_count;
        std::vector<VkExtensionProperties> properties;
        vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, nullptr);
        properties.resize(properties_count);

        err = vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, properties.data());
        CheckVkSuccese(err);

        vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, properties.data());

        // Enable required extensions
        if (IsExtensionAvailable(properties, VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME))
            m_InstanceExtensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);

        app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app_info.pApplicationName = "TeacupEngine";
        app_info.apiVersion = VK_API_VERSION_1_3;

        create_info.pApplicationInfo = &app_info;
        create_info.enabledExtensionCount =
                static_cast<uint32_t>(m_InstanceExtensions.size());
        create_info.ppEnabledExtensionNames = m_InstanceExtensions.data();

        if (enableValidationLayers &&
            IsExtensionAvailable(properties, VK_EXT_DEBUG_UTILS_EXTENSION_NAME))
        {
            m_InstanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }


        create_info.pApplicationInfo = &app_info;
        create_info.enabledExtensionCount =
            static_cast<uint32_t>(m_InstanceExtensions.size());
        create_info.ppEnabledExtensionNames = m_InstanceExtensions.data();

        static const char* validationLayers[] = {
            "VK_LAYER_KHRONOS_validation"
        };

        if (enableValidationLayers)
        {
            create_info.enabledLayerCount = 1;
            create_info.ppEnabledLayerNames = validationLayers;
        }
    }

    bool VulkanDevice::IsExtensionAvailable(const std::vector<VkExtensionProperties> &properties,
                                             const char *extension)
    {
        for (const VkExtensionProperties &p: properties)
            if (strcmp(p.extensionName, extension) == 0)
                return true;
        return false;
    }

    QueueFamilyIndices VulkanDevice::FindPhysicalQueueFamilies() const
    {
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
                m_PhysicalDevice, i, m_Surface, &presentSupport);

            if (presentSupport)
                indices.presentFamily = i;

            if (indices.isComplete())
                break;
        }

        return indices;
    }

    SwapChainSupportDetails VulkanDevice::GetSwapChainSupport() const
    {
        SwapChainSupportDetails details;

        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
            m_PhysicalDevice, m_Surface, &details.capabilities);

        uint32_t formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            m_PhysicalDevice, m_Surface, &formatCount, nullptr);

        if (formatCount > 0)
        {
            details.formats.resize(formatCount);
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                m_PhysicalDevice, m_Surface, &formatCount, details.formats.data());
        }

        uint32_t presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(
            m_PhysicalDevice, m_Surface, &presentModeCount, nullptr);

        if (presentModeCount > 0)
        {
            details.presentModes.resize(presentModeCount);
            vkGetPhysicalDeviceSurfacePresentModesKHR(
                m_PhysicalDevice, m_Surface, &presentModeCount,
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
            VkFormatProperties props;
            vkGetPhysicalDeviceFormatProperties(
                m_PhysicalDevice, format, &props);

            if (tiling == VK_IMAGE_TILING_LINEAR &&
                (props.linearTilingFeatures & features) == features)
                return format;

            if (tiling == VK_IMAGE_TILING_OPTIMAL &&
                (props.optimalTilingFeatures & features) == features)
                return format;
        }

        throw std::runtime_error("failed to find supported format!");
    }

    uint32_t VulkanDevice::FindMemoryType(
    uint32_t typeFilter,
    VkMemoryPropertyFlags properties) const
    {
        VkPhysicalDeviceMemoryProperties memProperties;
        vkGetPhysicalDeviceMemoryProperties(
            m_PhysicalDevice, &memProperties);

        for (uint32_t i = 0; i < memProperties.memoryTypeCount; ++i)
        {
            if ((typeFilter & (1u << i)) &&
                (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
                return i;
        }

        throw std::runtime_error("failed to find suitable memory type!");
    }

    void VulkanDevice::CreateImageWithInfo(
    const VkImageCreateInfo& imageInfo,
    VkMemoryPropertyFlags properties,
    VkImage& image,
    VkDeviceMemory& imageMemory) const
    {
        if (vkCreateImage(
                m_Device, &imageInfo, nullptr, &image) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create image!");
        }

        VkMemoryRequirements memRequirements;
        vkGetImageMemoryRequirements(m_Device, image, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = FindMemoryType(
            memRequirements.memoryTypeBits, properties);

        if (vkAllocateMemory(
                m_Device, &allocInfo, nullptr, &imageMemory) != VK_SUCCESS)
        {
            vkDestroyImage(m_Device, image, nullptr);
            throw std::runtime_error("failed to allocate image memory!");
        }

        vkBindImageMemory(m_Device, image, imageMemory, 0);
    }


    void VulkanDevice::CreateCommandPool()
    {
        QueueFamilyIndices queueFamilyIndices = FindPhysicalQueueFamilies();

        VkCommandPoolCreateInfo poolInfo = {};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily;
        poolInfo.flags =
            VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

        if (vkCreateCommandPool(m_Device, &poolInfo, nullptr, &m_CommandPool) != VK_SUCCESS) {
            throw std::runtime_error("failed to create command pool!");
        }
    }


    void VulkanDevice::PickPhysicalDevice()
    {
        uint32_t device_count = 0;
        vkEnumeratePhysicalDevices(m_Instance, &device_count, nullptr);

        TC_ASSERT_MSG(device_count == 0, "No Vulkan GPU found")

        std::vector<VkPhysicalDevice> devices(device_count);

        vkEnumeratePhysicalDevices(m_Instance, &device_count, devices.data());

        for (const auto &device: devices) {
            uint32_t extension_count = 0;

            vkEnumerateDeviceExtensionProperties(device, nullptr, &extension_count, nullptr);
            std::vector<VkExtensionProperties> extensions(extension_count);

            vkEnumerateDeviceExtensionProperties(device, nullptr, &extension_count, extensions.data());
            if (!IsExtensionAvailable(extensions,VK_KHR_SWAPCHAIN_EXTENSION_NAME))
                continue;

            uint32_t queue_count = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, nullptr);

            std::vector<VkQueueFamilyProperties> queues(queue_count);
            vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_count, queues.data());

            for (uint32_t i = 0; i < queue_count; i++) {
                if (!(queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                    continue;

                VkBool32 present_support = false;
                VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_Surface, &present_support);

                CheckVkSuccese(result);

                if (present_support) {
                    m_PhysicalDevice = device;
                    m_GraphicsQueueFamily = i;
                    m_PresentQueueFamily = i;
                    return;
                }
            }

            TC_ASSERT_MSG(true, "No Vulkan device supports graphics, present, and VK_KHR_swapchain");
        }
    }
}
