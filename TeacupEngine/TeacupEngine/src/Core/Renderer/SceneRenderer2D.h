//
// Created by 30205 on 2026/12/14.
//

#ifndef TEACUPENGINE_SCENERENDERER2D_H
#define TEACUPENGINE_SCENERENDERER2D_H
#include <vulkan\vulkan_core.h>

namespace Teacup
{
    class Scene2D;
    class SceneRenderer2D
    {
        public:
        static void Render(const Scene2D& scene,VkCommandBuffer commandBuffer);
    };
} // Teacup

#endif //TEACUPENGINE_SCENERENDERER2D_H
