# - The entry point: names the project and includes cmake/ in order.
# - Gives one place to see how the whole build fits together.
# - Stops a build inside the source folder, which would litter the code with build files.

cmake_minimum_required(VERSION 3.28)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_CURRENT_BINARY_DIR)
    message(FATAL_ERROR
        "Do not configure in the source folder. Run: make build\n"
        "Then remove the CMakeCache.txt and CMakeFiles that this attempt wrote here.")
endif()

set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "Oldest macOS supported")

project(bfrost VERSION 0.1.0 LANGUAGES C CXX)

include(cmake/settings.cmake)
include(cmake/libraries.cmake)
include(cmake/engine.cmake)

if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
    include(cmake/tests.cmake)
    include(cmake/install.cmake)
endif()
