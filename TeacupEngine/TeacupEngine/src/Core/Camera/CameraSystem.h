#pragma once

#include "Core/ECS/Components.h"
#include "Core/ECS/ECS/ECSQueryer.h"
#include "Core/ECS/ECS/ECSWorld.h"

#include <glm/gtc/matrix_transform.hpp>

namespace Teacup
{
    inline void UpdateCamera(ECSWorld& world)
    {
        world.View<CameraComponent, TransformComponent>().Each(
            [](Entity,
               CameraComponent& camera,
               TransformComponent& transform)
            {
                const glm::mat4 cameraTransform =
                    glm::translate(
                        glm::mat4(1.0f),
                        glm::vec3(transform.Position, 0.0f)) *
                    glm::rotate(
                        glm::mat4(1.0f),
                        glm::radians(transform.Rotation),
                        glm::vec3(0.0f, 0.0f, 1.0f));

                camera.view = glm::inverse(cameraTransform);
                camera.viewProjection =
                    camera.projection * camera.view;
            });
    }
}
