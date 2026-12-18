//
// Created by 30205 on 2026/12/18.
//

#ifndef TEACUPENGINE_ECSQUERYER_H
#define TEACUPENGINE_ECSQUERYER_H

#include "ECSWorld.h"

#include <functional>
#include <type_traits>
#include <utility>

namespace Teacup
{
    template<typename... Components>
    class Queryer final
    {
    public:
        explicit Queryer(ECSWorld& world)
            : m_World(world)
        {
        }

        template<typename Fn>
        void Each(Fn&& fn) const
        {
            for (auto& [entity, components] : m_World.entities)
            {
                if (!ContainsAll<Components...>(components))
                    continue;

                std::invoke(
                    fn,
                    entity,
                    GetComponent<Components>(components)...);
            }
        }

    private:
        template<typename... Ts>
        static bool ContainsAll(
            const ECSWorld::ComponentContainer& components)
        {
            return (
                ... &&
                components.find(
                    IndexGetter<Component>::Get<std::decay_t<Ts>>())
                    != components.end());
        }

        template<typename T>
        static std::decay_t<T>& GetComponent(
            ECSWorld::ComponentContainer& components)
        {
            using ComponentT = std::decay_t<T>;

            const ComponentID index =
                IndexGetter<Component>::Get<ComponentT>();

            auto it = components.find(index);
            return *static_cast<ComponentT*>(it->second);
        }

        ECSWorld& m_World;
    };

    class ECSQueryer final
    {
    public:
        explicit ECSQueryer(ECSWorld& world)
            : world(world)
        {
        }

        template<typename... Components>
        Queryer<Components...> Query()
        {
            return Queryer<Components...>(world);
        }

        template<typename T>
        bool Has(Entity entity)
        {
            using ComponentT = std::decay_t<T>;

            auto entityIt = world.entities.find(entity);
            if (entityIt == world.entities.end())
                return false;

            const ComponentID index =
                IndexGetter<Component>::Get<ComponentT>();

            return entityIt->second.find(index) != entityIt->second.end();
        }

    private:
        ECSWorld& world;
    };
}

#endif // TEACUPENGINE_ECSQUERYER_H
