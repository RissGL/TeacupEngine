//
// Created by 30205 on 2026/12/18.
//

#ifndef TEACUPENGINE_ECSRESOURCES_H
#define TEACUPENGINE_ECSRESOURCES_H
#include "ECSWorld.h"

namespace Teacup
{
  class ECSResource final
  {
  public:
    ECSResource(ECSWorld& world):world(world){}
    template<typename T>
    bool Has()
    {
      auto index = IndexGetter<Resource>::Get<T>();
      auto it = world.resources.find(index);
      return it != world.resources.end() && it->second.resource != nullptr;
    }

    template<typename T>
    T& Get()
    {
      auto index = IndexGetter<Resource>::Get<T>();
      auto it = world.resources.find(index);

      if (it == world.resources.end() || it->second.resource == nullptr)
        throw std::runtime_error("Resource does not exist");

      return *static_cast<T*>(it->second.resource);
    }

  private:
    ECSWorld& world;
  };
}

#endif //TEACUPENGINE_ECSRESOURCES_H
