//
// Created by 30205 on 2026/12/9.
//

#ifndef TEACUPENGINE_TEAMODEL_H
#define TEACUPENGINE_TEAMODEL_H

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include "Base/VulkanDevice.h"
#include "Tcpch.h"
#include <glm/glm.hpp>

namespace Teacup
{
    class VulkanMesh
    {
    public:
        struct Vertex
        {
            glm::vec2 position;
            glm::vec3 color;
            static std::vector<VkVertexInputBindingDescription> GetBindingDescriptions() ;
            static std::vector<VkVertexInputAttributeDescription> GetAttributeDescriptions() ;
        };

        VulkanMesh(VulkanDevice &device, const std::vector<Vertex> &vertices);
        ~VulkanMesh();

        VulkanMesh(const VulkanMesh &)=delete;
        void operator=(const VulkanMesh &)=delete;

        void Bind(VkCommandBuffer commandBuffer);
        void Draw(VkCommandBuffer commandBuffer);
    private:
        void CreateVertexBuffer(const std::vector <Vertex> &vertices);

        VulkanDevice &m_Device;
        VkBuffer m_VertexBuffer;
        VkDeviceMemory m_VertexBufferMemory;
        uint32_t m_VertexCount;
    };
} // Teacup

#endif //TEACUPENGINE_TEAMODEL_H
