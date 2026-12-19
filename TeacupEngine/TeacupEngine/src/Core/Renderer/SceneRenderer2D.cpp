//
// Created by 30205 on 2026/12/14.
//

#include "SceneRenderer2D.h"

#include "Renderer2D.h"
#include "Core/ECS/Scene2D.h"
#include "Core/ECS/ECSPch.h"

namespace Teacup
{
    void SceneRenderer2D::Render(
    Scene2D& scene,
    VkCommandBuffer commandBuffer)
    {
        Renderer2D::BeginScene(
            scene.GetMainCamera().viewProjection);

        scene.GetWorld()
            .View<TransformComponent, QuadRendererComponent>()
            .Each(
            [](Entity, TransformComponent& transform, QuadRendererComponent& renderer)
            {
                Renderer2D::DrawQuad(
                    transform.Position,
                    renderer.Size * transform.Scale,
                    renderer.Color);
            });

        Renderer2D::EndScene();
        Renderer2D::Flush(commandBuffer);
    }
} // Teacup
