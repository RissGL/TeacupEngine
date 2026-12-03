#pragma once

#include "Core/Core.h"
#include "KeyCode.h"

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

    private:
        static void HandleSDLEvent(const SDL_Event& event);
        static void BeginFrame();
        static void SetKey(KeyCode key,bool down);
        static void HandleKeyEvent(KeyCode key,bool down,bool repeat);
    };
}
