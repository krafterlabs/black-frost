#pragma once

#include <base/config/config.h>

#include <string_view>

namespace bfrost {

    [[nodiscard]] bool LoadEngineSettings(Config& settings, std::string_view directory = "config");

    void ApplyLogSettings(const Config& settings);

}  // namespace bfrost
