//
// Created by 30205 on 2026/12/17.
//

#ifndef TEACUPENGINE_ECSCOMMANDS_H
#define TEACUPENGINE_ECSCOMMANDS_H
#include "ECSWorld.h"

#include <tuple>
#include <utility>

namespace Teacup
{
    class ECSCommands final
    {
    public:
        explicit ECSCommands(ECSWorld& world)
            : world(world)
        {
        }

        // 生成 Entity，但真正的组件创建延迟到 Flush()。
        template<typename... Components>
        Entity Spawn(Components&&... components)
        {
            Entity entity = world.AllocateEntity();
            pendingEntities.push_back(entity);

            auto componentTuple = std::make_tuple(
                std::forward<Components>(components)...);

            ECSWorld* worldPtr = &world;

            pendingCommands.emplace_back(
                [worldPtr,
                 entity,
                 componentTuple = std::move(componentTuple)]() mutable
                {
                    worldPtr->EnsureEntityImmediate(entity);

                    if constexpr (sizeof...(Components) != 0)
                    {
                        std::apply(
                            [worldPtr, entity](auto&&... comps)
                            {
                                (worldPtr->AddComponentImmediate(
                                    entity,
                                    std::forward<decltype(comps)>(comps)),
                                 ...);
                            },
                            std::move(componentTuple));
                    }
                });

            return entity;
        }

        // 真正的销毁延迟到 Flush()。
        void Destroy(Entity entity)
        {
            ECSWorld* worldPtr = &world;

            pendingCommands.emplace_back(
                [worldPtr, entity]()
                {
                    worldPtr->DestroyImmediate(entity);
                });
        }

        // 应用所有延迟命令。
        void Flush()
        {
            auto commands = std::move(pendingCommands);
            pendingCommands.clear();
            pendingEntities.clear();

            for (auto& command : commands)
                command();
        }

        // 丢弃尚未应用的命令，并回收这些 Spawn 预留的实体句柄。
        void Clear()
        {
            for (Entity entity : pendingEntities)
                world.ReleaseEntityHandle(entity);

            pendingEntities.clear();
            pendingCommands.clear();
        }

        template<typename T>
        ECSCommands& SetResource(T&& resource)
        {
            using ResourceT = std::decay_t<T>;

            ECSWorld* worldPtr = &world;

            auto resourceValue = std::make_shared<ResourceT>(
                std::forward<T>(resource));

            pendingCommands.emplace_back(
                [worldPtr, resourceValue = std::move(resourceValue)]() mutable
                {
                    const auto index =
                        IndexGetter<Resource>::Get<ResourceT>();

                    if (worldPtr->resources.find(index) !=
                        worldPtr->resources.end())
                    {
                        TC_ASSERT_MSG(true, "Resource is already in use");
                        return;
                    }

                    auto [it, inserted] = worldPtr->resources.emplace(
                        index,
                        ECSWorld::ResourcesInfo());

                    if (!inserted)
                        return;

                    it->second.resource = resourceValue.get();
                    it->second.owner = std::move(resourceValue);
                });

            return *this;
        }

        template<typename T>
        ECSCommands& RemoveResource(T&& value)
        {
            using ResourceT = std::decay_t<T>;
            (void)value;

            ECSWorld* worldPtr = &world;

            pendingCommands.emplace_back(
                [worldPtr]()
                {
                    const auto index =
                        IndexGetter<Resource>::Get<ResourceT>();

                    auto it = worldPtr->resources.find(index);
                    if (it == worldPtr->resources.end())
                    {
                        TC_ASSERT_MSG(true, "Resource does not exist");
                        return;
                    }

                    if (it->second.resource && it->second.destroyFunc)
                        it->second.destroyFunc(it->second.resource);

                    worldPtr->resources.erase(it);
                });

            return *this;
        }

    private:
        ECSWorld& world;
        std::vector<std::function<void()>> pendingCommands;
        std::vector<Entity> pendingEntities;
    };
}

#endif //TEACUPENGINE_ECSCOMMANDS_H
