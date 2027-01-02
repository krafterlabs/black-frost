#include "outline.h"
#include "parenting.h"
#include "sceneFile.h"

#include <doctest/doctest.h>
#include <glm/gtc/quaternion.hpp>

#include <string>
#include <vector>

namespace
{
    using bfrost::Transform;
    using bfrost::Vec3;
    using bfrost::editor::CanAdopt;
    using bfrost::editor::OutlineOf;
    using bfrost::editor::Parenting;
    using bfrost::editor::ReadScene;
    using bfrost::editor::SceneText;
    using bfrost::world::EntityId;
    using bfrost::world::Name;
    using bfrost::world::Parent;
    using bfrost::world::World;

    struct Family
    {
    public:
        Family()
        {
            Scene.Add<Name>(Top, {"Top"});
            Scene.Add<Transform>(Top, {.Position = {10.0F, 0.0F, 0.0F}});
            Scene.Add<Name>(Below, {"Below"});
            Scene.Add<Transform>(Below, {.Position = {12.0F, 0.0F, 0.0F}});
            Scene.Add<Parent>(Below, {Top});
        }

        Vec3 Place(EntityId entity)
        {
            return Scene.Find<Transform>(entity)->Position;
        }

        World Scene;
        EntityId Below = Scene.Create();
        EntityId Top = Scene.Create();
        Parenting Links;
    };

    TEST_CASE("AChildMovesTurnsAndGrowsWithItsParentAndComesBack")
    {
        Family family;
        family.Links.Follow(family.Scene);
        Transform& top = *family.Scene.Find<Transform>(family.Top);
        const Transform before = top;

        top.Rotation = glm::angleAxis(glm::radians(90.0F), Vec3{0.0F, 1.0F, 0.0F});
        top.Scale = Vec3{2.0F};
        family.Links.Follow(family.Scene);
        const Vec3 moved = family.Place(family.Below);
        top = before;
        family.Links.Follow(family.Scene);

        CHECK(static_cast<double>(moved.x) == doctest::Approx(static_cast<double>(10.0F)));
        CHECK(static_cast<double>(moved.z) == doctest::Approx(static_cast<double>(-4.0F)));
        CHECK(static_cast<double>(family.Place(family.Below).x) == doctest::Approx(static_cast<double>(12.0F)));
    }

    TEST_CASE("AChildMovedByItselfKeepsItsNewPlaceBesideTheParent")
    {
        Family family;
        family.Links.Follow(family.Scene);
        family.Scene.Find<Transform>(family.Below)->Position.x = 15.0F;
        family.Links.Follow(family.Scene);

        family.Scene.Find<Transform>(family.Top)->Position.x = 20.0F;
        family.Links.Follow(family.Scene);

        CHECK(static_cast<double>(family.Place(family.Below).x) == doctest::Approx(static_cast<double>(25.0F)));
        CHECK(family.Place(family.Top).x == 20.0F);
    }

    TEST_CASE("NothingIsAdoptedByItselfItsChildOrTheDead")
    {
        Family family;
        const EntityId gone = family.Scene.Create();
        family.Scene.Destroy(gone);

        CHECK_FALSE(CanAdopt(family.Scene, family.Top, family.Top));
        CHECK_FALSE(CanAdopt(family.Scene, family.Top, family.Below));
        CHECK_FALSE(CanAdopt(family.Scene, family.Top, gone));
        CHECK_FALSE(CanAdopt(family.Scene, gone, family.Top));
        CHECK(CanAdopt(family.Scene, family.Below, EntityId{}));
    }

    TEST_CASE("TheOutlinePutsAChildUnderItsParentAndASearchListsItAlone")
    {
        Family family;

        const auto rows = OutlineOf(family.Scene, "");
        const auto found = OutlineOf(family.Scene, "Below");

        REQUIRE(rows.size() == 1);
        REQUIRE(rows[0].Entries.size() == 2);
        CHECK(rows[0].Entries[0].Name == "Top");
        CHECK(rows[0].Entries[1].Name == "Below");
        CHECK(rows[0].Entries[1].Depth == 1);
        REQUIRE(found.size() == 1);
        CHECK(found[0].Entries[0].Depth == 0);
    }

    TEST_CASE("AParentInASceneTextMustExistAndNotLoop")
    {
        const std::string head = "[scene]\nversion = 1\nentities = 2\n";
        const auto scene = [&](const char* first, const char* second)
        {
            return ReadScene(head + "[entity1]\nkind = entity\n" + first + "[entity2]\nkind = entity\n" + second,
                             nullptr);
        };

        const auto good = scene("", "parent = 1\n");

        REQUIRE(good.Entities.size() == 2);
        CHECK(good.Entities[1].ParentAt == 0U);
        CHECK(SceneText(good.Entities, nullptr).find("parent = 1") != std::string::npos);
        CHECK_FALSE(scene("", "parent = 3\n").Problem.empty());
        CHECK_FALSE(scene("", "parent = 0\n").Problem.empty());
        CHECK_FALSE(scene("", "parent = 2\n").Problem.empty());
        CHECK_FALSE(scene("parent = 2\n", "parent = 1\n").Problem.empty());
        CHECK_FALSE(scene("parent = x\n", "").Problem.empty());
    }
}  // namespace
