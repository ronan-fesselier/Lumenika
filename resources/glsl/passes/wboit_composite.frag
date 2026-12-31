#version 450 core

in vec2 vTexCoord;

out vec4 fragColor;

uniform sampler2D uAccum;
uniform sampler2D uReveal;

void main()
{
    vec4 accum = texture(uAccum, vTexCoord);
    float reveal = texture(uReveal, vTexCoord).r;

    if (accum.a < 1e-4)
    {
        discard;
    }

    vec3 avgColor = accum.rgb / accum.a;
    fragColor = vec4(avgColor, 1.0 - reveal);
}
