#version 460

layout(location = 0) in vec4 v_Color;
layout(location = 1) in vec2 v_TexCoord;

layout(set = 0, binding = 0) uniform sampler2D u_Texture;

layout(location = 0) out vec4 outColor;

void main()
{
    outColor = texture(u_Texture, v_TexCoord) * v_Color;
}