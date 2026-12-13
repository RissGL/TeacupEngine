//
// Created by 30205 on 2026/12/13.
//

#include "VulkanBuffer.h"
#include <vulkan/vulkan.h>


namespace Teacup
{
    VulkanBuffer::VulkanBuffer(VulkanDevice &device, VkDeviceSize size, VkBufferUsageFlags flags, bool persistentMap)
        :m_Device(device),m_Size(size),m_PersistentMap(persistentMap)
    {
        VkDevice vkDevice = m_Device.GetVulkanDevice();

        VkBufferCreateInfo bufferInfo = {};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = flags;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (IsVkError(vkCreateBuffer(vkDevice, &bufferInfo, nullptr, &m_Buffer)))
        {
            throw std::runtime_error("Failed to create Vulkan buffer!");
        }

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(vkDevice, m_Buffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo = {};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = m_Device.FindMemoryType(
            memRequirements.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

        if (IsVkError(vkAllocateMemory(vkDevice, &allocInfo, nullptr, &m_Memory)))
        {
            throw std::runtime_error("Failed to allocate Vulkan memory!");
        }

        if (IsVkError(vkBindBufferMemory(vkDevice, m_Buffer, m_Memory,0)))
        {
            vkFreeMemory(vkDevice, m_Memory, nullptr);
            vkDestroyBuffer(vkDevice, m_Buffer, nullptr);

            m_Buffer=VK_NULL_HANDLE;
            m_Memory=VK_NULL_HANDLE;

            throw std::runtime_error("Failed to bind Vulkan memory!");
        }

        if (m_PersistentMap)
        {
            if (vkMapMemory(vkDevice,m_Memory,0,VK_WHOLE_SIZE,0,&m_Mapped))
            {
                vkDestroyBuffer(vkDevice, m_Buffer, nullptr);
                vkFreeMemory(vkDevice, m_Memory, nullptr);

                m_Buffer=VK_NULL_HANDLE;
                m_Memory=VK_NULL_HANDLE;

                throw std::runtime_error("Failed to map Vulkan memory!");
            }
        }
    }

    VulkanBuffer::~VulkanBuffer()
    {
        VkDevice device = m_Device.GetVulkanDevice();

        if (m_Mapped)
        {
            vkUnmapMemory(device, m_Memory);
            m_Mapped = nullptr;
        }

        if (m_Buffer != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(device, m_Buffer, nullptr);
            m_Buffer = VK_NULL_HANDLE;
        }

        if (m_Memory != VK_NULL_HANDLE)
        {
            vkFreeMemory(device, m_Memory, nullptr);
            m_Memory = VK_NULL_HANDLE;
        }
    }

    void VulkanBuffer::SetData(const void *data, VkDeviceSize size, VkDeviceSize offset)
    {
        if (data == nullptr | size == 0)
        {
            return;
        }

        if (offset >= m_Size || size > m_Size - offset)
        {
            throw std::runtime_error("VulkanBuffer::SetData(): Invalid offset!");
            return;
        }

        VkDevice vkDevice = m_Device.GetVulkanDevice();

        if (!m_PersistentMap)
        {
            if (IsVkError(vkMapMemory(vkDevice, m_Memory, 0, VK_WHOLE_SIZE, 0, &m_Mapped))
            {
                throw std::runtime_error("Failed to map Vulkan memory!");
            }
        }

        std::memcpy(static_cast<char *>(m_Mapped) + offset, data,static_cast<size_t> size);

        if (!m_PersistentMap)
        {
            vkUnmapMemory(vkDevice, m_Memory);
        }
    }
} // Teacup