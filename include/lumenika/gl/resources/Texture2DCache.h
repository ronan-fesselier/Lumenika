#pragma once

/**
 * \file Texture2DCache.h
 * \brief Declares the cache used to store 2D textures and upload them from pixel data.
 */

#include "lumenika/gfx/resources/ResourceCache.h"
#include "lumenika/gl/core/textures/Texture2D.h"

#include <cstdio>
#include <utility>

namespace lmnk::gl
{
    /**
     * \brief Cache of 2D textures keyed by Texture2DHandle.
     */
    class Texture2DCache final : public gfx::ResourceCache<gfx::Texture2DTag, Texture2D>
    {
    public:
        /**
         * \brief Uploads pixel data to the GPU and stores the resulting 2D texture.
         * \param pixels Source pixel data, expected as 8-bit RGBA.
         * \param width Texture width in pixels.
         * \param height Texture height in pixels.
         * \param params Sampling and storage parameters used to create the texture.
         * \return A stable handle referencing the cached texture.
         *
         * This forwards to Texture2D::fromMemory(). Uploads currently support only
         * Texture2D::InternalFormat::RGBA8 and Texture2D::InternalFormat::SRGB8_Alpha.
         */
        [[nodiscard]] gfx::Texture2DHandle upload(
            const unsigned char* pixels, int width, int height, const Texture2D::Params& params = {})
        {
            Texture2D tex = Texture2D::fromMemory(pixels, width, height, params);
            if (!tex.isValid())
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: Texture2DCache::upload(): texture creation failed\n");
                return {};
            }
            return add(std::move(tex));
        }
    };
} // namespace lmnk::gl
