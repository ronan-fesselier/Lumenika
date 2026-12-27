#include "lumenika/gl/pipeline/RenderState.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace
    {
        GLenum toGl(gfx::RenderState::DepthFunc value) noexcept
        {
            switch (value)
            {
                    // clang-format off
                    case gfx::RenderState::DepthFunc::Never:          return NEVER;
                    case gfx::RenderState::DepthFunc::Less:           return LESS;
                    case gfx::RenderState::DepthFunc::Equal:          return EQUAL;
                    case gfx::RenderState::DepthFunc::LessOrEqual:    return LEQUAL;
                    case gfx::RenderState::DepthFunc::Greater:        return GREATER;
                    case gfx::RenderState::DepthFunc::NotEqual:       return NOTEQUAL;
                    case gfx::RenderState::DepthFunc::GreaterOrEqual: return GEQUAL;
                    case gfx::RenderState::DepthFunc::Always:         return ALWAYS;
                    // clang-format on
            }
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: toGl(gfx::RenderState::DepthFunc): invalid DepthFunc value\n");
            return LESS;
        }

        GLenum toGl(gfx::RenderState::BlendFactor value) noexcept
        {
            switch (value)
            {
                    // clang-format off
                    case gfx::RenderState::BlendFactor::Zero:                  return ZERO;
                    case gfx::RenderState::BlendFactor::One:                   return ONE;
                    case gfx::RenderState::BlendFactor::SrcColor:              return SRC_COLOR;
                    case gfx::RenderState::BlendFactor::OneMinusSrcColor:      return ONE_MINUS_SRC_COLOR;
                    case gfx::RenderState::BlendFactor::DstColor:              return DST_COLOR;
                    case gfx::RenderState::BlendFactor::OneMinusDstColor:      return ONE_MINUS_DST_COLOR;
                    case gfx::RenderState::BlendFactor::SrcAlpha:              return SRC_ALPHA;
                    case gfx::RenderState::BlendFactor::OneMinusSrcAlpha:      return ONE_MINUS_SRC_ALPHA;
                    case gfx::RenderState::BlendFactor::DstAlpha:              return DST_ALPHA;
                    case gfx::RenderState::BlendFactor::OneMinusDstAlpha:      return ONE_MINUS_DST_ALPHA;
                    case gfx::RenderState::BlendFactor::ConstantColor:         return CONSTANT_COLOR;
                    case gfx::RenderState::BlendFactor::OneMinusConstantColor: return ONE_MINUS_CONSTANT_COLOR;
                    case gfx::RenderState::BlendFactor::ConstantAlpha:         return CONSTANT_ALPHA;
                    case gfx::RenderState::BlendFactor::OneMinusConstantAlpha: return ONE_MINUS_CONSTANT_ALPHA;
                    // clang-format on
            }
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: toGl(gfx::RenderState::BlendFactor): invalid BlendFactor value\n");
            return ONE;
        }

        GLenum toGl(gfx::RenderState::BlendOp value) noexcept
        {
            switch (value)
            {
                    // clang-format off
                    case gfx::RenderState::BlendOp::Add:             return FUNC_ADD;
                    case gfx::RenderState::BlendOp::Subtract:        return FUNC_SUBTRACT;
                    case gfx::RenderState::BlendOp::ReverseSubtract: return FUNC_REVERSE_SUBTRACT;
                    case gfx::RenderState::BlendOp::Min:             return MIN;
                    case gfx::RenderState::BlendOp::Max:             return MAX;
                    // clang-format on
            }
            std::fprintf(stderr, "[lumenika::gl] WARNING: toGl(gfx::RenderState::BlendOp): invalid BlendOp value\n");
            return FUNC_ADD;
        }

        GLenum toGl(gfx::RenderState::CullFace value) noexcept
        {
            switch (value)
            {
                    // clang-format off
                    case gfx::RenderState::CullFace::Front:        return FRONT;
                    case gfx::RenderState::CullFace::Back:         return BACK;
                    case gfx::RenderState::CullFace::FrontAndBack: return FRONT_AND_BACK;
                    // clang-format on
            }
            std::fprintf(stderr, "[lumenika::gl] WARNING: toGl(gfx::RenderState::CullFace): invalid CullFace value\n");
            return BACK;
        }

        GLenum toGl(gfx::RenderState::FrontFace value) noexcept
        {
            switch (value)
            {
                    // clang-format off
                    case gfx::RenderState::FrontFace::CCW: return CCW;
                    case gfx::RenderState::FrontFace::CW:  return CW;
                    // clang-format on
            }
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: toGl(gfx::RenderState::FrontFace): invalid FrontFace value\n");
            return CCW;
        }
    } // namespace

    void applyRenderState(const gfx::RenderState& state)
    {
        const auto& gl = Context::current().functions();

        // Depth testing
        if (state.depthTest)
        {
            gl.glEnable(DEPTH_TEST);
            gl.glDepthFunc(toGl(state.depthFunc));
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
                toGl(state.blendSrc), toGl(state.blendDst), toGl(state.blendSrcAlpha), toGl(state.blendDstAlpha));
            gl.glBlendEquationSeparate(toGl(state.blendOp), toGl(state.blendOpAlpha));
        }
        else
        {
            gl.glDisable(BLEND);
        }

        // Face culling
        if (state.cullFace)
        {
            gl.glEnable(CULL_FACE);
            gl.glCullFace(toGl(state.cullMode));
        }
        else
        {
            gl.glDisable(CULL_FACE);
        }
        gl.glFrontFace(toGl(state.frontFace));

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
