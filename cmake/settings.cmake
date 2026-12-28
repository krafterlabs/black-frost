# - C++ version, the develop, sanitize and release kinds, and their definitions.
# - Every target and library must be built the same way, or the program may not link.
# - A change here rebuilds everything. A new compiler is selected at the bottom.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(BFROST_OUTPUT ${PROJECT_BINARY_DIR}/bin CACHE PATH "where programs are written")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${BFROST_OUTPUT})

find_program(BFROST_CCACHE ccache)
if(BFROST_CCACHE)
    set(CMAKE_C_COMPILER_LAUNCHER ${BFROST_CCACHE})
    set(CMAKE_CXX_COMPILER_LAUNCHER ${BFROST_CCACHE})
endif()

set(BFROST_KIND "develop" CACHE STRING "develop, sanitize or release")
if(NOT BFROST_KIND MATCHES "^(develop|sanitize|release)$")
    message(FATAL_ERROR "Unknown BFROST_KIND '${BFROST_KIND}'")
endif()

if(BFROST_KIND STREQUAL "release")
    set(BFROST_CHECKS 0)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
    if(APPLE)
        add_link_options(-Wl,-dead_strip -Wl,-x -Wl,-S)
    endif()
else()
    set(BFROST_CHECKS 1)
endif()

add_compile_definitions(
    BFROST_ASSERTS=${BFROST_CHECKS}
    BFROST_PROFILING=${BFROST_CHECKS}
    BFROST_DEV_TOOLS=${BFROST_CHECKS}
    _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST
    _GLIBCXX_ASSERTIONS
    _MSVC_STL_HARDENING=1)

if(EMSCRIPTEN)
    add_compile_options(-msimd128 -msse2)
    add_link_options(-sALLOW_MEMORY_GROWTH -sEXIT_RUNTIME=1)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    include(cmake/clang.cmake)
else()
    message(FATAL_ERROR
        "No settings for the ${CMAKE_CXX_COMPILER_ID} compiler. Add cmake/<name>.cmake with its flags "
        "and bfrost_warnings, and select it in cmake/settings.cmake.")
endif()
