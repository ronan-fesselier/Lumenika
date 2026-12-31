#pragma once

/**
 * \file ToGl.h
 * \brief Internal helpers mapping backend-neutral gfx enums to their matching GL constants.
 */

#include "lumenika/gfx/buffers/VertexLayout.h"
#include "lumenika/gfx/pipeline/RenderMode.h"
#include "lumenika/gfx/pipeline/RenderState.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/core/GlTypes.h"

#include <cstdio>

namespace lmnk::gl
{
    namespace detail
    {
        inline GLenum renderModeToGl(gfx::RenderMode mode) noexcept
        {
            switch (mode)
            {
                case gfx::RenderMode::Points:
                    return POINTS;
                case gfx::RenderMode::Lines:
                    return LINES;
                case gfx::RenderMode::LineLoop:
                    return LINE_LOOP;
                case gfx::RenderMode::LineStrip:
                    return LINE_STRIP;
                case gfx::RenderMode::Triangles:
                    return TRIANGLES;
                case gfx::RenderMode::TriangleStrip:
                    return TRIANGLE_STRIP;
                case gfx::RenderMode::TriangleFan:
                    return TRIANGLE_FAN;
                case gfx::RenderMode::LinesAdjacency:
                    return LINES_ADJACENCY;
                case gfx::RenderMode::LineStripAdjacency:
                    return LINE_STRIP_ADJACENCY;
                case gfx::RenderMode::TrianglesAdjacency:
                    return TRIANGLES_ADJACENCY;
                case gfx::RenderMode::TriangleStripAdjacency:
                    return TRIANGLE_STRIP_ADJACENCY;
                case gfx::RenderMode::Patches:
                    return PATCHES;
            }

            std::fprintf(stderr, "[lumenika::gl] WARNING: renderModeToGl(): invalid RenderMode value\n");
            return TRIANGLES;
        }

        inline GLenum vertexAttribTypeToGl(gfx::VertexLayout::Type t) noexcept
        {
            switch (t)
            {
                case gfx::VertexLayout::Type::Float:
                case gfx::VertexLayout::Type::Float2:
                case gfx::VertexLayout::Type::Float3:
                case gfx::VertexLayout::Type::Float4:
                    return FLOAT;
                case gfx::VertexLayout::Type::Half:
                case gfx::VertexLayout::Type::Half2:
                case gfx::VertexLayout::Type::Half3:
                case gfx::VertexLayout::Type::Half4:
                    return HALF_FLOAT;
                case gfx::VertexLayout::Type::Int:
                case gfx::VertexLayout::Type::Int2:
                case gfx::VertexLayout::Type::Int3:
                case gfx::VertexLayout::Type::Int4:
                    return INT;
                case gfx::VertexLayout::Type::UInt:
                    return UNSIGNED_INT;
                case gfx::VertexLayout::Type::Short2:
                case gfx::VertexLayout::Type::Short4:
                case gfx::VertexLayout::Type::Short2Norm:
                case gfx::VertexLayout::Type::Short4Norm:
                    return SHORT;
                case gfx::VertexLayout::Type::UShort2:
                case gfx::VertexLayout::Type::UShort4:
                case gfx::VertexLayout::Type::UShort2Norm:
                case gfx::VertexLayout::Type::UShort4Norm:
                    return UNSIGNED_SHORT;
                case gfx::VertexLayout::Type::Byte4:
                case gfx::VertexLayout::Type::Byte4Norm:
                    return BYTE;
                case gfx::VertexLayout::Type::UByte2:
                case gfx::VertexLayout::Type::UByte3:
                case gfx::VertexLayout::Type::UByte4:
                case gfx::VertexLayout::Type::UByte2Norm:
                case gfx::VertexLayout::Type::UByte3Norm:
                case gfx::VertexLayout::Type::UByte4Norm:
                    return UNSIGNED_BYTE;
            }

            std::fprintf(stderr, "[lumenika::gl] WARNING: vertexAttribTypeToGl(): invalid gfx::VertexLayout::Type\n");
            return FLOAT;
        }

        inline GLenum depthFuncToGl(gfx::RenderState::DepthFunc value) noexcept
        {
            switch (value)
            {
                case gfx::RenderState::DepthFunc::Never:
                    return NEVER;
                case gfx::RenderState::DepthFunc::Less:
                    return LESS;
                case gfx::RenderState::DepthFunc::Equal:
                    return EQUAL;
                case gfx::RenderState::DepthFunc::LessOrEqual:
                    return LEQUAL;
                case gfx::RenderState::DepthFunc::Greater:
                    return GREATER;
                case gfx::RenderState::DepthFunc::NotEqual:
                    return NOTEQUAL;
                case gfx::RenderState::DepthFunc::GreaterOrEqual:
                    return GEQUAL;
                case gfx::RenderState::DepthFunc::Always:
                    return ALWAYS;
            }
            std::fprintf(stderr, "[lumenika::gl] WARNING: depthFuncToGl(): invalid DepthFunc value\n");
            return LESS;
        }

        inline GLenum blendFactorToGl(gfx::RenderState::BlendFactor value) noexcept
        {
            switch (value)
            {
                case gfx::RenderState::BlendFactor::Zero:
                    return ZERO;
                case gfx::RenderState::BlendFactor::One:
                    return ONE;
                case gfx::RenderState::BlendFactor::SrcColor:
                    return SRC_COLOR;
                case gfx::RenderState::BlendFactor::OneMinusSrcColor:
                    return ONE_MINUS_SRC_COLOR;
                case gfx::RenderState::BlendFactor::DstColor:
                    return DST_COLOR;
                case gfx::RenderState::BlendFactor::OneMinusDstColor:
                    return ONE_MINUS_DST_COLOR;
                case gfx::RenderState::BlendFactor::SrcAlpha:
                    return SRC_ALPHA;
                case gfx::RenderState::BlendFactor::OneMinusSrcAlpha:
                    return ONE_MINUS_SRC_ALPHA;
                case gfx::RenderState::BlendFactor::DstAlpha:
                    return DST_ALPHA;
                case gfx::RenderState::BlendFactor::OneMinusDstAlpha:
                    return ONE_MINUS_DST_ALPHA;
                case gfx::RenderState::BlendFactor::ConstantColor:
                    return CONSTANT_COLOR;
                case gfx::RenderState::BlendFactor::OneMinusConstantColor:
                    return ONE_MINUS_CONSTANT_COLOR;
                case gfx::RenderState::BlendFactor::ConstantAlpha:
                    return CONSTANT_ALPHA;
                case gfx::RenderState::BlendFactor::OneMinusConstantAlpha:
                    return ONE_MINUS_CONSTANT_ALPHA;
            }
            std::fprintf(stderr, "[lumenika::gl] WARNING: blendFactorToGl(): invalid BlendFactor value\n");
            return ONE;
        }

        inline GLenum blendOpToGl(gfx::RenderState::BlendOp value) noexcept
        {
            switch (value)
            {
                case gfx::RenderState::BlendOp::Add:
                    return FUNC_ADD;
                case gfx::RenderState::BlendOp::Subtract:
                    return FUNC_SUBTRACT;
                case gfx::RenderState::BlendOp::ReverseSubtract:
                    return FUNC_REVERSE_SUBTRACT;
                case gfx::RenderState::BlendOp::Min:
                    return MIN;
                case gfx::RenderState::BlendOp::Max:
                    return MAX;
            }
            std::fprintf(stderr, "[lumenika::gl] WARNING: blendOpToGl(): invalid BlendOp value\n");
            return FUNC_ADD;
        }

        inline GLenum cullFaceToGl(gfx::RenderState::CullFace value) noexcept
        {
            switch (value)
            {
                case gfx::RenderState::CullFace::Front:
                    return FRONT;
                case gfx::RenderState::CullFace::Back:
                    return BACK;
                case gfx::RenderState::CullFace::FrontAndBack:
                    return FRONT_AND_BACK;
            }
            std::fprintf(stderr, "[lumenika::gl] WARNING: cullFaceToGl(): invalid CullFace value\n");
            return BACK;
        }

        inline GLenum frontFaceToGl(gfx::RenderState::FrontFace value) noexcept
        {
            switch (value)
            {
                case gfx::RenderState::FrontFace::CCW:
                    return CCW;
                case gfx::RenderState::FrontFace::CW:
                    return CW;
            }
            std::fprintf(stderr, "[lumenika::gl] WARNING: frontFaceToGl(): invalid FrontFace value\n");
            return CCW;
        }
    } // namespace detail
} // namespace lmnk::gl
