#pragma once

#define Bit(x) (1 << x)

#define TC_BIND_EVENT_FN(fn) [this](auto&&... args) -> decltype(auto) { return this->fn(std::forward<decltype(args)>(args)...); }

#include "Core/Log/Log.h"

namespace Teacup
{
    template<typename T>
    using UniPtr = std::unique_ptr<T>;
    template<typename T>
    using SharedPtr = std::shared_ptr<T>;
    template<typename T,typename... Args>
    constexpr UniPtr<T> CreateUniPtr(Args&& ... args)
    {
        return std::make_unique<T>(std::forward<Args>(args)...);
    }
    template<typename T,typename... Args>
    constexpr SharedPtr<T> CreteSharedPtr(Args&& ... args)
    {
        return std::make_shared<T>(std::forward<Args>(args)...);
    }
}

