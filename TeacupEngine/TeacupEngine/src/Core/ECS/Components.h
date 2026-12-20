#pragma once

#include <glm/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp>

namespace Teacup
{
    struct TransformComponent
    {
        glm::vec2 Position{0.0f};
        float Rotation = 0.0f;
        glm::vec2 Scale{1.0f};
    };

    struct QuadRendererComponent
    {
        glm::vec2 Size{1.0f};
        glm::vec4 Color{1.0f};
    };

    struct LightComponent
    {
        glm::vec3 Color{1.0f};
        float Intensity = 1.0f;
        float Radius = 3.0f;
        bool Enabled = true;
    };

    struct OccluderComponent
    {
        glm::vec2 HalfSize{0.5f};
        bool Enabled = true;
    };

    struct CameraComponent
    {
        glm::mat4 projection = glm::mat4(1.0f);
        glm::mat4 view{1.0f};
        glm::mat4 viewProjection{1.0f};

        CameraComponent()=default;
        CameraComponent(float left, float right, float bottom, float top)
        : projection(glm::ortho(left, right, bottom, top))
        {
        }
    };
}
