//
// Created by 30205 on 2026/12/4.
//
#include "Tcpch.h"
#include "Window.h"
#include "Platform/Windows/WindowsWindow.h"

namespace Teacup
{
    UniPtr<Window> Window::CreateTeaWindow(const WindowProps &props)
    {
#ifdef TC_PLATFORM_WINDOWS
        return CreateUniPtr<WindowsWindow>(props);
#else
        TC_CORE_ASSERT(false, "Unknown platform!");
        return nullptr;
#endif
    }
} // Teacup
