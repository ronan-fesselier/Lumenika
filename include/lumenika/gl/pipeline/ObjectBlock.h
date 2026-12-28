#pragma once

/**
 * \file ObjectBlock.h
 * \brief Declares the per-draw std140 uniform block uploaded before each RenderCommand draw.
 */

namespace lmnk::gl
{
    /**
     * \brief std140-compatible per-draw payload holding the model and normal matrices.
     *
     * Bound at gfx::UboBindings::OBJECT_BLOCK. Unlike Material, which is shared state for every
     * draw using that material, ObjectBlock is uploaded once per RenderCommand so that two draws
     * sharing the same material never clobber each other's transform.
     */
    struct ObjectBlock
    {
        // clang-format off
        float model[16] = {
            1.f, 0.f, 0.f, 0.f,
            0.f, 1.f, 0.f, 0.f,
            0.f, 0.f, 1.f, 0.f,
            0.f, 0.f, 0.f, 1.f
        }; ///< Column-major model matrix

        float normalMatrix[16] = {
            1.f, 0.f, 0.f, 0.f,
            0.f, 1.f, 0.f, 0.f,
            0.f, 0.f, 1.f, 0.f,
            0.f, 0.f, 0.f, 1.f
        }; ///< Column-major normal matrix, upper-left 3x3 used (read as mat3(...) in GLSL)
        // clang-format on
    };
} // namespace lmnk::gl
