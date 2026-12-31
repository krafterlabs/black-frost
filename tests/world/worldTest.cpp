#include <doctest/doctest.h>
#include <world/world.h>

#include <vector>

namespace
{
    struct Speed
    {
        float Value = 0.0F;
    };

    TEST_CASE("WorldCreateGivesEachEntityItsOwnId")
    {
        bfrost::world::World world;

        const bfrost::world::EntityId first = world.Create();
        const bfrost::world::EntityId second = world.Create();

        CHECK(first.Index != second.Index);
    }

    TEST_CASE("WorldFindAfterAddReturnsTheComponent")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId empty = world.Create();
        const bfrost::world::EntityId jet = world.Create();

        world.Add<Speed>(jet, {5.0F});

        REQUIRE(world.Find<Speed>(jet) != nullptr);
        CHECK(world.Find<Speed>(jet)->Value == 5.0F);
        CHECK(world.Find<Speed>(empty) == nullptr);
    }

    TEST_CASE("WorldEachVisitsOnlyEntitiesWithBothComponents")
    {
        struct Mark
        {
        };

        bfrost::world::World world;
        const bfrost::world::EntityId both = world.Create();
        const bfrost::world::EntityId speedOnly = world.Create();
        world.Add<Speed>(both, {1.0F});
        world.Add<Mark>(both, {});
        world.Add<Speed>(speedOnly, {2.0F});
        float total = 0.0F;

        world.Each<Speed, Mark>([&total](bfrost::world::EntityId, Speed& speed, Mark&) { total += speed.Value; });

        CHECK(total == 1.0F);
    }

    TEST_CASE("WorldDefaultIdFindsNothing")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});

        const Speed* found = world.Find<Speed>(bfrost::world::EntityId{});

        CHECK(found == nullptr);
    }

    TEST_CASE("WorldAddAgainReplacesTheComponent")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {1.0F});

        world.Add<Speed>(jet, {2.0F});

        REQUIRE(world.Find<Speed>(jet) != nullptr);
        CHECK(world.Find<Speed>(jet)->Value == 2.0F);
    }

    TEST_CASE("WorldIdNeverCreatedFindsNothing")
    {
        bfrost::world::World world;
        world.Add<Speed>(world.Create(), {1.0F});

        const Speed* found = world.Find<Speed>(bfrost::world::EntityId{100, 1});

        CHECK(found == nullptr);
    }

    TEST_CASE("WorldEachWithoutEntitiesVisitsNothing")
    {
        bfrost::world::World world;
        int visits = 0;

        world.Each<Speed, Speed>([&visits](bfrost::world::EntityId, Speed&, Speed&) { ++visits; });

        CHECK(visits == 0);
    }

    TEST_CASE("WorldEachVisitsInTheOrderOfAdding")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId first = world.Create();
        const bfrost::world::EntityId second = world.Create();
        world.Add<Speed>(second, {2.0F});
        world.Add<Speed>(first, {1.0F});
        std::vector<float> seen;

        world.Each<Speed, Speed>([&seen](bfrost::world::EntityId, Speed& speed, Speed&)
                                 { seen.push_back(speed.Value); });

        CHECK(seen == std::vector<float>{2.0F, 1.0F});
    }

    TEST_CASE("WorldDestroyedIdFindsNothing")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});

        world.Destroy(jet);

        CHECK_FALSE(world.IsAlive(jet));
        CHECK(world.Find<Speed>(jet) == nullptr);
        CHECK(world.Size() == 0);
    }

    TEST_CASE("WorldReusedSlotDoesNotAnswerTheOldId")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});
        world.Destroy(jet);

        const bfrost::world::EntityId next = world.Create();
        world.Add<Speed>(next, {7.0F});

        CHECK(next.Index == jet.Index);
        CHECK(next != jet);
        CHECK(world.Find<Speed>(jet) == nullptr);
        CHECK_FALSE(world.IsAlive(jet));
    }

    TEST_CASE("WorldDestroyTwiceDestroysOnce")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});
        world.Destroy(jet);

        world.Destroy(jet);
        const bfrost::world::EntityId a = world.Create();
        const bfrost::world::EntityId b = world.Create();

        CHECK(a.Index != b.Index);
        CHECK(world.Size() == 2);
    }

    TEST_CASE("WorldRemoveTakesOnlyThatComponent")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});
        world.Add<int>(jet, 3);
        const bfrost::world::EntityId other = world.Create();
        world.Add<Speed>(other, {9.0F});

        world.Remove<Speed>(jet);

        CHECK(world.Find<Speed>(jet) == nullptr);
        CHECK(world.Find<int>(jet) != nullptr);
        REQUIRE(world.Find<Speed>(other) != nullptr);
        CHECK(world.Find<Speed>(other)->Value == 9.0F);
    }

    TEST_CASE("WorldDestroyLaterWaitsForApply")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});
        int visits = 0;

        world.Each<Speed>(
            [&world](bfrost::world::EntityId entity, Speed&)
            {
                world.DestroyLater(entity);
                world.DestroyLater(entity);
            });

        const bool isAliveBefore = world.IsAlive(jet);
        world.ApplyDeferred();
        world.Each<Speed>([&visits](bfrost::world::EntityId, Speed&) { ++visits; });

        CHECK(isAliveBefore);
        CHECK_FALSE(world.IsAlive(jet));
        CHECK(visits == 0);
    }

    TEST_CASE("WorldAddDuringEachKeepsReferencesAndSkipsTheNewOnes")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});
        int visits = 0;

        world.Each<Speed>(
            [&world, &visits](bfrost::world::EntityId, Speed& speed)
            {
                ++visits;
                for (int shot = 0; shot < 500; ++shot)
                {
                    world.Add<Speed>(world.Create(), {1.0F});
                }

                speed.Value = 6.0F;
            });

        CHECK(visits == 1);
        CHECK(world.Find<Speed>(jet)->Value == 6.0F);
        CHECK(world.Size() == 501);
    }

    TEST_CASE("WorldEachOverThreeComponentsVisitsOnlyFullMatches")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId jet = world.Create();
        world.Add<Speed>(jet, {5.0F});
        world.Add<int>(jet, 1);
        world.Add<char>(jet, 'a');
        const bfrost::world::EntityId part = world.Create();
        world.Add<Speed>(part, {1.0F});
        world.Add<int>(part, 2);
        int sum = 0;

        world.Each<Speed, int, char>([&sum](bfrost::world::EntityId, Speed&, int& number, char&) { sum += number; });

        CHECK(sum == 1);
    }

    TEST_CASE("WorldEachAliveVisitsOnlyLivingEntities")
    {
        bfrost::world::World world;
        const bfrost::world::EntityId kept = world.Create();
        world.Destroy(world.Create());
        std::vector<bfrost::world::EntityId> seen;

        world.EachAlive([&seen](bfrost::world::EntityId entity) { seen.push_back(entity); });

        CHECK(seen == std::vector<bfrost::world::EntityId>{kept});
    }
}  // namespace
