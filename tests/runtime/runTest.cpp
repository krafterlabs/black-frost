#include <runtime/run.h>

#include <doctest/doctest.h>

namespace {
    TEST_CASE("RuntimeWindowSizeComesFromTheSettings") {
        // Arrange
        bfrost::Config settings;
        REQUIRE(settings.Set("window", "width", "800"));
        REQUIRE(settings.Set("window", "height", "600"));

        // Act
        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        // Assert
        CHECK(desc.Title == "Game");
        CHECK(desc.Size.Width == 800);
        CHECK(desc.Size.Height == 600);
    }

    TEST_CASE("RuntimeWindowSizeThatIsNotANumberKeepsTheDefault") {
        // Arrange
        bfrost::Config settings;
        REQUIRE(settings.Set("window", "width", "wide"));
        REQUIRE(settings.Set("window", "height", "0"));

        // Act
        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        // Assert
        CHECK(desc.Size.Width == bfrost::platform::WindowDesc{}.Size.Width);
        CHECK(desc.Size.Height == bfrost::platform::WindowDesc{}.Size.Height);
    }

    TEST_CASE("RuntimeFramePacingComesFromTheSettings") {
        // Arrange
        bfrost::Config settings;
        REQUIRE(settings.Set("window", "fps", "0"));
        REQUIRE(settings.Set("window", "vsync", "true"));

        // Act
        const bfrost::platform::WindowDesc desc = bfrost::runtime::ReadWindow(settings, "Game");

        // Assert
        CHECK(desc.FrameRate == 0);
        CHECK(desc.VSync);
    }
}  // namespace
