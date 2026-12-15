//
// Created by 30205 on 2026/12/14.
//

#ifndef TEACUPENGINE_SCENE2D_H
#define TEACUPENGINE_SCENE2D_H
#include "Core/Camera/OrthographicCamera.h"

namespace Teacup
{
    struct Quad2D
    {
        glm::vec2 Position{0.0f};
        glm::vec2 Size{1.0f};
        glm::vec4 Color{1.0f};
    };

    class Scene2D
    {
    public:
        Scene2D();

        OrthographicCamera& GetCamera() { return m_Camera; }
        const OrthographicCamera& GetCamera() const { return m_Camera; }

        std::vector<Quad2D>& GetQuads() { return m_Quads; }
        const std::vector<Quad2D>& GetQuads() const { return m_Quads; }

        private:
        OrthographicCamera m_Camera;
        std::vector<Quad2D> m_Quads;
    };

} // Teacup

#endif //TEACUPENGINE_SCENE2D_H
