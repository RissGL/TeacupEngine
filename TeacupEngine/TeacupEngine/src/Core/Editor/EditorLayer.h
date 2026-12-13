
//
// Created by 30205 on 2026/12/13.
//

#ifndef TEACUPENGINE_EDITORLAYER_H
#define TEACUPENGINE_EDITORLAYER_H

#include "Tcpch.h"
#include "Core/Layer/Layer.h"


namespace Teacup
{
    class EditorLayer:public Layer
    {
    public:
        EditorLayer();
        ~EditorLayer();

        void OnAttach() override;
        void OnDetach() override;
        void OnEvent(Teacup::Event &event) override;
        void OnUpdate(float deltaTime) override;
        void OnImGuiRender(float dt) override;
    };
} // Teacup

#endif //TEACUPENGINE_EDITORLAYER_H
