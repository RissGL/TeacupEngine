//
// Created by 30205 on 2026/12/7.
//

#ifndef TEACUPENGINE_VULKANPIPELINE_H
#define TEACUPENGINE_VULKANPIPELINE_H
#pragma once

#include "Base/VulkanDevice.h"
#include "Tcpch.h"

namespace Teacup
{
    struct PipelineConfigInfo
    {
        VkViewport viewport{};
        VkRect2D scissor{};

        VkPipelineViewportStateCreateInfo viewportInfo{};
        VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo{};
        VkPipelineRasterizationStateCreateInfo rasterizationInfo{};
        VkPipelineMultisampleStateCreateInfo multisampleInfo{};
        VkPipelineColorBlendAttachmentState colorBlendAttachment{};
        VkPipelineColorBlendStateCreateInfo colorBlendInfo{};
        VkPipelineDepthStencilStateCreateInfo depthStencilInfo{};

        VkRenderPass renderPass = VK_NULL_HANDLE;
        VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
        uint32_t subpass = 0;
    };

    class VulkanPipeline
    {
    public:
        VulkanPipeline(
            VulkanDevice &device,
            const std::string &vertexShaderFile,
            const std::string &fragmentShaderFile,
            const PipelineConfigInfo &configInfo);

        ~VulkanPipeline();

        VulkanPipeline(const VulkanPipeline &) = delete;

        VulkanPipeline &operator=(const VulkanPipeline &) = delete;

        static PipelineConfigInfo DefaultPipelineConfigInfo(
            uint32_t width,
            uint32_t height);

        void Bind(VkCommandBuffer commandBuffer) const;

        VkPipeline GetPipeline() const { return m_GraphicsPipeline; }
        //VkPipelineLayout GetPipelineLayout() const { return m_PipelineLayout; }

    private:
        static std::vector<char> ReadFile(const std::string &filePath);

        void CreateGraphicsPipeline(
            const std::string &vertexShaderFile,
            const std::string &fragmentShaderFile,
            const PipelineConfigInfo &configInfo);

        VkShaderModule CreateShaderModule(const std::vector<char> &code);

    private:
        VulkanDevice &m_Device;

        VkPipeline m_GraphicsPipeline = VK_NULL_HANDLE;
        //VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;

        VkShaderModule m_VertShader = VK_NULL_HANDLE;
        VkShaderModule m_FragShader = VK_NULL_HANDLE;
    };
}
#endif //TEACUPENGINE_VULKANPIPELINE_H
