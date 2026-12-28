#pragma once

/**
 * \file RenderMode.h
 * \brief Declares the primitive topology modes used for draw calls.
 */

namespace lmnk::gfx
{
    /**
     * \brief Primitive topology modes used for draw calls.
     */
    enum class RenderMode : unsigned int
    {
        Points = 0,
        Lines,
        LineLoop,
        LineStrip,
        Triangles,
        TriangleStrip,
        TriangleFan,
        LinesAdjacency,
        LineStripAdjacency,
        TrianglesAdjacency,
        TriangleStripAdjacency,
        Patches
    };
} // namespace lmnk::gfx
