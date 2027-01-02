#include "lumenika/gl/material/Pbr.h"

#include "lumenika/gl/material/Material.h"
#include "lumenika/gl/material/ShaderFeatures.h"
#include "lumenika/gl/pipeline/RenderResources.h"

#include <embedded_shaders.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <unordered_map>

namespace lmnk::gl
{
    namespace
    {
        std::unordered_map<std::uint32_t, gfx::ShaderHandle>& shaderVariantCache()
        {
            static std::unordered_map<std::uint32_t, gfx::ShaderHandle> cache;
            return cache;
        }

        std::string injectDefines(std::string_view src, const std::vector<std::string_view>& defines)
        {
            std::string out(src);
            if (defines.empty())
            {
                return out;
            }

            std::string block;
            for (std::string_view def : defines)
            {
                block += "#define ";
                block += def;
                block += '\n';
            }

            const std::size_t firstLineEnd = out.find('\n');
            if (firstLineEnd == std::string::npos)
            {
                return out;
            }
            out.insert(firstLineEnd + 1, block);
            return out;
        }

        gfx::ShaderHandle resolveShaderVariant(RenderResources& resources, ShaderFeature features)
        {
            const std::uint32_t key = static_cast<std::uint32_t>(features);
            if (auto it = shaderVariantCache().find(key);
                it != shaderVariantCache().end() && resources.shaders.contains(it->second))
            {
                return it->second;
            }

            const auto* vert = shaders::find("materials/pbr.vert");
            const auto* frag = shaders::find("materials/pbr.frag");
            if (!vert || !frag)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: PbrMaterial::build(): missing embedded shader resources\n");
                return {};
            }

            const auto defines = toDefines(features);
            const std::string vertSrc = injectDefines(vert->str(), defines);
            const std::string fragSrc = injectDefines(frag->str(), defines);

            const gfx::ShaderHandle handle = resources.shaders.compile(
                { { ShaderProgram::Stage::Vertex, vertSrc }, { ShaderProgram::Stage::Fragment, fragSrc } });
            if (!handle.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: PbrMaterial::build(): failed to compile shader variant (key=%u)\n",
                    key);
                return {};
            }

            shaderVariantCache()[key] = handle;
            return handle;
        }
    } // namespace

    gfx::MaterialHandle PbrMaterial::build(RenderResources& resources) const
    {
        ShaderFeature features = ShaderFeature::None;
        if (baseColorMap.isValid())
        {
            features |= ShaderFeature::HasBaseColorMap;
        }
        if (normalMap.isValid())
        {
            features |= ShaderFeature::HasNormalMap;
        }
        if (armMap.isValid())
        {
            features |= ShaderFeature::HasArmMap;
        }
        else if (metallicRoughnessMap.isValid())
        {
            features |= ShaderFeature::HasMetallicRoughnessMap;
        }
        if (hasDirectionalShadow)
        {
            features |= ShaderFeature::HasDirectionalShadow;
        }
        if (hasPunctualLights)
        {
            features |= ShaderFeature::HasPunctualLights;
        }
        if (hasPunctualShadows)
        {
            features |= ShaderFeature::HasPunctualShadows;
        }
        if (hasEnvMap)
        {
            features |= ShaderFeature::HasEnvMap;
        }

        const gfx::ShaderHandle shader = resolveShaderVariant(resources, features);
        if (!shader.isValid())
        {
            return {};
        }

        const float clampedAlpha = std::clamp(alpha, 0.0f, 1.0f);
        const gfx::RenderState state =
            (clampedAlpha < 1.0f) ? gfx::RenderState::transparent() : gfx::RenderState::opaque();

        const gfx::MaterialHandle handle = resources.materials.create(shader, state);
        Material* mat = resources.materials.get(handle);
        if (!mat)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: PbrMaterial::build(): failed to resolve created material\n");
            return {};
        }

        apply(*mat);
        return handle;
    }

    void PbrMaterial::apply(Material& mat) const
    {
        const float clampedAlpha = std::clamp(alpha, 0.0f, 1.0f);
        const float clampedMetallic = std::clamp(metallic, 0.0f, 1.0f);
        const float clampedRoughness = std::clamp(roughness, 0.045f, 1.0f);
        const float clampedAo = std::clamp(ao, 0.0f, 1.0f);

        mat.setRenderState((clampedAlpha < 1.0f) ? gfx::RenderState::transparent() : gfx::RenderState::opaque());

        PbrMaterial::Block block;
        block.baseColorAlpha[0] = baseColor[0];
        block.baseColorAlpha[1] = baseColor[1];
        block.baseColorAlpha[2] = baseColor[2];
        block.baseColorAlpha[3] = clampedAlpha;
        block.metallicRoughnessAo[0] = clampedMetallic;
        block.metallicRoughnessAo[1] = clampedRoughness;
        block.metallicRoughnessAo[2] = clampedAo;
        block.emissive[0] = emissive[0];
        block.emissive[1] = emissive[1];
        block.emissive[2] = emissive[2];
        mat.setMaterialBlock(block);

        if (baseColorMap.isValid())
        {
            mat.setTexture("uBaseColorMap", baseColorMap);
        }
        if (normalMap.isValid())
        {
            mat.setTexture("uNormalMap", normalMap);
        }
        if (armMap.isValid())
        {
            mat.setTexture("uArmMap", armMap);
        }
        else if (metallicRoughnessMap.isValid())
        {
            mat.setTexture("uMetallicRoughnessMap", metallicRoughnessMap);
        }
    }
} // namespace lmnk::gl
