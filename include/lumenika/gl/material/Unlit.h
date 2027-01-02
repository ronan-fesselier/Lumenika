#pragma once

/**
 * \file Unlit.h
 * \brief Declares an unlit constant-color material descriptor and helpers to build runtime Material instances.
 */

#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gfx/shaders/Uniforms.h"

#include <GlExport.h>

#include <cstddef>

namespace lmnk::gl
{
    class ShaderCache;
    class MaterialCache;
    class Material;

    /**
     * \brief Describes the parameters of an unlit constant-color material.
     */
    struct UnlitMaterial
    {
        /**
         * \brief std140-compatible payload uploaded to MaterialBlock.
         */
        struct Block
        {
            float baseColorAlpha[4] = { 1.f, 1.f, 1.f, 1.f }; ///< rgb = base color, a = alpha
        };

        gfx::UniformVec3 color = { 1.f, 1.f, 1.f };
        float alpha = 1.f;
        gfx::Texture2DHandle diffuseMap = {};

        /**
         * \brief Builds a runtime Material from the descriptor.
         */
        [[nodiscard]] LUMENIKA_GL_API gfx::MaterialHandle build(ShaderCache& shaders, MaterialCache& materials) const;

        /**
         * \brief Applies the descriptor values to an existing runtime Material.
         */
        LUMENIKA_GL_API void apply(Material& mat) const;
    };

    static_assert(offsetof(UnlitMaterial::Block, baseColorAlpha) == 0);
    static_assert(sizeof(UnlitMaterial::Block) == 16);
} // namespace lmnk::gl
