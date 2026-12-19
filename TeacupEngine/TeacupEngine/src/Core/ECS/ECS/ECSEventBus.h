#pragma once

#include "ECSEvent.h"

#include <cstdint>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Teacup
{
    class ECSEventBus final
    {
    public:
        using ListenerID = uint64_t;

    private:
        struct Listener
        {
            ListenerID id = 0;
            std::function<void(ECSEvent&)> callback;
        };

    public:
        ECSEventBus() = default;
        ~ECSEventBus() = default;

        ECSEventBus(const ECSEventBus&) = delete;
        ECSEventBus& operator=(const ECSEventBus&) = delete;

        template<typename EventT, typename Fn>
        ListenerID Subscribe(Fn&& fn)
        {
            static_assert(
                std::is_base_of_v<ECSEvent, EventT>,
                "EventT must derive from ECSEvent");

            const ListenerID id = m_NextId++;

            auto& listeners =
                m_Listeners[std::type_index(typeid(EventT))];

            listeners.push_back({
                id,
                [handler = std::forward<Fn>(fn)](ECSEvent& event) mutable
                {
                    handler(static_cast<EventT&>(event));
                }
            });

            return id;
        }

        template<typename EventT>
        void Unsubscribe(ListenerID id)
        {
            static_assert(
                std::is_base_of_v<ECSEvent, EventT>,
                "EventT must derive from ECSEvent");

            auto mapIt =
                m_Listeners.find(std::type_index(typeid(EventT)));

            if (mapIt == m_Listeners.end())
                return;

            auto& listeners = mapIt->second;

            for (auto it = listeners.begin(); it != listeners.end(); ++it)
            {
                if (it->id == id)
                {
                    listeners.erase(it);
                    break;
                }
            }

            if (listeners.empty())
                m_Listeners.erase(mapIt);
        }

        template<typename EventT>
        void Emit(EventT& event)
        {
            static_assert(
                std::is_base_of_v<ECSEvent, EventT>,
                "EventT must derive from ECSEvent");

            auto mapIt =
                m_Listeners.find(std::type_index(typeid(EventT)));

            if (mapIt == m_Listeners.end())
                return;

            // 复制监听器列表，允许回调里 Unsubscribe。
            const auto listeners = mapIt->second;

            for (const Listener& listener : listeners)
                listener.callback(event);
        }

        void Clear()
        {
            m_Listeners.clear();
        }

    private:
        std::unordered_map<
            std::type_index,
            std::vector<Listener>> m_Listeners;

        ListenerID m_NextId = 1;
    };
}
