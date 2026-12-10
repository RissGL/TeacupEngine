//
// Created by 30205 on 2026/12/9.
//

#include "VulkanMesh.h"

namespace Teacup
{
    std::vector<VkVertexInputBindingDescription> VulkanMesh::Vertex::GetBindingDescriptions()
    {
        std::vector<VkVertexInputBindingDescription> bindingDescriptions(1);
        bindingDescriptions[0].binding=0;
        bindingDescriptions[0].stride=sizeof(Vertex);
        bindingDescriptions[0].inputRate=VK_VERTEX_INPUT_RATE_VERTEX;
        return bindingDescriptions;
    }

    std::vector<VkVertexInputAttributeDescription> VulkanMesh::Vertex::GetAttributeDescriptions()
    {
        std::vector<VkVertexInputAttributeDescription> attributeDescriptions(1);

        attributeDescriptions[0].binding=0;
        attributeDescriptions[0].location=0;
        attributeDescriptions[0].format=VK_FORMAT_R32G32_SFLOAT;
        attributeDescriptions[0].offset=0;
        return attributeDescriptions;
    }

    VulkanMesh::VulkanMesh(VulkanDevice &device, std::vector<Vertex> &vertices):m_Device(device)
    {
        CreateVertexBuffer(vertices);
    }

    VulkanMesh::~VulkanMesh()
    {
        vkDestroyBuffer(m_Device.GetVulkanDevice(), m_VertexBuffer, nullptr);
        vkFreeMemory(m_Device.GetVulkanDevice(),m_VertexBufferMemory, nullptr);
    }


    void VulkanMesh::CreateVertexBuffer(const std::vector<Vertex> &vertices)
    {
        m_VertexCount=static_cast<uint32_t>(vertices.size());
        TC_ASSERT_MSG(m_VertexCount<3,"vertex count must be greater than 3")
        VkDeviceSize bufferSize=sizeof(vertices[0])*m_VertexCount;
        m_Device.CreateBuffer(
            bufferSize,
            VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            m_VertexBuffer,
            m_VertexBufferMemory);

        void* data;
        vkMapMemory(m_Device.GetVulkanDevice(), m_VertexBufferMemory, 0, bufferSize,0, &data);
        memcpy(data, vertices.data(), static_cast<size_t>(bufferSize));
        vkUnmapMemory(m_Device.GetVulkanDevice(), m_VertexBufferMemory);
    }


    void VulkanMesh::bind(VkCommandBuffer commandBuffer)
    {
        VkBuffer buffers[]={m_VertexBuffer};
        VkDeviceSize offsets[]={0};
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, buffers, offsets);
    }

    void VulkanMesh::draw(VkCommandBuffer commandBuffer)
    {
        vkCmdDraw(commandBuffer, m_VertexCount, 1, 0,0);
    }

} // Teacup