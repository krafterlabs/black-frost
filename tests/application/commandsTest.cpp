#include <application/commands.h>

#include <doctest/doctest.h>

namespace
{
    using bfrost::Transform;
    using bfrost::Vec3;
    using bfrost::application::Commands;
    using bfrost::world::EntityId;
    using bfrost::world::Name;
    using bfrost::world::Parent;
    using bfrost::world::Shape;
    using bfrost::world::World;

    struct Scene
    {
        World Entities;
        EntityId Box = Entities.Create();
        Commands History;

        Scene()
        {
            Entities.Add<Transform>(Box, {});
        }

        void Move(float x, bool isContinuing = false)
        {
            History.Post({Box, Transform{.Position = {x, 0.0F, 0.0F}}, isContinuing});
            History.Apply(Entities);
        }

        float Place()
        {
            return Entities.Find<Transform>(Box)->Position.x;
        }
    };

    TEST_CASE("CommandsChangeNothingBeforeTheyAreApplied")
    {
        Scene scene;

        scene.History.Post({scene.Box, Transform{.Position = Vec3{3.0F}}});

        CHECK(scene.Place() == 0.0F);
        CHECK_FALSE(scene.History.CanUndo());
    }

    TEST_CASE("CommandsForgetTheEditsOfAnEntityThatIsGone")
    {
        Scene scene;
        scene.Move(3.0F);
        scene.Move(4.0F);
        scene.History.Undo(scene.Entities);

        scene.History.Forget(scene.Box);

        CHECK_FALSE(scene.History.CanUndo());
        CHECK_FALSE(scene.History.CanRedo());
    }

    TEST_CASE("CommandsKeepOnlyAsManyEditsAsTheNewLimit")
    {
        Scene scene;
        scene.Move(1.0F);
        scene.Move(2.0F);
        scene.Move(3.0F);

        scene.History.Limit(1);
        scene.History.Undo(scene.Entities);

        CHECK(scene.Place() == 2.0F);
        CHECK_FALSE(scene.History.CanUndo());
    }

    TEST_CASE("CommandsUndoAndRedoAnEdit")
    {
        Scene scene;
        scene.Move(3.0F);

        scene.History.Undo(scene.Entities);
        const float undone = scene.Place();
        scene.History.Redo(scene.Entities);

        CHECK(undone == 0.0F);
        CHECK(scene.Place() == 3.0F);
    }

    TEST_CASE("CommandsUndoAWholeDragAtOnce")
    {
        Scene scene;
        scene.Move(1.0F);
        scene.Move(2.0F, true);
        scene.Move(3.0F, true);

        scene.History.Undo(scene.Entities);

        CHECK(scene.Place() == 0.0F);
        CHECK_FALSE(scene.History.CanUndo());
    }

    TEST_CASE("CommandsANewEditForgetsWhatWasUndone")
    {
        Scene scene;
        scene.Move(1.0F);
        scene.History.Undo(scene.Entities);

        scene.Move(5.0F);

        CHECK_FALSE(scene.History.CanRedo());
    }

    TEST_CASE("CommandsKeepOnlyTheNewestEditsPastTheDepth")
    {
        Scene scene;
        scene.History = Commands{2};
        scene.Move(1.0F);
        scene.Move(2.0F);
        scene.Move(3.0F);

        scene.History.Undo(scene.Entities);
        scene.History.Undo(scene.Entities);
        scene.History.Undo(scene.Entities);

        CHECK(scene.Place() == 1.0F);
    }

    TEST_CASE("CommandsNameAnEntityThatHadNoName")
    {
        Scene scene;
        scene.History.Post({scene.Box, Name{"Tower"}});
        scene.History.Apply(scene.Entities);
        const std::string named = scene.Entities.Find<Name>(scene.Box)->Text;

        scene.History.Undo(scene.Entities);

        CHECK(named == "Tower");
        CHECK(scene.Entities.Find<Name>(scene.Box)->Text.empty());
    }

    TEST_CASE("CommandsIgnoreAComponentTheEntityDoesNotHave")
    {
        Scene scene;

        scene.History.Post({scene.Box, Shape{.IsHidden = true}});
        scene.History.Apply(scene.Entities);

        CHECK(scene.Entities.Find<Shape>(scene.Box) == nullptr);
        CHECK_FALSE(scene.History.CanUndo());
    }

    TEST_CASE("CommandsUndoAndRedoAnAddedComponent")
    {
        Scene scene;
        scene.History.Post({.Entity = scene.Box, .Value = Shape{.IsHidden = true}, .IsAdding = true});
        scene.History.Apply(scene.Entities);
        const bool isAdded = scene.Entities.Find<Shape>(scene.Box) != nullptr;

        scene.History.Undo(scene.Entities);
        const bool isRemoved = scene.Entities.Find<Shape>(scene.Box) == nullptr;
        scene.History.Redo(scene.Entities);

        CHECK(isAdded);
        CHECK(isRemoved);
        REQUIRE(scene.Entities.Find<Shape>(scene.Box) != nullptr);
        CHECK(scene.Entities.Find<Shape>(scene.Box)->IsHidden);
    }

    TEST_CASE("CommandsAddingAComponentThatIsThereChangesNothing")
    {
        Scene scene;
        scene.Move(2.0F);
        scene.History = Commands{};

        scene.History.Post({.Entity = scene.Box, .Value = Transform{}, .IsAdding = true});
        scene.History.Apply(scene.Entities);

        CHECK(scene.Place() == 2.0F);
        CHECK_FALSE(scene.History.CanUndo());
    }

    TEST_CASE("CommandsIgnoreAStaleEntity")
    {
        Scene scene;
        scene.Move(1.0F);
        scene.Entities.Destroy(scene.Box);

        scene.History.Post({scene.Box, Name{"Ghost"}});
        scene.History.Apply(scene.Entities);
        scene.History.Undo(scene.Entities);

        CHECK_FALSE(scene.History.CanUndo());
        CHECK_FALSE(scene.History.CanRedo());
    }

    TEST_CASE("CommandsUndoAndRedoOfACreatedEntityRemoveItAndBringItBack")
    {
        Scene scene;
        const EntityId made = scene.Entities.Create();
        scene.Entities.Add<Name>(made, {"Crate"});
        scene.History.Created(scene.Entities, made);

        scene.History.Undo(scene.Entities);
        const bool isGone = !scene.Entities.IsAlive(made);
        scene.History.Redo(scene.Entities);
        const auto revived = scene.History.TakeRevived();

        CHECK(isGone);
        REQUIRE(revived.size() == 1);
        CHECK(revived[0].Old == made);
        CHECK(scene.Entities.Find<Name>(revived[0].New)->Text == "Crate");
    }

    TEST_CASE("CommandsUndoOfADeleteKeepsTheOlderEditsAndTheChildrensParent")
    {
        Scene scene;
        const EntityId child = scene.Entities.Create();
        scene.Entities.Add<Parent>(child, {scene.Box});
        scene.Move(5.0F);
        scene.History.Destroy(scene.Entities, scene.Box);

        scene.History.Undo(scene.Entities);
        const EntityId back = scene.History.TakeRevived().at(0).New;
        const float restored = scene.Entities.Find<Transform>(back)->Position.x;
        scene.History.Undo(scene.Entities);

        CHECK(restored == 5.0F);
        CHECK(scene.Entities.Find<Transform>(back)->Position.x == 0.0F);
        CHECK(scene.Entities.Find<Parent>(child)->Of == back);
    }

    TEST_CASE("CommandsDestroyAndCreatedOfAStaleEntityRecordNothing")
    {
        Scene scene;
        scene.Entities.Destroy(scene.Box);

        scene.History.Destroy(scene.Entities, scene.Box);
        scene.History.Created(scene.Entities, scene.Box);

        CHECK_FALSE(scene.History.CanUndo());
    }
}  // namespace
