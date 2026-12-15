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
        ImGui::Begin("Scene");

        if (ImGui::Button("Add Quad"))
        {
            m_Scene.GetQuads().push_back({
                {0.0f, 0.0f},
                {1.0f, 1.0f},
                {0.8f, 0.8f, 0.8f, 1.0f}
            });
        }

        auto& quads = m_Scene.GetQuads();

        for (int i = 0; i < static_cast<int>(quads.size()); ++i)
        {
            ImGui::PushID(i);

            const bool selected = (m_SelectedQuad == i);

            if (ImGui::Selectable(
                    ("Quad " + std::to_string(i)).c_str(),
                    selected))
            {
                m_SelectedQuad = i;
            }

            ImGui::PopID();
        }

        ImGui::Separator();

        if (m_SelectedQuad >= 0 &&
            m_SelectedQuad < static_cast<int>(quads.size()))
        {
            Quad2D& quad = quads[m_SelectedQuad];

            ImGui::DragFloat2(
                "Position",
                &quad.Position.x,
                0.1f);

            ImGui::DragFloat2(
                "Size",
                &quad.Size.x,
                0.1f);

            ImGui::ColorEdit4(
                "Color",
                &quad.Color.x);

            if (ImGui::Button("Delete"))
            {
                quads.erase(quads.begin() + m_SelectedQuad);
                m_SelectedQuad = -1;
            }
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