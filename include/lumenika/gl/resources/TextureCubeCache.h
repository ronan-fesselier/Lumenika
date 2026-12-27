#pragma once

/**
 * \file TextureCubeCache.h
 * \brief Declares the cache used to store cube map textures and upload them from face data.
 */

#include "lumenika/gfx/resources/ResourceCache.h"
#include "lumenika/gl/core/textures/TextureCube.h"

#include <cstdio>
#include <utility>

namespace lmnk::gl
{
    /**
     * \brief Cache of cube map textures keyed by TextureCubeHandle.
     */
    class TextureCubeCache final : public gfx::ResourceCache<gfx::TextureCubeTag, TextureCube>
    {
    public:
        /**
         * \brief Uploads six face images to the GPU and stores the resulting cube map.
         * \param faces Array of six face descriptions ordered as expected by TextureCube::fromMemory().
         * \param params Sampling and storage parameters used to create the cube map.
         * \return A stable handle referencing the cached cube map texture.
         *
         * This forwards to TextureCube::fromMemory(). Faces must be square, share identical dimensions,
         * and this upload path currently supports only TextureCube::InternalFormat::RGBA8.
         */
        [[nodiscard]] gfx::TextureCubeHandle upload(
            const TextureCube::FaceData faces[6], const TextureCube::Params& params)
        {
            TextureCube tex = TextureCube::fromMemory(faces, params);
            if (!tex.isValid())
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: TextureCubeCache::upload(): cube map creation failed\n");
                return {};
            }
            return add(std::move(tex));
        }
    };
} // namespace lmnk::gl
