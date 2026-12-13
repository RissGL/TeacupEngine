//
// Created by 30205 on 2026/12/6.
//

#ifndef TEACUPENGINE_LAYER_H
#define TEACUPENGINE_LAYER_H
#include "Tcpch.h"
#include "Core/Events/Event.h"


namespace Teacup
{
    class Layer
    {
    public:
        Layer(std::string name) : m_LayerName(name) {};
        virtual ~Layer() =default;

        virtual std::string GetName(){return m_LayerName;};
        virtual void OnAttach(){};
        virtual void OnDetach(){};
        virtual void OnEvent(Teacup::Event& event){};
        virtual void OnUpdate(float deltaTime){};
        virtual void OnImGuiRender(float dt){};
    private:
        std::string m_LayerName;
    };
}


#endif //TEACUPENGINE_LAYER_H
