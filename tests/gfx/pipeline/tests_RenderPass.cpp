#include <doctest/doctest.h>

#include <lumenika/gfx/pipeline/passes/RenderPass.h>

using namespace lmnk::gfx;

namespace
{
    class FakePass final : public RenderPass
    {
    public:
        explicit FakePass(std::string name)
            : RenderPass{ std::move(name) }
        {}

        bool initialize(void*) override
        {
            ++initializeCount;
            return true;
        }

        void begin(void*) override { ++beginCount; }

        void execute(void*) override { ++executeCount; }

        void end(void*) override { ++endCount; }

        int initializeCount = 0;
        int beginCount = 0;
        int executeCount = 0;
        int endCount = 0;
    };
} // namespace

TEST_SUITE("RenderPass")
{
    TEST_CASE("Stores the name given at construction")
    {
        FakePass pass{ "Opaque" };
        CHECK(pass.name() == "Opaque");
    }

    TEST_CASE("Is enabled by default")
    {
        FakePass pass{ "Opaque" };
        CHECK(pass.isEnabled());
    }

    TEST_CASE("setEnabled toggles the enabled state")
    {
        FakePass pass{ "Opaque" };
        pass.setEnabled(false);
        CHECK_FALSE(pass.isEnabled());

        pass.setEnabled(true);
        CHECK(pass.isEnabled());
    }

    TEST_CASE("Virtual lifecycle methods dispatch through the base pointer")
    {
        FakePass pass{ "Opaque" };
        RenderPass& base = pass;

        CHECK(base.initialize(nullptr));
        base.begin(nullptr);
        base.execute(nullptr);
        base.end(nullptr);

        CHECK(pass.initializeCount == 1);
        CHECK(pass.beginCount == 1);
        CHECK(pass.executeCount == 1);
        CHECK(pass.endCount == 1);
    }
}
