#include "VulkanFullscreenPass.h"

#include "VulkanFrameContext.h"
#include "VulkanRenderTarget.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

#include <SDL3/SDL.h>

namespace Teacup
{
    namespace
    {
        std::filesystem::path ResolveShaderPath(
            const std::string& filePath)
        {
            const std::filesystem::path requested(filePath);

            if (requested.is_absolute() ||
                std::filesystem::exists(requested))
            {
                return requested;
            }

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

        std::vector<char> ReadFile(const std::string& filePath)
        {
            const std::filesystem::path resolvedPath =
                ResolveShaderPath(filePath);

            std::ifstream file(
                resolvedPath,
                std::ios::ate | std::ios::binary);

            if (!file.is_open())
            {
                throw std::runtime_error(
                    "Failed to open shader: " +
                    resolvedPath.string());
            }

            const std::streamsize size = file.tellg();
            if (size <= 0)
                throw std::runtime_error("Empty shader file");

            std::vector<char> buffer(static_cast<size_t>(size));
            file.seekg(0);
            file.read(buffer.data(), size);

            return buffer;
        }

        VkShaderModule CreateShaderModule(
            VulkanDevice& device,
            const std::vector<char>& code)
        {
            if (code.empty() || code.size() % 4 != 0)
                throw std::runtime_error("Invalid SPIR-V code");

            VkShaderModuleCreateInfo info{};
            info.sType =
                VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            info.codeSize = code.size();
            info.pCode =
                reinterpret_cast<const uint32_t*>(code.data());

            VkShaderModule module = VK_NULL_HANDLE;

            if (vkCreateShaderModule(
                    device.GetVulkanDevice(),
                    &info,
                    nullptr,
                    &module) != VK_SUCCESS)
            {
                throw std::runtime_error(
                    "Failed to create fullscreen shader module");
            }

            return module;
        }
    }

    VulkanFullscreenPass::VulkanFullscreenPass(
        VulkanDevice& device,
        VkRenderPass swapChainRenderPass,
        VkExtent2D extent)
        : m_Device(device)
        , m_RenderPass(swapChainRenderPass)
        , m_Extent(extent)
    {
        if (m_RenderPass == VK_NULL_HANDLE)
            throw std::runtime_error(
                "VulkanFullscreenPass: invalid render pass");

        CreateDescriptorSetLayout();
        CreateDescriptorSet();
        CreatePipeline();
    }

    VulkanFullscreenPass::~VulkanFullscreenPass()
    {
        if (m_Device.GetVulkanDevice() != VK_NULL_HANDLE)
            vkDeviceWaitIdle(m_Device.GetVulkanDevice());

        DestroyPipeline();

        if (m_PipelineLayout != VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(
                m_Device.GetVulkanDevice(),
                m_PipelineLayout,
                nullptr);
            m_PipelineLayout = VK_NULL_HANDLE;
        }

        if (m_DescriptorPool != VK_NULL_HANDLE)
        {
            vkDestroyDescriptorPool(
                m_Device.GetVulkanDevice(),
                m_DescriptorPool,
                nullptr);
            m_DescriptorPool = VK_NULL_HANDLE;
            m_DescriptorSets.clear();
        }

        if (m_DescriptorSetLayout != VK_NULL_HANDLE)
        {
            vkDestroyDescriptorSetLayout(
                m_Device.GetVulkanDevice(),
                m_DescriptorSetLayout,
                nullptr);
            m_DescriptorSetLayout = VK_NULL_HANDLE;
        }
    }

    void VulkanFullscreenPass::CreateDescriptorSetLayout()
    {
        VkDescriptorSetLayoutBinding binding{};
        binding.binding = 0;
        binding.descriptorType =
            VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        binding.descriptorCount = 1;
        binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo info{};
        info.sType =
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        info.bindingCount = 1;
        info.pBindings = &binding;

        if (vkCreateDescriptorSetLayout(
                m_Device.GetVulkanDevice(),
                &info,
                nullptr,
                &m_DescriptorSetLayout) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanFullscreenPass: failed to create descriptor layout");
        }
    }

    void VulkanFullscreenPass::CreateDescriptorSet()
    {
        const uint32_t frameCount =
            VulkanFrameContext::MAX_FRAMES_IN_FLIGHT;

        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSize.descriptorCount = frameCount;

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType =
            VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.maxSets = frameCount;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;

        if (vkCreateDescriptorPool(
                m_Device.GetVulkanDevice(),
                &poolInfo,
                nullptr,
                &m_DescriptorPool) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanFullscreenPass: failed to create descriptor pool");
        }

        std::vector<VkDescriptorSetLayout> layouts(
            frameCount,
            m_DescriptorSetLayout);

        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType =
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = m_DescriptorPool;
        allocInfo.descriptorSetCount = frameCount;
        allocInfo.pSetLayouts = layouts.data();

        m_DescriptorSets.resize(frameCount);

        if (vkAllocateDescriptorSets(
                m_Device.GetVulkanDevice(),
                &allocInfo,
                m_DescriptorSets.data()) != VK_SUCCESS)
        {
            throw std::runtime_error(
                "VulkanFullscreenPass: failed to allocate descriptor sets");
        }
    }

    void VulkanFullscreenPass::CreatePipeline()
    {
        const std::vector<char> vertCode =
            ReadFile("shaders/fullscreen.vert.spv");
        const std::vector<char> fragCode =
            ReadFile("shaders/composite.frag.spv");

        VkShaderModule vertModule =
            CreateShaderModule(m_Device, vertCode);
        VkShaderModule fragModule =
            CreateShaderModule(m_Device, fragCode);

        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType =
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = vertModule;
        stages[0].pName = "main";

        stages[1].sType =
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = fragModule;
        stages[1].pName = "main";

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType =
            VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType =
            VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkViewport viewport{};
        viewport.width = static_cast<float>(m_Extent.width);
        viewport.height = static_cast<float>(m_Extent.height);
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.extent = m_Extent;

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType =
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.pViewports = &viewport;
        viewportState.scissorCount = 1;
        viewportState.pScissors = &scissor;

        VkPipelineRasterizationStateCreateInfo rasterization{};
        rasterization.sType =
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterization.polygonMode = VK_POLYGON_MODE_FILL;
        rasterization.cullMode = VK_CULL_MODE_NONE;
        rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterization.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType =
            VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState colorAttachment{};
        colorAttachment.blendEnable = VK_FALSE;
        colorAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT |
            VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT |
            VK_COLOR_COMPONENT_A_BIT;

        VkPipelineColorBlendStateCreateInfo colorBlend{};
        colorBlend.sType =
            VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlend.attachmentCount = 1;
        colorBlend.pAttachments = &colorAttachment;

        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType =
            VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = VK_FALSE;
        depthStencil.depthWriteEnable = VK_FALSE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_ALWAYS;
        depthStencil.stencilTestEnable = VK_FALSE;

        VkDynamicState dynamicStates[] = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };

        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType =
            VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates = dynamicStates;

        if (m_PipelineLayout == VK_NULL_HANDLE)
        {
            VkPipelineLayoutCreateInfo layoutInfo{};
            layoutInfo.sType =
                VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
            layoutInfo.setLayoutCount = 1;
            layoutInfo.pSetLayouts = &m_DescriptorSetLayout;

            if (vkCreatePipelineLayout(
                    m_Device.GetVulkanDevice(),
                    &layoutInfo,
                    nullptr,
                    &m_PipelineLayout) != VK_SUCCESS)
            {
                vkDestroyShaderModule(
                    m_Device.GetVulkanDevice(),
                    vertModule,
                    nullptr);
                vkDestroyShaderModule(
                    m_Device.GetVulkanDevice(),
                    fragModule,
                    nullptr);

                throw std::runtime_error(
                    "VulkanFullscreenPass: failed to create pipeline layout");
            }
        }

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType =
            VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterization;
        pipelineInfo.pMultisampleState = &multisample;
        pipelineInfo.pDepthStencilState = &depthStencil;
        pipelineInfo.pColorBlendState = &colorBlend;
        pipelineInfo.pDynamicState = &dynamicState;
        pipelineInfo.layout = m_PipelineLayout;
        pipelineInfo.renderPass = m_RenderPass;
        pipelineInfo.subpass = 0;
        pipelineInfo.basePipelineIndex = -1;

        const VkResult result = vkCreateGraphicsPipelines(
            m_Device.GetVulkanDevice(),
            VK_NULL_HANDLE,
            1,
            &pipelineInfo,
            nullptr,
            &m_Pipeline);

        vkDestroyShaderModule(
            m_Device.GetVulkanDevice(),
            vertModule,
            nullptr);
        vkDestroyShaderModule(
            m_Device.GetVulkanDevice(),
            fragModule,
            nullptr);

        if (result != VK_SUCCESS)
            throw std::runtime_error(
                "VulkanFullscreenPass: failed to create pipeline");
    }

    void VulkanFullscreenPass::DestroyPipeline()
    {
        if (m_Pipeline != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(
                m_Device.GetVulkanDevice(),
                m_Pipeline,
                nullptr);
            m_Pipeline = VK_NULL_HANDLE;
        }
    }

    void VulkanFullscreenPass::SetSource(
        const VulkanRenderTarget& target,
        uint32_t frameIndex)
    {
        SetSource(
            target.GetImageView(),
            target.GetSampler(),
            frameIndex);
    }

    void VulkanFullscreenPass::SetSource(
        VkImageView imageView,
        VkSampler sampler,
        uint32_t frameIndex)
    {
        if (frameIndex >= m_DescriptorSets.size())
            return;

        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout =
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView = imageView;
        imageInfo.sampler = sampler;

        VkWriteDescriptorSet write{};
        write.sType =
            VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = m_DescriptorSets[frameIndex];
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType =
            VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo = &imageInfo;

        vkUpdateDescriptorSets(
            m_Device.GetVulkanDevice(),
            1,
            &write,
            0,
            nullptr);
    }

    void VulkanFullscreenPass::Render(
        VkCommandBuffer commandBuffer,
        VkExtent2D extent,
        uint32_t frameIndex)
    {
        if (m_Pipeline == VK_NULL_HANDLE ||
            frameIndex >= m_DescriptorSets.size())
            return;

        VkViewport viewport{};
        viewport.width = static_cast<float>(extent.width);
        viewport.height = static_cast<float>(extent.height);
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.extent = extent;

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_Pipeline);

        const VkDescriptorSet descriptorSet =
            m_DescriptorSets[frameIndex];

        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_PipelineLayout,
            0,
            1,
            &descriptorSet,
            0,
            nullptr);

        vkCmdDraw(commandBuffer, 3, 1, 0, 0);
    }

    void VulkanFullscreenPass::OnResize(VkExtent2D extent)
    {
        m_Extent = extent;
    }

    void VulkanFullscreenPass::OnRenderPassRecreated(
        VkRenderPass swapChainRenderPass)
    {
        if (swapChainRenderPass == VK_NULL_HANDLE ||
            swapChainRenderPass == m_RenderPass)
        {
            return;
        }

        vkDeviceWaitIdle(m_Device.GetVulkanDevice());
        DestroyPipeline();
        m_RenderPass = swapChainRenderPass;
        CreatePipeline();
    }
}
