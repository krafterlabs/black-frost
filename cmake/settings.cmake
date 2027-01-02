# - How every target and library is compiled: language, build kinds, platform and output folder.
# - Each build kind is two switches set here, so no other file has to work out what a kind means.
# - An unknown compiler or build kind stops the configure.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_program(BFROST_CCACHE ccache)
if(BFROST_CCACHE)
    set(CMAKE_C_COMPILER_LAUNCHER ${BFROST_CCACHE})
    set(CMAKE_CXX_COMPILER_LAUNCHER ${BFROST_CCACHE})
endif()

set(BFROST_KIND "debug" CACHE STRING "debug, release or dist")
set(BFROST_OPTIMIZED OFF)
set(BFROST_DEVELOPMENT ON)
if(BFROST_KIND STREQUAL "release")
    set(BFROST_OPTIMIZED ON)
elseif(BFROST_KIND STREQUAL "dist")
    set(BFROST_OPTIMIZED ON)
    set(BFROST_DEVELOPMENT OFF)
elseif(NOT BFROST_KIND STREQUAL "debug")
    message(FATAL_ERROR "Unknown BFROST_KIND '${BFROST_KIND}'")
endif()

if(BFROST_OPTIMIZED)
    add_compile_definitions(_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST)
else()
    add_compile_definitions(_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG)
endif()
add_compile_definitions(
    _GLIBCXX_ASSERTIONS
    BFROST_ASSERTS=$<BOOL:${BFROST_DEVELOPMENT}>
    BFROST_DEV_TOOLS=$<BOOL:${BFROST_DEVELOPMENT}>
    BFROST_OPTIMIZED=$<BOOL:${BFROST_OPTIMIZED}>)

if(NOT BFROST_DEVELOPMENT)
    if(NOT DEFINED ENV{BFROST_ARCHIVE})
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
    endif()
    set(CMAKE_C_VISIBILITY_PRESET hidden)
    set(CMAKE_CXX_VISIBILITY_PRESET hidden)
    set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
endif()

if(APPLE AND BFROST_OPTIMIZED)
    add_link_options(-Wl,-dead_strip -Wl,-S)
    if(NOT BFROST_DEVELOPMENT)
        add_link_options(-Wl,-x)
    endif()
elseif(NOT EMSCRIPTEN AND NOT BFROST_DEVELOPMENT)
    add_link_options(-Wl,--strip-all)
endif()

set(BFROST_LIBRARY_TYPE STATIC)
if(BFROST_DEVELOPMENT AND NOT EMSCRIPTEN)
    set(BFROST_LIBRARY_TYPE SHARED)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    if(APPLE)
        set(CMAKE_INSTALL_RPATH @loader_path @loader_path/../lib)
    else()
        set(CMAKE_INSTALL_RPATH $ORIGIN $ORIGIN/../lib)
        add_link_options(-Wl,--no-undefined)
    endif()
endif()

if(EMSCRIPTEN)
    add_compile_options(-msimd128 -msse2)
    add_compile_options("SHELL:-idirafter ${EMSCRIPTEN_SYSROOT}/include")
    add_link_options(-sALLOW_MEMORY_GROWTH -sEXIT_RUNTIME=1)
endif()

set(BFROST_OUTPUT ${PROJECT_BINARY_DIR}/bin CACHE PATH "where programs are written")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${BFROST_OUTPUT})

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    include(${CMAKE_CURRENT_LIST_DIR}/compiler/clang.cmake)
else()
    message(FATAL_ERROR
        "No settings for the ${CMAKE_CXX_COMPILER_ID} compiler. Add cmake/compiler/<name>.cmake with its flags "
        "and bfrost_warnings, and select it in cmake/settings.cmake.")
endif()
