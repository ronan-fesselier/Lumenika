#pragma once

/**
 * \file DirectionalLight.h
 * \brief Declares the directional light descriptor and its GPU upload layout.
 */

#include "lumenika/gfx/Pad.h"
#include "lumenika/math/Vec3.h"

#include <cstddef>

namespace lmnk::scene
{
    /**
     * \brief Directional light descriptor storing color and intensity with GPU upload support.
     */
    struct DirectionalLight
    {
        float direction[3] = { 0.0f, -1.0f, 0.0f }; ///< World-space light direction
        float color[3] = { 1.0f, 1.0f, 1.0f };      ///< Directional light color
        float intensity = 1.0f;                     ///< Scalar intensity multiplier

        /**
         * \brief std140-compatible directional light payload uploaded to the directional light uniform buffer.
         */
        struct GpuData
        {
            float direction[3];      // normalized world direction
            gfx::Pad<4> pad0;        // std140 pads vec3 to 16 bytes
            float colorIntensity[4]; // rgb = color, w = intensity
        };

        static_assert(offsetof(GpuData, direction) == 0);
        static_assert(offsetof(GpuData, colorIntensity) == 16);
        static_assert(sizeof(GpuData) == 32);

        /**
         * \brief Packs the light into its GPU payload representation.
         */
        [[nodiscard]] GpuData toGpuData() const noexcept { return toGpuData(direction, color, intensity); }

        /**
         * \brief Packs directional light parameters into their GPU payload representation.
         *
         * The direction vector is normalized internally.
         * \param direction World-space light direction.
         * \param color Light color.
         * \param intensity Scalar intensity multiplier.
         */
        [[nodiscard]] static GpuData toGpuData(const float direction[3], const float color[3], float intensity) noexcept
        {
            const auto normalized = math::vec3normalize(direction);

            GpuData d{};
            d.direction[0] = normalized[0];
            d.direction[1] = normalized[1];
            d.direction[2] = normalized[2];
            d.colorIntensity[0] = color[0];
            d.colorIntensity[1] = color[1];
            d.colorIntensity[2] = color[2];
            d.colorIntensity[3] = intensity;
            return d;
        }

        /**
         * \brief Packs directional light parameters into their GPU payload representation.
         *
         * The direction vector is normalized internally.
         * \param direction World-space light direction.
         * \param color Light color.
         * \param intensity Scalar intensity multiplier.
         */
        [[nodiscard]] static GpuData toGpuData(
            const math::Vec3& direction, const math::Vec3& color, float intensity) noexcept
        {
            return toGpuData(direction.data(), color.data(), intensity);
        }
    };
} // namespace lmnk::scene
