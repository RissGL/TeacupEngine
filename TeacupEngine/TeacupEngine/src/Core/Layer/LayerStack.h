//
// Created by 30205 on 2026/12/6.
//

#ifndef TEACUPENGINE_LAYERSTACK_H
#define TEACUPENGINE_LAYERSTACK_H
#include "Tcpch.h"
#include "Layer.h"

namespace Teacup
{
    class LayerStack
    {
    public:
        ~LayerStack();

        Layer &PushLayer(UniPtr<Layer> layer, bool isOverlay=false);
        bool RemoveLayer(Layer &layer);
        void ClearLayers();

        void OnUpdate(float dt);
        void OnUIRender(float dt);
        void OnEvent(Event& event);

        std::vector<UniPtr<Layer>>::iterator begin() { return m_Layers.begin(); }
        std::vector<UniPtr<Layer>>::iterator end() { return m_Layers.end(); }
        std::vector<UniPtr<Layer>>::reverse_iterator rbegin() { return m_Layers.rbegin(); }
        std::vector<UniPtr<Layer>>::reverse_iterator rend() { return m_Layers.rend(); }

        std::vector<UniPtr<Layer>>::const_iterator begin() const { return m_Layers.begin(); }
        std::vector<UniPtr<Layer>>::const_iterator end()	const { return m_Layers.end(); }
        std::vector<UniPtr<Layer>>::const_reverse_iterator rbegin() const { return m_Layers.rbegin(); }
        std::vector<UniPtr<Layer>>::const_reverse_iterator rend() const { return m_Layers.rend(); }
    private:
        std::vector<UniPtr<Layer>> m_Layers;
        size_t m_LayerInsertIndex = 0;
    };
}


#endif //TEACUPENGINE_LAYERSTACK_H
