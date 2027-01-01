#version 450 core

in vec3 vNormalWS;
in vec3 vFragPosWS;

#if defined(HAS_DIFFUSE_MAP) || defined(HAS_NORMAL_MAP) || defined(HAS_SPECULAR_MAP)
    in vec2 vTexCoord;
#endif

#ifdef HAS_NORMAL_MAP
    in mat3 vTBN;
#endif

#ifdef HAS_DIRECTIONAL_SHADOW
    in vec4 vFragPosLS;
#endif

out vec4 fragColor;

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

#ifdef HAS_DIFFUSE_MAP
    layout(binding = 16) uniform sampler2D uDiffuseMap;
#endif

#ifdef HAS_NORMAL_MAP
    layout(binding = 17) uniform sampler2D uNormalMap;
#endif

#ifdef HAS_SPECULAR_MAP
    layout(binding = 18) uniform sampler2D uSpecularMap;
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
    vec4 specColor_shine;
} material;

void main()
{
#ifdef HAS_NORMAL_MAP
    vec3 normalSample = texture(uNormalMap, vTexCoord).rgb * 2.0 - 1.0;
    vec3 N = normalize(vTBN * normalSample);
    N = gl_FrontFacing ? N : -N;
#else
    vec3 N = normalize(gl_FrontFacing ? vNormalWS : -vNormalWS);
#endif

    vec3 L = normalize(-dirLight.direction.xyz);
    vec3 V = normalize(camera.position - vFragPosWS);
    vec3 H = normalize(L + V);

    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), material.specColor_shine.w) * step(0.0, diff);

    float shadow = 1.0;
#ifdef HAS_DIRECTIONAL_SHADOW
    shadow = (shadowMatrices.shadowInfo.z != 0) ? shadowFactor(vFragPosLS, N, L) : 1.0;
#endif

    vec3 ambientColor = ambient.colorIntensity.rgb * ambient.colorIntensity.a;
    vec3 lightColor = dirLight.colorIntensity.rgb * dirLight.colorIntensity.a;

#ifdef HAS_DIFFUSE_MAP
    vec3 diffuseColor = texture(uDiffuseMap, vTexCoord).rgb * material.baseColor_alpha.rgb;
#else
    vec3 diffuseColor = material.baseColor_alpha.rgb;
#endif
#ifdef HAS_SPECULAR_MAP
    vec3 specularColor = texture(uSpecularMap, vTexCoord).rgb * material.specColor_shine.rgb;
#else
    vec3 specularColor = material.specColor_shine.rgb;
#endif

    vec3 color = ambientColor * diffuseColor + shadow * diff * lightColor * diffuseColor +
                 shadow * spec * lightColor * specularColor;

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

        float dp = max(dot(N, Lp), 0.0);
        float sp = pow(max(dot(N, Hp), 0.0), material.specColor_shine.w) * step(0.0, dp);
        color += atten * lInt * lColor * (dp * diffuseColor + sp * specularColor);
    }
#endif

#ifdef HAS_ENV_MAP
    {
        // Fresnel-Schlick approximation (Schlick 1994, "An Inexpensive BRDF Model for
        // Physically-based Rendering")
        vec3 R = reflect(-V, N);
        vec3 envColor = texture(uEnvMap, R).rgb;

        vec3 F0 = clamp(specularColor, vec3(0.0), vec3(1.0));
        float cosTheta = clamp(dot(N, V), 0.0, 1.0);
        vec3 F = clamp(F0 + (vec3(1.0) - F0) * pow(1.0 - cosTheta, 5.0), vec3(0.0), vec3(1.0));

        color = mix(color, envColor, F);
    }
#endif

    fragColor = vec4(color, material.baseColor_alpha.a);
}
