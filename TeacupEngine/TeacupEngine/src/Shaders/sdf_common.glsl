#ifndef SDF_COMMON_GLSL
#define SDF_COMMON_GLSL

struct Occluder
{
    vec4 CenterHalfSize;
};

layout(set = 0, binding = 1, std430)
readonly buffer OccluderBuffer
{
    Occluder occluders[];
};

float BoxSDF(vec2 p, vec4 centerHalfSize)
{
    vec2 center = centerHalfSize.xy;
    vec2 halfSize = centerHalfSize.zw;

    vec2 d = abs(p - center) - halfSize;

    return length(max(d, 0.0))
         + min(max(d.x, d.y), 0.0);
}

float SceneSDF(vec2 p, int occluderCount)
{
    float result = 1e20;

    for (int i = 0; i < occluderCount; ++i)
    {
        result = min(
            result,
            BoxSDF(p, occluders[i].CenterHalfSize));
    }

    return result;
}

bool RayMarchOccluded(
    vec2 origin,
    vec2 target,
    int occluderCount)
{
    vec2 delta = target - origin;
    float maxDistance = length(delta);

    if (maxDistance < 0.0001)
        return false;

    vec2 direction = delta / maxDistance;
    float t = 0.0;

    for (int i = 0; i < 64; ++i)
    {
        float d = SceneSDF(
            origin + direction * t,
            occluderCount);

        if (d < 0.001)
            return true;

        t += max(d, 0.01);

        if (t > maxDistance)
            return false;
    }

    return false;
}

float RayMarchShadow(
    vec2 origin,
    vec2 target,
    int occluderCount)
{
    vec2 delta = target - origin;
    float maxDistance = length(delta);

    if (maxDistance < 0.0001)
        return 1.0;

    vec2 direction = delta / maxDistance;
    float t = 0.01;
    float shadow = 1.0;

    for (int i = 0; i < 64; ++i)
    {
        float d = SceneSDF(
            origin + direction * t,
            occluderCount);

        if (d < 0.001)
            return 0.0;

        shadow = min(
            shadow,
            clamp(8.0 * d / t, 0.0, 1.0));

        t += max(d, 0.01);

        if (t > maxDistance)
            break;
    }

    return shadow;
}

bool RayMarchHit(
    vec2 origin,
    vec2 direction,
    float maxDistance,
    int occluderCount,
    out vec2 hitPosition)
{
    float t = 0.0f;

    for (int i = 0; i < 64; ++i)
    {
        vec2 p = origin + direction * t;
        float d = SceneSDF(p, occluderCount);

        if (d < 0.001)
        {
            hitPosition = p;
            return true;
        }

        t += max(d, 0.01);

        if (t > maxDistance)
            break;
    }

    hitPosition = vec2(0.0, 0.0);
    return false;
}

#endif
