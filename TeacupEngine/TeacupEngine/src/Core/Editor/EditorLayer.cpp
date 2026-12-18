//
// Created by 30205 on 2026/12/13.
//

#include "EditorLayer.h"

#include "imgui.h"
#include "Core/Camera/OrthographicCamera.h"
#include "Core/ECS/Scene2D.h"
#include "Theme/EditorStyle.h"


namespace Teacup
{
    EditorLayer::EditorLayer(Scene2D& scene)
        :Layer("Editor"),m_Scene(scene)
    {

    }

    EditorLayer::~EditorLayer()
    {
    }

    void EditorLayer::OnAttach()
    {
        EditorStyle::SetupImguiStyle();
    }

    void EditorLayer::OnDetach()
    {
        Layer::OnDetach();
    }

    void EditorLayer::OnEvent(Teacup::Event &event)
    {
        Layer::OnEvent(event);
    }

    void EditorLayer::OnUpdate(float deltaTime)
    {
        Layer::OnUpdate(deltaTime);
    }

    void EditorLayer::OnImGuiRender(float)
    {
        ECSWorld& world = m_Scene.GetWorld();
        ECSCommands& commands = m_Scene.GetCommands();
        ECSQueryer queryer(world);

        ImGui::Begin("Scene");

        if (ImGui::Button("Add Quad"))
        {
            commands.Spawn(
                TransformComponent{{0.0f, 0.0f}, 0.0f, {1.0f, 1.0f}},
                QuadRendererComponent{{1.0f, 1.0f}, {0.8f, 0.8f, 0.8f, 1.0f}});
        }

        queryer.Query<TransformComponent, QuadRendererComponent>().Each(
            [this](Entity entity, TransformComponent&, QuadRendererComponent&)
            {
                ImGui::PushID(static_cast<int>(entity.Index));

                if (ImGui::Selectable(
                        "Quad",
                        m_Selected == entity))
                {
                    m_Selected = entity;
                }

                ImGui::PopID();
            });

        ImGui::Separator();

        if (world.IsEntityAlive(m_Selected))
        {
            queryer.Query<TransformComponent, QuadRendererComponent>().Each(
                [this, &commands](
                    Entity entity,
                    TransformComponent& transform,
                    QuadRendererComponent& renderer)
                {
                    if (entity != m_Selected)
                        return;

                    ImGui::DragFloat2(
                        "Position",
                        &transform.Position.x,
                        0.1f);

                    ImGui::DragFloat2(
                        "Scale",
                        &transform.Scale.x,
                        0.1f,
                        0.01f,
                        100.0f);

                    ImGui::DragFloat2(
                        "Size",
                        &renderer.Size.x,
                        0.1f);

                    ImGui::ColorEdit4(
                        "Color",
                        &renderer.Color.x);

                    if (ImGui::Button("Delete"))
                    {
                        commands.Destroy(entity);
                        m_Selected = {};
                    }
                });
        }

        ImGui::End();

        ImGui::Begin("Camera");

        OrthographicCamera& camera = m_Scene.GetCamera();

        glm::vec3 position = camera.GetPosition();
        if (ImGui::DragFloat3(
                "Position",
                &position.x,
                0.1f))
        {
            camera.SetPosition(position);
        }

        float rotation = camera.GetRotation();
        if (ImGui::DragFloat(
                "Rotation",
                &rotation,
                0.5f))
        {
            camera.SetRotation(rotation);
        }

        ImGui::End();
    }
} // Teacup
