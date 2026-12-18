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
            Entity entity = EntityGenerator::Gen();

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

            for (auto& command : commands)
                command();
        }

        // 丢弃尚未应用的命令。
        void Clear()
        {
            pendingCommands.clear();
        }

        template<typename T>
        ECSCommands& SetResource(T&& resource)
        {
            using ResourceT = std::decay_t<T>;
            auto index = IndexGetter<Resource>::Get<ResourceT>();

            if (world.resources.find(index) != world.resources.end())
            {
                TC_ASSERT_MSG(true, "Resource is already in use");
                return *this;
            }

            auto* resourcePtr =
                new ResourceT(std::forward<T>(resource));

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
                delete resourcePtr;
                return *this;
            }

            it->second.resource = resourcePtr;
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
        ECSWorld& world;
        std::vector<std::function<void()>> pendingCommands;
    };
}

#endif //TEACUPENGINE_ECSCOMMANDS_H
