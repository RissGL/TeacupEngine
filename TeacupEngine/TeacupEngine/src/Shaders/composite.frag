#version 460

layout(location = 0) in vec2 v_UV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0)
uniform sampler2D u_Scene;

void main()
{
    vec4 scene = texture(u_Scene, v_UV);
    outColor = vec4(scene.rgb, 1.0);
}
