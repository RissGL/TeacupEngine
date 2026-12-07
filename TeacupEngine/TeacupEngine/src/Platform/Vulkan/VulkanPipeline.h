//
// Created by 30205 on 2026/12/7.
//

#ifndef TEACUPENGINE_VULKANPIPELINE_H
#define TEACUPENGINE_VULKANPIPELINE_H
#include "VulkanDevice.h"
#include "Tcpch.h"

namespace Teacup
{
    struct PipelineConfigInfo{};

    class VulkanPipeline
    {
        public:
        VulkanPipeline(
        VulkanDevice& device,
        const std::string& vertexShaderFile,
        const std::string& fragmentShaderFile,
        const PipelineConfigInfo& configInfo);

        ~VulkanPipeline(){};

        VulkanPipeline(const VulkanPipeline&) = delete;
        void operator=(const VulkanPipeline&) = delete;

        static PipelineConfigInfo DefaultPipelineConfigInfo(uint32_t width, uint32_t height);

        private:
        static std::vector<char> ReadFile(const std::string &filePath);

        void CreateGraphicsPipeline(std::string& vertexShaderFile,
            std::string& fragmentShaderFile,PipelineConfigInfo& configInfo);
        void CreateShaderModule(const std::vector<char>& shaderCode,VkShaderModule& shaderModule);

        VkPipeline graphicsPipeline;
        VkShaderModule vertShaderModule;
        VkShaderModule fragShaderModule;
        VulkanDevice& m_device;
    };
} // Teacup

#endif //TEACUPENGINE_VULKANPIPELINE_H
