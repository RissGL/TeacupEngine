//
// Created by 30205 on 2026/12/6.
//

#include "VulkanContext.h"
#include "Tcpch.h"
#include <SDL3/SDL_vulkan.h>

namespace Teacup
{
    VulkanContext::~VulkanContext()
    {
        Shutdown();
    }

    void VulkanContext::Init(SDL_Window *window)
    {
        VkResult err;
        VkInstanceCreateInfo create_info = {};
        VkApplicationInfo app_info{};
        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;


        VKExtensionInitialize(err,create_info,app_info);
        CreateVulkanInstance(create_info);
        CreateVulkanSurface(window,m_Surface);
        PickPhysicalDevice();
        CreateLogicalDevice();
    }

    void VulkanContext::Shutdown()
    {
        if (m_Device!=VK_NULL_HANDLE)
        {
            vkDeviceWaitIdle(m_Device);
            vkDestroyDevice(m_Device,m_Allocator);
            m_Device=VK_NULL_HANDLE;
        }
        if (m_Surface!=VK_NULL_HANDLE)
        {
            vkDestroySurfaceKHR(m_Instance,m_Surface,m_Allocator);
            m_Surface=VK_NULL_HANDLE;
        }
        if (m_Instance!=VK_NULL_HANDLE)
        {
            vkDestroyInstance(m_Instance,m_Allocator);
            m_Instance=VK_NULL_HANDLE;
        }
    }

    void VulkanContext::CreateVulkanInstance(VkInstanceCreateInfo& create_info )
    {
        VkResult result = vkCreateInstance(&create_info,nullptr,&m_Instance);
        CheckVkResult(result);
    }

    void VulkanContext::CreateVulkanSurface(SDL_Window *window, VkSurfaceKHR &surface)
    {
        TC_ASSERT_MSG(SDL_Vulkan_CreateSurface(window,m_Instance,nullptr,&surface)==0,"Vulkan surface creation failed")
    }

     // Create Logical Device (with 1 queue)
        void VulkanContext::CreateLogicalDevice()
        {
            std::vector<const char*> device_extensions;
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

            const float queue_priority[] = { 1.0f };
            VkDeviceQueueCreateInfo queue_info[1] = {};
            queue_info[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queue_info[0].queueFamilyIndex = m_QueueFamily;
            queue_info[0].queueCount = 1;
            queue_info[0].pQueuePriorities = queue_priority;
            VkDeviceCreateInfo create_info = {};
            create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
            create_info.queueCreateInfoCount = sizeof(queue_info) / sizeof(queue_info[0]);
            create_info.pQueueCreateInfos = queue_info;
            create_info.enabledExtensionCount = (uint32_t)device_extensions.size();
            create_info.ppEnabledExtensionNames = device_extensions.data();
            auto err = vkCreateDevice(m_PhysicalDevice, &create_info, m_Allocator, &m_Device);
            CheckVkResult(err);
            vkGetDeviceQueue(m_Device, m_QueueFamily, 0, &m_Queue);
        }



    VkInstance VulkanContext::GetVulkanInstance() const
    {
        return m_Instance;
    }


    VkPhysicalDevice VulkanContext::GetVulkanPhysicalDevice() const
    {
        return m_PhysicalDevice;
    }


    void VulkanContext::VKExtensionInitialize
    (VkResult& err, VkInstanceCreateInfo &create_info,
     VkApplicationInfo &app_info)
    {

        uint32_t sdl_extensions_count = 0;
        const char* const* sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&sdl_extensions_count);
        for (uint32_t n = 0; n < sdl_extensions_count; n++)
           m_InstanceExtensions.push_back(sdl_extensions[n]);

        // Enumerate available extensions
        uint32_t properties_count;
        std::vector<VkExtensionProperties> properties;
        vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, nullptr);
        properties.resize(properties_count);

        err = vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, properties.data());
        CheckVkResult(err);

        vkEnumerateInstanceExtensionProperties(nullptr,&properties_count,properties.data());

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
    }

    bool VulkanContext::IsExtensionAvailable(const std::vector<VkExtensionProperties>& properties, const char* extension)
    {
        for (const VkExtensionProperties& p : properties)
            if (strcmp(p.extensionName, extension) == 0)
                return true;
        return false;
    }

    void VulkanContext::CheckVkResult(VkResult err)
    {
        if (err == VK_SUCCESS)
            return;
        TC_CORE_WARN("[vulkan] Error: VkResult = {}", static_cast<int>(err));
        TC_ASSERT(err < 0);
    }

    void VulkanContext::PickPhysicalDevice()
    {
        uint32_t device_count = 0;
        vkEnumeratePhysicalDevices(m_Instance,&device_count,nullptr);

        TC_ASSERT_MSG(device_count == 0,"No Vulkan GPU found")

        std::vector<VkPhysicalDevice> devices(device_count);

        vkEnumeratePhysicalDevices(m_Instance,&device_count,devices.data());

        for (const auto& device : devices) {
            uint32_t extension_count = 0;

            vkEnumerateDeviceExtensionProperties(device,nullptr,&extension_count,nullptr);
            std::vector<VkExtensionProperties> extensions(extension_count);

            vkEnumerateDeviceExtensionProperties(device,nullptr,&extension_count,extensions.data());
            if (!IsExtensionAvailable(extensions,VK_KHR_SWAPCHAIN_EXTENSION_NAME))
                continue;

            uint32_t queue_count = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(device,&queue_count,nullptr);

            std::vector<VkQueueFamilyProperties> queues(queue_count);
            vkGetPhysicalDeviceQueueFamilyProperties(device,&queue_count,queues.data());

            for (uint32_t i = 0; i < queue_count; i++)
            {
                if (!(queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT))
                    continue;

                VkBool32 present_support = false;
                VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(device,i,m_Surface,&present_support);

                CheckVkResult(result);

                if (present_support)
                {
                    m_PhysicalDevice = device;
                    m_QueueFamily = i;
                    return;
                }
            }

            TC_ASSERT_MSG(true,"No Vulkan device supports graphics, present, and VK_KHR_swapchain");
        }
    }
}
