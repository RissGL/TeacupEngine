//
// Created by 30205 on 2026/12/17.
//

#ifndef TEACUPENGINE_ECSWORLD_H
#define TEACUPENGINE_ECSWORLD_H

#include "Tcpch.h"
#include "SparseSet.h"
#include "ECSEventBus.h"
#include "ECSSystem.h"
#include <unordered_map>

namespace Teacup
{
    class ECSCommands;

    template<typename... Components>
    class Queryer;

    using Entity =uint32_t;
    using ComponentID = uint32_t;

    template <typename T,typename = std::enable_if<std::is_integral_v<T>>>
    struct IDGenerator final
    {
    public:
        static T Gen()
        {
            return curIdx++;
        }
    private:
        inline static T curIdx = 0;
    };

    using EntityGenerator=IDGenerator<Entity>;

    struct Resource{};
    struct Component{};

    template<typename Category>
    class IndexGetter final
    {
    public:
        template <typename T>
        static uint32_t Get()
        {
            static uint32_t id=curIdx++;
            return id;
        }
    private:
        inline static uint32_t curIdx = 0;
    };

    class ECSWorld final
    {
    public:
        ECSWorld() = default;
        ~ECSWorld();

        ECSWorld(const ECSWorld&) = delete;
        ECSWorld& operator=(const ECSWorld&) = delete;

        friend class ECSCommands;
        friend class ECSQueryer;
        friend class ECSResource;

        template<typename... Components>
        friend class Queryer;

        template<typename T, typename... Args>
        T& AddSystem(Args&&... args)
        {
            static_assert(
                std::is_base_of_v<ECSSystem, T>,
                "T must derive from ECSSystem");

            auto system =
                std::make_unique<T>(std::forward<Args>(args)...);

            T& reference = *system;
            systems.push_back(std::move(system));
            reference.OnInit(*this);
            return reference;
        }

        void UpdateSystems(float deltaTime, ECSCommands& commands)
        {
            for (auto& system : systems)
                system->OnUpdate(*this, commands, deltaTime);
        }

        void ShutdownSystems()
        {
            for (auto it = systems.rbegin(); it != systems.rend(); ++it)
                (*it)->OnShutdown(*this);

            systems.clear();
        }

        ECSEventBus& Events()
        {
            return events;
        }

        const ECSEventBus& Events() const
        {
            return events;
        }

        using ComponentContainer= std::unordered_map<ComponentID,void*>;
    private:
        struct Pool final
        {
            std::vector<void*> instances;
            std::vector<void*> cache;

            using CreateFunc=void*(*)(void);
            using DestroyFunc=void(*)(void*);

            Pool(
                CreateFunc createFunc = nullptr,
                DestroyFunc destroyFunc = nullptr)
                : create(createFunc)
                , destroy(destroyFunc)
            {
            }

            CreateFunc create = nullptr;
            DestroyFunc destroy = nullptr;

            void* Create()
            {
                 if (!cache.empty())
                 {
                     instances.push_back(cache.back());
                     cache.pop_back();
                 }
                 else
                 {
                    instances.push_back(create());
                 }
                return instances.back();
            }

            void Destroy(void* elm)
            {
                if (auto it=std::find(instances.begin(),instances.end(),elm); it!=instances.end())
                {
                    cache.push_back(elm);
                    std::swap(*it,instances.back());
                    instances.pop_back();
                }
                else
                {
                    TC_ASSERT_MSG(true, "No instance to destroy");
                }
            }
        };

        struct ComponentInfo
        {
            Pool pool;
            SparseSet<Entity,32> sparseSet;

            void AddEntity(Entity entity){sparseSet.Add(entity); }
            void RemoveEntity(Entity entity){sparseSet.Remove(entity); }
        };

        using ComponentMap=std::unordered_map<ComponentID,ComponentInfo>;
        ComponentMap componentMap;
        std::unordered_map<Entity,ComponentContainer> entities;

        // ECSCommands 的延迟命令在 Flush 时通过这些函数真正修改世界。
        void EnsureEntityImmediate(Entity entity)
        {
            entities.try_emplace(entity);
        }

        template<typename T>
        void AddComponentImmediate(Entity entity, T&& component)
        {
            using ComponentT = std::decay_t<T>;

            const ComponentID index =
                IndexGetter<Component>::Get<ComponentT>();

            auto& componentInfo = componentMap[index];

            if (componentInfo.pool.create == nullptr)
            {
                componentInfo.pool.create =
                    []() -> void* { return new ComponentT(); };

                componentInfo.pool.destroy =
                    [](void* elem) { delete static_cast<ComponentT*>(elem); };
            }

            auto entityIt = entities.try_emplace(entity).first;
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
        }

        void DestroyImmediate(Entity entity)
        {
            auto it = entities.find(entity);
            if (it == entities.end())
                return;

            for (auto& [id, component] : it->second)
            {
                auto& componentInfo = componentMap[id];
                componentInfo.pool.Destroy(component);
                componentInfo.sparseSet.Remove(entity);
            }

            entities.erase(it);
        }

        struct ResourcesInfo
        {
            void* resource = nullptr;

            using CreateFunc = void*(*)(void);
            using DestroyFunc = void(*)(void*);

            CreateFunc createFunc = nullptr;
            DestroyFunc destroyFunc = nullptr;

            ResourcesInfo(
                CreateFunc createFunc = nullptr,
                DestroyFunc destroyFunc = nullptr)
                : createFunc(createFunc)
                , destroyFunc(destroyFunc)
            {
            }
        };

        std::unordered_map<ComponentID, ResourcesInfo> resources;

        std::vector<UniPtr<ECSSystem>> systems;
        ECSEventBus events;
    };

    inline ECSWorld::~ECSWorld()
    {
        ShutdownSystems();

        for (auto& [id, info] : componentMap)
        {
            for (void* instance : info.pool.instances)
            {
                if (info.pool.destroy)
                    info.pool.destroy(instance);
            }

            for (void* instance : info.pool.cache)
            {
                if (info.pool.destroy)
                    info.pool.destroy(instance);
            }
        }

        for (auto& [id, info] : resources)
        {
            if (info.resource && info.destroyFunc)
                info.destroyFunc(info.resource);
        }
    }

}

#endif //TEACUPENGINE_ECSWORLD_H
