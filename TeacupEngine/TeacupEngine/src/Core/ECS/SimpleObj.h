//
// Created by 30205 on 2026/12/13.
//

#ifndef TEACUPENGINE_SIMPLEOBJ_H
#define TEACUPENGINE_SIMPLEOBJ_H

#include <glm/glm.hpp>
#include "Platform/Vulkan/VulkanMesh.h"

namespace Teacup
{
    struct TransformComponent
    {
        glm::vec2 Position;

        TransformComponent(glm::vec2 Position=glm::vec2(0,0)) : Position(Position) {}
    };


    //占位测试使用 未来重构
    class SimpleObj
    {
    public:
        static UniPtr<SimpleObj> CreateSimpleObj();

        SimpleObj(int id);

        int GetId() const{return m_Id;};

        SimpleObj(SimpleObj&& other)=default;

        UniPtr<VulkanMesh> m_Mesh;
        glm::vec3 m_Color;
        TransformComponent m_Transform{};
    private:
        int m_Id;
    };
} // Teacup

#endif //TEACUPENGINE_SIMPLEOBJ_H
