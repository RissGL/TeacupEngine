#version 460
#extension GL_GOOGLE_include_directive : require

#include "sdf_common.glsl"

layout(location = 0) in vec2 v_UV;
layout(location = 0) out vec4 outColor;

struct Light
{
    vec4 PositionRadius;
    vec4 ColorIntensity;
};

layout(set = 0, binding = 0, std430)
readonly buffer LightBuffer
{
    Light lights[];
};

layout(push_constant) uniform Push
{
    mat4 InverseViewProjection;
    int LightCount;
    int OccluderCount;
} pc;

void main()
{
    vec4 world = pc.InverseViewProjection * vec4(
        v_UV * 2.0 - 1.0,
        0.0,
        1.0);

    vec2 worldPos = world.xy / world.w;

    vec3 result = vec3(0.0);

    for (int i = 0; i < pc.LightCount; ++i)
    {
        vec2 lightPos = lights[i].PositionRadius.xy;
        float radius = lights[i].PositionRadius.w;

        float distanceToLight =
            length(lightPos - worldPos);

        if (distanceToLight > radius)
            continue;

        if (RayMarchOccluded(
                worldPos,
                lightPos,
                pc.OccluderCount))
        {
            continue;
        }

        float attenuation =
            1.0 - smoothstep(
                0.0,
                radius,
                distanceToLight);

        result +=
            lights[i].ColorIntensity.rgb *
            lights[i].ColorIntensity.w *
            attenuation;
    }

    outColor = vec4(result, 1.0);
}
