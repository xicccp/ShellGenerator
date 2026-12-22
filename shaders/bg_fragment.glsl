#version 330 core

in vec2 uv;

out vec4 color;

uniform sampler2D bgTexture;
uniform int useBgTexture;
uniform vec2 uvScale;

void main()
{
    vec2 centered = (uv - 0.5) * uvScale + 0.5;

    if (useBgTexture != 0)
    {
        vec2 sampleUv = vec2(centered.x, 1.0 - centered.y);
        vec3 bg = texture(bgTexture, clamp(sampleUv, 0.0, 1.0)).rgb;
        color = vec4(bg, 1.0);
    }
    else
    {
        vec3 bottom = vec3(0.08, 0.10, 0.13);
        vec3 top = vec3(0.18, 0.24, 0.29);
        color = vec4(mix(bottom, top, uv.y), 1.0);
    }
}
