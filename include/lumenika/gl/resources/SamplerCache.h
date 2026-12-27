#pragma once

/**
 * \file SamplerCache.h
 * \brief Declares the cache used to store Sampler instances.
 */

#include "lumenika/gfx/resources/ResourceCache.h"
#include "lumenika/gl/core/textures/Sampler.h"

#include <cstdio>
#include <utility>

namespace lmnk::gl
{
    /**
     * \brief Cache of sampler objects keyed by SamplerHandle.
     */
    class SamplerCache final : public gfx::ResourceCache<gfx::SamplerTag, Sampler>
    {
    public:
        /**
         * \brief Creates a sampler with default parameters and stores it in the cache.
         * \return A stable handle referencing the cached sampler, or an invalid handle on failure.
         */
        [[nodiscard]] gfx::SamplerHandle create()
        {
            Sampler sampler = Sampler::create();
            if (!sampler.isValid())
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: SamplerCache::create(): sampler creation failed\n");
                return {};
            }
            return add(std::move(sampler));
        }

        /**
         * \brief Creates a sampler with explicit parameters and stores it in the cache.
         * \param params Sampling parameters passed to Sampler::create().
         * \return A stable handle referencing the cached sampler, or an invalid handle on failure.
         */
        [[nodiscard]] gfx::SamplerHandle create(const Sampler::Params& params)
        {
            Sampler sampler = Sampler::create(params);
            if (!sampler.isValid())
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: SamplerCache::create(): sampler creation failed\n");
                return {};
            }
            return add(std::move(sampler));
        }
    };
} // namespace lmnk::gl
