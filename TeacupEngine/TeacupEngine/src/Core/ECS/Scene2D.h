//
// Created by 30205 on 2026/12/14.
//

#ifndef TEACUPENGINE_SCENE2D_H
#define TEACUPENGINE_SCENE2D_H
#include "Core/ECS/ECSPch.h"

namespace Teacup
{
    class Scene2D
    {
    public:
        Scene2D();
        ~Scene2D() = default;

        CameraComponent& GetMainCamera()
        {
            return m_World.Get<CameraComponent>(m_MainCamera);
        }

        TransformComponent& GetMainCameraTransform()
        {
            return m_World.Get<TransformComponent>(m_MainCamera);
        }

        Entity GetMainCameraEntity() const
        {
            return m_MainCamera;
        }

        ECSWorld& GetWorld() { return m_World; }

        void Update(float deltaTime);
        void UpdateCamera();

    private:
        ECSWorld m_World;
        Entity m_MainCamera;
    };

} // Teacup

#endif //TEACUPENGINE_SCENE2D_H
