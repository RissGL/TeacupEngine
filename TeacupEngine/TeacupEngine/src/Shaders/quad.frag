#version 460

layout(location = 0) in vec4 v_Color;
layout(location = 1) in vec2 v_TexCoord;
layout(location = 2) in vec2 v_WorldPosition;

layout(set = 0, binding = 0) uniform sampler2D u_Texture;

layout(location = 0) out vec4 outAlbedo;
layout(location = 1) out vec2 outNormal;
layout(location = 2) out vec2 outWorldPosition;

void main()
{
    outAlbedo = texture(u_Texture, v_TexCoord) * v_Color;
    outNormal = vec2(0.0, 1.0);
    outWorldPosition = v_WorldPosition;
}
