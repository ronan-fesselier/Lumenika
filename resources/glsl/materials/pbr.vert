#version 450 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
#if defined(HAS_BASE_COLOR_MAP) || defined(HAS_NORMAL_MAP) || defined(HAS_METALLIC_ROUGHNESS_MAP) || defined(HAS_ARM_MAP)
    layout(location = 2) in vec2 aTexCoord;
#endif
#ifdef HAS_NORMAL_MAP
    layout(location = 3) in vec4 aTangent;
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
} camera;

layout(std140, binding = 8) uniform ObjectBlock
{
    mat4 model;
    mat4 normalMatrix;
} object;

#ifdef HAS_DIRECTIONAL_SHADOW
    layout(std140, binding = 3) uniform ShadowMatricesBlock
    {
        mat4 dirLightSpace;
        mat4 spotLightSpace[4];
        ivec4 shadowInfo;
    } shadowMatrices;
#endif

out vec3 vNormalWS;
out vec3 vFragPosWS;
#if defined(HAS_BASE_COLOR_MAP) || defined(HAS_NORMAL_MAP) || defined(HAS_METALLIC_ROUGHNESS_MAP) || defined(HAS_ARM_MAP)
    out vec2 vTexCoord;
#endif
#ifdef HAS_DIRECTIONAL_SHADOW
    out vec4 vFragPosLS;
#endif
#ifdef HAS_NORMAL_MAP
    out mat3 vTBN;
#endif

void main()
{
    vec4 worldPos = object.model * vec4(aPosition, 1.0);
    gl_Position = camera.viewProj * worldPos;
    vFragPosWS = worldPos.xyz;
    vNormalWS = mat3(object.normalMatrix) * aNormal;
#if defined(HAS_BASE_COLOR_MAP) || defined(HAS_NORMAL_MAP) || defined(HAS_METALLIC_ROUGHNESS_MAP) || defined(HAS_ARM_MAP)
    vTexCoord = aTexCoord;
#endif
#ifdef HAS_DIRECTIONAL_SHADOW
    vFragPosLS = shadowMatrices.dirLightSpace * worldPos;
#endif
#ifdef HAS_NORMAL_MAP
    vec3 T = normalize(mat3(object.normalMatrix) * aTangent.xyz);
    vec3 N = normalize(mat3(object.normalMatrix) * aNormal);
    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T) * aTangent.w;
    vTBN = mat3(T, B, N);
#endif
}
