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
            if constexpr (sizeof...(Components) == 0)
            {
                for (auto& [entity, components] : m_World.entities)
                    std::invoke(fn, entity);
                return;
            }
            else
            {
                const SparseSet<EntityIndex, 32>* candidate = nullptr;
                bool possible = true;


                auto consider = [&]<typename T>()
                {
                    const ComponentID index =
                        IndexGetter<Component>::Get<std::decay_t<T>>();

                    auto it = m_World.componentMap.find(index);
                    if (it == m_World.componentMap.end())
                    {
                        possible = false;
                        return;
                    }

                    const auto& set = it->second.sparseSet;

                    if (candidate == nullptr ||
                        set.Size() < candidate->Size())
                    {
                        candidate = &set;
                    }
                };

                (consider.template operator()<Components>(), ...);

                if (!possible || candidate == nullptr)
                    return;

                for (EntityIndex entityIndex : *candidate)
                {
                    if (entityIndex >= m_World.entityGenerations.size())
                        continue;

                    Entity entity{
                        entityIndex,
                        m_World.entityGenerations[entityIndex] };

                    auto entityIt = m_World.entities.find(entity);
                    if (entityIt == m_World.entities.end())
                        continue;

                    if (!ContainsAll<Components...>(entityIt->second))
                        continue;

                    std::invoke(
                        fn,
                        entity,
                        GetComponent<Components>(entityIt->second)...);
                }
            }
        }

    private:
        template<typename... Ts>
        static bool ContainsAll(
            const ECSWorld::ComponentContainer& components)
        {
            return (
                (components.find(
                     IndexGetter<Component>::Get<std::decay_t<Ts>>())
                 != components.end()) && ...);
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

        template<typename T>
        std::decay_t<T>* TryGet(Entity entity)
        {
            using ComponentT = std::decay_t<T>;

            auto entityIt = world.entities.find(entity);
            if (entityIt == world.entities.end())
                return nullptr;

            const ComponentID index =
                IndexGetter<Component>::Get<ComponentT>();

            auto componentIt = entityIt->second.find(index);
            if (componentIt == entityIt->second.end())
                return nullptr;

            return static_cast<ComponentT*>(componentIt->second);
        }

        template<typename T>
        std::decay_t<T>& Get(Entity entity)
        {
            auto component=TryGet<T>(entity);

            if (component == nullptr)
            {
                TC_ASSERT_MSG(true, "Component does not exist");
                throw std::runtime_error("Component does not exist");
            }
            return *component;
        }

    private:
        ECSWorld& world;
    };
}

#endif // TEACUPENGINE_ECSQUERYER_H
