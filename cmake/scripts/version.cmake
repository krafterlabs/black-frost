# - Writes base/version.h with the version, commit, build kind and platform.
# - A log or bug report then says exactly which build it came from.
# - Runs on every build but rewrites only on change, so nothing rebuilds needlessly.

execute_process(COMMAND git -C ${BFROST_SOURCE} rev-parse --short=12 HEAD
    OUTPUT_VARIABLE BFROST_COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
execute_process(COMMAND git -C ${BFROST_SOURCE} status --porcelain
    OUTPUT_VARIABLE BFROST_CHANGES ERROR_QUIET)
if(NOT BFROST_COMMIT)
    set(BFROST_COMMIT unknown)
elseif(BFROST_CHANGES)
    string(APPEND BFROST_COMMIT -dirty)
endif()

file(CONFIGURE OUTPUT ${BFROST_HEADER} CONTENT [[#pragma once

#include <string_view>

namespace bfrost {

    inline constexpr std::string_view VERSION = "@BFROST_VERSION@";
    inline constexpr std::string_view COMMIT = "@BFROST_COMMIT@";
    inline constexpr std::string_view BUILD_KIND = "@BFROST_KIND@";
    inline constexpr std::string_view PLATFORM = "@BFROST_PLATFORM@";

}
]] @ONLY)
