# - The third-party libraries in vendor/.
# - They are pinned git submodules, so a build never downloads.
# - To add one: add the submodule, then its target here. Link it privately.

if(NOT EXISTS ${PROJECT_SOURCE_DIR}/vendor/spdlog/CMakeLists.txt)
    message(FATAL_ERROR "spdlog is missing. Run: git submodule update --init --depth 1")
endif()

set(SPDLOG_NO_EXCEPTIONS ON CACHE BOOL "" FORCE)
set(SPDLOG_USE_STD_FORMAT ON CACHE BOOL "" FORCE)
set(CMAKE_POLICY_DEFAULT_CMP0069 NEW)

add_subdirectory(
    ${PROJECT_SOURCE_DIR}/vendor/spdlog
    ${PROJECT_BINARY_DIR}/vendor/spdlog
    SYSTEM
    EXCLUDE_FROM_ALL)

if(NOT EXISTS ${PROJECT_SOURCE_DIR}/vendor/inih/ini.c)
    message(FATAL_ERROR "inih is missing. Run: git submodule update --init --depth 1")
endif()

add_library(bfrost_inih STATIC ${PROJECT_SOURCE_DIR}/vendor/inih/ini.c)
add_library(inih::inih ALIAS bfrost_inih)
target_include_directories(bfrost_inih SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/vendor/inih)
target_compile_definitions(bfrost_inih PRIVATE INI_USE_STACK=0 INI_ALLOW_REALLOC=1 INI_MAX_LINE=2147483647)

foreach(BFROST_HEADER_ONLY doctest/doctest/doctest.h glm/glm/glm.hpp)
    if(NOT EXISTS ${PROJECT_SOURCE_DIR}/vendor/${BFROST_HEADER_ONLY})
        message(FATAL_ERROR "${BFROST_HEADER_ONLY} is missing. Run: git submodule update --init --depth 1")
    endif()
endforeach()

add_library(bfrost_doctest INTERFACE)
add_library(doctest::doctest ALIAS bfrost_doctest)
target_include_directories(bfrost_doctest SYSTEM INTERFACE ${PROJECT_SOURCE_DIR}/vendor/doctest)

add_library(bfrost_glm INTERFACE)
add_library(glm::glm ALIAS bfrost_glm)
target_include_directories(bfrost_glm SYSTEM INTERFACE ${PROJECT_SOURCE_DIR}/vendor/glm)
target_compile_definitions(bfrost_glm INTERFACE GLM_FORCE_INTRINSICS)

if(NOT EXISTS ${PROJECT_SOURCE_DIR}/vendor/raylib/CMakeLists.txt)
    message(FATAL_ERROR "raylib is missing. Run: git submodule update --init --depth 1")
endif()

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

add_subdirectory(
    ${PROJECT_SOURCE_DIR}/vendor/raylib
    ${PROJECT_BINARY_DIR}/vendor/raylib
    SYSTEM
    EXCLUDE_FROM_ALL)
