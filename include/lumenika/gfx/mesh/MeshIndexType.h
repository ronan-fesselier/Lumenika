#pragma once

/**
 * \file MeshIndexType.h
 * \brief Declares shared mesh-related public types.
 */

namespace lmnk::gfx
{
    /**
     * \brief Supported index buffer element formats for mesh data and mesh runtime upload.
     */
    enum class MeshIndexType
    {
        UInt16,
        UInt32
    };
} // namespace lmnk::gfx
