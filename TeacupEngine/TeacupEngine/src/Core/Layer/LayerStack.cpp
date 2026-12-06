//
// Created by 30205 on 2026/12/6.
//

#include "LayerStack.h"
#include "TeaMath/matht.h"

namespace Teacup
{
    LayerStack::~LayerStack()
    {
        ClearLayers();
    }

    Layer &LayerStack::PushLayer(UniPtr<Layer> layer, bool isOverlay)
    {
        if (!layer) TC_CORE_ERROR("layer is null");

        auto position=isOverlay?m_Layers.end():m_Layers.begin()+m_LayerInsertIndex;
        auto it=m_Layers.insert(position,std::move(layer));
        if (!isOverlay) m_LayerInsertIndex++;
        try
        {
            (*it)->OnAttach();
        }
        catch (...)
        {
            m_Layers.erase(it);
            if (!isOverlay)
                --m_LayerInsertIndex;
            throw;
        }

        return **it;
    }

    bool LayerStack::RemoveLayer(Layer &layer)
    {
        auto it = std::find_if(m_Layers.begin(), m_Layers.end(),
        [&layer](const auto& entry) { return entry.get() == &layer; });
        if (it == m_Layers.end())
            return false;

        const bool isRegularLayer = it < m_Layers.begin() + m_LayerInsertIndex;
        (*it)->OnDetach();
        m_Layers.erase(it);  // 销毁这一层
        if (isRegularLayer)
            --m_LayerInsertIndex;

        return true;
    }

    void LayerStack::ClearLayers()
    {
        while (!m_Layers.empty())
        {
            m_Layers.back()->OnDetach();
            m_Layers.pop_back();
            m_LayerInsertIndex=matht::Min(m_LayerInsertIndex,m_Layers.size());
        }
    }
}
