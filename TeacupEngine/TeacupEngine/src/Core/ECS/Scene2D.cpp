//
// Created by 30205 on 2026/12/14.
//

#include "Scene2D.h"
#include "Core/Camera/CameraSystem.h"

namespace Teacup
{
    Scene2D::Scene2D()
    {
        Entity quad0 = m_World.Create();

        m_World.EmplaceComponent<TransformComponent>(
            quad0,
            TransformComponent{{0.0f, 0.0f}, 0.0f, {1.0f, 1.0f}});

        m_World.EmplaceComponent<QuadRendererComponent>(
            quad0,
            QuadRendererComponent{{1.0f, 1.0f}, {1.0f, 0.2f, 0.2f, 1.0f}});

        Entity quad1 = m_World.Create();

        m_World.EmplaceComponent<TransformComponent>(
            quad1,
            TransformComponent{{1.5f, 0.0f}, 0.0f, {1.0f, 1.0f}});

        m_World.EmplaceComponent<QuadRendererComponent>(
            quad1,
            QuadRendererComponent{{1.0f, 1.0f}, {0.2f, 0.4f, 1.0f, 1.0f}});

        Entity wall = m_World.Create();

        m_World.EmplaceComponent<TransformComponent>(
            wall,
            TransformComponent{{2.5f, 0.0f}, 0.0f, {1.0f, 1.0f}});

        m_World.EmplaceComponent<QuadRendererComponent>(
            wall,
            QuadRendererComponent{
                {0.25f, 2.0f},
                {0.35f, 0.35f, 0.35f, 1.0f}});

        m_World.EmplaceComponent<OccluderComponent>(
            wall,
            OccluderComponent{
                {0.125f, 1.0f},
                true});

        m_MainCamera = m_World.Create();

        m_World.EmplaceComponent<TransformComponent>(
            m_MainCamera,
            TransformComponent{{1.5f, 0.0f}, 0.0f, {1.0f, 1.0f}});

        m_World.EmplaceComponent<CameraComponent>(
            m_MainCamera,
            CameraComponent{-8.0f, 8.0f, -4.5f, 4.5f});

        Entity light = m_World.Create();

        m_World.EmplaceComponent<TransformComponent>(
            light,
            TransformComponent{{0.0f, 1.0f}, 0.0f, {1.0f, 1.0f}});

        m_World.EmplaceComponent<LightComponent>(
            light,
            LightComponent{
                {1.0f, 0.9f, 0.7f},
                2.0f,
                8.0f,
                true});

        Teacup::UpdateCamera(m_World);
    }

    void Scene2D::Update(float deltaTime)
    {
        (void)deltaTime;
    }

    void Scene2D::UpdateCamera()
    {
        Teacup::UpdateCamera(m_World);
    }
} // Teacup
