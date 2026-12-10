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
        m_Render.reset();
        m_VulkanDevice.reset();
        m_VulkanContext.reset();
        m_Window.reset();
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
        while (m_Running) {
            TeaTime::OnUpdate();
            Input::BeginFrame();

            SDL_Event event{};
            while (m_Running && SDL_PollEvent(&event)) {
                HandleSDLEvent(event);
            }
            if (!m_Running)
                break;
            m_Render->Draw();

            if (Input::GetKeyDown(KeyCode::Space)) {
                TC_CORE_INFO("Running TeaTime:{0}", TeaTime::MsToHourMinSS(TeaTime::GetTime()).ToString());
            }
            OnUpdate(TeaTime::GetDeltaTime());
            SDL_Delay(1);
        }

        m_Render.reset();
        m_VulkanDevice.reset();
        m_VulkanContext.reset();
        m_Window.reset();
        SDL_Quit();
    }

    void Application::OnUpdate(float)
    {
    }

    Layer &Application::PushLayer(UniPtr<Layer> layer)
    {
        Layer &stored = m_LayerStack->PushLayer(std::move(layer));
        stored.OnAttach();

        return stored;
    }

    Layer &Application::PushOverlay(UniPtr<Layer> overlay)
    {
        Layer &stored = m_LayerStack->PushLayer(std::move(overlay), true);
        stored.OnAttach();
        return stored;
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
                break;
        }
    }
}
