#pragma once

/**
 * \file PunctualLight.h
 * \brief Declares shared punctual light GPU payload types used by point/spot light descriptors.
 */

#include "lumenika/gfx/Pad.h"

#include <cstddef>

namespace lmnk::scene
{
    /**
     * \brief Shared punctual light contract for packed GPU payloads.
     */
    struct PunctualLight
    {
        static constexpr int MAX_LIGHTS = 64; ///< Maximum number of lights packed into one GpuBlock.

        /**
         * \brief Encodes the punctual light kind packed into \c GpuData::type.
         */
        enum class Type : int
        {
            Point = 0,
            Spot
        };

        /**
         * \brief std430-friendly packed punctual light payload.
         */
        struct GpuData
        {
            float position[4];       // xyz = world pos, w = radius
            float direction[3];      // normalized direction (spot) or unused (point)
            int type;                // Light kind: 0=point, 1=spot (see PunctualLight::Type)
            float colorIntensity[4]; // rgb = color    , w = intensity
            float
                params[4]; // x = cos(inner) for spot / 1 for point
                           // y = cos(outer) for spot / 1 for point
                           // z = shadow far plane for both kinds
                           // w = shadow near plane for both kinds, used as the cube map projection near plane for point
        };

        static_assert(offsetof(GpuData, position) == 0);
        static_assert(offsetof(GpuData, direction) == 16);
        static_assert(offsetof(GpuData, type) == 28);
        static_assert(offsetof(GpuData, colorIntensity) == 32);
        static_assert(offsetof(GpuData, params) == 48);
        static_assert(sizeof(GpuData) == 64);

        /**
         * \brief std430-friendly array block of packed punctual lights.
         */
        struct GpuBlock
        {
            int count = 0;                   ///< Number of active lights in the block.
            gfx::Pad<12> pad0;               ///< std140/std430 pad count to 16 bytes before the lights array.
            GpuData lights[MAX_LIGHTS] = {}; ///< Packed light payloads.
        };

        static_assert(offsetof(GpuBlock, count) == 0);
        static_assert(offsetof(GpuBlock, lights) == 16);
        static_assert(sizeof(GpuBlock) == 16 + MAX_LIGHTS * sizeof(GpuData));

        /**
         * \brief Returns the punctual light kind encoded in a packed GPU payload.
         * \param data Packed light payload to inspect.
         * \return The light kind stored in \c data.type.
         */
        [[nodiscard]] static Type typeOf(const GpuData& data) noexcept { return static_cast<Type>(data.type); }
    };
} // namespace lmnk::scene
