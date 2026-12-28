#pragma once

#include <application/game.h>
#include <base/config/config.h>
#include <platform/window.h>

#include <memory>
#include <string_view>

namespace bfrost::runtime {

    [[nodiscard]] platform::WindowDesc ReadWindow(const Config& settings, std::string_view title);
    [[nodiscard]] int Run(std::string_view title, std::unique_ptr<application::Game> game);

}  // namespace bfrost::runtime
