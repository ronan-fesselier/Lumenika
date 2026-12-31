#version 450 core

out vec3 vTexCoord;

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

void main()
{
    const vec3 positions[36] = vec3[](
        // +X
        vec3( 1, -1, -1), vec3( 1, -1,  1), vec3( 1,  1,  1),
        vec3( 1,  1,  1), vec3( 1,  1, -1), vec3( 1, -1, -1),
        // -X
        vec3(-1, -1,  1), vec3(-1, -1, -1), vec3(-1,  1, -1),
        vec3(-1,  1, -1), vec3(-1,  1,  1), vec3(-1, -1,  1),
        // +Y
        vec3(-1,  1, -1), vec3( 1,  1, -1), vec3( 1,  1,  1),
        vec3( 1,  1,  1), vec3(-1,  1,  1), vec3(-1,  1, -1),
        // -Y
        vec3(-1, -1,  1), vec3( 1, -1,  1), vec3( 1, -1, -1),
        vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1, -1,  1),
        // +Z
        vec3(-1, -1,  1), vec3(-1,  1,  1), vec3( 1,  1,  1),
        vec3( 1,  1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1),
        // -Z
        vec3( 1, -1, -1), vec3( 1,  1, -1), vec3(-1,  1, -1),
        vec3(-1,  1, -1), vec3(-1, -1, -1), vec3( 1, -1, -1)
    );

    vec3 pos = positions[gl_VertexID];
    vTexCoord = pos;

    mat4 viewNoTranslation = mat4(mat3(camera.view));
    vec4 clipPos = camera.proj * viewNoTranslation * vec4(pos, 1.0);

    gl_Position = clipPos.xyww;
}
