#include <scene/world.h>

#include <doctest/doctest.h>

namespace {
    struct Speed {
    public:
        float Value = 0.0F;
    };

    TEST_CASE("WorldCreateGivesEachEntityItsOwnId") {
        // Arrange
        bfrost::scene::World world;

        // Act
        const bfrost::scene::EntityId first = world.Create();
        const bfrost::scene::EntityId second = world.Create();

        // Assert
        CHECK(first.Index != second.Index);
    }

    TEST_CASE("WorldFindAfterAddReturnsTheComponent") {
        // Arrange
        bfrost::scene::World world;
        const bfrost::scene::EntityId empty = world.Create();
        const bfrost::scene::EntityId jet = world.Create();

        // Act
        world.Add<Speed>(jet, {5.0F});

        // Assert
        REQUIRE(world.Find<Speed>(jet) != nullptr);
        CHECK(world.Find<Speed>(jet)->Value == 5.0F);
        CHECK(world.Find<Speed>(empty) == nullptr);
    }

    TEST_CASE("WorldEachVisitsOnlyEntitiesWithBothComponents") {
        // Arrange
        struct Mark {};

        bfrost::scene::World world;
        const bfrost::scene::EntityId both = world.Create();
        const bfrost::scene::EntityId speedOnly = world.Create();
        world.Add<Speed>(both, {1.0F});
        world.Add<Mark>(both, {});
        world.Add<Speed>(speedOnly, {2.0F});
        float total = 0.0F;

        // Act
        world.Each<Speed, Mark>([&total](bfrost::scene::EntityId, Speed& speed, Mark&) { total += speed.Value; });

        // Assert
        CHECK(total == 1.0F);
    }
}  // namespace
