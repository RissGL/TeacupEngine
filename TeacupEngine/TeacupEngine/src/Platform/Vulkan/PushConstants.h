//
// Created by 30205 on 2026/12/12.
//

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE

#include <glm/glm.hpp>
namespace Teacup
{
    struct PushConstants
    {
        glm::vec2 offset;
        alignas(16) glm::vec3 color;
        alignas(16) glm::mat2 transform;
    };
}