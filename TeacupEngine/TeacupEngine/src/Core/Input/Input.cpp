#include "Input.h"

#include <SDL3/SDL_keyboard.h>

namespace Teacup
{
    bool Input::GetKey(KeyCode key)
    {
        if (key == KeyCode::Unknown || SDL_GetKeyboardFocus() == nullptr)
            return false;

        int keyCount = 0;
        const bool* keys = SDL_GetKeyboardState(&keyCount);
        const auto index = static_cast<int>(key);
        return index < keyCount && keys[index];
    }
}
