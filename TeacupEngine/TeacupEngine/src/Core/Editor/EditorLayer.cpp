//
// Created by 30205 on 2026/12/13.
//

#include "EditorLayer.h"

#include "imgui.h"
#include "imgui_internal.h"
#include "Core/ECS/Scene2D.h"
#include "Theme/EditorStyle.h"

#include <cstdio>

namespace Teacup
{
    EditorLayer::EditorLayer(Scene2D& scene)
        : Layer("Editor")
        , m_Scene(scene)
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

    void EditorLayer::OnEvent(Teacup::Event& event)
    {
        Layer::OnEvent(event);
    }

    void EditorLayer::OnUpdate(float deltaTime)
    {
        Layer::OnUpdate(deltaTime);
    }

    void EditorLayer::OnImGuiRender(float)
    {
        DrawDockSpace();
        DrawGameViewport();
        DrawHierarchy();
        DrawInspector();
        //DrawCamera();
    }

    void EditorLayer::SetViewportTexture(
        uint64_t texture,
        uint32_t width,
        uint32_t height)
    {
        m_ViewportTexture = texture;
        m_ViewportWidth = static_cast<float>(width);
        m_ViewportHeight = static_cast<float>(height);
    }

    void EditorLayer::DrawDockSpace()
    {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();

        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(
            ImGuiStyleVar_WindowPadding,
            ImVec2(0.0f, 0.0f));

        const ImGuiWindowFlags hostFlags =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus |
            ImGuiWindowFlags_NoDocking;

        ImGui::Begin(
            "DockHost###MainDockHost",
            nullptr,
            hostFlags);

        ImGui::PopStyleVar(3);

        const ImGuiID dockspaceId =
            ImGui::GetID("MainDockSpace");

        if (ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
        {
            ImGui::DockBuilderRemoveNode(dockspaceId);
            ImGui::DockBuilderAddNode(
                dockspaceId,
                ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(
                dockspaceId,
                viewport->WorkSize);

            ImGuiID centerId = dockspaceId;

            const ImGuiID leftId =
                ImGui::DockBuilderSplitNode(
                    centerId,
                    ImGuiDir_Left,
                    0.22f,
                    nullptr,
                    &centerId);

            const ImGuiID rightId =
                ImGui::DockBuilderSplitNode(
                    centerId,
                    ImGuiDir_Right,
                    0.28f,
                    nullptr,
                    &centerId);

            const ImGuiID bottomId =
                ImGui::DockBuilderSplitNode(
                    centerId,
                    ImGuiDir_Down,
                    0.24f,
                    nullptr,
                    &centerId);

            ImGui::DockBuilderDockWindow("Hierarchy", leftId);
            ImGui::DockBuilderDockWindow("Inspector", rightId);
            ImGui::DockBuilderDockWindow("Game", centerId);
            ImGui::DockBuilderDockWindow("Camera", bottomId);

            ImGui::DockBuilderFinish(dockspaceId);
        }

        ImGui::DockSpace(
            dockspaceId,
            ImVec2(0.0f, 0.0f),
            ImGuiDockNodeFlags_None);

        ImGui::End();
    }

    void EditorLayer::DrawGameViewport()
    {
        ImGui::PushStyleVar(
            ImGuiStyleVar_WindowPadding,
            ImVec2(0.0f, 0.0f));

        const bool open = ImGui::Begin(
            "Game",
            nullptr,
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::PopStyleVar();

        if (open)
        {
            const ImVec2 available =
                ImGui::GetContentRegionAvail();

            if (m_ViewportTexture != 0 &&
                available.x > 0.0f &&
                available.y > 0.0f)
            {
                ImVec2 imageSize = available;

                if (m_ViewportWidth > 0.0f &&
                    m_ViewportHeight > 0.0f)
                {
                    const float aspect =
                        m_ViewportWidth / m_ViewportHeight;

                    if (available.x / available.y > aspect)
                        imageSize.x = available.y * aspect;
                    else
                        imageSize.y = available.x / aspect;
                }

                const ImVec2 cursor = ImGui::GetCursorPos();
                ImGui::SetCursorPos(ImVec2(
                    cursor.x + (available.x - imageSize.x) * 0.5f,
                    cursor.y + (available.y - imageSize.y) * 0.5f));

                ImGui::Image(
                    ImTextureRef(static_cast<ImTextureID>(m_ViewportTexture)),
                    imageSize);
            }
            else
            {
                ImGui::TextUnformatted("No scene texture");
            }
        }

        ImGui::End();
    }

    void EditorLayer::DrawHierarchy()
    {
        ECSWorld& world = m_Scene.GetWorld();
        ECSQueryer queryer(world);

        ImGui::Begin("Hierarchy");

        if (ImGui::Button("Add Quad"))
        {
            Entity entity = world.Create();

            world.EmplaceComponent<TransformComponent>(
                entity,
                TransformComponent{{0.0f, 0.0f}, 0.0f, {1.0f, 1.0f}});

            world.EmplaceComponent<QuadRendererComponent>(
                entity,
                QuadRendererComponent{
                    {1.0f, 1.0f},
                    {0.8f, 0.8f, 0.8f, 1.0f}});
        }

        ImGui::Separator();

        queryer.Query<TransformComponent>().Each(
            [this](Entity entity, TransformComponent&)
            {
                const std::string label =
                    "Entity " + std::to_string(entity.Index);

                ImGui::PushID(static_cast<int>(entity.Index));

                if (ImGui::Selectable(
                        label.c_str(),
                        m_Selected == entity))
                {
                    m_Selected = entity;
                }

                ImGui::PopID();
            });

        ImGui::End();
    }

    void EditorLayer::DrawInspector()
    {
        ECSWorld& world = m_Scene.GetWorld();
        ECSQueryer queryer(world);

        ImGui::Begin("Inspector");

        if (!world.IsEntityAlive(m_Selected))
        {
            ImGui::TextUnformatted("No entity selected");
            ImGui::End();
            return;
        }

        ImGui::Text(
            "Entity %u",
            static_cast<unsigned>(m_Selected.Index));

        if (queryer.Has<TransformComponent>(m_Selected))
        {
            if (ImGui::CollapsingHeader(
                    "Transform",
                    ImGuiTreeNodeFlags_DefaultOpen))
            {
                queryer.Query<TransformComponent>().Each(
                    [this](Entity entity, TransformComponent& transform)
                    {
                        if (entity != m_Selected)
                            return;

                        ImGui::DragFloat2(
                            "Position",
                            &transform.Position.x,
                            0.1f);

                        ImGui::DragFloat(
                            "Rotation",
                            &transform.Rotation,
                            0.5f);

                        ImGui::DragFloat2(
                            "Scale",
                            &transform.Scale.x,
                            0.1f,
                            0.01f,
                            100.0f);
                    });
            }
        }

        if (queryer.Has<QuadRendererComponent>(m_Selected))
        {
            if (ImGui::CollapsingHeader(
                    "Quad Renderer",
                    ImGuiTreeNodeFlags_DefaultOpen))
            {
                queryer.Query<QuadRendererComponent>().Each(
                    [this](Entity entity, QuadRendererComponent& renderer)
                    {
                        if (entity != m_Selected)
                            return;

                        ImGui::DragFloat2(
                            "Size",
                            &renderer.Size.x,
                            0.1f);

                        ImGui::ColorEdit4(
                            "Color",
                            &renderer.Color.x);
                    });
            }
        }

        if (queryer.Has<CameraComponent>(m_Selected))
        {
            if (ImGui::CollapsingHeader(
                    "Camera",
                    ImGuiTreeNodeFlags_DefaultOpen))
            {
                queryer.Query<CameraComponent>().Each(
                    [this](Entity entity, CameraComponent& camera_component)
                    {
                        if (entity != m_Selected)
                            return;
                    });
            }
        }


        if (queryer.Has<OccluderComponent>(m_Selected))
        {
            if (ImGui::CollapsingHeader(
                    "OccluderComponent",
                    ImGuiTreeNodeFlags_DefaultOpen))
            {
                queryer.Query<OccluderComponent>().Each(
                    [this](Entity entity, OccluderComponent& occluder_component)
                    {
                        if (entity != m_Selected)
                            return;
                        ImGui::Checkbox(
                            "BlocksLight",
                            &occluder_component.Enabled);
                    });
            }
        }


        ImGui::Separator();

        if (ImGui::Button("Delete Entity"))
        {
            world.Destroy(m_Selected);
            m_Selected = {};
        }

        ImGui::End();
    }

} // Teacup
