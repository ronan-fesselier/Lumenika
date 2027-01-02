#version 450 core

in vec3 vNormalWS;
in vec3 vFragPosWS;

#if defined(HAS_BASE_COLOR_MAP) || defined(HAS_NORMAL_MAP) || defined(HAS_METALLIC_ROUGHNESS_MAP) || defined(HAS_ARM_MAP)
    in vec2 vTexCoord;
#endif

#ifdef HAS_NORMAL_MAP
    in mat3 vTBN;
#endif

#ifdef HAS_DIRECTIONAL_SHADOW
    in vec4 vFragPosLS;
#endif

out vec4 fragColor;

const float PI = 3.14159265359;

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

layout(std140, binding = 1) uniform AmbientLightBlock
{
    vec4 colorIntensity;
} ambient;

layout(std140, binding = 2) uniform DirectionalLightBlock
{
    vec4 direction;
    vec4 colorIntensity;
} dirLight;

#ifdef HAS_BASE_COLOR_MAP
    layout(binding = 16) uniform sampler2D uBaseColorMap;
#endif

#ifdef HAS_NORMAL_MAP
    layout(binding = 17) uniform sampler2D uNormalMap;
#endif

#ifdef HAS_METALLIC_ROUGHNESS_MAP
    layout(binding = 18) uniform sampler2D uMetallicRoughnessMap;
#endif

#ifdef HAS_ARM_MAP
    layout(binding = 19) uniform sampler2D uArmMap;
#endif

#ifdef HAS_ENV_MAP
    layout(binding = 13) uniform samplerCube uEnvMap;
#endif

#if defined(HAS_DIRECTIONAL_SHADOW) || defined(HAS_PUNCTUAL_LIGHTS)
    layout(std140, binding = 3) uniform ShadowMatricesBlock
    {
        mat4 dirLightSpace;
        mat4 spotLightSpace[4];
        ivec4 shadowInfo;
    } shadowMatrices;
#endif

#ifdef HAS_PUNCTUAL_SHADOWS
    layout(binding = 4) uniform samplerCube uPointShadowMaps[4];
    layout(binding = 8) uniform sampler2D uSpotShadowMaps[4];
#endif

#ifdef HAS_DIRECTIONAL_SHADOW
    layout(binding = 12) uniform sampler2D uShadowMap;

    float shadowFactor(vec4 fragPosLS, vec3 N, vec3 L)
    {
        vec3 proj = fragPosLS.xyz / fragPosLS.w;
        proj = proj * 0.5 + 0.5;
        if (proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
        {
            return 1.0;
        }
        float bias = max(0.005 * (1.0 - dot(N, L)), 0.001);
        float shadow = 0.0;
        vec2 texelSize = 1.0 / textureSize(uShadowMap, 0);
        for (int x = -1; x <= 1; ++x)
        {
            for (int y = -1; y <= 1; ++y)
            {
                float pcfDepth = texture(uShadowMap, proj.xy + vec2(x, y) * texelSize).r;
                shadow += (proj.z - bias) > pcfDepth ? 0.0 : 1.0;
            }
        }
        return shadow / 9.0;
    }
#endif

#ifdef HAS_PUNCTUAL_LIGHTS
    struct PunctualLightData
    {
        vec4 position;
        vec3 direction;
        int type;
        vec4 colorIntensity;
        vec4 params;
    };

    layout(std430, binding = 0) readonly buffer PunctualLightsBlock
    {
        PunctualLightData lights[];
    } punctualLights;
#endif

#ifdef HAS_PUNCTUAL_SHADOWS
    float pcfSpot(int idx, vec2 uv, float depth, float bias)
    {
        float s = 0.0;
        vec2 ts;
        if (idx == 0)
        {
            ts = 1.0 / textureSize(uSpotShadowMaps[0], 0);
        }
        else if (idx == 1)
        {
            ts = 1.0 / textureSize(uSpotShadowMaps[1], 0);
        }
        else if (idx == 2)
        {
            ts = 1.0 / textureSize(uSpotShadowMaps[2], 0);
        }
        else
        {
            ts = 1.0 / textureSize(uSpotShadowMaps[3], 0);
        }
        for (int x = -1; x <= 1; ++x)
        {
            for (int y = -1; y <= 1; ++y)
            {
                vec2 sampleUv = uv + vec2(x, y) * ts;
                float pcfDepth;
                if (idx == 0)
                {
                    pcfDepth = texture(uSpotShadowMaps[0], sampleUv).r;
                }
                else if (idx == 1)
                {
                    pcfDepth = texture(uSpotShadowMaps[1], sampleUv).r;
                }
                else if (idx == 2)
                {
                    pcfDepth = texture(uSpotShadowMaps[2], sampleUv).r;
                }
                else
                {
                    pcfDepth = texture(uSpotShadowMaps[3], sampleUv).r;
                }
                s += (depth - bias) > pcfDepth ? 0.0 : 1.0;
            }
        }
        return s / 9.0;
    }

    float spotShadow(int idx, vec3 N, vec3 Lp)
    {
        // Defensive bound: should never trigger when frame.lights has spots ordered first
        if (idx < 0 || idx >= 4)
        {
            return 1.0;
        }
        vec4 fragPosLS = shadowMatrices.spotLightSpace[idx] * vec4(vFragPosWS, 1.0);
        if (fragPosLS.w <= 0.0)
        {
            return 1.0;
        }
        vec3 proj = fragPosLS.xyz / fragPosLS.w;
        proj = proj * 0.5 + 0.5;
        if (proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
        {
            return 1.0;
        }
        float bias = max(0.005 * (1.0 - dot(N, Lp)), 0.001);
        return pcfSpot(idx, proj.xy, proj.z, bias);
    }

    float pointShadow(int idx, int cubeIndex, vec3 N, vec3 Lp, float farPlane, float nearPlane)
    {
        // Defensive bound: should never trigger when frame.lights has points ordered after spots
        if (cubeIndex < 0 || cubeIndex >= 4)
        {
            return 1.0;
        }
        vec3 fragToLight = vFragPosWS - punctualLights.lights[idx].position.xyz;
        float currentDepth = length(fragToLight);
        if (currentDepth < nearPlane)
        {
            return 1.0;
        }

        float bias = max(0.08 * (1.0 - dot(N, Lp)), 0.02);

        const int numSamples = 9;
        const float offset = 0.02;
        vec3 offsets[9] = vec3[](
            vec3(0, 0, 0),
            vec3(offset, 0, 0),
            vec3(-offset, 0, 0),
            vec3(0, offset, 0),
            vec3(0, -offset, 0),
            vec3(0, 0, offset),
            vec3(0, 0, -offset),
            vec3(offset, offset, 0),
            vec3(-offset, -offset, 0));

        float shadow = 0.0;
        for (int s = 0; s < numSamples; ++s)
        {
            vec3 sampleDir = fragToLight + offsets[s];
            float closestDepth;
            if (cubeIndex == 0)
            {
                closestDepth = texture(uPointShadowMaps[0], sampleDir).r;
            }
            else if (cubeIndex == 1)
            {
                closestDepth = texture(uPointShadowMaps[1], sampleDir).r;
            }
            else if (cubeIndex == 2)
            {
                closestDepth = texture(uPointShadowMaps[2], sampleDir).r;
            }
            else
            {
                closestDepth = texture(uPointShadowMaps[3], sampleDir).r;
            }
            closestDepth *= farPlane;
            shadow += (currentDepth - bias) > closestDepth ? 0.0 : 1.0;
        }
        return shadow / float(numSamples);
    }
#endif

layout(std140, binding = 16) uniform MaterialBlock
{
    vec4 baseColor_alpha;
    vec4 metallicRoughness_ao;
    vec4 emissive;
} material;

// Trowbridge-Reitz/GGX normal distribution function (Trowbridge & Reitz 1975, Walter et al. 2007
// "Microfacet Models for Refraction through Rough Surfaces")
float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    return a2 / max(denom, 1e-4);
}

// Schlick-GGX geometry/visibility term (Schlick 1994, direct-lighting k remapping as used by
// Karis 2013 "Real Shading in Unreal Engine 4")
float geometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

// Smith separable masking-shadowing (Smith 1967), combining two Schlick-GGX G1 terms
float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    return geometrySchlickGGX(NdotV, roughness) * geometrySchlickGGX(NdotL, roughness);
}

// Fresnel-Schlick approximation (Schlick 1994, "An Inexpensive BRDF Model for
// Physically-based Rendering")
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (vec3(1.0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main()
{
#ifdef HAS_NORMAL_MAP
    vec3 normalSample = texture(uNormalMap, vTexCoord).rgb * 2.0 - 1.0;
    vec3 N = normalize(vTBN * normalSample);
    N = gl_FrontFacing ? N : -N;
#else
    vec3 N = normalize(gl_FrontFacing ? vNormalWS : -vNormalWS);
#endif

    vec3 V = normalize(camera.position - vFragPosWS);

#ifdef HAS_BASE_COLOR_MAP
    vec3 albedo = texture(uBaseColorMap, vTexCoord).rgb * material.baseColor_alpha.rgb;
#else
    vec3 albedo = material.baseColor_alpha.rgb;
#endif

#ifdef HAS_ARM_MAP
    // Packed ARM texture: R = ao, G = roughness, B = metallic.
    vec3 arm = texture(uArmMap, vTexCoord).rgb;
    float metallic = clamp(arm.b * material.metallicRoughness_ao.x, 0.0, 1.0);
    float roughness = clamp(arm.g * material.metallicRoughness_ao.y, 0.045, 1.0);
    float ao = clamp(arm.r * material.metallicRoughness_ao.z, 0.0, 1.0);
#elif defined(HAS_METALLIC_ROUGHNESS_MAP)
    // G = roughness, B = metallic (glTF metallic-roughness convention). R is unused here, AO
    // comes from the material block, not this texture.
    vec3 mr = texture(uMetallicRoughnessMap, vTexCoord).rgb;
    float metallic = clamp(mr.b * material.metallicRoughness_ao.x, 0.0, 1.0);
    float roughness = clamp(mr.g * material.metallicRoughness_ao.y, 0.045, 1.0);
    float ao = material.metallicRoughness_ao.z;
#else
    float metallic = material.metallicRoughness_ao.x;
    float roughness = clamp(material.metallicRoughness_ao.y, 0.045, 1.0);
    float ao = material.metallicRoughness_ao.z;
#endif

    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    vec3 L = normalize(-dirLight.direction.xyz);
    vec3 H = normalize(V + L);

    float shadow = 1.0;
#ifdef HAS_DIRECTIONAL_SHADOW
    shadow = (shadowMatrices.shadowInfo.z != 0) ? shadowFactor(vFragPosLS, N, L) : 1.0;
#endif

    vec3 radiance = dirLight.colorIntensity.rgb * dirLight.colorIntensity.a;

    float NDF = distributionGGX(N, H, roughness);
    float G = geometrySmith(N, V, L, roughness);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3 numerator = NDF * G * F;
    float denom = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 1e-4;
    vec3 specular = numerator / denom;

    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    float NdotL = max(dot(N, L), 0.0);

    vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.a * albedo * ao;
    vec3 color = ambientColor + (kD * albedo / PI + specular) * radiance * NdotL * shadow;

#ifdef HAS_PUNCTUAL_LIGHTS
    int spotCount = shadowMatrices.shadowInfo.x;
    int pointCount = shadowMatrices.shadowInfo.y;
    for (int i = 0; i < spotCount + pointCount; ++i)
    {
        vec3 lPos = punctualLights.lights[i].position.xyz;
        float radius = punctualLights.lights[i].position.w;
        vec3 lDir = punctualLights.lights[i].direction.xyz;
        int lType = punctualLights.lights[i].type;
        vec3 lColor = punctualLights.lights[i].colorIntensity.rgb;
        float lInt = punctualLights.lights[i].colorIntensity.w;
        float cosInner = punctualLights.lights[i].params.x;
        float cosOuter = punctualLights.lights[i].params.y;
        float farPlane = punctualLights.lights[i].params.z;
        float nearPlane = punctualLights.lights[i].params.w;

        vec3 toLight = lPos - vFragPosWS;
        float dist = length(toLight);
        vec3 Lp = toLight / max(dist, 1e-4);
        vec3 Hp = normalize(Lp + V);

        float atten;
        if (radius > 0.0)
        {
            float x = clamp(1.0 - dist / radius, 0.0, 1.0);
            atten = x * x;
        }
        else
        {
            atten = 1.0 / (1.0 + dist * dist);
        }

        if (lType == 1)
        {
            float cosTheta = dot(-Lp, normalize(lDir));
            atten *= smoothstep(cosOuter, cosInner, cosTheta);
    #ifdef HAS_PUNCTUAL_SHADOWS
            if (farPlane > 0.0)
            {
                atten *= spotShadow(i, N, Lp);
            }
    #endif
        }
    #ifdef HAS_PUNCTUAL_SHADOWS
        else if (farPlane > 0.0)
        {
            atten *= pointShadow(i, i - spotCount, N, Lp, farPlane, nearPlane);
        }
    #endif

        vec3 pRadiance = lColor * lInt * atten;
        float pNDF = distributionGGX(N, Hp, roughness);
        float pG = geometrySmith(N, V, Lp, roughness);
        vec3 pF = fresnelSchlick(max(dot(Hp, V), 0.0), F0);

        vec3 pNumerator = pNDF * pG * pF;
        float pDenom = 4.0 * max(dot(N, V), 0.0) * max(dot(N, Lp), 0.0) + 1e-4;
        vec3 pSpecular = pNumerator / pDenom;

        vec3 pKd = (vec3(1.0) - pF) * (1.0 - metallic);
        float pNdotL = max(dot(N, Lp), 0.0);

        color += (pKd * albedo / PI + pSpecular) * pRadiance * pNdotL;
    }
#endif

#ifdef HAS_ENV_MAP
    {
        // Fresnel-Schlick approximation (Schlick 1994, "An Inexpensive BRDF Model for
        // Physically-based Rendering"). Full IBL (irradiance/prefiltered env/BRDF LUT) deferred.
        vec3 R = reflect(-V, N);
        vec3 envColor = texture(uEnvMap, R).rgb;
        vec3 Fenv = fresnelSchlick(clamp(dot(N, V), 0.0, 1.0), F0);
        color = mix(color, envColor, Fenv);
    }
#endif

    color += material.emissive.rgb;

    fragColor = vec4(color, material.baseColor_alpha.a);
}
