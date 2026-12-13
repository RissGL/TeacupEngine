//
// Created by 30205 on 2026/12/14.
//

#ifndef TEACUPENGINE_CAMERA_H
#define TEACUPENGINE_CAMERA_H
#include <glm/glm.hpp>


namespace Teacup
{
    class Camera
    {
    public:
        Camera() = default;
        Camera(const glm::mat4& projection)
            : m_Projection(projection) {}

        virtual ~Camera() = default;

        const glm::mat4& GetProjection() const { return m_Projection; }
    protected:
        glm::mat4 m_Projection = glm::mat4(1.0f);
    };
}


#endif //TEACUPENGINE_CAMERA_H
