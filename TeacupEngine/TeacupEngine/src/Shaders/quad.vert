#version 460

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec4 a_Color;
layout(location = 2) in vec2 a_TexCoord;

layout(push_constant) uniform Camera
{
    mat4 u_ViewProjection;
} camera;

layout(location = 0) out vec4 v_Color;
layout(location = 1) out vec2 v_TexCoord;
layout(location = 2) out vec2 v_WorldPosition;

void main()
{
    v_Color = a_Color;
    v_TexCoord = a_TexCoord;
    v_WorldPosition = a_Position.xy;

    gl_Position =
    camera.u_ViewProjection *
    vec4(a_Position, 1.0);
}
