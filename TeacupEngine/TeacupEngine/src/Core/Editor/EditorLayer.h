
//
// Created by 30205 on 2026/12/13.
//

#ifndef TEACUPENGINE_EDITORLAYER_H
#define TEACUPENGINE_EDITORLAYER_H

#include "Tcpch.h"
#include "Core/Layer/Layer.h"
#include "Core/ECS/ECSPch.h"


namespace Teacup
{
    class Scene2D;
    class EditorLayer:public Layer
    {
    public:
        EditorLayer(Scene2D& scene);
        ~EditorLayer();

        void OnAttach() override;
        void OnDetach() override;
        void OnEvent(Teacup::Event &event) override;
        void OnUpdate(float deltaTime) override;
        void OnImGuiRender(float dt) override;

        void SetViewportTexture(
            uint64_t texture,
            uint32_t width,
            uint32_t height);

    private:
        void DrawDockSpace();
        void DrawGameViewport();
        void DrawHierarchy();
        void DrawInspector();
        //void DrawCamera();

        Scene2D& m_Scene;
        Entity m_Selected{};
        uint64_t m_ViewportTexture = 0;
        float m_ViewportWidth = 0.0f;
        float m_ViewportHeight = 0.0f;
    };
} // Teacup

#endif //TEACUPENGINE_EDITORLAYER_H
