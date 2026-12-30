#include "tooling/package/settings.h"

#include <base/config/config.h>

#include <doctest/doctest.h>

namespace
{
    using bfrost::tooling::MergeSettings;

    constexpr std::string_view ENGINE = "; engine\n[window]\nwidth = 1280\nheight = 720\n\n[audio]\nvolume = 1.0\n";

    TEST_CASE("SettingsGameValueReplacesTheEngineValue")
    {
        const std::string_view game = "[window]\nwidth = 640\n[game]\nlives = 3\n";

        const std::optional<std::string> merged = MergeSettings(ENGINE, game);
        bfrost::Config settings;

        REQUIRE(settings.LoadText(merged.value_or("broken")));
        CHECK(settings.ReadU32("window", "width", 0) == 640);
        CHECK(settings.ReadU32("window", "height", 0) == 720);
        CHECK(settings.ReadU32("game", "lives", 0) == 3);
        CHECK(settings.ReadF32("audio", "volume", 0.0F) == 1.0F);
    }

    TEST_CASE("SettingsWithoutAGameFileKeepTheEngineValues")
    {
        const std::optional<std::string> merged = MergeSettings(ENGINE, "");
        bfrost::Config settings;

        REQUIRE(settings.LoadText(merged.value_or("broken")));
        CHECK(settings.ReadU32("window", "width", 0) == 1280);
    }

    TEST_CASE("SettingsBrokenLineIsRefused")
    {
        const std::string_view broken[]{"[window]\nwidth\n", "width = 1\n", "[window\nwidth = 1\n", "[a]\n= 1\n"};

        for (const std::string_view game : broken)
        {
            const std::optional<std::string> merged = MergeSettings(ENGINE, game);

            // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks): reported inside doctest's message
            CHECK_MESSAGE(!merged.has_value(), game);
        }
    }
}  // namespace
