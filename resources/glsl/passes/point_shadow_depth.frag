#version 450 core

in vec3 gFragPosWS;

// binding = gfx::UboBindings::SHADOW_DEPTH_BLOCK
layout(std140, binding = 4) uniform ShadowDepthBlock
{
    mat4 lightSpaceMatrix[6];
    vec4 lightPosAndFar;
}
lightSpace;

void main()
{
    float dist = length(gFragPosWS - lightSpace.lightPosAndFar.xyz);
    gl_FragDepth = dist / lightSpace.lightPosAndFar.w;
}
