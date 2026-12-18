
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

        private:
        Scene2D& m_Scene;
        Entity m_Selected{};
    };
} // Teacup

#endif //TEACUPENGINE_EDITORLAYER_H
