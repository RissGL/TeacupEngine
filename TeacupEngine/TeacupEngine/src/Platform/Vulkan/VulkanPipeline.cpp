//
// Created by 30205 on 2026/12/7.
//

#include "VulkanPipeline.h"
#include <fstream>

namespace Teacup
{
    VulkanPipeline::VulkanPipeline(VulkanDevice &device, const std::string &vertexShaderFile,
        const std::string &fragmentShaderFile, const PipelineConfigInfo &configInfo)
    :m_device(device)
    {
    }

    PipelineConfigInfo VulkanPipeline::DefaultPipelineConfigInfo(uint32_t width, uint32_t height)
    {
        PipelineConfigInfo pipelineConfigInfo{};
        return pipelineConfigInfo;
    }

    std::vector<char> VulkanPipeline::ReadFile(const std::string &filePath)
    {
        std::ifstream file(filePath,std::ios::ate| std::ios::binary);
        if (!file.is_open())
            throw std::runtime_error("Failed to open shader file: " + filePath);

        const std::streamsize fileSize = file.tellg();
        if (fileSize <= 0)
            throw std::runtime_error("Failed to open shader file: " + filePath);

        std::vector<char> buffer(static_cast<std::size_t>(fileSize));
        file.seekg(0);
        file.read(buffer.data(), fileSize);

        if (!file)
            throw std::runtime_error("Failed to read shader file: " + filePath);
        return buffer;
    }

    void VulkanPipeline::CreateGraphicsPipeline(std::string &vertexShaderFile, std::string &fragmentShaderFile,
        PipelineConfigInfo &configInfo)
    {
    }

    void VulkanPipeline::CreateShaderModule(const std::vector<char> &shaderCode, VkShaderModule&shaderModule)
    {
        VkShaderModuleCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = shaderCode.size();
        createInfo.pCode=reinterpret_cast<const uint32_t*>(shaderCode.data());

        TC_ASSERT_MSG(!CheckVkResult
            (vkCreateShaderModule(m_device.GetVulkanDevice(), &createInfo, nullptr, &shaderModule))
            , "Failed to create shader module");
    }
} // Teacup