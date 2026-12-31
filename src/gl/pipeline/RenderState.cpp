#include "lumenika/gl/pipeline/RenderState.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "gl/core/ToGl.h"

namespace lmnk::gl
{
    void applyRenderState(const gfx::RenderState& state)
    {
        const auto& gl = Context::current().functions();

        // Depth testing
        if (state.depthTest)
        {
            gl.glEnable(DEPTH_TEST);
            gl.glDepthFunc(detail::depthFuncToGl(state.depthFunc));
        }
        else
        {
            gl.glDisable(DEPTH_TEST);
        }
        gl.glDepthMask(state.depthWrite);

        // Blending
        if (state.blend)
        {
            gl.glEnable(BLEND);
            gl.glBlendFuncSeparate(
                detail::blendFactorToGl(state.blendSrc),
                detail::blendFactorToGl(state.blendDst),
                detail::blendFactorToGl(state.blendSrcAlpha),
                detail::blendFactorToGl(state.blendDstAlpha));
            gl.glBlendEquationSeparate(detail::blendOpToGl(state.blendOp), detail::blendOpToGl(state.blendOpAlpha));
        }
        else
        {
            gl.glDisable(BLEND);
        }

        // Face culling
        if (state.cullFace)
        {
            gl.glEnable(CULL_FACE);
            gl.glCullFace(detail::cullFaceToGl(state.cullMode));
        }
        else
        {
            gl.glDisable(CULL_FACE);
        }
        gl.glFrontFace(detail::frontFaceToGl(state.frontFace));

        // Color write mask
        gl.glColorMask(state.colorWriteR, state.colorWriteG, state.colorWriteB, state.colorWriteA);

        // Polygon offset (for shadow maps)
        if (state.polygonOffset)
        {
            gl.glEnable(POLYGON_OFFSET_FILL);
            gl.glPolygonOffset(state.polygonOffsetFactor, state.polygonOffsetUnits);
        }
        else
        {
            gl.glDisable(POLYGON_OFFSET_FILL);
        }
    }
} // namespace lmnk::gl
