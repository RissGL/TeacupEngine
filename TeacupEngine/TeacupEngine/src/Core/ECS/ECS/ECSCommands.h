//
// Created by 30205 on 2026/12/17.
//

#ifndef TEACUPENGINE_ECSCOMMANDS_H
#define TEACUPENGINE_ECSCOMMANDS_H
#include "ECSWorld.h"

namespace Teacup
{
    class ECSCommands final
    {
    public:
        ECSCommands(ECSWorld& world):world(world){}

        template<typename... CommandType>
        ECSCommands& Spawn(CommandType&&... commands)
        {
            Entity entity = EntityGenerator::Gen();
            world.entities.try_emplace(entity);

            if constexpr (sizeof...(commands) != 0)
                DoSpawn(entity, std::forward<CommandType>(commands)...);

            return *this;
        }

        ECSCommands& Destroy(Entity entity)
        {
            if (auto it= world.entities.find(entity);it!=world.entities.end())
            {
                for (auto[id,component]:it->second)
                {
                    auto& componentInfo=world.componentMap[id];
                    componentInfo.pool.Destroy(component);
                    componentInfo.sparseSet.Remove(entity);
                }
                world.entities.erase(it);
            }
            return *this;
        }

        template<typename T>
        ECSCommands& SetResource(T&& value)
        {
            using ResourceT = std::decay_t<T>;
            auto index = IndexGetter<Resource>::Get<ResourceT>();

            if (world.resources.find(index) != world.resources.end())
            {
                TC_ASSERT_MSG(true, "Resource is already in use");
                return *this;
            }

            auto* resource = new ResourceT(std::forward<T>(value));

            auto [it, inserted] = world.resources.emplace(
                index,
                ECSWorld::ResourcesInfo(
                    nullptr,
                    [](void* elem)
                    {
                        delete static_cast<ResourceT*>(elem);
                    }));

            if (!inserted)
            {
                delete resource;
                return *this;
            }

            it->second.resource = resource;
            return *this;
        }

        template<typename T>
        ECSCommands& RemoveResource(T&& value)
        {
            using ResourceT = std::decay_t<T>;
            (void)value;

            auto index = IndexGetter<Resource>::Get<ResourceT>();
            auto it = world.resources.find(index);

            if (it == world.resources.end())
            {
                TC_ASSERT_MSG(true, "Resource does not exist");
                return *this;
            }

            if (it->second.resource && it->second.destroyFunc)
                it->second.destroyFunc(it->second.resource);

            world.resources.erase(it);
            return *this;
        }

    private:
        ECSWorld &world;
        template<typename T,typename... Remains>
        void DoSpawn(Entity entity,T&& component,Remains&& ...remains)
        {
            using ComponentT = std::decay_t<T>;

            auto index = IndexGetter<Component>::Get<ComponentT>();
            auto& componentInfo = world.componentMap[index];

            if (componentInfo.pool.create == nullptr)
            {
                componentInfo.pool.create =
                    []() -> void* { return new ComponentT(); };

                componentInfo.pool.destroy =
                    [](void* elem) { delete static_cast<ComponentT*>(elem); };
            }

            auto entityIt = world.entities.try_emplace(entity).first;
            auto existing = entityIt->second.find(index);

            if (existing != entityIt->second.end())
            {
                *static_cast<ComponentT*>(existing->second) =
                    std::forward<T>(component);
            }
            else
            {
                void* elem = componentInfo.pool.Create();
                *static_cast<ComponentT*>(elem) =
                    std::forward<T>(component);
                componentInfo.sparseSet.Add(entity);
                entityIt->second[index] = elem;
            }

            if constexpr (sizeof...(remains) != 0)
            {
                DoSpawn<Remains...>(
                    entity,
                    std::forward<Remains>(remains)...);
            }
        }
    };
}

#endif //TEACUPENGINE_ECSCOMMANDS_H
