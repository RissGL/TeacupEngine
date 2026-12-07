//
// Created by 30205 on 2026/12/4.
//

#include "WindowsWindow.h"
#include "Core/Events/ApplicationEvent.h"
#include <SDL3/SDL_render.h>
#include <stdexcept>

namespace Teacup
{
    WindowsWindow::WindowsWindow(const Teacup::WindowProps& props)
    {
        SDL_WindowFlags window_flags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
        m_Window = SDL_CreateWindow(props.title.c_str(),props.width,props.height,window_flags);
        TC_ASSERT_MSG(m_Window==nullptr,"Window Creation");
        Init(props);
    }

    WindowsWindow::~WindowsWindow()
    {
        Shutdown();
    }

    int WindowsWindow::GetWidth() const
    {
        return m_WindowData.width;
    }

    int WindowsWindow::GetHeight() const
    {
        return m_WindowData.height;
    }

    void WindowsWindow::OnUpdate()
    {
        TC_INFO("Window Update Event");
    }

    void WindowsWindow::SetVSync(bool enabled)
    {
        /*m_WindowData.vsync = enabled;
            SDL_SetRenderVSync(enabled ? SDL_TRUE : SDL_FALSE);*/
    }

    bool WindowsWindow::IsVSync() const
    {
        return m_WindowData.vsync;
    }

    void WindowsWindow::Init(const WindowProps& props)
    {
        m_WindowData.title = props.title;
        m_WindowData.width = props.width;
        m_WindowData.height = props.height;

        TC_CORE_INFO("Creating window {0} ({1}, {2})", props.title,  props.width, props.height);
    }

    void WindowsWindow::Shutdown()
    {
        TC_CORE_INFO("Destroying window {0}", m_WindowData.title);
        SDL_DestroyWindow(m_Window);
    }

    void WindowsWindow::HandleSDLWindowEvent(const SDL_Event &event)
    {
        if (!m_Window || event.window.windowID != SDL_GetWindowID(m_Window))
            return;

        switch (event.type)
        {
            case SDL_EVENT_WINDOW_RESIZED:
            {
                m_WindowData.width = event.window.data1;
                m_WindowData.height = event.window.data2;

                WindowResizeEvent resizeE(m_WindowData.width,m_WindowData.height);
                if (m_WindowData.eventCallback)
                    m_WindowData.eventCallback(resizeE);
                break;
            }
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            {
                WindowCloseEvent closeEvent;
                if (m_WindowData.eventCallback)
                    m_WindowData.eventCallback(closeEvent);

                break;
            }
        };
    }
}
