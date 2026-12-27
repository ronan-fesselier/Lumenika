#pragma once

/**
 * \file MaterialCache.h
 * \brief Declares the cache used to store runtime Material instances.
 */

#include "lumenika/gfx/resources/ResourceCache.h"
#include "lumenika/gl/material/Material.h"

#include <cstdio>

namespace lmnk::gl
{
    /**
     * \brief Cache of materials keyed by MaterialHandle.
     */
    class MaterialCache final : public gfx::ResourceCache<gfx::MaterialTag, Material>
    {
    public:
        /**
         * \brief Creates a material and stores it in the cache.
         * \param shader Shader handle used by the material.
         * \param state Render state applied when binding the material.
         * \return A stable handle referencing the cached material, or an invalid handle when shader is invalid.
         */
        [[nodiscard]] gfx::MaterialHandle create(gfx::ShaderHandle shader, gfx::RenderState state)
        {
            if (!shader.isValid())
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: MaterialCache::create(): shader handle is invalid\n");
                return {};
            }
            return add(Material::create(shader, state));
        }
    };
} // namespace lmnk::gl
