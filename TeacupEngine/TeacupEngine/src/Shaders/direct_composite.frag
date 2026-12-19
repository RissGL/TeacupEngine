#version 460

layout(location = 0) in vec2 v_UV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0)
uniform sampler2D u_Albedo;

layout(set = 0, binding = 1)
uniform sampler2D u_Direct;

layout(push_constant) uniform Push
{
    vec4 Ambient;
} pc;

void main()
{
    vec3 albedo =
        texture(u_Albedo, v_UV).rgb;

    vec3 direct =
        texture(u_Direct, v_UV).rgb;

    outColor = vec4(
        albedo * (pc.Ambient.rgb + direct),
        1.0);
}
