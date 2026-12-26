#pragma once

/**
 * \file Pad.h
 * \brief Declares a generic typed padding helper for explicitly-aligned GPU struct layouts.
 */

#include <cstddef>

namespace lmnk::gfx
{
    /**
     * \brief Explicit byte padding for GPU struct layouts requiring a specific alignment
     * (e.g. std140, std430, or any similar rule).
     * \tparam N Number of padding bytes.
     */
    template <std::size_t N>
    struct Pad
    {
        static_assert(N > 0, "Pad<0> is not supported. Guard padding computation before instantiating Pad<N>");
        std::byte _[N]{};
    };
} // namespace lmnk::gfx
