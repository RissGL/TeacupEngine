//
// Created by 30205 on 2026/12/7.
//

#include "VulkanPipeline.h"
#include <filesystem>
#include <fstream>

#include <SDL3/SDL.h>
#include "VulkanMesh.h"
namespace Teacup
{
    VulkanPipeline::VulkanPipeline(
        VulkanDevice& device,
        const std::string& vertexShaderFile,
        const std::string& fragmentShaderFile,
        const PipelineConfigInfo& configInfo)
        : m_Device(device)
    {
        CreateGraphicsPipeline(vertexShaderFile, fragmentShaderFile, configInfo);
    }

    VulkanPipeline::~VulkanPipeline()
    {
        VkDevice device = m_Device.GetVulkanDevice();

        if (m_GraphicsPipeline != VK_NULL_HANDLE)
            vkDestroyPipeline(device, m_GraphicsPipeline, nullptr);

        // if (m_PipelineLayout != VK_NULL_HANDLE)
        //     vkDestroyPipelineLayout(device, m_PipelineLayout, nullptr);

        if (m_VertShader != VK_NULL_HANDLE)
            vkDestroyShaderModule(device, m_VertShader, nullptr);

        if (m_FragShader != VK_NULL_HANDLE)
            vkDestroyShaderModule(device, m_FragShader, nullptr);
    }

    PipelineConfigInfo VulkanPipeline::DefaultPipelineConfigInfo(uint32_t width, uint32_t height)
    {
        PipelineConfigInfo configInfo{};

        configInfo.inputAssemblyInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        configInfo.inputAssemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        configInfo.inputAssemblyInfo.primitiveRestartEnable = VK_FALSE;

        configInfo.viewport.x = 0.0f;
        configInfo.viewport.y = 0.0f;
        configInfo.viewport.width = static_cast<float>(width);
        configInfo.viewport.height = static_cast<float>(height);
        configInfo.viewport.minDepth = 0.0f;
        configInfo.viewport.maxDepth = 1.0f;

        configInfo.scissor.offset = {0, 0};
        configInfo.scissor.extent = {width, height};

        configInfo.viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        configInfo.viewportInfo.viewportCount = 1;
        //configInfo.viewportInfo.pViewports = &configInfo.viewport;
        configInfo.viewportInfo.scissorCount = 1;
        //configInfo.viewportInfo.pScissors = &configInfo.scissor;

        configInfo.rasterizationInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        configInfo.rasterizationInfo.depthClampEnable = VK_FALSE;
        configInfo.rasterizationInfo.rasterizerDiscardEnable = VK_FALSE;
        configInfo.rasterizationInfo.polygonMode = VK_POLYGON_MODE_FILL;
        configInfo.rasterizationInfo.lineWidth = 1.0f;
        configInfo.rasterizationInfo.cullMode = VK_CULL_MODE_NONE;
        configInfo.rasterizationInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
        configInfo.rasterizationInfo.depthBiasEnable = VK_FALSE;
        configInfo.rasterizationInfo.depthBiasConstantFactor = 0.0f; // Optional
        configInfo.rasterizationInfo.depthBiasClamp = 0.0f; // Optional
        configInfo.rasterizationInfo.depthBiasSlopeFactor = 0.0f; // Optional

        configInfo.multisampleInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        configInfo.multisampleInfo.sampleShadingEnable = VK_FALSE;
        configInfo.multisampleInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        configInfo.multisampleInfo.minSampleShading = 1.0f; // Optional
        configInfo.multisampleInfo.pSampleMask = nullptr; // Optional
        configInfo.multisampleInfo.alphaToCoverageEnable = VK_FALSE; // Optional
        configInfo.multisampleInfo.alphaToOneEnable = VK_FALSE; // Optional

        configInfo.colorBlendAttachment.colorWriteMask =
                VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                VK_COLOR_COMPONENT_A_BIT;
        configInfo.colorBlendAttachment.blendEnable = VK_TRUE;
        configInfo.colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        configInfo.colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        configInfo.colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        configInfo.colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        configInfo.colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        configInfo.colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;

        configInfo.colorBlendInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        configInfo.colorBlendInfo.logicOpEnable = VK_FALSE;
        configInfo.colorBlendInfo.logicOp = VK_LOGIC_OP_COPY; // Optional
        configInfo.colorBlendInfo.attachmentCount = 1;
        //configInfo.colorBlendInfo.pAttachments = &configInfo.colorBlendAttachment;
        configInfo.colorBlendInfo.blendConstants[0] = 0.0f; // Optional
        configInfo.colorBlendInfo.blendConstants[1] = 0.0f; // Optional
        configInfo.colorBlendInfo.blendConstants[2] = 0.0f; // Optional
        configInfo.colorBlendInfo.blendConstants[3] = 0.0f; // Optional

        configInfo.depthStencilInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        configInfo.depthStencilInfo.depthTestEnable = VK_FALSE;
        configInfo.depthStencilInfo.depthWriteEnable = VK_FALSE;
        configInfo.depthStencilInfo.depthCompareOp = VK_COMPARE_OP_LESS;
        configInfo.depthStencilInfo.depthBoundsTestEnable = VK_FALSE;
        configInfo.depthStencilInfo.minDepthBounds = 0.0f; // Optional
        configInfo.depthStencilInfo.maxDepthBounds = 1.0f; // Optional
        configInfo.depthStencilInfo.stencilTestEnable = VK_FALSE;
        configInfo.depthStencilInfo.front = {}; // Optional
        configInfo.depthStencilInfo.back = {}; // Optional

        
        return configInfo;
    }

    static std::filesystem::path ResolveShaderPath(
        const std::string& filePath)
    {
        const std::filesystem::path requested(filePath);

        if (requested.is_absolute() || std::filesystem::exists(requested))
            return requested;

        const char* basePath = SDL_GetBasePath();
        if (basePath != nullptr)
        {
            const std::filesystem::path candidate =
                std::filesystem::path(basePath) / requested;

            if (std::filesystem::exists(candidate))
                return candidate;
        }

        return requested;
    }

    std::vector<char> VulkanPipeline::ReadFile(const std::string &filePath)
    {
        const std::filesystem::path resolvedPath =
            ResolveShaderPath(filePath);

        std::ifstream file(
            resolvedPath,
            std::ios::ate | std::ios::binary);

        if (!file.is_open())
        {
            throw std::runtime_error(
                "Failed to open shader file: " +
                resolvedPath.string());
        }

        const std::streamsize fileSize = file.tellg();
        if (fileSize <= 0)
        {
            throw std::runtime_error(
                "Failed to open shader file: " +
                resolvedPath.string());
        }

        std::vector<char> buffer(static_cast<std::size_t>(fileSize));
        file.seekg(0);
        file.read(buffer.data(), fileSize);

        if (!file)
            throw std::runtime_error("Failed to read shader file: " + filePath);
        return buffer;
    }

    void VulkanPipeline::CreateGraphicsPipeline(
        const std::string &vertexShaderFile,
        const std::string &fragmentShaderFile,
        const PipelineConfigInfo &configInfo)
    {
        auto vertCode = ReadFile(vertexShaderFile);
        auto fragCode = ReadFile(fragmentShaderFile);

        m_VertShader = CreateShaderModule(vertCode);
        m_FragShader = CreateShaderModule(fragCode);

        VkPipelineShaderStageCreateInfo shaderStages[2]{};

        shaderStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        shaderStages[0].module = m_VertShader;
        shaderStages[0].pName = "main";

        shaderStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        shaderStages[1].module = m_FragShader;
        shaderStages[1].pName = "main";

        auto bindingDes=VulkanMesh::Vertex::GetBindingDescriptions();
        auto attributeDes=VulkanMesh::Vertex::GetAttributeDescriptions();
        VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
        vertexInputInfo.sType =
                VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInputInfo.vertexBindingDescriptionCount =static_cast<uint32_t>(bindingDes.size());
        vertexInputInfo.vertexAttributeDescriptionCount=static_cast<uint32_t>(attributeDes.size());
        vertexInputInfo.pVertexBindingDescriptions = bindingDes.data();
        vertexInputInfo.pVertexAttributeDescriptions = attributeDes.data();

        VkViewport viewport = configInfo.viewport;
        VkRect2D scissor = configInfo.scissor;

        VkPipelineViewportStateCreateInfo viewportInfo = configInfo.viewportInfo;
        viewportInfo.pViewports = &viewport;
        viewportInfo.pScissors = &scissor;

        VkPipelineColorBlendAttachmentState colorAttachment =
                configInfo.colorBlendAttachment;

        VkPipelineColorBlendStateCreateInfo colorBlendInfo =
                configInfo.colorBlendInfo;
        colorBlendInfo.pAttachments = &colorAttachment;

        /*VkPipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

        if (IsVkError(vkCreatePipelineLayout(
            m_Device.GetVulkanDevice(),
            &layoutInfo,
            nullptr,
            &m_PipelineLayout))) {
            throw std::runtime_error("Failed to create pipeline layout");
        }
        */

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = shaderStages;
        pipelineInfo.pVertexInputState = &vertexInputInfo;
        pipelineInfo.pInputAssemblyState = &configInfo.inputAssemblyInfo;
        pipelineInfo.pViewportState = &viewportInfo;
        pipelineInfo.pRasterizationState = &configInfo.rasterizationInfo;
        pipelineInfo.pMultisampleState = &configInfo.multisampleInfo;
        pipelineInfo.pColorBlendState = &colorBlendInfo;
        pipelineInfo.pDepthStencilState = &configInfo.depthStencilInfo;
        pipelineInfo.pDynamicState = nullptr;

        if (configInfo.pipelineLayout == VK_NULL_HANDLE)
            throw std::runtime_error("Pipeline layout is null");

        pipelineInfo.layout = configInfo.pipelineLayout;

        pipelineInfo.renderPass = configInfo.renderPass;
        pipelineInfo.subpass = configInfo.subpass;

        pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
        pipelineInfo.basePipelineIndex = -1;

        if (IsVkError(vkCreateGraphicsPipelines(
            m_Device.GetVulkanDevice(),
            VK_NULL_HANDLE,
            1,
            &pipelineInfo,
            nullptr,
            &m_GraphicsPipeline))) {
            throw std::runtime_error("Failed to create graphics pipeline");
        }
    }

    VkShaderModule VulkanPipeline::CreateShaderModule(
        const std::vector<char> &shaderCode)
    {
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = shaderCode.size();
        createInfo.pCode =
                reinterpret_cast<const uint32_t *>(shaderCode.data());

        VkShaderModule shaderModule = VK_NULL_HANDLE;

        if (IsVkError(vkCreateShaderModule(
            m_Device.GetVulkanDevice(),
            &createInfo,
            nullptr,
            &shaderModule))) {
            throw std::runtime_error("Failed to create shader module");
        }

        return shaderModule;
    }

    void VulkanPipeline::Bind(VkCommandBuffer commandBuffer) const
    {
        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_GraphicsPipeline);
    }
} // Teacup