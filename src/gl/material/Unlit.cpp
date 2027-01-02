#include "lumenika/gl/material/Unlit.h"

#include "lumenika/gl/material/Material.h"
#include "lumenika/gl/material/ShaderFeatures.h"
#include "lumenika/gl/resources/MaterialCache.h"
#include "lumenika/gl/resources/ShaderCache.h"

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

        gfx::ShaderHandle resolveShaderVariant(ShaderCache& shaders, ShaderFeature features)
        {
            const std::uint32_t key = static_cast<std::uint32_t>(features);
            if (auto it = shaderVariantCache().find(key);
                it != shaderVariantCache().end() && shaders.contains(it->second))
            {
                return it->second;
            }

            const auto* vert = shaders::find("materials/unlit.vert");
            const auto* frag = shaders::find("materials/unlit.frag");
            if (!vert || !frag)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: UnlitMaterial::build(): missing embedded shader resources\n");
                return {};
            }

            const auto defines = toDefines(features);
            const std::string vertSrc = injectDefines(vert->str(), defines);
            const std::string fragSrc = injectDefines(frag->str(), defines);

            const gfx::ShaderHandle handle = shaders.compile(
                { { ShaderProgram::Stage::Vertex, vertSrc }, { ShaderProgram::Stage::Fragment, fragSrc } });
            if (!handle.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UnlitMaterial::build(): failed to compile shader variant (key=%u)\n",
                    key);
                return {};
            }

            shaderVariantCache()[key] = handle;
            return handle;
        }
    } // namespace

    gfx::MaterialHandle UnlitMaterial::build(ShaderCache& shaders, MaterialCache& materials) const
    {
        ShaderFeature features = ShaderFeature::None;
        if (diffuseMap.isValid())
        {
            features |= ShaderFeature::HasDiffuseMap;
        }

        const gfx::ShaderHandle shader = resolveShaderVariant(shaders, features);
        if (!shader.isValid())
        {
            return {};
        }

        const float clampedAlpha = std::clamp(alpha, 0.0f, 1.0f);
        const gfx::RenderState state =
            (clampedAlpha < 1.0f) ? gfx::RenderState::transparent() : gfx::RenderState::opaque();

        const gfx::MaterialHandle handle = materials.create(shader, state);
        Material* mat = materials.get(handle);
        if (!mat)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: UnlitMaterial::build(): failed to resolve created material\n");
            return {};
        }

        apply(*mat);
        return handle;
    }

    void UnlitMaterial::apply(Material& mat) const
    {
        const float clampedAlpha = std::clamp(alpha, 0.0f, 1.0f);

        mat.setRenderState((clampedAlpha < 1.0f) ? gfx::RenderState::transparent() : gfx::RenderState::opaque());

        UnlitMaterial::Block block;
        block.baseColorAlpha[0] = color[0];
        block.baseColorAlpha[1] = color[1];
        block.baseColorAlpha[2] = color[2];
        block.baseColorAlpha[3] = clampedAlpha;
        mat.setMaterialBlock(block);

        if (diffuseMap.isValid())
        {
            mat.setTexture("uDiffuseMap", diffuseMap);
        }
    }
} // namespace lmnk::gl
