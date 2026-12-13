//
// Created by 30205 on 2026/12/13.
//

#include "SimpleObj.h"

namespace Teacup
{
    UniPtr<SimpleObj> SimpleObj::CreateSimpleObj()
    {
        static int currentID =0;
        return CreateUniPtr<SimpleObj>(currentID++);
    }

    SimpleObj::SimpleObj(int id):m_Id(id)
    {
        m_Color = glm::vec3((m_Id)%3, (m_Id+1)%3, (m_Id+2)%3);
    }
} // Teacup