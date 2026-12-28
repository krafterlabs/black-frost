# - The entry point: names the project and includes cmake/ in order.
# - Stops a build inside the source folder, which would scatter build files among the code.
# - Keep targets and flags out, so this file stays a table of contents.

cmake_minimum_required(VERSION 3.28)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
    message(FATAL_ERROR
        "Do not configure in the source folder. Run: cmake --workflow --preset bfrost-develop\n"
        "Then remove the CMakeCache.txt and CMakeFiles that this attempt wrote here.")
endif()

set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "Oldest macOS supported")

project(bfrost VERSION 0.1.0 LANGUAGES C CXX)

include(cmake/settings.cmake)
include(cmake/libraries.cmake)
include(cmake/engine.cmake)

if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
    include(cmake/programs.cmake)
endif()
