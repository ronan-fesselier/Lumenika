#version 450 core

layout(location = 0) in vec3 aPosition;
    #ifdef HAS_DIFFUSE_MAP
    layout(location = 2) in vec2 aTexCoord;
#endif

layout(std140, binding = 0) uniform CameraBlock
{
    mat4 view;
    mat4 proj;
    mat4 viewProj;
    vec3 position;
    float _pad0;
    vec3 direction;
    float _pad1;
}
camera;

layout(std140, binding = 8) uniform ObjectBlock
{
    mat4 model;
    mat4 normalMatrix;
}
object;

#ifdef HAS_DIFFUSE_MAP
    out vec2 vTexCoord;
#endif

void main()
{
    gl_Position = camera.viewProj * object.model * vec4(aPosition, 1.0);
#ifdef HAS_DIFFUSE_MAP
    vTexCoord = aTexCoord;
#endif
}
