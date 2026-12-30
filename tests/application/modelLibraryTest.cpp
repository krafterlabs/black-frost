#include "../assets/meshPack.h"
#include "fakeRenderer.h"

#include <application/modelLibrary.h>

#include <doctest/doctest.h>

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

    TEST_CASE("ModelLibraryFindMissingNameReturnsNothing")
    {
        Library library;

        const bfrost::world::ModelId found = library.Models.Find("missing");

        CHECK(found.Index == 0);
        CHECK(library.Screen.Uploads == 0);
    }

}  // namespace
