#include <doctest/doctest.h>

#include <lumenika/gl/material/Pbr.h>

#include <cstddef>

using namespace lmnk::gl;

TEST_SUITE("PbrMaterial::Block")
{
    TEST_CASE("Size matches std140 expectation (48 bytes)")
    {
        CHECK(sizeof(PbrMaterial::Block) == 48);
    }

    TEST_CASE("Layout offsets and alignment match std140 expectations")
    {
        CHECK(alignof(PbrMaterial::Block) >= alignof(float));
        CHECK(offsetof(PbrMaterial::Block, baseColorAlpha) == 0);
        CHECK(offsetof(PbrMaterial::Block, metallicRoughnessAo) == 16);
        CHECK(offsetof(PbrMaterial::Block, emissive) == 32);
    }

    TEST_CASE("Default base color is white, alpha 1")
    {
        PbrMaterial::Block block;
        CHECK(block.baseColorAlpha[0] == doctest::Approx(1.f));
        CHECK(block.baseColorAlpha[1] == doctest::Approx(1.f));
        CHECK(block.baseColorAlpha[2] == doctest::Approx(1.f));
        CHECK(block.baseColorAlpha[3] == doctest::Approx(1.f));
    }

    TEST_CASE("Default metallic-roughness-ao is dielectric, mid roughness, full ao")
    {
        PbrMaterial::Block block;
        CHECK(block.metallicRoughnessAo[0] == doctest::Approx(0.f));
        CHECK(block.metallicRoughnessAo[1] == doctest::Approx(0.5f));
        CHECK(block.metallicRoughnessAo[2] == doctest::Approx(1.f));
    }

    TEST_CASE("Default emissive is black")
    {
        PbrMaterial::Block block;
        CHECK(block.emissive[0] == doctest::Approx(0.f));
        CHECK(block.emissive[1] == doctest::Approx(0.f));
        CHECK(block.emissive[2] == doctest::Approx(0.f));
    }
}
