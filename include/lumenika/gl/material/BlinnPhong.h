#pragma once

/**
 * \file BlinnPhong.h
 * \brief Declares a Blinn-Phong material descriptor and helpers to build runtime Material instances.
 */

#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gfx/shaders/Uniforms.h"

#include <GlExport.h>

#include <cstddef>

namespace lmnk::gl
{
    struct RenderResources;
    class Material;

    /**
     * \brief Describes the parameters of a lit Blinn-Phong material.
     */
    struct BlinnPhongMaterial
    {
        /**
         * \brief std140-compatible payload uploaded to MaterialBlock.
         */
        struct Block
        {
            float baseColorAlpha[4] = { 1.f, 1.f, 1.f, 1.f };  ///< rgb = diffuse/base color, a = alpha
            float specColorShine[4] = { 1.f, 1.f, 1.f, 32.f }; ///< rgb = specular color    , w = shininess
        };

        gfx::UniformVec3 diffuseColor = { 1.f, 1.f, 1.f };
        gfx::UniformVec3 specularColor = { 1.f, 1.f, 1.f };

        float shininess = 32.f;
        float alpha = 1.f;

        gfx::Texture2DHandle diffuseMap = {};
        gfx::Texture2DHandle normalMap = {};
        gfx::Texture2DHandle specularMap = {};

        bool hasDirectionalShadow = false;
        bool hasPunctualLights = false;
        bool hasPunctualShadows = false;

        /// \note Requires FrameData::hasEnvMap = true and FrameData::envMap to be set.
        bool hasEnvMap = false;

        /**
         * \brief Builds a runtime Material from the descriptor.
         */
        [[nodiscard]] LUMENIKA_GL_API gfx::MaterialHandle build(RenderResources& resources) const;

        /**
         * \brief Applies the descriptor values to an existing runtime Material.
         */
        LUMENIKA_GL_API void apply(Material& mat) const;
    };

    static_assert(offsetof(BlinnPhongMaterial::Block, baseColorAlpha) == 0);
    static_assert(offsetof(BlinnPhongMaterial::Block, specColorShine) == 16);
    static_assert(sizeof(BlinnPhongMaterial::Block) == 32);
} // namespace lmnk::gl
