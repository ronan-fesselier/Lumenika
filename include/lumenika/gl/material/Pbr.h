#pragma once

/**
 * \file Pbr.h
 * \brief Declares a metallic-roughness PBR material descriptor and helpers to build runtime Material instances.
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
     * \brief Describes the parameters of a metallic-roughness PBR material.
     */
    struct PbrMaterial
    {
        /**
         * \brief std140-compatible payload uploaded to MaterialBlock.
         */
        struct Block
        {
            float baseColorAlpha[4] = { 1.f, 1.f, 1.f, 1.f };       ///< rgb = albedo, a = alpha
            float metallicRoughnessAo[4] = { 0.f, 0.5f, 1.f, 0.f }; ///< x = metallic, y = roughness, z = ao
            float emissive[4] = { 0.f, 0.f, 0.f, 0.f };             ///< rgb = emissive color
        };

        gfx::UniformVec3 baseColor = { 1.f, 1.f, 1.f };
        float alpha = 1.f;

        float metallic = 0.f;
        float roughness = 0.5f;
        float ao = 1.f;

        gfx::UniformVec3 emissive = { 0.f, 0.f, 0.f };

        gfx::Texture2DHandle baseColorMap = {};
        gfx::Texture2DHandle normalMap = {};

        /// \note G channel = roughness, B channel = metallic (glTF metallic-roughness convention).
        ///       Ignored when armMap is valid.
        gfx::Texture2DHandle metallicRoughnessMap = {};

        /// \note R channel = ao, G channel = roughness, B channel = metallic (packed ARM
        ///       convention). Takes priority over metallicRoughnessMap when valid.
        gfx::Texture2DHandle armMap = {};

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

    static_assert(offsetof(PbrMaterial::Block, baseColorAlpha) == 0);
    static_assert(offsetof(PbrMaterial::Block, metallicRoughnessAo) == 16);
    static_assert(offsetof(PbrMaterial::Block, emissive) == 32);
    static_assert(sizeof(PbrMaterial::Block) == 48);
} // namespace lmnk::gl
