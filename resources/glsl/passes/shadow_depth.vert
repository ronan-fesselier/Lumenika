#version 450 core

layout(location = 0) in vec3 aPosition;

// binding = gfx::UboBindings::SHADOW_DEPTH_BLOCK
layout(std140, binding = 4) uniform LightSpaceBlock
{
    mat4 matrix;
} lightSpace;

uniform mat4 uModel;

void main()
{
    gl_Position = lightSpace.matrix * uModel * vec4(aPosition, 1.0);
}
