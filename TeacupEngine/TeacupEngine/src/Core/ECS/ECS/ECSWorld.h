//
// Created by 30205 on 2026/12/17.
//

#ifndef TEACUPENGINE_ECSWORLD_H
#define TEACUPENGINE_ECSWORLD_H

#include "Tcpch.h"
#include "SparseSet.h"
#include "ECSEventBus.h"
#include <unordered_map>

namespace Teacup
{
    class ECSCommands;

    template<typename... Components>
    class Queryer;

    using EntityIndex = uint32_t;
    using ComponentID = uint32_t;

    struct Entity
    {
        EntityIndex Index = std::numeric_limits<EntityIndex>::max();
        uint32_t Generation = 0;

        friend bool operator==(const Entity&, const Entity&) = default;
    };
}

namespace std
{
    template<>
    struct hash<Teacup::Entity>
    {
        size_t operator()(const Teacup::Entity& entity) const noexcept
        {
            return (static_cast<uint64_t>(entity.Index) << 32) ^
                   static_cast<uint64_t>(entity.Generation);
        }
    };
}

namespace Teacup
{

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

        /*template<typename T, typename... Args>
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
        }*/

        ECSEventBus& Events()
        {
            return events;
        }

        const ECSEventBus& Events() const
        {
            return events;
        }

        using ComponentContainer= std::unordered_map<ComponentID,void*>;

        bool IsEntityAlive(Entity entity) const
        {
            return IsEntityHandleValid(entity) &&
                   entities.find(entity) != entities.end();
        }

        Entity Create()
        {
            Entity entity = AllocateEntity();
            entities.try_emplace(entity);
            return entity;
        }

        void Destroy(Entity entity)
        {
            DestroyImmediate(entity);
        }


        template<typename T, typename... Args>
        T &EmplaceComponent(Entity entity, Args &&... args)
        {
            using ComponentT = std::decay_t<T>;

            ComponentT component(std::forward<Args>(args)...);

            AddComponentImmediate(entity, std::move(component));

            return Get<ComponentT>(entity);
        }

        template<typename T>
        void RemoveComponent(Entity entity)
        {
            using ComponentT = std::decay_t<T>;

            auto ent=entities.find(entity);
            if (ent==entities.end())
            {
                TC_CORE_INFO(
                    "Can't find Entity when removing component {0}",
                    entity.Index);
                return;
            }

            const ComponentID index =
                    IndexGetter<Component>::Get<ComponentT>();
            auto componentIt=ent->second.find(index);
            if (componentIt==ent->second.end())
                return;

            const ComponentID id = index;
            void* component = componentIt->second;
            ent->second.erase(componentIt);

            auto& componentInfo = componentMap[id];
            componentInfo.pool.Destroy(component);
            componentInfo.RemoveEntity(entity);

        }

        template<typename T>
        T *TryGet(Entity entity)
        {
            using ComponentT = std::decay_t<T>;

            auto entityIt = entities.find(entity);
            if (entityIt == entities.end())
                return nullptr;

            const ComponentID index =
                IndexGetter<Component>::Get<ComponentT>();

            auto componentIt = entityIt->second.find(index);
            if (componentIt == entityIt->second.end())
                return nullptr;

            return static_cast<ComponentT*>(componentIt->second);
        }

        template<typename T>
        T &Get(Entity entity)
        {
            auto* component = TryGet<T>(entity);

            if (component == nullptr)
            {
                TC_ASSERT_MSG(true, "Component does not exist");
                throw std::runtime_error("Component does not exist");
            }

            return *component;
        }

        template<typename T>
        bool Has(Entity entity) const
        {
            using ComponentT = std::decay_t<T>;

            auto entityIt =entities.find(entity);
            if (entityIt ==entities.end())
                return false;

            const ComponentID index =
                IndexGetter<Component>::Get<ComponentT>();

            return entityIt->second.find(index) != entityIt->second.end();
        }

        template<typename... Ts>
        bool AllOf(Entity entity) const
        {
            return (Has<Ts>(entity) && ...);
        }

        template<typename... Ts>
        bool AnyOf(Entity entity) const
        {
            return (Has<Ts>(entity) || ...);
        }

        template<typename... Ts>
        Queryer<Ts...> View()
        {
            return Queryer<Ts...>(*this);
        }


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
            SparseSet<EntityIndex,32> sparseSet;

            void AddEntity(Entity entity){sparseSet.Add(entity.Index); }
            void RemoveEntity(Entity entity){sparseSet.Remove(entity.Index); }
        };

        using ComponentMap=std::unordered_map<ComponentID,ComponentInfo>;
        ComponentMap componentMap;
        std::unordered_map<Entity,ComponentContainer> entities;

        std::vector<uint32_t> entityGenerations;
        std::vector<EntityIndex> freeEntityIndices;

        // ECSCommands 的延迟命令在 Flush 时通过这些函数真正修改世界。
        bool IsEntityHandleValid(Entity entity) const
        {
            return entity.Index < entityGenerations.size() &&
                   entityGenerations[entity.Index] == entity.Generation;
        }

        Entity AllocateEntity()
        {
            EntityIndex index;

            if (!freeEntityIndices.empty())
            {
                index = freeEntityIndices.back();
                freeEntityIndices.pop_back();
            }
            else
            {
                index = static_cast<EntityIndex>(
                    entityGenerations.size());
                entityGenerations.push_back(0);
            }

            return { index, entityGenerations[index] };
        }

        void ReleaseEntityHandle(Entity entity)
        {
            if (entity.Index >= entityGenerations.size())
                return;

            if (entityGenerations[entity.Index] != entity.Generation)
                return;

            // 递增版本号，使旧句柄失效后复用 Index。
            ++entityGenerations[entity.Index];
            freeEntityIndices.push_back(entity.Index);
        }

        bool EnsureEntityImmediate(Entity entity)
        {
            if (!IsEntityHandleValid(entity))
                return false;

            entities.try_emplace(entity);
            return true;
        }

        template<typename T>
        void AddComponentImmediate(Entity entity, T&& component)
        {
            using ComponentT = std::decay_t<T>;

            if (!EnsureEntityImmediate(entity))
                return;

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

                componentInfo.AddEntity(entity);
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
                componentInfo.RemoveEntity(entity);
            }

            entities.erase(it);
            ReleaseEntityHandle(entity);
        }

        struct ResourcesInfo
        {
            void* resource = nullptr;
            std::shared_ptr<void> owner;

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

        //std::vector<UniPtr<ECSSystem>> systems;
        ECSEventBus events;
    };

    inline ECSWorld::~ECSWorld()
    {
        //ShutdownSystems();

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
            if (!info.owner && info.resource && info.destroyFunc)
                info.destroyFunc(info.resource);
        }
    }

}

#endif //TEACUPENGINE_ECSWORLD_H
