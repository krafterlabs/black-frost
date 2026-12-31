#pragma once

#include <application/debugWindow.h>
#include <application/game.h>
#include <base/config/config.h>
#include <platform/window.h>

#include <filesystem>
#include <memory>
#include <string_view>

namespace bfrost::runtime
{

    inline constexpr std::string_view SPLASH_MARKER = "bfrost.splash.v1";

    std::filesystem::path ResourceFolder(const std::filesystem::path& programFolder);
    void EnterResourceFolder();
    platform::WindowDesc ReadWindow(const Config& settings, std::string_view title);
    f32 ReadMaxFrameSeconds(const Config& settings);
    application::DebugStyle ReadDebugStyle(const Config& settings);
    int Run(std::string_view title, std::unique_ptr<application::Game> game);

}  // namespace bfrost::runtime
