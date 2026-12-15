//
// Created by 30205 on 2026/12/14.
//

#include "SceneRenderer2D.h"

#include "Renderer2D.h"
#include "Core/ECS/Scene2D.h"

namespace Teacup
{
    void SceneRenderer2D::Render(
    const Scene2D& scene,
    VkCommandBuffer commandBuffer)
    {
        Renderer2D::BeginScene(scene.GetCamera());

        for (const Quad2D& quad : scene.GetQuads())
        {
            Renderer2D::DrawQuad(
                quad.Position,
                quad.Size,
                quad.Color);
        }

        Renderer2D::EndScene();
        Renderer2D::Flush(commandBuffer);
    }
} // Teacup