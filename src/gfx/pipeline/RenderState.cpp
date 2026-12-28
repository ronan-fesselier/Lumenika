#include "lumenika/gfx/pipeline/RenderState.h"

namespace lmnk::gfx
{
    RenderState RenderState::opaque()
    {
        RenderState state;

        state.depthTest = true;
        state.depthWrite = true;
        state.depthFunc = DepthFunc::Less;

        state.blend = false;
        state.blendSrc = BlendFactor::SrcAlpha;
        state.blendDst = BlendFactor::OneMinusSrcAlpha;
        state.blendSrcAlpha = BlendFactor::SrcAlpha;
        state.blendDstAlpha = BlendFactor::OneMinusSrcAlpha;
        state.blendOp = BlendOp::Add;
        state.blendOpAlpha = BlendOp::Add;

        state.cullFace = true;
        state.cullMode = CullFace::Back;
        state.frontFace = FrontFace::CCW;

        state.colorWriteR = true;
        state.colorWriteG = true;
        state.colorWriteB = true;
        state.colorWriteA = true;

        state.polygonOffset = false;
        state.polygonOffsetFactor = 1.0f;
        state.polygonOffsetUnits = 1.0f;

        return state;
    }

    RenderState RenderState::transparent()
    {
        RenderState state;

        state.depthTest = true;
        state.depthWrite = false;
        state.depthFunc = DepthFunc::Less;

        state.blend = true;
        state.blendSrc = BlendFactor::SrcAlpha;
        state.blendDst = BlendFactor::OneMinusSrcAlpha;
        state.blendSrcAlpha = BlendFactor::SrcAlpha;
        state.blendDstAlpha = BlendFactor::OneMinusSrcAlpha;
        state.blendOp = BlendOp::Add;
        state.blendOpAlpha = BlendOp::Add;

        state.cullFace = false;
        state.cullMode = CullFace::Back;
        state.frontFace = FrontFace::CCW;

        state.colorWriteR = true;
        state.colorWriteG = true;
        state.colorWriteB = true;
        state.colorWriteA = true;

        state.polygonOffset = false;
        state.polygonOffsetFactor = 1.0f;
        state.polygonOffsetUnits = 1.0f;

        return state;
    }
} // namespace lmnk::gfx
