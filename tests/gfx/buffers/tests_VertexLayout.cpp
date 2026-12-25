#include <doctest/doctest.h>

#include <lumenika/gfx/buffers/VertexLayout.h>

using namespace lmnk::gfx;

TEST_SUITE("VertexLayout")
{
    TEST_CASE("count returns the component count for each family")
    {
        CHECK(VertexLayout::count(VertexLayout::Type::Half) == 1);
        CHECK(VertexLayout::count(VertexLayout::Type::Float4) == 4);
        CHECK(VertexLayout::count(VertexLayout::Type::UInt) == 1);
        CHECK(VertexLayout::count(VertexLayout::Type::Int3) == 3);
        CHECK(VertexLayout::count(VertexLayout::Type::UShort2) == 2);
        CHECK(VertexLayout::count(VertexLayout::Type::Short4) == 4);
        CHECK(VertexLayout::count(VertexLayout::Type::UByte3) == 3);
        CHECK(VertexLayout::count(VertexLayout::Type::Byte4) == 4);
        CHECK(VertexLayout::count(VertexLayout::Type::UByte4Norm) == 4);
        CHECK(VertexLayout::count(VertexLayout::Type::Short2Norm) == 2);
    }

    TEST_CASE("size returns the byte size for each family")
    {
        CHECK(VertexLayout::size(VertexLayout::Type::Half) == 2);
        CHECK(VertexLayout::size(VertexLayout::Type::Float4) == 16);
        CHECK(VertexLayout::size(VertexLayout::Type::UInt) == 4);
        CHECK(VertexLayout::size(VertexLayout::Type::Int3) == 12);
        CHECK(VertexLayout::size(VertexLayout::Type::UShort4) == 8);
        CHECK(VertexLayout::size(VertexLayout::Type::UByte3) == 3);
        CHECK(VertexLayout::size(VertexLayout::Type::Byte4) == 4);
        CHECK(VertexLayout::size(VertexLayout::Type::UByte4Norm) == 4);
        CHECK(VertexLayout::size(VertexLayout::Type::Short2Norm) == 4);
    }

    TEST_CASE("isInteger distinguishes true integer formats from float and normalized formats")
    {
        CHECK_FALSE(VertexLayout::isInteger(VertexLayout::Type::Half));
        CHECK_FALSE(VertexLayout::isInteger(VertexLayout::Type::Float4));
        CHECK_FALSE(VertexLayout::isInteger(VertexLayout::Type::UByte4Norm));
        CHECK_FALSE(VertexLayout::isInteger(VertexLayout::Type::Short2Norm));

        CHECK(VertexLayout::isInteger(VertexLayout::Type::UInt));
        CHECK(VertexLayout::isInteger(VertexLayout::Type::Int3));
        CHECK(VertexLayout::isInteger(VertexLayout::Type::UByte4));
        CHECK(VertexLayout::isInteger(VertexLayout::Type::Byte4));
    }

    TEST_CASE("empty layout has no attributes and zero stride")
    {
        const VertexLayout layout;
        CHECK(layout.empty());
        CHECK(layout.stride() == 0);
        CHECK(layout.attributes().empty());
    }

    TEST_CASE("addAttribute assigns sequential locations and packs offsets by cumulative size")
    {
        VertexLayout layout;
        layout.addAttribute(VertexLayout::Type::Float3);
        layout.addAttribute(VertexLayout::Type::UByte4Norm);
        layout.addAttribute(VertexLayout::Type::Float2);

        REQUIRE(layout.attributes().size() == 3);

        const auto& attrs = layout.attributes();

        CHECK(attrs[0].location == 0);
        CHECK(attrs[0].type == VertexLayout::Type::Float3);
        CHECK(attrs[0].offset == 0);

        CHECK(attrs[1].location == 1);
        CHECK(attrs[1].type == VertexLayout::Type::UByte4Norm);
        CHECK(attrs[1].offset == 12);

        CHECK(attrs[2].location == 2);
        CHECK(attrs[2].type == VertexLayout::Type::Float2);
        CHECK(attrs[2].offset == 16);

        CHECK(layout.stride() == 24);
        CHECK_FALSE(layout.empty());
    }

    TEST_CASE("initializer_list constructor builds the same layout as repeated addAttribute calls")
    {
        const VertexLayout layout{ VertexLayout::Type::Float3, VertexLayout::Type::UByte4Norm };

        REQUIRE(layout.attributes().size() == 2);
        CHECK(layout.attributes()[0].offset == 0);
        CHECK(layout.attributes()[1].offset == 12);
        CHECK(layout.stride() == 16);
    }
}
