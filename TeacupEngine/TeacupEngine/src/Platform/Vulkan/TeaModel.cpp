//
// Created by 30205 on 2026/12/9.
//

#include "TeaModel.h"

namespace Teacup
{
    std::vector<VkVertexInputBindingDescription> TeaModel::Vertex::GetBindingDescriptions()
    {
    }

    std::vector<VkVertexInputAttributeDescription> TeaModel::Vertex::GetAttributeDescriptions()
    {

    }

    TeaModel::TeaModel(VulkanDevice &device, std::vector<Vertex> &vertices):m_Device(device)
    {
        CreateVertexBuffer(vertices);
    }

    TeaModel::~TeaModel()
    {
        vkDestroyBuffer(m_Device.GetVulkanDevice(), m_VertexBuffer, nullptr);
        vkFreeMemory(m_Device.GetVulkanDevice(),m_VertexBufferMemory, nullptr);
    }

    void TeaModel::bind(VkCommandBuffer commandBuffer)
    {
    }

    void TeaModel::draw(VkCommandBuffer commandBuffer)
    {
    }

    void TeaModel::CreateVertexBuffer(const std::vector<Vertex> &vertices)
    {
    }
} // Teacup