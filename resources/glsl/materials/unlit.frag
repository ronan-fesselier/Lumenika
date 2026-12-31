#version 450 core

#ifdef HAS_DIFFUSE_MAP
    in vec2 vTexCoord;
    layout(binding = 16) uniform sampler2D uDiffuseMap;
#endif

layout(std140, binding = 16) uniform MaterialBlock
{
    vec4 baseColor_alpha;
    vec4 specColor_shine;
}
material;

out vec4 fragColor;

void main()
{
#ifdef HAS_DIFFUSE_MAP
    vec3 color = texture(uDiffuseMap, vTexCoord).rgb * material.baseColor_alpha.rgb;
#else
    vec3 color = material.baseColor_alpha.rgb;
#endif
    fragColor = vec4(color, material.baseColor_alpha.a);
}
