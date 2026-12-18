//
// Created by 30205 on 2026/12/14.
//

#ifndef TEACUPENGINE_SCENE2D_H
#define TEACUPENGINE_SCENE2D_H
#include "Core/Camera/OrthographicCamera.h"
#include "Core/ECS/ECSPch.h"

namespace Teacup
{
    class Scene2D
    {
    public:
        Scene2D();
        ~Scene2D();

        OrthographicCamera& GetCamera() { return m_Camera; }
        const OrthographicCamera& GetCamera() const { return m_Camera; }

        ECSWorld& GetWorld() { return m_World; }
        ECSCommands& GetCommands() { return m_Commands; }

        void Update(float deltaTime);
        void FlushCommands();

    private:
        OrthographicCamera m_Camera;
        ECSWorld m_World;
        ECSCommands m_Commands;
    };

} // Teacup

#endif //TEACUPENGINE_SCENE2D_H
