#version 460

layout(location = 0) in vec2 v_UV;
layout(location = 0) out vec4 outColor;

void main()
{
    vec2 uv = v_UV;

    // Triangle grid density
    float scale = 24.0;

    uv *= scale;

    // Hexagonal / triangular grid coordinates
    float row = floor(uv.y);
    float offset = mod(row, 2.0) * 0.5;

    vec2 cell = vec2(
            floor(uv.x - offset),
            row
    );

    vec2 local = fract(vec2(uv.x - offset, uv.y));

    // Triangle diagonal
    float diagonal = local.x + local.y;

    float triangle = mod(cell.x + cell.y, 2.0);

    float edge = triangle < 1.0
    ? diagonal
    : 2.0 - diagonal;

    // Distance to triangle edge (approximation)
    float line = min(
            min(local.x, 1.0 - local.x),
            min(local.y, 1.0 - local.y)
    );

    float diagonalLine = abs(diagonal - 1.0);

    float border = min(line, diagonalLine);

    // Colors
    vec3 colorA = vec3(0.04, 0.12, 0.24);
    vec3 colorB = vec3(0.05, 0.65, 0.85);
    vec3 colorC = vec3(0.55, 0.15, 0.85);

    float gradient = fract(
            sin(dot(cell, vec2(127.1, 311.7))) * 43758.5453
    );

    vec3 color = mix(colorA, colorB, gradient * 0.5);

    color = mix(color, colorC, triangle * 0.25);

    // Triangle borders
    float glow = 1.0 - smoothstep(0.0, 0.045, border);

    color += vec3(0.1, 0.6, 1.0) * glow * 0.8;

    // Subtle center brightness
    color += vec3(0.02, 0.04, 0.08) * (1.0 - border);

    outColor = vec4(color, 1.0);
}