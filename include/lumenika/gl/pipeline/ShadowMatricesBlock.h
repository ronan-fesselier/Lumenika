#pragma once

/**
 * \file ShadowMatricesBlock.h
 * \brief Declares the std140 CPU layout uploaded once per frame to the ShadowMatricesBlock UBO.
 */

#include "lumenika/gfx/pipeline/Bindings.h"

#include <cstddef>

namespace lmnk::gl
{
    /**
     * \brief Packed light-space matrices and active shadow counts, consumed by materials declaring
     *        HAS_DIRECTIONAL_SHADOW and/or HAS_PUNCTUAL_LIGHTS.
     *
     * \c shadowInfo packs: x = active spot shadow count, y = active point shadow count,
     * z = 1 if the directional shadow map is active, w unused.
     */
    struct alignas(16) ShadowMatricesBlockData
    {
        float dirLightSpace[16] = { 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f };

        float spotLightSpace[gfx::PipelineLimits::MAX_SPOT_SHADOWS][16] = {};

        int shadowInfo[4] = {};
    };

    static_assert(offsetof(ShadowMatricesBlockData, dirLightSpace) == 0);
    static_assert(offsetof(ShadowMatricesBlockData, spotLightSpace) == 64);
    static_assert(offsetof(ShadowMatricesBlockData, shadowInfo) == 320);
    static_assert(sizeof(ShadowMatricesBlockData) == 336);
} // namespace lmnk::gl
