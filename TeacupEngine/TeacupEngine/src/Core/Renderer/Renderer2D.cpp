#include "Renderer2D.h"

#include "Core/Camera/OrthographicCamera.h"
#include "Platform/Vulkan/Base/VulkanDevice.h"
#include "Platform/Vulkan/Buffer/VulkanBuffer.h"

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <vector>

#include <SDL3/SDL.h>

#include "Platform/Vulkan/VulkanTexture2D.h"

namespace Teacup
{
    namespace
    {
        struct QuadVertex
        {
            glm::vec3 Position;
            glm::vec4 Color;
            glm::vec2 TexCoord;
        };

        struct Batch
        {
            VkDescriptorSet DescriptorSet = VK_NULL_HANDLE;
            uint32_t FirstQuad = 0;
            uint32_t QuadCount = 0;
        };

        struct TextureEntry
        {
            std::unique_ptr<VulkanTexture2D> Texture;
            VkDescriptorSet DescriptorSet = VK_NULL_HANDLE;
        };

        struct Renderer2DData
        {
            static constexpr uint32_t MaxQuads = 10000;
            static constexpr uint32_t MaxVertices = MaxQuads * 4;
            static constexpr uint32_t MaxIndices = MaxQuads * 6;

            VulkanDevice* Device = nullptr;
            VkRenderPass RenderPass = VK_NULL_HANDLE;
            VkExtent2D Extent{};

            VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;
            VkPipeline Pipeline = VK_NULL_HANDLE;

            VkDescriptorSetLayout DescriptorSetLayout = VK_NULL_HANDLE;
            VkDescriptorPool DescriptorPool = VK_NULL_HANDLE;
            VkDescriptorSet WhiteTextureDescriptorSet = VK_NULL_HANDLE;

            std::unique_ptr<VulkanTexture2D> WhiteTexture;
            std::vector<TextureEntry> Textures;

            std::unique_ptr<VulkanBuffer> VertexBuffer;
            std::unique_ptr<VulkanBuffer> IndexBuffer;

            std::vector<QuadVertex> Vertices;
            std::vector<Batch> Batches;
            uint32_t QuadCount = 0;

            glm::mat4 ViewProjection{1.0f};

            bool Initialized = false;
        };

        static Renderer2DData s_Data;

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

        static std::vector<char> ReadFile(const std::string& filePath)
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

        static VkShaderModule CreateShaderModule(
            const std::vector<char>& code)
        {
            if (code.empty() || code.size() % 4 != 0)
                throw std::runtime_error("Invalid SPIR-V code");

            VkShaderModuleCreateInfo createInfo{};
            createInfo.sType =
                VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
            createInfo.codeSize = code.size();
            createInfo.pCode =
                reinterpret_cast<const uint32_t*>(code.data());

            VkShaderModule module = VK_NULL_HANDLE;

            if (vkCreateShaderModule(
                    s_Data.Device->GetVulkanDevice(),
                    &createInfo,
                    nullptr,
                    &module) != VK_SUCCESS)
            {
                throw std::runtime_error("Failed to create shader module");
            }

            return module;
        }

        static void DestroyPipeline()
        {
            if (s_Data.Pipeline != VK_NULL_HANDLE)
            {
                vkDestroyPipeline(
                    s_Data.Device->GetVulkanDevice(),
                    s_Data.Pipeline,
                    nullptr);
                s_Data.Pipeline = VK_NULL_HANDLE;
            }

            if (s_Data.PipelineLayout != VK_NULL_HANDLE)
            {
                vkDestroyPipelineLayout(
                    s_Data.Device->GetVulkanDevice(),
                    s_Data.PipelineLayout,
                    nullptr);
                s_Data.PipelineLayout = VK_NULL_HANDLE;
            }
        }

        static void CreateBuffers()
        {
            s_Data.VertexBuffer = std::make_unique<VulkanBuffer>(
                *s_Data.Device,
                Renderer2DData::MaxVertices * sizeof(QuadVertex),
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                true);

            s_Data.IndexBuffer = std::make_unique<VulkanBuffer>(
                *s_Data.Device,
                Renderer2DData::MaxIndices * sizeof(uint32_t),
                VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                true);

            std::vector<uint32_t> indices(Renderer2DData::MaxIndices);

            for (uint32_t i = 0; i < Renderer2DData::MaxQuads; ++i)
            {
                const uint32_t vertexOffset = i * 4;
                const uint32_t indexOffset = i * 6;

                indices[indexOffset + 0] = vertexOffset + 0;
                indices[indexOffset + 1] = vertexOffset + 1;
                indices[indexOffset + 2] = vertexOffset + 2;
                indices[indexOffset + 3] = vertexOffset + 2;
                indices[indexOffset + 4] = vertexOffset + 3;
                indices[indexOffset + 5] = vertexOffset + 0;
            }

            s_Data.IndexBuffer->SetData(
                indices.data(),
                indices.size() * sizeof(uint32_t),
                0);
        }

        static constexpr uint32_t MaxTextures = 1024;

        static void CreateDescriptors()
        {
            VkDescriptorSetLayoutBinding binding{};
            binding.binding = 0;
            binding.descriptorType =
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            binding.descriptorCount = 1;
            binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

            VkDescriptorSetLayoutCreateInfo layoutInfo{};
            layoutInfo.sType =
                VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
            layoutInfo.bindingCount = 1;
            layoutInfo.pBindings = &binding;

            if (vkCreateDescriptorSetLayout(
                    s_Data.Device->GetVulkanDevice(),
                    &layoutInfo,
                    nullptr,
                    &s_Data.DescriptorSetLayout) != VK_SUCCESS)
            {
                throw std::runtime_error(
                    "Failed to create Renderer2D descriptor layout");
            }

            VkDescriptorPoolSize poolSize{};
            poolSize.type =
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            poolSize.descriptorCount = MaxTextures;

            VkDescriptorPoolCreateInfo poolInfo{};
            poolInfo.sType =
                VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
            poolInfo.maxSets = MaxTextures;
            poolInfo.poolSizeCount = 1;
            poolInfo.pPoolSizes = &poolSize;

            if (vkCreateDescriptorPool(
                    s_Data.Device->GetVulkanDevice(),
                    &poolInfo,
                    nullptr,
                    &s_Data.DescriptorPool) != VK_SUCCESS)
            {
                throw std::runtime_error(
                    "Failed to create Renderer2D descriptor pool");
            }
        }

        static VkDescriptorSet AllocateTextureDescriptorSet()
        {
            VkDescriptorSetAllocateInfo allocInfo{};
            allocInfo.sType =
                VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
            allocInfo.descriptorPool = s_Data.DescriptorPool;
            allocInfo.descriptorSetCount = 1;
            allocInfo.pSetLayouts = &s_Data.DescriptorSetLayout;

            VkDescriptorSet set = VK_NULL_HANDLE;

            if (vkAllocateDescriptorSets(
                    s_Data.Device->GetVulkanDevice(),
                    &allocInfo,
                    &set) != VK_SUCCESS)
            {
                throw std::runtime_error(
                    "Failed to allocate texture descriptor set");
            }

            return set;
        }

        static void WriteTextureDescriptor(
            VkDescriptorSet set,
            const VulkanTexture2D& texture)
        {
            VkDescriptorImageInfo imageInfo{};
            imageInfo.imageLayout =
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfo.imageView = texture.GetImageView();
            imageInfo.sampler = texture.GetSampler();

            VkWriteDescriptorSet write{};
            write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write.dstSet = set;
            write.dstBinding = 0;
            write.descriptorCount = 1;
            write.descriptorType =
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            write.pImageInfo = &imageInfo;

            vkUpdateDescriptorSets(
                s_Data.Device->GetVulkanDevice(),
                1,
                &write,
                0,
                nullptr);
        }

        static VkDescriptorSet GetTextureDescriptorSet(
            const VulkanTexture2D* texture)
        {
            if (texture == nullptr)
                return s_Data.WhiteTextureDescriptorSet;

            for (const TextureEntry& entry : s_Data.Textures)
            {
                if (entry.Texture.get() == texture)
                    return entry.DescriptorSet;
            }

            return s_Data.WhiteTextureDescriptorSet;
        }

        static void DestroyDescriptors()
        {
            VkDevice device = s_Data.Device->GetVulkanDevice();

            if (s_Data.DescriptorPool != VK_NULL_HANDLE)
            {
                vkDestroyDescriptorPool(
                    device,
                    s_Data.DescriptorPool,
                    nullptr);
                s_Data.DescriptorPool = VK_NULL_HANDLE;
            }

            if (s_Data.DescriptorSetLayout != VK_NULL_HANDLE)
            {
                vkDestroyDescriptorSetLayout(
                    device,
                    s_Data.DescriptorSetLayout,
                    nullptr);
                s_Data.DescriptorSetLayout = VK_NULL_HANDLE;
            }
        }

        static void CreatePipeline()
        {
            const std::vector<char> vertCode =
                ReadFile("shaders/quad.vert.spv");
            const std::vector<char> fragCode =
                ReadFile("shaders/quad.frag.spv");

            VkShaderModule vertModule = CreateShaderModule(vertCode);
            VkShaderModule fragModule = CreateShaderModule(fragCode);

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

            VkVertexInputBindingDescription binding{};
            binding.binding = 0;
            binding.stride = sizeof(QuadVertex);
            binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

            std::array<VkVertexInputAttributeDescription, 3> attributes{};
            attributes[0].location = 0;
            attributes[0].binding = 0;
            attributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
            attributes[0].offset = offsetof(QuadVertex, Position);

            attributes[1].location = 1;
            attributes[1].binding = 0;
            attributes[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
            attributes[1].offset = offsetof(QuadVertex, Color);

            attributes[2].location = 2;
            attributes[2].binding = 0;
            attributes[2].format = VK_FORMAT_R32G32_SFLOAT;
            attributes[2].offset = offsetof(QuadVertex, TexCoord);

            VkPipelineVertexInputStateCreateInfo vertexInput{};
            vertexInput.sType =
                VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
            vertexInput.vertexBindingDescriptionCount = 1;
            vertexInput.pVertexBindingDescriptions = &binding;
            vertexInput.vertexAttributeDescriptionCount =
                static_cast<uint32_t>(attributes.size());
            vertexInput.pVertexAttributeDescriptions = attributes.data();

            VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
            inputAssembly.sType =
                VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
            inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

            VkViewport viewport{};
            viewport.width = static_cast<float>(s_Data.Extent.width);
            viewport.height = static_cast<float>(s_Data.Extent.height);
            viewport.maxDepth = 1.0f;

            VkRect2D scissor{};
            scissor.extent = s_Data.Extent;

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
            colorAttachment.blendEnable = VK_TRUE;
            colorAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
            colorAttachment.dstColorBlendFactor =
                VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            colorAttachment.colorBlendOp = VK_BLEND_OP_ADD;
            colorAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
            colorAttachment.dstAlphaBlendFactor =
                VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            colorAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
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

            VkPushConstantRange pushRange{};
            pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
            pushRange.size = sizeof(glm::mat4);

            VkDescriptorSetLayout setLayouts[] = {
                s_Data.DescriptorSetLayout
            };

            VkPipelineLayoutCreateInfo layoutInfo{};
            layoutInfo.sType =
                VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
            layoutInfo.setLayoutCount = 1;
            layoutInfo.pSetLayouts = setLayouts;
            layoutInfo.pushConstantRangeCount = 1;
            layoutInfo.pPushConstantRanges = &pushRange;

            if (vkCreatePipelineLayout(
                    s_Data.Device->GetVulkanDevice(),
                    &layoutInfo,
                    nullptr,
                    &s_Data.PipelineLayout) != VK_SUCCESS)
            {
                vkDestroyShaderModule(
                    s_Data.Device->GetVulkanDevice(),
                    vertModule,
                    nullptr);
                vkDestroyShaderModule(
                    s_Data.Device->GetVulkanDevice(),
                    fragModule,
                    nullptr);

                throw std::runtime_error("Failed to create Renderer2D layout");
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
            pipelineInfo.layout = s_Data.PipelineLayout;
            pipelineInfo.renderPass = s_Data.RenderPass;
            pipelineInfo.subpass = 0;
            pipelineInfo.basePipelineIndex = -1;

            const VkResult result = vkCreateGraphicsPipelines(
                s_Data.Device->GetVulkanDevice(),
                VK_NULL_HANDLE,
                1,
                &pipelineInfo,
                nullptr,
                &s_Data.Pipeline);

            vkDestroyShaderModule(
                s_Data.Device->GetVulkanDevice(),
                vertModule,
                nullptr);
            vkDestroyShaderModule(
                s_Data.Device->GetVulkanDevice(),
                fragModule,
                nullptr);

            if (result != VK_SUCCESS)
                throw std::runtime_error("Failed to create Renderer2D pipeline");
        }
    }

    void Renderer2D::Init(const Renderer2DConfig& config)
    {
        if (config.Device == nullptr ||
            config.RenderPass == VK_NULL_HANDLE)
        {
            throw std::runtime_error("Renderer2D::Init: invalid config");
        }

        Shutdown();

        s_Data.Device = config.Device;
        s_Data.RenderPass = config.RenderPass;
        s_Data.Extent = config.Extent;
        s_Data.Vertices.reserve(Renderer2DData::MaxVertices);

        CreateBuffers();
        CreateDescriptors();

        uint32_t whitePixel = 0xffffffff;

        s_Data.WhiteTexture = CreateUniPtr<VulkanTexture2D>(
            *s_Data.Device,
            1,
            1,
            &whitePixel);

        s_Data.WhiteTextureDescriptorSet =
            AllocateTextureDescriptorSet();

        WriteTextureDescriptor(
            s_Data.WhiteTextureDescriptorSet,
            *s_Data.WhiteTexture);

        CreatePipeline();

        s_Data.Initialized = true;
    }

    void Renderer2D::Shutdown()
    {
        if (s_Data.Device != nullptr)
        {
            DestroyPipeline();
            DestroyDescriptors();
        }

        s_Data.Textures.clear();

        s_Data.WhiteTexture.reset();
        s_Data.VertexBuffer.reset();
        s_Data.IndexBuffer.reset();
        s_Data.Vertices.clear();

        s_Data = Renderer2DData{};
    }

    VulkanTexture2D* Renderer2D::LoadTexture(
        const std::string& filePath)
    {
        if (!s_Data.Initialized)
            return nullptr;

        auto texture = std::make_unique<VulkanTexture2D>(
            *s_Data.Device,
            filePath);

        VulkanTexture2D* raw = texture.get();

        const VkDescriptorSet descriptorSet =
            AllocateTextureDescriptorSet();

        WriteTextureDescriptor(descriptorSet, *texture);

        s_Data.Textures.push_back({
            std::move(texture),
            descriptorSet
        });

        return raw;
    }

    static void EnsureBatch(VkDescriptorSet descriptorSet)
    {
        if (!s_Data.Batches.empty() &&
            s_Data.Batches.back().DescriptorSet == descriptorSet)
        {
            return;
        }

        Batch batch{};
        batch.DescriptorSet = descriptorSet;
        batch.FirstQuad = s_Data.QuadCount;
        batch.QuadCount = 0;
        s_Data.Batches.push_back(batch);
    }

    void Renderer2D::BeginScene(const OrthographicCamera& camera)
    {
        if (!s_Data.Initialized)
            return;

        s_Data.ViewProjection = camera.GetViewProjectionMatrix();
        s_Data.Vertices.clear();
        s_Data.Batches.clear();
        s_Data.QuadCount = 0;
    }

    void Renderer2D::EndScene()
    {
        if (!s_Data.Initialized || s_Data.Vertices.empty())
            return;

        s_Data.VertexBuffer->SetData(
            s_Data.Vertices.data(),
            s_Data.Vertices.size() * sizeof(QuadVertex),
            0);
    }

    void Renderer2D::DrawQuad(
        const glm::vec2& position,
        const glm::vec2& size,
        const glm::vec4& color)
    {
        if (!s_Data.Initialized)
            return;

        if (s_Data.QuadCount >= Renderer2DData::MaxQuads)
            throw std::runtime_error("Renderer2D batch full");

        EnsureBatch(s_Data.WhiteTextureDescriptorSet);

        const glm::vec2 min = position - size * 0.5f;
        const glm::vec2 max = position + size * 0.5f;

        s_Data.Vertices.push_back(
            {{min.x, min.y, 0.0f}, color, {0.0f, 0.0f}});
        s_Data.Vertices.push_back(
            {{max.x, min.y, 0.0f}, color, {1.0f, 0.0f}});
        s_Data.Vertices.push_back(
            {{max.x, max.y, 0.0f}, color, {1.0f, 1.0f}});
        s_Data.Vertices.push_back(
            {{min.x, max.y, 0.0f}, color, {0.0f, 1.0f}});

        ++s_Data.Batches.back().QuadCount;
        ++s_Data.QuadCount;
    }

    void Renderer2D::DrawQuad(
    const glm::vec2& position,
    const glm::vec2& size,
    const VulkanTexture2D& texture,
    const glm::vec4& tint)
    {
        if (!s_Data.Initialized)
            return;

        if (s_Data.QuadCount >= Renderer2DData::MaxQuads)
            throw std::runtime_error("Renderer2D batch full");

        EnsureBatch(GetTextureDescriptorSet(&texture));

        const glm::vec2 min = position - size * 0.5f;
        const glm::vec2 max = position + size * 0.5f;

        s_Data.Vertices.push_back(
            {{min.x, min.y, 0.0f}, tint, {0.0f, 0.0f}});
        s_Data.Vertices.push_back(
            {{max.x, min.y, 0.0f}, tint, {1.0f, 0.0f}});
        s_Data.Vertices.push_back(
            {{max.x, max.y, 0.0f}, tint, {1.0f, 1.0f}});
        s_Data.Vertices.push_back(
            {{min.x, max.y, 0.0f}, tint, {0.0f, 1.0f}});

        ++s_Data.Batches.back().QuadCount;
        ++s_Data.QuadCount;
    }

    void Renderer2D::Flush(VkCommandBuffer commandBuffer)
    {
        if (!s_Data.Initialized || s_Data.QuadCount == 0)
            return;

        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            s_Data.Pipeline);

        vkCmdPushConstants(
            commandBuffer,
            s_Data.PipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT,
            0,
            sizeof(glm::mat4),
            &s_Data.ViewProjection);

        VkViewport viewport{};
        viewport.width = static_cast<float>(s_Data.Extent.width);
        viewport.height = static_cast<float>(s_Data.Extent.height);
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.extent = s_Data.Extent;

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        const VkDeviceSize offset = 0;
        const VkBuffer vertexBuffer = s_Data.VertexBuffer->GetBuffer();

        vkCmdBindVertexBuffers(
            commandBuffer,
            0,
            1,
            &vertexBuffer,
            &offset);

        vkCmdBindIndexBuffer(
            commandBuffer,
            s_Data.IndexBuffer->GetBuffer(),
            0,
            VK_INDEX_TYPE_UINT32);

        for (const Batch& batch : s_Data.Batches)
        {
            vkCmdBindDescriptorSets(
                commandBuffer,
                VK_PIPELINE_BIND_POINT_GRAPHICS,
                s_Data.PipelineLayout,
                0,
                1,
                &batch.DescriptorSet,
                0,
                nullptr);

            vkCmdDrawIndexed(
                commandBuffer,
                batch.QuadCount * 6,
                1,
                batch.FirstQuad * 6,
                0,
                0);
        }
    }

    void Renderer2D::OnResize(VkExtent2D extent)
    {
        if (extent.width == 0 || extent.height == 0)
            return;

        s_Data.Extent = extent;
    }

    void Renderer2D::OnRenderPassRecreated(VkRenderPass renderPass)
    {
        if (!s_Data.Initialized || renderPass == VK_NULL_HANDLE)
            return;

        vkDeviceWaitIdle(s_Data.Device->GetVulkanDevice());

        s_Data.RenderPass = renderPass;
        DestroyPipeline();
        CreatePipeline();
    }
}
