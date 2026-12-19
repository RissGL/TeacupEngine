//
// Created by 30205 on 2026/12/14.
//

#include "Scene2D.h"

namespace Teacup
{
    Scene2D::Scene2D()
        :m_Commands(m_World)
    {
        m_Commands.Spawn(
            TransformComponent{{0.0f, 0.0f}, 0.0f, {1.0f, 1.0f}},
            QuadRendererComponent{{1.0f, 1.0f}, {1.0f, 0.2f, 0.2f, 1.0f}});

        m_Commands.Spawn(
            TransformComponent{{1.5f, 0.0f}, 0.0f, {1.0f, 1.0f}},
            QuadRendererComponent{{1.0f, 1.0f}, {0.2f, 0.4f, 1.0f, 1.0f}});

        m_MainCamera= m_Commands.Spawn(
            TransformComponent{{1.5f, 0.0f}, 0.0f, {1.0f, 1.0f}},
            CameraComponent{-8.0f, 8.0f, -4.5f, 4.5f});

        m_Commands.Flush();
    }

    Scene2D::~Scene2D()
    {
        m_Commands.Clear();
    }

    void Scene2D::Update(float deltaTime)
    {
        m_World.UpdateSystems(deltaTime, m_Commands);
        m_Commands.Flush();
    }

    void Scene2D::FlushCommands()
    {
        m_Commands.Flush();
    }
} // Teacup
