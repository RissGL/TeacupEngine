#include "Input.h"

#include <bitset>
#include <cstddef>
#include <SDL3/SDL_events.h>

namespace Teacup
{
    namespace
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
    }

    bool Input::GetKey(KeyCode key) { return ReadKey(held, key); }
    bool Input::GetKeyDown(KeyCode key) { return ReadKey(pressed, key); }
    bool Input::GetKeyUp(KeyCode key) { return ReadKey(released, key); }

    void Input::HandleSDLEvent(const SDL_Event &event)
    {
        const auto code = event.key.scancode;
        if (code > 0 && code < KeyCount)
            HandleKeyEvent(static_cast<KeyCode>(code),
                           event.type == SDL_EVENT_KEY_DOWN,
                           event.key.repeat);
    }

    void Input::BeginFrame()
    {
        pressed.reset();
        released.reset();
    }

    void Input::SetKey(KeyCode key, bool down)
    {
        const auto i = static_cast<std::size_t>(key);
        if (i == 0 || i >= KeyCount && held[i] == down)
            return;

        held[i] = down;
        (down ? pressed : released).set(i);
    }

    void Input::HandleKeyEvent(KeyCode key, bool down, bool repeat)
    {
        if (!repeat || !down)
            SetKey(key, down);
    }
}
