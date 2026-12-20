//
// Created by 30205 on 2026/12/20.
//

#include "RenderPipeline2D.h"

#include "Renderer2D.h"
#include "SceneRenderer2D.h"
#include "Core/ECS/Components.h"
#include "Core/ECS/Scene2D.h"
#include "Platform/Vulkan/Buffer/VulkanBuffer.h"
#include "Platform/Vulkan/VulkanFrameContext.h"
#include "Platform/Vulkan/VulkanFullscreenPass.h"
#include "Platform/Vulkan/VulkanGBuffer.h"
#include "Platform/Vulkan/VulkanRenderTarget.h"
#include "Platform/Vulkan/VulkanDirectProbePass.h"
#include "Platform/Vulkan/VulkanDirectCompositePass.h"
#include "Platform/Vulkan/VulkanGIProbePass.h"

#include <algorithm>
#include <array>
#include <glm/glm.hpp>

namespace Teacup
{
    namespace
    {
        constexpr uint32_t MaxLights = 256;
        constexpr uint32_t MaxOccluders = 1024;

        struct LightData
        {
            glm::vec4 PositionRadius;
            glm::vec4 ColorIntensity;
        };

        struct OccluderData
        {
            glm::vec4 CenterHalfSize;
        };

        VkExtent2D MakeGIProbeExtent(VkExtent2D extent)
        {
            return {
                std::max(1u, (extent.width + 7u) / 8u),
                std::max(1u, (extent.height + 7u) / 8u)
            };
        }
    }

    RenderPipeline2D::RenderPipeline2D() = default;

    RenderPipeline2D::~RenderPipeline2D()
    {
    }

    void RenderPipeline2D::Init(const RenderPipeline2DConfig& config)
    {
        m_Device = config.Device;
        m_SwapChainRenderPass = config.SwapChainRenderPass;
        m_Extent = config.Extent;
        m_DirectProbeExtent = m_Extent;
        m_GIProbeExtent = MakeGIProbeExtent(m_Extent);

        for (uint32_t i = 0;
             i < VulkanFrameContext::MAX_FRAMES_IN_FLIGHT;
             ++i)
        {
            m_GBuffers.push_back(
                CreateUniPtr<VulkanGBuffer>(
                    *m_Device,
                    m_Extent.width,
                    m_Extent.height));

            m_LitTargets.push_back(
                CreateUniPtr<VulkanRenderTarget>(
                    *m_Device,
                    m_Extent.width,
                    m_Extent.height));

            m_DirectProbeTargets.push_back(
                CreateUniPtr<VulkanRenderTarget>(
                    *m_Device,
                    m_DirectProbeExtent.width,
                    m_DirectProbeExtent.height,
                    VK_FORMAT_R16G16B16A16_SFLOAT));

            m_GIProbeTargets.push_back(
                CreateUniPtr<VulkanRenderTarget>(
                    *m_Device,
                    m_GIProbeExtent.width,
                    m_GIProbeExtent.height,
                    VK_FORMAT_R16G16B16A16_SFLOAT));

            m_LightBuffers.push_back(
                CreateUniPtr<VulkanBuffer>(
                    *m_Device,
                    MaxLights * sizeof(LightData),
                    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                    true));

            m_OccluderBuffers.push_back(
                CreateUniPtr<VulkanBuffer>(
                    *m_Device,
                    MaxOccluders * sizeof(OccluderData),
                    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                    true));
        }

        Renderer2DConfig rendererConfig{};
        rendererConfig.Device = m_Device;
        rendererConfig.RenderPass = m_GBuffers[0]->GetRenderPass();
        rendererConfig.Extent = m_GBuffers[0]->GetExtent();

        Renderer2D::Init(rendererConfig);

        m_DirectProbePass = CreateUniPtr<VulkanDirectProbePass>(
            *m_Device,
            m_DirectProbeTargets[0]->GetRenderPass(),
            m_DirectProbeExtent);

        m_GIProbePass = CreateUniPtr<VulkanGIProbePass>(
            *m_Device,
            m_GIProbeTargets[0]->GetRenderPass(),
            m_GIProbeExtent);

        m_DirectCompositePass = CreateUniPtr<VulkanDirectCompositePass>(
            *m_Device,
            m_LitTargets[0]->GetRenderPass(),
            m_Extent);

        m_CompositePass = CreateUniPtr<VulkanFullscreenPass>(
            *m_Device,
            m_SwapChainRenderPass,
            m_Extent);
    }

    void RenderPipeline2D::Shutdown()
    {
        m_DirectCompositePass.reset();
        m_GIProbePass.reset();
        m_DirectProbePass.reset();
        m_CompositePass.reset();

        m_LitTargets.clear();
        m_GIProbeTargets.clear();
        m_DirectProbeTargets.clear();
        m_LightBuffers.clear();
        m_OccluderBuffers.clear();
        m_GBuffers.clear();

        Renderer2D::Shutdown();
    }

    void RenderPipeline2D::OnResize(VkExtent2D extent)
    {
        if (extent.width == 0 || extent.height == 0)
            return;

        m_Extent = extent;
        m_DirectProbeExtent = extent;
        m_GIProbeExtent = MakeGIProbeExtent(extent);

        for (auto& gbuffer : m_GBuffers)
            gbuffer->Resize(extent.width, extent.height);

        for (auto& target : m_LitTargets)
            target->Resize(extent.width, extent.height);

        for (auto& target : m_DirectProbeTargets)
            target->Resize(
                m_DirectProbeExtent.width,
                m_DirectProbeExtent.height);

        for (auto& target : m_GIProbeTargets)
            target->Resize(
                m_GIProbeExtent.width,
                m_GIProbeExtent.height);

        m_DirectProbePass->OnResize(m_DirectProbeExtent);
        m_GIProbePass->OnResize(m_GIProbeExtent);
        m_DirectCompositePass->OnResize(extent);
        m_CompositePass->OnResize(extent);
        Renderer2D::OnResize(extent);
    }

    void RenderPipeline2D::OnSwapChainRenderPassRecreated(
        VkRenderPass renderPass)
    {
        if (m_CompositePass)
            m_CompositePass->OnRenderPassRecreated(renderPass);
    }

    void RenderPipeline2D::RenderOffscreen(
        Scene2D& scene,
        VkCommandBuffer commandBuffer,
        uint32_t frameIndex)
    {
        ECSWorld& world = scene.GetWorld();

        std::vector<LightData> lights;
        std::vector<OccluderData> occluders;

        world.View<LightComponent, TransformComponent>().Each(
            [&](Entity,
                LightComponent& light,
                TransformComponent& transform)
            {
                if (!light.Enabled || lights.size() >= MaxLights)
                    return;

                LightData data{};
                data.PositionRadius = {
                    transform.Position.x,
                    transform.Position.y,
                    0.0f,
                    light.Radius
                };
                data.ColorIntensity = {
                    light.Color.r,
                    light.Color.g,
                    light.Color.b,
                    light.Intensity
                };

                lights.push_back(data);
            });

        world.View<OccluderComponent, TransformComponent>().Each(
            [&](Entity,
                OccluderComponent& occluder,
                TransformComponent& transform)
            {
                if (!occluder.Enabled ||
                    occluders.size() >= MaxOccluders)
                {
                    return;
                }

                OccluderData data{};
                data.CenterHalfSize = {
                    transform.Position.x,
                    transform.Position.y,
                    occluder.HalfSize.x*transform.Scale.x,
                    occluder.HalfSize.y*transform.Scale.y
                };

                occluders.push_back(data);
            });

        if (!lights.empty())
        {
            m_LightBuffers[frameIndex]->SetData(
                lights.data(),
                lights.size() * sizeof(LightData),
                0);
        }

        if (!occluders.empty())
        {
            m_OccluderBuffers[frameIndex]->SetData(
                occluders.data(),
                occluders.size() * sizeof(OccluderData),
                0);
        }

        VulkanGBuffer& gbuffer =
            *m_GBuffers[frameIndex];

        std::array<VkClearValue, VulkanGBuffer::AttachmentCount> gbufferClears{};
        gbufferClears[0].color = {0.0f, 0.0f, 0.0f, 1.0f};
        gbufferClears[1].color = {0.0f, 0.0f, 0.0f, 1.0f};
        gbufferClears[2].color = {0.0f, 0.0f, 0.0f, 1.0f};

        gbuffer.BeginPass(commandBuffer, gbufferClears);
        SceneRenderer2D::Render(scene, commandBuffer);
        gbuffer.EndPass(commandBuffer);
        gbuffer.TransitionToShaderRead(commandBuffer);

        VulkanRenderTarget& probeTarget =
            *m_DirectProbeTargets[frameIndex];

        VkClearValue probeClear{};
        probeClear.color = {0.0f, 0.0f, 0.0f, 1.0f};

        probeTarget.BeginPass(commandBuffer, probeClear);

        m_DirectProbePass->SetSource(
            m_LightBuffers[frameIndex]->GetBuffer(),
            static_cast<uint32_t>(lights.size()),
            m_OccluderBuffers[frameIndex]->GetBuffer(),
            static_cast<uint32_t>(occluders.size()),
            glm::inverse(scene.GetMainCamera().viewProjection),
            frameIndex);

        m_DirectProbePass->Render(
            commandBuffer,
            m_DirectProbeExtent,
            frameIndex);

        probeTarget.EndPass(commandBuffer);
        probeTarget.TransitionToShaderRead(commandBuffer);

        VulkanRenderTarget& giTarget =
            *m_GIProbeTargets[frameIndex];

        VkClearValue giClear{};
        giClear.color = {0.0f, 0.0f, 0.0f, 1.0f};

        giTarget.BeginPass(commandBuffer, giClear);

        const CameraComponent& camera =
            scene.GetMainCamera();

        m_GIProbePass->SetSource(
            probeTarget.GetImageView(),
            probeTarget.GetSampler(),
            m_OccluderBuffers[frameIndex]->GetBuffer(),
            static_cast<uint32_t>(occluders.size()),
            glm::inverse(camera.viewProjection),
            frameIndex);

        m_GIProbePass->Render(
            commandBuffer,
            m_GIProbeExtent,
            frameIndex);

        giTarget.EndPass(commandBuffer);
        giTarget.TransitionToShaderRead(commandBuffer);

        VulkanRenderTarget& litTarget =
            *m_LitTargets[frameIndex];

        VkClearValue litClear{};
        litClear.color = {0.0f, 0.0f, 0.0f, 1.0f};

        litTarget.BeginPass(commandBuffer, litClear);

        m_DirectCompositePass->SetSource(
            gbuffer.GetAlbedoView(),
            gbuffer.GetSampler(),
            probeTarget.GetImageView(),
            probeTarget.GetSampler(),
            giTarget.GetImageView(),
            giTarget.GetSampler(),
            frameIndex);

        m_DirectCompositePass->Render(
            commandBuffer,
            m_Extent,
            glm::vec4{0.1f, 0.1f, 0.15f, 1.0f},
            frameIndex);

        litTarget.EndPass(commandBuffer);
        litTarget.TransitionToShaderRead(commandBuffer);
    }

    void RenderPipeline2D::CompositeToSwapChain(
        VkCommandBuffer commandBuffer,
        VkExtent2D extent,
        uint32_t frameIndex)
    {
        VulkanRenderTarget& litTarget =
            *m_LitTargets[frameIndex];

        m_CompositePass->SetSource(
            litTarget.GetImageView(),
            litTarget.GetSampler(),
            frameIndex);

        m_CompositePass->Render(
            commandBuffer,
            extent,
            frameIndex);
    }

    VkImageView RenderPipeline2D::GetSceneImageView(
        uint32_t frameIndex) const
    {
        if (frameIndex >= m_LitTargets.size())
            return VK_NULL_HANDLE;

        return m_LitTargets[frameIndex]->GetImageView();
    }
}
