//
// Created by 30205 on 2026/12/4.
//

#include "WindowsWindow.h"

namespace Teacup
{
    WindowsWindow::WindowsWindow(const Teacup::WindowProps &props)
        :m_Window(SDL_CreateWindow(props.title.c_str(),props.width,props.height,0))
    {
        
    }

    WindowsWindow::~WindowsWindow()
    {
        SDL_DestroyWindow(m_Window);
    }

    int WindowsWindow::GetWidth() const
    {
        return m_WindowData.width;
    }

    int WindowsWindow::GetHeight() const
    {
        return m_WindowData.height;
    }

    void WindowsWindow::SetVSync(bool enabled)
    {
        m_WindowData.vsync = enabled;
    }

    bool WindowsWindow::IsVSync() const
    {
        return m_WindowData.vsync;
    }

    void WindowsWindow::Init()
    {
    }

    void WindowsWindow::Shutdown()
    {
    }
}
