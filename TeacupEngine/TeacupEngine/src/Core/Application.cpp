#include "Application.h"
#include "Core/Events/ApplicationEvent.h"
#include "Core/Log/Log.h"
#include <SDL3/SDL.h>
#include "Core/Input/Input.h"
#include "Time/TeaTime.h"
#include <stdexcept>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#include "Layer/TestLayer.h"
#include "Platform/Vulkan/Base/VulkanContext.h"
#include "Platform/Vulkan/Base/VulkanDevice.h"
#include "Platform/Vulkan/VulkanRender.h"
#include "UI/Imgui/ImGuiLayer.h"
#include "Core/Camera/OrthographicCamera.h"
#include "Core/Renderer/Renderer2D.h"
#include "Platform/Vulkan/VulkanTexture2D.h"

namespace Teacup
{
    Application::Application()
        : m_WindowProps{lunchWindowWidth, lunchWindowHeight, "Teacup Engine"}
    {
        m_Running = true;
        m_LayerStack = CreateUniPtr<LayerStack>();
    }

    Application::~Application()
    {
        Shutdown();
    }

    void Application::Run()
    {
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

        OrthographicCamera camera(-8.0f, 8.0f, -4.5f, 4.5f);

        Renderer2DConfig config{};
        config.Device = m_VulkanDevice.get();
        config.RenderPass = m_Render->GetRenderPass();
        config.Extent = m_Render->GetExtent();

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


        m_EditorLayer=new EditorLayer();
        PushLayer(m_EditorLayer);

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
            m_ImGuiLayer->BeginFrame();
            m_LayerStack->OnImGuiRender(dt);
            m_ImGuiLayer->EndFrame();

            if (m_Render->BeginFrame())
            {
                VkCommandBuffer commandBuffer =
                        m_Render->GetCommandBuffer();

                Renderer2D::BeginScene(camera);

                if (texture != nullptr)
                {
                    Renderer2D::DrawQuad(
                        {0.0f, 0.0f},
                        {4.0f, 4.0f},
                        *texture);
                }

                Renderer2D::EndScene();
                Renderer2D::Flush(commandBuffer);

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

        Renderer2D::Shutdown();

        m_LayerStack.reset();
        m_ImGuiLayer.reset();

        m_Render.reset();
        m_VulkanDevice.reset();
        m_VulkanContext.reset();
        m_Window.reset();

        SDL_Quit();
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
                Renderer2D::OnResize(
                    { static_cast<uint32_t>(m_Window->GetWidth()),
                      static_cast<uint32_t>(m_Window->GetHeight()) });
                break;
        }
    }
}
