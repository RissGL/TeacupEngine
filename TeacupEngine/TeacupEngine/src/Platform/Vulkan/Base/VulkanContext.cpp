//
// Created by 30205 on 2026/12/8.
//

#include "VulkanContext.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

#include <SDL3/SDL_vulkan.h>

namespace Teacup
{
    bool CheckVkSuccess(VkResult result)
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

        TC_CORE_ERROR(
            "[vulkan] Error: VkResult = {0}",
            static_cast<int>(result));
        return false;
    }

    static VkResult CreateDebugUtilsMessengerEXT(
        VkInstance instance,
        const VkDebugUtilsMessengerCreateInfoEXT* createInfo,
        const VkAllocationCallbacks* allocator,
        VkDebugUtilsMessengerEXT* debugMessenger)
    {
        auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));

        if (func == nullptr)
            return VK_ERROR_EXTENSION_NOT_PRESENT;

        return func(instance, createInfo, allocator, debugMessenger);
    }

    static void DestroyDebugUtilsMessengerEXT(
        VkInstance instance,
        VkDebugUtilsMessengerEXT debugMessenger,
        const VkAllocationCallbacks* allocator)
    {
        auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));

        if (func != nullptr)
            func(instance, debugMessenger, allocator);
    }

    VulkanContext::VulkanContext() = default;

    VulkanContext::~VulkanContext()
    {
        Shutdown();
    }

    void VulkanContext::Init(SDL_Window* window)
    {
        if (m_Instance != VK_NULL_HANDLE)
            return;

        CreateInstance();
        SetupDebugMessenger();
        CreateSurface(window);
    }

    void VulkanContext::Shutdown()
    {
        DestroyDebugMessenger();

        if (m_Surface != VK_NULL_HANDLE)
        {
            vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);
            m_Surface = VK_NULL_HANDLE;
        }

        if (m_Instance != VK_NULL_HANDLE)
        {
            vkDestroyInstance(m_Instance, nullptr);
            m_Instance = VK_NULL_HANDLE;
        }
    }

    void VulkanContext::BuildInstanceCreateInfo(
        VkInstanceCreateInfo& createInfo,
        VkApplicationInfo& appInfo)
    {
        uint32_t sdlExtensionCount = 0;
        const char* const* sdlExtensions =
            SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount);

        if (sdlExtensions == nullptr)
            throw std::runtime_error("SDL_Vulkan_GetInstanceExtensions failed");

        m_InstanceExtensions.clear();
        for (uint32_t i = 0; i < sdlExtensionCount; ++i)
            m_InstanceExtensions.push_back(sdlExtensions[i]);

        uint32_t propertyCount = 0;
        vkEnumerateInstanceExtensionProperties(
            nullptr, &propertyCount, nullptr);

        std::vector<VkExtensionProperties> properties(propertyCount);
        vkEnumerateInstanceExtensionProperties(
            nullptr, &propertyCount, properties.data());

        if (IsInstanceExtensionAvailable(
                properties, VK_EXT_DEBUG_UTILS_EXTENSION_NAME))
        {
            m_InstanceExtensions.push_back(
                VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }

        if (IsInstanceExtensionAvailable(
                properties,
                VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME))
        {
            m_InstanceExtensions.push_back(
                VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
        }

        appInfo = {};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "TeacupEngine";
        appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
        appInfo.pEngineName = "TeacupEngine";
        appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
        appInfo.apiVersion = VK_API_VERSION_1_3;

        createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount =
            static_cast<uint32_t>(m_InstanceExtensions.size());
        createInfo.ppEnabledExtensionNames =
            m_InstanceExtensions.data();

        static const char* validationLayers[] = {
            "VK_LAYER_KHRONOS_validation"
        };

        if (m_EnableValidationLayers &&
            IsLayerAvailable(validationLayers[0]))
        {
            createInfo.enabledLayerCount = 1;
            createInfo.ppEnabledLayerNames = validationLayers;
        }
    }

    void VulkanContext::CreateInstance()
    {
        VkInstanceCreateInfo createInfo{};
        VkApplicationInfo appInfo{};
        BuildInstanceCreateInfo(createInfo, appInfo);

        const VkResult result = vkCreateInstance(
            &createInfo, nullptr, &m_Instance);

        if (!CheckVkSuccess(result))
            throw std::runtime_error("Failed to create Vulkan instance");
    }

    void VulkanContext::CreateSurface(SDL_Window* window)
    {
        if (window == nullptr)
            throw std::runtime_error("CreateSurface: window is null");

        if (m_Instance == VK_NULL_HANDLE)
            throw std::runtime_error("CreateSurface: instance is null");

        if (!SDL_Vulkan_CreateSurface(
                window, m_Instance, nullptr, &m_Surface))
        {
            throw std::runtime_error(
                std::string("SDL_Vulkan_CreateSurface failed: ") +
                SDL_GetError());
        }
    }

    void VulkanContext::SetupDebugMessenger()
    {
        if (!m_EnableValidationLayers)
            return;

        VkDebugUtilsMessengerCreateInfoEXT createInfo{};
        PopulateDebugMessengerCreateInfo(createInfo);

        const VkResult result = CreateDebugUtilsMessengerEXT(
            m_Instance, &createInfo, nullptr, &m_DebugMessenger);

        if (!CheckVkSuccess(result))
        {
            TC_CORE_ERROR(
                "Failed to set up debug messenger: {0}",
                static_cast<int>(result));
            m_DebugMessenger = VK_NULL_HANDLE;
        }
    }

    void VulkanContext::DestroyDebugMessenger()
    {
        if (m_DebugMessenger != VK_NULL_HANDLE && m_Instance != VK_NULL_HANDLE)
        {
            DestroyDebugUtilsMessengerEXT(
                m_Instance, m_DebugMessenger, nullptr);
            m_DebugMessenger = VK_NULL_HANDLE;
        }
    }

    void VulkanContext::PopulateDebugMessengerCreateInfo(
        VkDebugUtilsMessengerCreateInfoEXT& createInfo) const
    {
        createInfo = {};
        createInfo.sType =
            VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        createInfo.messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        createInfo.messageType =
            VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
            VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        createInfo.pfnUserCallback = DebugCallback;
        createInfo.pUserData = nullptr;
    }

    bool VulkanContext::IsInstanceExtensionAvailable(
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

    bool VulkanContext::IsLayerAvailable(const char* layerName) const
    {
        uint32_t layerCount = 0;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

        std::vector<VkLayerProperties> layers(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, layers.data());

        for (const VkLayerProperties& layer : layers)
        {
            if (std::strcmp(layer.layerName, layerName) == 0)
                return true;
        }
        return false;
    }

    VKAPI_ATTR VkBool32 VKAPI_CALL VulkanContext::DebugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT messageType,
        const VkDebugUtilsMessengerCallbackDataEXT* callbackData,
        void* userData)
    {
        (void)messageSeverity;
        (void)messageType;
        (void)userData;

        if (callbackData != nullptr && callbackData->pMessage != nullptr)
            std::cerr << "validation layer: " << callbackData->pMessage
                      << std::endl;

        return VK_FALSE;
    }
}
