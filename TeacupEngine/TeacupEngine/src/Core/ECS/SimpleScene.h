//
// Created by 30205 on 2026/12/13.
//

#ifndef TEACUPENGINE_SIMPLESCENE_H
#define TEACUPENGINE_SIMPLESCENE_H
#include "Tcpch.h"
#include "SimpleObj.h"

namespace Teacup
{
    //测试占位 未来重构
    class SimpleScene
    {
    public:
        std::vector<UniPtr<SimpleObj>>& GetObject()
        {
            return m_Objects;
        }

        UniPtr<SimpleObj>& CreateObject()
        {
            auto obj= SimpleObj::CreateSimpleObj();
            m_Objects.push_back(std::move(obj));
            return obj;
        }

    private:
        std::vector<UniPtr<SimpleObj>> m_Objects;
    };
} // Teacup

#endif //TEACUPENGINE_SIMPLESCENE_H
