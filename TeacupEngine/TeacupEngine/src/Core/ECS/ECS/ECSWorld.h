//
// Created by 30205 on 2026/12/17.
//

#ifndef TEACUPENGINE_ECSWORLD_H
#define TEACUPENGINE_ECSWORLD_H

#include "Tcpch.h"
#include "SparseSet.h"
#include <unordered_map>

namespace Teacup
{
    class ECSCommands;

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
    };

    inline ECSWorld::~ECSWorld()
    {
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
