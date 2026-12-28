#pragma once

/**
 * \file RenderCommand.h
 * \brief Declares the backend-neutral description of one draw submission.
 */

#include "lumenika/gfx/pipeline/RenderMode.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/math/Mat4.h"

namespace lmnk::gfx
{
    /**
     * \brief Backend-neutral description of one mesh draw, resolved against caches at submit time.
     *
     * RenderCommand carries opaque handles only, never resolved pointers, so a RenderQueue stays
     * independent of any concrete backend (GL, Vulkan, ...) and of cache lifetime.
     */
    struct RenderCommand
    {
        MeshHandle mesh;                         ///< Mesh to draw
        MaterialHandle material;                 ///< Material bound before the draw
        math::Mat4 transform;                    ///< World-space model transform
        RenderMode mode = RenderMode::Triangles; ///< Primitive topology
    };
} // namespace lmnk::gfx
