#include "Application.h"
#include "Core/Events/ApplicationEvent.h"
#include "Core/Log/Log.h"
#include <SDL3/SDL.h>
#include "Core/Input/Input.h"
#include "Time/TeaTime.h"
#include <stdexcept>
#include <array>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#include "Layer/TestLayer.h"
#include "Platform/Vulkan/Base/VulkanContext.h"
#include "Platform/Vulkan/Base/VulkanDevice.h"
#include "Platform/Vulkan/VulkanRender.h"
#include "Platform/Vulkan/VulkanRenderTarget.h"
#include "Platform/Vulkan/VulkanGBuffer.h"
#include "Platform/Vulkan/VulkanFrameContext.h"
#include "UI/Imgui/ImGuiLayer.h"
#include "Core/Renderer/Renderer2D.h"
#include "Renderer/SceneRenderer2D.h"
#include "ECS/ECSPch.h"
#include "ECS/Scene2D.h"
#include "Platform/Vulkan/VulkanFullscreenPass.h"


namespace Teacup
{
    Application::Application()
        : m_WindowProps{lunchWindowWidth, lunchWindowHeight, "Teacup Engine"}
    {
        m_Running = true;
        m_LayerStack = CreateUniPtr<LayerStack>();
        m_Scene = CreateUniPtr<Scene2D>();

        SDL_SetMainReady();
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            SDL_Log("SDL_Init: %s", SDL_GetError());
            return;
        }

        m_Window = Window::CreateTeaWindow(m_WindowProps);
        m_Window->SetEventCallback([this](Event &event) {
            if (event.GetEventType() == EventType::WindowClose)
                m_Running = false;
        });

        m_VulkanContext = CreateUniPtr<VulkanContext>();
        m_VulkanContext->Init(m_Window->GetSDLWindow());

        m_VulkanDevice = CreateUniPtr<VulkanDevice>(*m_VulkanContext);
        m_VulkanDevice->Init();

        VkExtent2D extent = {
            static_cast<uint32_t>(m_Window->GetWidth()),
            static_cast<uint32_t>(m_Window->GetHeight())
        };

        m_Render = CreateUniPtr<VulkanRender>(*m_VulkanDevice, extent);
        m_Render->Init();

        const VkExtent2D renderExtent = m_Render->GetExtent();

        for (uint32_t i = 0;
             i < VulkanFrameContext::MAX_FRAMES_IN_FLIGHT;
             ++i)
        {
            m_GBufferTargets.push_back(
                CreateUniPtr<VulkanGBuffer>(
                    *m_VulkanDevice,
                    renderExtent.width,
                    renderExtent.height));
        }

        Renderer2DConfig config{};
        config.Device = m_VulkanDevice.get();
        config.RenderPass = m_GBufferTargets[0]->GetRenderPass();
        config.Extent = m_GBufferTargets[0]->GetExtent();

        Renderer2D::Init(config);

        m_ImGuiLayer=CreateUniPtr<ImGuiLayer>(
            m_Window->GetSDLWindow(),
            *m_VulkanDevice,
            m_Render->GetRenderPass(),
            m_Render->GetImageCount());

        m_Render->SetOverlayCallback(
            [this](VkCommandBuffer commandBuffer)
            {
                m_ImGuiLayer->Render(commandBuffer);
            });

        for (const auto& target : m_GBufferTargets)
        {
            m_SceneTextureIDs.push_back(
                m_ImGuiLayer->AddTexture(
                    target->GetAlbedoView()));
        }
        m_FullscreenPass = CreateUniPtr<VulkanFullscreenPass>(
            *m_VulkanDevice,
            m_Render->GetRenderPass(),
            m_Render->GetExtent());

        m_EditorLayer = new EditorLayer(*m_Scene);
        PushLayer(m_EditorLayer);


    }

    Application::~Application()
    {
        Shutdown();
    }

    void Application::Run()
    {

        VulkanTexture2D* texture =
                Renderer2D::LoadTexture("assets/testTex.png");

        while (m_Running) {
            TeaTime::OnUpdate();
            Input::BeginFrame();

            float dt=TeaTime::GetDeltaTime();
            SDL_Event event{};
            while (m_Running && SDL_PollEvent(&event))
            {
                if (m_ImGuiLayer)
                    m_ImGuiLayer->ProcessEvent(event);

                HandleSDLEvent(event);
            }
            if (!m_Running)
                break;

            m_Scene->Update(dt);

            if (m_Render->BeginFrame())
            {
                VkCommandBuffer commandBuffer =
                        m_Render->GetCommandBuffer();

                const VkExtent2D renderExtent =
                    m_Render->GetExtent();

                if (!m_GBufferTargets.empty() &&
                    (m_GBufferTargets[0]->GetExtent().width !=
                         renderExtent.width ||
                     m_GBufferTargets[0]->GetExtent().height !=
                         renderExtent.height))
                    {
                        vkDeviceWaitIdle(
                            m_VulkanDevice->GetVulkanDevice());

                        if (m_ImGuiLayer)
                        {
                            for (uint64_t texture : m_SceneTextureIDs)
                                m_ImGuiLayer->RemoveTexture(texture);
                            m_SceneTextureIDs.clear();
                        }

                        for (auto& target : m_GBufferTargets)
                        {
                            target->Resize(
                                renderExtent.width,
                                renderExtent.height);
                        }

                        m_FullscreenPass->OnResize(renderExtent);
                        m_FullscreenPass->OnRenderPassRecreated(
                            m_Render->GetRenderPass());

                        if (m_ImGuiLayer)
                        {
                            for (const auto& target : m_GBufferTargets)
                            {
                                m_SceneTextureIDs.push_back(
                                    m_ImGuiLayer->AddTexture(
                                        target->GetAlbedoView()));
                            }
                        }

                        Renderer2D::OnResize(renderExtent);
                }

                const uint32_t frameIndex =
                    m_Render->GetFrameIndex();

                if (m_EditorLayer &&
                    frameIndex < m_SceneTextureIDs.size())
                {
                    m_EditorLayer->SetViewportTexture(
                        m_SceneTextureIDs[frameIndex],
                        renderExtent.width,
                        renderExtent.height);
                }

                m_ImGuiLayer->BeginFrame();
                m_LayerStack->OnImGuiRender(dt);
                m_ImGuiLayer->EndFrame();

                m_Scene->UpdateCamera();

                VulkanGBuffer& gbuffer =
                    *m_GBufferTargets[frameIndex];

                std::array<
                    VkClearValue,
                    VulkanGBuffer::AttachmentCount> clearValues{};
                clearValues[0].color = {0.0f, 0.0f, 0.0f, 1.0f};
                clearValues[1].color = {0.5f, 0.5f, 0.5f, 1.0f};
                clearValues[2].color = {0.0f, 0.0f, 0.0f, 1.0f};

                gbuffer.BeginPass(
                    commandBuffer,
                    clearValues);

                SceneRenderer2D::Render(
                    *m_Scene,
                    commandBuffer);

                gbuffer.EndPass(commandBuffer);
                gbuffer.TransitionToShaderRead(commandBuffer);

                m_Render->BeginSwapChainPass();

                m_FullscreenPass->SetSource(
                    gbuffer.GetAlbedoView(),
                    gbuffer.GetSampler(),
                    frameIndex);
                m_FullscreenPass->Render(
                    commandBuffer,
                    m_Render->GetExtent(),
                    frameIndex);

                m_Render->EndFrame();
            }
            if (Input::GetKeyDown(KeyCode::Space)) {
                TC_CORE_INFO("Running TeaTime:{0}", TeaTime::MsToHourMinSS(TeaTime::GetTime()).ToString());
            }
            OnUpdate(dt);
            SDL_Delay(1);
        }

        Shutdown();
    }

    void Application::OnUpdate(float dt)
    {
        m_LayerStack->OnUpdate(dt);
    }

    void Application::PushLayer(Layer* layer)
    {
        m_LayerStack->PushLayer(layer);
        layer->OnAttach();
    }

    void Application::PushOverlay(Layer* overlay)
    {
        m_LayerStack->PushLayer(overlay, true);
        overlay->OnAttach();
    }

    bool Application::RemoveLayer(Layer &layer)
    {
        return m_LayerStack->RemoveLayer(layer);
    }

    void Application::Shutdown()
    {
        if (m_Render)
            m_Render->ClearOverlayCallback();

        if (m_VulkanDevice)
        {
            const VkDevice device =
                    m_VulkanDevice->GetVulkanDevice();

            if (device != VK_NULL_HANDLE)
                vkDeviceWaitIdle(device);
        }

        if (m_ImGuiLayer)
        {
            for (uint64_t texture : m_SceneTextureIDs)
                m_ImGuiLayer->RemoveTexture(texture);
        }
        m_SceneTextureIDs.clear();

        Renderer2D::Shutdown();
        m_FullscreenPass.reset();
        m_GBufferTargets.clear();

        m_LayerStack.reset();
        m_Scene.reset();
        m_ImGuiLayer.reset();

        m_Render.reset();
        m_VulkanDevice.reset();
        m_VulkanContext.reset();
        m_Window.reset();

        SDL_Quit();
    }


    inline void Application::HandleSDLEvent(const SDL_Event &event)
    {
        switch (event.type) {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_WHEEL:
                Input::HandleSDLEvent(event);
                break;

            case SDL_EVENT_QUIT:
                m_Running = false;
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                m_Window->HandleSDLWindowEvent(event);
                break;
            case SDL_EVENT_WINDOW_RESIZED:
                m_Window->HandleSDLWindowEvent(event);
                m_Render->OnWindowResized(
                    static_cast<uint32_t>(m_Window->GetWidth()),
                    static_cast<uint32_t>(m_Window->GetHeight()));
                break;
        }
    }
}
