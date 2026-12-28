#pragma once

/**
 * \file RenderState.h
 * \brief Declares the fixed-function render state description applied before draw calls.
 */

#include <GfxExport.h>

namespace lmnk::gfx
{
    /**
     * \brief Aggregates the fixed-function render state used for a draw or pass.
     */
    struct RenderState
    {
        /**
         * \brief Supported depth comparison functions.
         */
        enum class DepthFunc
        {
            Never = 0,
            Less,
            Equal,
            LessOrEqual,
            Greater,
            NotEqual,
            GreaterOrEqual,
            Always
        };

        /**
         * \brief Supported source and destination blend factors.
         */
        enum class BlendFactor
        {
            Zero = 0,
            One,
            SrcColor,
            OneMinusSrcColor,
            DstColor,
            OneMinusDstColor,
            SrcAlpha,
            OneMinusSrcAlpha,
            DstAlpha,
            OneMinusDstAlpha,
            ConstantColor,
            OneMinusConstantColor,
            ConstantAlpha,
            OneMinusConstantAlpha
        };

        /**
         * \brief Supported blend equations.
         */
        enum class BlendOp
        {
            Add = 0,
            Subtract,
            ReverseSubtract,
            Min,
            Max
        };

        /**
         * \brief Supported face culling modes.
         */
        enum class CullFace
        {
            Front = 0,
            Back,
            FrontAndBack
        };

        /**
         * \brief Winding order used to determine the front face.
         */
        enum class FrontFace
        {
            CCW = 0,
            CW
        };

        // Depth testing
        bool depthTest = true;
        bool depthWrite = true;
        DepthFunc depthFunc = DepthFunc::Less;

        // Blending
        bool blend = false;
        BlendFactor blendSrc = BlendFactor::SrcAlpha;
        BlendFactor blendDst = BlendFactor::OneMinusSrcAlpha;
        BlendFactor blendSrcAlpha = BlendFactor::SrcAlpha;
        BlendFactor blendDstAlpha = BlendFactor::OneMinusSrcAlpha;
        BlendOp blendOp = BlendOp::Add;
        BlendOp blendOpAlpha = BlendOp::Add;

        // Face culling
        bool cullFace = true;
        CullFace cullMode = CullFace::Back;
        FrontFace frontFace = FrontFace::CCW;

        // Color write mask
        bool colorWriteR = true;
        bool colorWriteG = true;
        bool colorWriteB = true;
        bool colorWriteA = true;

        // Polygon offset (for shadow maps)
        bool polygonOffset = false;
        float polygonOffsetFactor = 1.0f;
        float polygonOffsetUnits = 1.0f;

        bool operator==(const RenderState&) const = default;
        bool operator!=(const RenderState&) const = default;

        /**
         * \brief Returns the default opaque rendering preset.
         */
        static LUMENIKA_GFX_API RenderState opaque();

        /**
         * \brief Returns the default alpha-blended transparent rendering preset.
         */
        static LUMENIKA_GFX_API RenderState transparent();
    };
} // namespace lmnk::gfx
