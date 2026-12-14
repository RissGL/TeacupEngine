//
// Created by 30205 on 2026/12/14.
//

#include "Scene2D.h"

namespace Teacup
{
    Scene2D::Scene2D()
    : m_Camera(-8.0f, 8.0f, -4.5f, 4.5f)
    {
        m_Quads.push_back({
            {0.0f, 0.0f},
            {1.0f, 1.0f},
            {1.0f, 0.2f, 0.2f, 1.0f}
        });

        m_Quads.push_back({
            {1.5f, 0.0f},
            {1.0f, 1.0f},
            {0.2f, 0.4f, 1.0f, 1.0f}
        });
    }
} // Teacup