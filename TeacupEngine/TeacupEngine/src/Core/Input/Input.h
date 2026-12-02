#pragma once

#include "Core/Core.h"
#include "KeyCode.h"

namespace Teacup
{
    class TC_API Input
    {
    public:
        // Call on the main thread after polling events for the frame.
        [[nodiscard]] static bool GetKey(KeyCode key);
    };
}
