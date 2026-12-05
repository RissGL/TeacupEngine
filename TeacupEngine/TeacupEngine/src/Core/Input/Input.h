#pragma once

#include "Core/Core.h"
#include "KeyCode.h"
#include "MouseCode.h"
#include "Core/Events/KeyEvent.h"
#include "Core/Events/MouseEvent.h"
#include "TeaMath/vector2.h"

union SDL_Event;

namespace Teacup
{
    class TC_API Input
    {
        friend class Application;
    public:
        [[nodiscard]] static bool GetKey(KeyCode key);
        [[nodiscard]] static bool GetKeyDown(KeyCode key);
        [[nodiscard]] static bool GetKeyUp(KeyCode key);
        [[nodiscard]] static bool GetMouseButton(MouseCode mouse);
        [[nodiscard]] static bool GetMouseButtonDown(MouseCode mouse);
        [[nodiscard]] static bool GetMouseButtonUp(MouseCode mouse);
        static float GetMouseX();
        static float GetMouseY();
        [[nodiscard]] static vector2 GetMousePosition();
        [[nodiscard]] static vector2 GetMouseScroll();

    private:
        static void HandleSDLEvent(const SDL_Event& event);
        static void HandleSDLKeyEvent(const SDL_Event& event);
        static void HandleSDLMouseEvent(const SDL_Event& event);
        static void BeginFrame();
        static void SetKey(KeyCode key,bool down);
        static void SetButton(MouseCode mouse,bool down);
        static void HandleKeyEvent(KeyCode key,bool down,bool repeat);
    };
}
