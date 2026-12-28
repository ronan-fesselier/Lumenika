#include <doctest/doctest.h>

#include <lumenika/gfx/pipeline/RenderQueue.h>

using namespace lmnk::gfx;

namespace
{
    RenderCommand makeCommand(std::uint64_t meshId, std::uint64_t materialId)
    {
        RenderCommand cmd;
        cmd.mesh = MeshHandle{ meshId };
        cmd.material = MaterialHandle{ materialId };
        return cmd;
    }
} // namespace

TEST_SUITE("RenderQueue")
{
    TEST_CASE("Default queue is empty")
    {
        RenderQueue queue;
        CHECK(queue.empty());
        CHECK(queue.size() == 0);
    }

    TEST_CASE("submit appends commands in order")
    {
        RenderQueue queue;
        queue.submit(makeCommand(1, 1));
        queue.submit(makeCommand(2, 1));

        CHECK(queue.size() == 2);
        CHECK(queue.commands()[0].mesh.id == 1);
        CHECK(queue.commands()[1].mesh.id == 2);
    }

    TEST_CASE("clear removes all commands")
    {
        RenderQueue queue;
        queue.submit(makeCommand(1, 1));
        queue.clear();

        CHECK(queue.empty());
        CHECK(queue.size() == 0);
    }

    TEST_CASE("sort groups commands by material id first")
    {
        RenderQueue queue;
        queue.submit(makeCommand(1, 2)); // material 2
        queue.submit(makeCommand(2, 1)); // material 1
        queue.submit(makeCommand(3, 2)); // material 2

        queue.sort();

        const auto& commands = queue.commands();
        REQUIRE(commands.size() == 3);
        CHECK(commands[0].material.id == 1);
        CHECK(commands[1].material.id == 2);
        CHECK(commands[2].material.id == 2);
    }

    TEST_CASE("sort orders by mesh id within the same material")
    {
        RenderQueue queue;
        queue.submit(makeCommand(3, 1));
        queue.submit(makeCommand(1, 1));
        queue.submit(makeCommand(2, 1));

        queue.sort();

        const auto& commands = queue.commands();
        REQUIRE(commands.size() == 3);
        CHECK(commands[0].mesh.id == 1);
        CHECK(commands[1].mesh.id == 2);
        CHECK(commands[2].mesh.id == 3);
    }

    TEST_CASE("sort is stable for equal material and mesh ids")
    {
        RenderQueue queue;
        RenderCommand first = makeCommand(1, 1);
        first.transform.val[0] = 1.0f;
        RenderCommand second = makeCommand(1, 1);
        second.transform.val[0] = 2.0f;

        queue.submit(first);
        queue.submit(second);
        queue.sort();

        const auto& commands = queue.commands();
        REQUIRE(commands.size() == 2);
        CHECK(commands[0].transform.val[0] == doctest::Approx(1.0f));
        CHECK(commands[1].transform.val[0] == doctest::Approx(2.0f));
    }
}
