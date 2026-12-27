#pragma once

/**
 * \file RenderState.h
 * \brief Declares the GL-specific application of the backend-neutral gfx::RenderState.
 */

#include "lumenika/gfx/pipeline/RenderState.h"

#include <GlExport.h>

namespace lmnk::gl
{
    /**
     * \brief Applies a backend-neutral RenderState to the current OpenGL context.
     * \param state Render state to apply.
     */
    LUMENIKA_GL_API void applyRenderState(const gfx::RenderState& state);
} // namespace lmnk::gl
