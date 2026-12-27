#include <doctest/doctest.h>

#include <lumenika/gfx/pipeline/RenderState.h>

using namespace lmnk::gfx;

TEST_SUITE("RenderState")
{
    TEST_CASE("Default state matches expected baseline")
    {
        const RenderState state{};

        CHECK(state.depthTest);
        CHECK(state.depthWrite);
        CHECK(state.depthFunc == RenderState::DepthFunc::Less);

        CHECK_FALSE(state.blend);
        CHECK(state.blendSrc == RenderState::BlendFactor::SrcAlpha);
        CHECK(state.blendDst == RenderState::BlendFactor::OneMinusSrcAlpha);
        CHECK(state.blendSrcAlpha == RenderState::BlendFactor::SrcAlpha);
        CHECK(state.blendDstAlpha == RenderState::BlendFactor::OneMinusSrcAlpha);
        CHECK(state.blendOp == RenderState::BlendOp::Add);
        CHECK(state.blendOpAlpha == RenderState::BlendOp::Add);

        CHECK(state.cullFace);
        CHECK(state.cullMode == RenderState::CullFace::Back);
        CHECK(state.frontFace == RenderState::FrontFace::CCW);

        CHECK(state.colorWriteR);
        CHECK(state.colorWriteG);
        CHECK(state.colorWriteB);
        CHECK(state.colorWriteA);

        CHECK_FALSE(state.polygonOffset);
        CHECK(state.polygonOffsetFactor == doctest::Approx(1.0f));
        CHECK(state.polygonOffsetUnits == doctest::Approx(1.0f));
    }

    TEST_CASE("Enum values are backend-neutral and start at zero")
    {
        CHECK(static_cast<unsigned int>(RenderState::DepthFunc::Never) == 0u);
        CHECK(static_cast<unsigned int>(RenderState::DepthFunc::Less) == 1u);
        CHECK(static_cast<unsigned int>(RenderState::BlendFactor::Zero) == 0u);
        CHECK(static_cast<unsigned int>(RenderState::BlendFactor::SrcAlpha) == 6u);
        CHECK(static_cast<unsigned int>(RenderState::BlendOp::Add) == 0u);
        CHECK(static_cast<unsigned int>(RenderState::CullFace::Back) == 1u);
        CHECK(static_cast<unsigned int>(RenderState::FrontFace::CCW) == 0u);
    }
}
