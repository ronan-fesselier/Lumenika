#include "lumenika/gl/material/BlinnPhong.h"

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

            const auto* vert = shaders::find("materials/blinn_phong.vert");
            const auto* frag = shaders::find("materials/blinn_phong.frag");
            if (!vert || !frag)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: BlinnPhongMaterial::build(): missing embedded shader resources\n");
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
                    "[lumenika::gl] WARNING: BlinnPhongMaterial::build(): failed to compile shader variant (key=%u)\n",
                    key);
                return {};
            }

            shaderVariantCache()[key] = handle;
            return handle;
        }
    } // namespace

    gfx::MaterialHandle BlinnPhongMaterial::build(RenderResources& resources) const
    {
        ShaderFeature features = ShaderFeature::None;
        if (diffuseMap.isValid())
        {
            features |= ShaderFeature::HasDiffuseMap;
        }
        if (normalMap.isValid())
        {
            features |= ShaderFeature::HasNormalMap;
        }
        if (specularMap.isValid())
        {
            features |= ShaderFeature::HasSpecularMap;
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
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: BlinnPhongMaterial::build(): failed to resolve created material\n");
            return {};
        }

        apply(*mat);
        return handle;
    }

    void BlinnPhongMaterial::apply(Material& mat) const
    {
        const float clampedAlpha = std::clamp(alpha, 0.0f, 1.0f);
        const float clampedShininess = std::max(shininess, 1.0f);

        mat.setRenderState((clampedAlpha < 1.0f) ? gfx::RenderState::transparent() : gfx::RenderState::opaque());

        BlinnPhongMaterial::Block block;
        block.baseColorAlpha[0] = diffuseColor[0];
        block.baseColorAlpha[1] = diffuseColor[1];
        block.baseColorAlpha[2] = diffuseColor[2];
        block.baseColorAlpha[3] = clampedAlpha;
        block.specColorShine[0] = specularColor[0];
        block.specColorShine[1] = specularColor[1];
        block.specColorShine[2] = specularColor[2];
        block.specColorShine[3] = clampedShininess;
        mat.setMaterialBlock(block);

        if (diffuseMap.isValid())
        {
            mat.setTexture("uDiffuseMap", diffuseMap);
        }
        if (normalMap.isValid())
        {
            mat.setTexture("uNormalMap", normalMap);
        }
        if (specularMap.isValid())
        {
            mat.setTexture("uSpecularMap", specularMap);
        }
    }
} // namespace lmnk::gl
