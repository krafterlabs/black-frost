# - The third-party libraries in vendor/, each as one target to link.
# - Keeps their build options and warnings away from our code.
# - Downloads nothing, so a build uses exactly the versions pinned in Git.

# Stops the configure with a fix when a library in vendor/ was not fetched.
function(bfrost_require_library file)
    if(NOT EXISTS ${PROJECT_SOURCE_DIR}/vendor/${file})
        message(FATAL_ERROR "vendor/${file} is missing. Run: make setup")
    endif()
endfunction()

bfrost_require_library(spdlog/CMakeLists.txt)
bfrost_require_library(inih/ini.c)
bfrost_require_library(doctest/doctest/doctest.h)
bfrost_require_library(glm/glm/glm.hpp)
bfrost_require_library(raylib/CMakeLists.txt)
bfrost_require_library(imgui/imgui.cpp)
bfrost_require_library(imguizmo/src/ImGuizmo.cpp)

set(SPDLOG_NO_EXCEPTIONS ON CACHE BOOL "" FORCE)
set(SPDLOG_USE_STD_FORMAT ON CACHE BOOL "" FORCE)
set(CMAKE_POLICY_DEFAULT_CMP0063 NEW)
set(CMAKE_POLICY_DEFAULT_CMP0069 NEW)

add_subdirectory(
    ${PROJECT_SOURCE_DIR}/vendor/spdlog
    ${PROJECT_BINARY_DIR}/vendor/spdlog
    SYSTEM
    EXCLUDE_FROM_ALL)

add_library(bfrost_inih STATIC
    ${PROJECT_SOURCE_DIR}/vendor/inih/ini.c
    ${PROJECT_SOURCE_DIR}/vendor/inih/cpp/INIReader.cpp)
add_library(inih::inih ALIAS bfrost_inih)
target_include_directories(bfrost_inih SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/vendor/inih)
target_compile_definitions(bfrost_inih PRIVATE
    INI_USE_STACK=0 INI_ALLOW_MULTILINE=0 INI_ALLOW_REALLOC=1 INI_MAX_LINE=2147483647)

add_library(bfrost_doctest INTERFACE)
add_library(doctest::doctest ALIAS bfrost_doctest)
target_include_directories(bfrost_doctest SYSTEM INTERFACE ${PROJECT_SOURCE_DIR}/vendor/doctest)

add_library(bfrost_glm INTERFACE)
add_library(glm::glm ALIAS bfrost_glm)
target_include_directories(bfrost_glm SYSTEM INTERFACE ${PROJECT_SOURCE_DIR}/vendor/glm)
target_compile_definitions(bfrost_glm INTERFACE GLM_FORCE_INTRINSICS)

if(NOT BFROST_KIND STREQUAL "dist")
    add_library(bfrost_dearImgui STATIC
        ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui.cpp
        ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui_draw.cpp
        ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui_tables.cpp
        ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui_widgets.cpp)
    target_include_directories(bfrost_dearImgui SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/vendor/imgui)
    target_compile_definitions(bfrost_dearImgui PUBLIC
        IMGUI_DISABLE_DEMO_WINDOWS IMGUI_DISABLE_DEBUG_TOOLS IMGUI_DISABLE_OBSOLETE_FUNCTIONS)

    add_library(bfrost_imGuizmo STATIC ${PROJECT_SOURCE_DIR}/vendor/imguizmo/src/ImGuizmo.cpp)
    target_include_directories(bfrost_imGuizmo SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/vendor/imguizmo/src)
    target_link_libraries(bfrost_imGuizmo PUBLIC bfrost_dearImgui)
endif()

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

add_subdirectory(
    ${PROJECT_SOURCE_DIR}/vendor/raylib
    ${PROJECT_BINARY_DIR}/vendor/raylib
    SYSTEM
    EXCLUDE_FROM_ALL)

foreach(BFROST_LIBRARY spdlog raylib glfw bfrost_inih bfrost_dearImgui bfrost_imGuizmo)
    if(TARGET ${BFROST_LIBRARY})
        target_compile_options(${BFROST_LIBRARY} PRIVATE -w)
    endif()
endforeach()
