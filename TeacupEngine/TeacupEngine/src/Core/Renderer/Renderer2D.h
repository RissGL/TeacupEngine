//
// Created by 30205 on 2026/12/14.
//

#ifndef TEACUPENGINE_RENDERER2D_H
#define TEACUPENGINE_RENDERER2D_H


#pragma once

#include <vulkan/vulkan.h>
#include <glm/glm.hpp>
#include <string>

#include "Base.h"

namespace Teacup
{
    class VulkanTexture2D;
    class VulkanDevice;
    class OrthographicCamera;

    struct Renderer2DConfig
    {
        VulkanDevice* Device = nullptr;
        VkRenderPass RenderPass = VK_NULL_HANDLE;
        VkExtent2D Extent{};
    };

    class Renderer2D
    {
    public:
        static void Init(const Renderer2DConfig& config);
        static void Shutdown();

        static VulkanTexture2D* LoadTexture(
            const std::string& filePath);

        static void BeginScene(const OrthographicCamera& camera);
        static void EndScene();

        static void DrawQuad(
            const glm::vec2& position,
            const glm::vec2& size,
            const glm::vec4& color);

        static void DrawQuad(
            const glm::vec2 &position,
            const glm::vec2 &size,
            const VulkanTexture2D &texture,
            const glm::vec4 &tint = glm::vec4(1.0f));

        static void Flush(VkCommandBuffer commandBuffer);

        static void OnResize(VkExtent2D extent);
        static void OnRenderPassRecreated(VkRenderPass renderPass);
    };
}
#endif //TEACUPENGINE_RENDERER2D_H
