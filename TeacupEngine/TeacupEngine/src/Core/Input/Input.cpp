#include "Input.h"

#include <bitset>
#include <cstddef>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL.h>
#include "TeaMath/vector2.h"

namespace Teacup
{
    constexpr auto KeyCount = static_cast<std::size_t>(KeyCode::EndCall) + 1;
    using KeyBits = std::bitset<KeyCount>;
    KeyBits held;
    KeyBits pressed;
    KeyBits released;

    bool ReadKey(const KeyBits& keys, KeyCode key)
    {
        const auto i = static_cast<std::size_t>(key);
        return i > 0 && i < KeyCount && keys[i];
    }

    constexpr auto MouseCount=static_cast<std::size_t>(MouseCode::X2)+1;
    using MouseButtonBits = std::bitset<MouseCount>;
    MouseButtonBits mouseHeld;
    MouseButtonBits mousePressed;
    MouseButtonBits mouseReleased;
    vector2 mousePosition={0,0};
    vector2 mouseScrollDelta={0,0};

    bool ReadMouseButton(const MouseButtonBits& mouse, MouseCode button)
    {
        const auto i = static_cast<std::size_t>(button);
        return i > 0 && i < MouseCount && mouse[i];
    }

    bool Input::GetKey(KeyCode key) { return ReadKey(held, key); }
    bool Input::GetKeyDown(KeyCode key) { return ReadKey(pressed, key); }
    bool Input::GetKeyUp(KeyCode key) { return ReadKey(released, key); }

    bool Input::GetMouseButton(MouseCode mouse){return ReadMouseButton(mouseHeld, mouse);}
    bool Input::GetMouseButtonDown(MouseCode mouse){return ReadMouseButton(mousePressed, mouse);}
    bool Input::GetMouseButtonUp(MouseCode mouse){return ReadMouseButton(mouseReleased,mouse);}

    float Input::GetMouseX(){return mousePosition.x;}
    float Input::GetMouseY(){return mousePosition.y;}
    vector2 Input::GetMousePosition(){return mousePosition;}
    vector2 Input::GetMouseScroll(){return mouseScrollDelta;}

    void Input::HandleSDLEvent(const SDL_Event &event)
    {
        switch (event.type) {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                HandleSDLKeyEvent(event);
                break;
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_WHEEL:
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                HandleSDLMouseEvent(event);
                break;
        }
    }

    void Input::HandleSDLKeyEvent(const SDL_Event &event)
    {
        const auto code = event.key.scancode;
        if (code > 0 && code < KeyCount)
            HandleKeyEvent(static_cast<KeyCode>(code),
                           event.type == SDL_EVENT_KEY_DOWN,
                           event.key.repeat);
    }

    void Input::HandleSDLMouseEvent(const SDL_Event &event)
    {
        switch (event.type)
        {
            case SDL_EVENT_MOUSE_MOTION:
                mousePosition = {event.motion.x, event.motion.y};
                break;

            case SDL_EVENT_MOUSE_WHEEL:
                mouseScrollDelta.x += event.wheel.x;
                mouseScrollDelta.y += event.wheel.y;
                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
            {
                mousePosition = {event.button.x, event.button.y};
                SetButton(static_cast<MouseCode>(event.button.button),event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
            }
        }
    }

    void Input::BeginFrame()
    {
        pressed.reset();
        released.reset();
        mousePressed.reset();
        mouseReleased.reset();
        mouseScrollDelta = {0, 0};
    }

    void Input::SetKey(KeyCode key, bool down)
    {
        const auto i = static_cast<std::size_t>(key);
        if (i == 0 || i >= KeyCount || held[i] == down)
            return;

        held[i] = down;
        (down ? pressed : released).set(i);
    }

    void Input::SetButton(const MouseCode mouse,const bool down)
    {
        const auto index = static_cast<std::size_t>(mouse);
        if (index == 0 || index >= MouseCount)
            return;

        if (mouseHeld[index] == down)
            return;

        mouseHeld[index] = down;
        (down ? mousePressed : mouseReleased).set(index);
    }

    void Input::HandleKeyEvent(KeyCode key, bool down, bool repeat)
    {
        if (!repeat || !down)
            SetKey(key, down);
    }
}
