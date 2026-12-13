//
// Created by 30205 on 2026/12/13.
//

#include "EditorLayer.h"

#include "imgui.h"
#include "Theme/EditorStyle.h"


namespace Teacup
{
    EditorLayer::EditorLayer()
        :Layer("Editor")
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

    void EditorLayer::OnImGuiRender(float dt)
    {
        ImGui::Begin("Editor");
        ImGui::Text("Hello World");
        ImGui::End();
    }
} // Teacup