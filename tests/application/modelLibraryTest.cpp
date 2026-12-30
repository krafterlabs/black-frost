#include "../assets/meshPack.h"
#include "fakeRenderer.h"

#include <application/modelLibrary.h>

#include <doctest/doctest.h>

#include <array>

namespace
{
    using bfrost::application::ModelLibrary;

    struct Library
    {
    public:
        FakeScreen Screen;
        FakeRenderer Renderer{Screen};
        bfrost::assets::AssetPack Pack = bfrost::assets::AssetPack::LoadFromMemory(bfrost::testing::MeshPack());
        ModelLibrary Models{Renderer, Pack};
    };

    TEST_CASE("ModelLibraryFindTwiceUploadsOnce")
    {
        Library library;

        const bfrost::world::ModelId first = library.Models.Find("jet");
        const bfrost::world::ModelId second = library.Models.Find("jet");

        CHECK(first.Index != 0);
        CHECK(second.Index == first.Index);
        CHECK(library.Screen.Uploads == 1);
    }

    TEST_CASE("ModelLibraryAddUploadsTheShape")
    {
        Library library;
        const std::array<bfrost::Vec3, 3> corners{};
        const std::array<bfrost::Color, 3> tints{};

        const bfrost::world::ModelId added = library.Models.Add(corners, tints);

        CHECK(added.Index != 0);
        CHECK(library.Screen.Uploads == 1);
    }

    TEST_CASE("ModelLibraryAddEmptyOrUnevenShapeReturnsNothing")
    {
        Library library;
        const std::array<bfrost::Vec3, 3> corners{};
        const std::array<bfrost::Color, 2> tints{};

        const bfrost::world::ModelId empty = library.Models.Add({}, {});
        const bfrost::world::ModelId uneven = library.Models.Add(corners, tints);

        CHECK(empty.Index == 0);
        CHECK(uneven.Index == 0);
        CHECK(library.Screen.Uploads == 0);
    }

    TEST_CASE("ModelLibraryFindMissingNameReturnsNothing")
    {
        Library library;

        const bfrost::world::ModelId found = library.Models.Find("missing");

        CHECK(found.Index == 0);
        CHECK(library.Screen.Uploads == 0);
    }

}  // namespace
