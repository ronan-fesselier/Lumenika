#version 450 core

layout(triangles) in;
layout(triangle_strip, max_vertices = 18) out;

// binding = gfx::UboBindings::SHADOW_DEPTH_BLOCK
layout(std140, binding = 4) uniform ShadowDepthBlock
{
    mat4 lightSpaceMatrix[6];
    vec4 lightPosAndFar;
}
lightSpace;

in vec3 vFragPosWS[];
out vec3 gFragPosWS;

void main()
{
    for (int face = 0; face < 6; ++face)
    {
        gl_Layer = face;
        for (int v = 0; v < 3; ++v)
        {
            gFragPosWS = vFragPosWS[v];
            gl_Position = lightSpace.lightSpaceMatrix[face] * vec4(vFragPosWS[v], 1.0);
            EmitVertex();
        }
        EndPrimitive();
    }
}
