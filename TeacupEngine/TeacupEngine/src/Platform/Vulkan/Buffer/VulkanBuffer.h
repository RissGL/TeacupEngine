//
// Created by 30205 on 2026/12/13.
//

#ifndef TEACUPENGINE_VULKANBUFFER_H
#define TEACUPENGINE_VULKANBUFFER_H

#include "Platform/Vulkan/Base/VulkanDevice.h"
#include <vulkan/vulkan_core.h>


namespace Teacup
{
    class VulkanBuffer
    {
        public:
        VulkanBuffer(VulkanDevice &device,VkDeviceSize size,VkBufferUsageFlags flags,bool persistentMap);

        ~VulkanBuffer();

        VulkanBuffer(const VulkanBuffer &) = delete;
        void operator=(const VulkanBuffer &) = delete;

        void SetData(const void *data,VkDeviceSize size,VkDeviceSize offset);

        VkBuffer GetBuffer(){return m_Buffer;};
        VkDeviceSize GetSize(){return m_Size;};

        private:
        VulkanDevice& m_Device;
        VkBuffer m_Buffer=VK_NULL_HANDLE;
        VkDeviceMemory m_Memory=VK_NULL_HANDLE;
        VkDeviceSize m_Size=0;
        void* m_Mapped=nullptr;
        bool m_PersistentMap = false;

    };
} // Teacup

#endif //TEACUPENGINE_VULKANBUFFER_H
