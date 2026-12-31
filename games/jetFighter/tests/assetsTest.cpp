#include "view/kit.h"
#include "view/surfaces.h"

#include <doctest/doctest.h>

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    bool HasSource(std::string_view name)
    {
        const std::filesystem::path stem = std::filesystem::path(BFROST_GAME_FOLDER) / "assetsSrc" / name;
        return std::filesystem::exists(std::filesystem::path(stem).concat(".glb")) ||
               std::filesystem::exists(std::filesystem::path(stem).concat(".obj"));
    }

    TEST_CASE("AssetsEveryModelAskedForByNameHasASourceFile")
    {
        std::vector<std::string_view> names{"jet", "enemy", "ace", "missile-mica"};
        for (bfrost::usize at = 0; at < rimerun::PROP_COUNT; ++at)
        {
            names.push_back(rimerun::NameOf(static_cast<rimerun::Prop>(at)));
        }

        for (const rimerun::Surface& surface : rimerun::JetSurfaces())
        {
            names.push_back(surface.Model);
        }

        std::string missing;
        for (const std::string_view name : names)
        {
            if (!HasSource(name))
            {
                missing += std::string(name) + ' ';
            }
        }

        CHECK(missing == "");
    }
}  // namespace
