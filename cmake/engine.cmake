# - What the engine is made of: its modules, lowest first, the raylib adapter and the runtime.
# - Shows every dependency between modules in one place.
# - A new module is one line here; modules.cmake says how it is built.

include(cmake/modules.cmake)

bfrost_add_module(base LAYER core PRIVATE_DEPENDS inih::inih spdlog::spdlog)

set(BFROST_GENERATED ${PROJECT_BINARY_DIR}/generated)
add_custom_target(bfrost_version
    COMMAND ${CMAKE_COMMAND}
        -DBFROST_SOURCE=${PROJECT_SOURCE_DIR}
        -DBFROST_HEADER=${BFROST_GENERATED}/base/version.h
        -DBFROST_VERSION=${PROJECT_VERSION}
        -DBFROST_KIND=${BFROST_KIND}
        -DBFROST_PLATFORM=${CMAKE_SYSTEM_NAME}
        -P ${PROJECT_SOURCE_DIR}/cmake/scripts/version.cmake
    BYPRODUCTS ${BFROST_GENERATED}/base/version.h
    VERBATIM)
add_dependencies(bfrost_base bfrost_version)
target_include_directories(bfrost_base PUBLIC ${BFROST_GENERATED})

bfrost_add_module(math LAYER core DEPENDS base PUBLIC_DEPENDS glm::glm)
bfrost_add_module(platform LAYER core DEPENDS base math)
bfrost_add_module(renderer LAYER systems DEPENDS base math)
bfrost_add_module(world LAYER systems DEPENDS base math)
bfrost_add_module(audio LAYER systems DEPENDS base)
bfrost_add_module(assets LAYER systems DEPENDS base math)
bfrost_add_module(application LAYER application DEPENDS base math platform renderer world audio assets)

set(BFROST_RAYLIB ${PROJECT_SOURCE_DIR}/source/adapters/raylib)
file(GLOB BFROST_RAYLIB_SOURCES CONFIGURE_DEPENDS
    ${BFROST_RAYLIB}/src/*.cpp
    ${BFROST_RAYLIB}/src/${BFROST_HOST}/*.cpp)
add_library(bfrost_raylib STATIC ${BFROST_RAYLIB_SOURCES})
add_library(bfrost::raylib ALIAS bfrost_raylib)
target_include_directories(bfrost_raylib PRIVATE ${BFROST_RAYLIB}/src)
target_include_directories(bfrost_raylib SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/vendor/raylib/src/external)
bfrost_warnings(bfrost_raylib)
target_link_libraries(bfrost_raylib
    PUBLIC bfrost::platform bfrost::renderer bfrost::audio
    PRIVATE raylib $<COMPILE_ONLY:bfrost::assets>)
target_link_libraries(bfrost_assets PRIVATE bfrost::raylib)
include(cmake/shaders.cmake)
bfrost_add_shader(bfrost_raylib mesh_vertex mesh.hlsl vert VertexMain)
bfrost_add_shader(bfrost_raylib mesh_pixel mesh.hlsl frag PixelMain)

if(NOT BFROST_KIND STREQUAL "dist")
    add_library(bfrost_imgui STATIC
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/debugPanel.cpp
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/debugWindow.cpp
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/host.cpp
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/theme.cpp)
    add_library(bfrost::imgui ALIAS bfrost_imgui)
    bfrost_warnings(bfrost_imgui)
    target_link_libraries(bfrost_imgui
        PUBLIC bfrost::application
        PRIVATE bfrost::base bfrost_dearImgui)
endif()

if(TARGET bfrost::imgui)
    add_library(bfrost_editor STATIC
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/bottomPanels.cpp
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/editorWindow.cpp
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/hierarchy.cpp
        ${PROJECT_SOURCE_DIR}/source/adapters/imgui/src/properties.cpp
        ${PROJECT_SOURCE_DIR}/source/editor/src/outline.cpp
        ${PROJECT_SOURCE_DIR}/source/editor/src/run.cpp
        ${PROJECT_SOURCE_DIR}/source/editor/src/settings.cpp)
    add_library(bfrost::editor ALIAS bfrost_editor)
    bfrost_warnings(bfrost_editor)
endif()

set(BFROST_SPLASH ${PROJECT_SOURCE_DIR}/docs/design/assets/splash)
add_library(bfrost_runtime STATIC
    ${PROJECT_SOURCE_DIR}/source/runtime/src/run.cpp
    ${PROJECT_SOURCE_DIR}/source/runtime/src/runSettings.cpp
    ${PROJECT_SOURCE_DIR}/source/runtime/src/splash.cpp)
add_library(bfrost::runtime ALIAS bfrost_runtime)
target_sources(bfrost_runtime PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}/source/runtime/include
    FILES
        ${PROJECT_SOURCE_DIR}/source/runtime/include/runtime/run.h)
set_target_properties(bfrost_runtime PROPERTIES VERIFY_INTERFACE_HEADER_SETS ON)
bfrost_warnings(bfrost_runtime)
target_link_libraries(bfrost_runtime
    PUBLIC bfrost::application bfrost::base
    PRIVATE bfrost::raylib)
if(TARGET bfrost::imgui)
    target_sources(bfrost_runtime PRIVATE ${PROJECT_SOURCE_DIR}/source/runtime/src/debugWindow.cpp)
    target_link_libraries(bfrost_runtime PRIVATE bfrost::imgui)
else()
    target_sources(bfrost_runtime PRIVATE ${PROJECT_SOURCE_DIR}/source/runtime/src/debugWindowNone.cpp)
endif()
add_custom_command(OUTPUT ${BFROST_GENERATED}/splash/splashArt.h
    COMMAND ${CMAKE_COMMAND}
        -DBFROST_ART=${BFROST_SPLASH}
        -DBFROST_HEADER=${BFROST_GENERATED}/splash/splashArt.h
        -P ${PROJECT_SOURCE_DIR}/cmake/scripts/embedImages.cmake
    DEPENDS ${PROJECT_SOURCE_DIR}/cmake/scripts/embedImages.cmake ${BFROST_SPLASH}/splash.png ${BFROST_SPLASH}/sound.wav
    VERBATIM)
target_sources(bfrost_runtime PRIVATE ${BFROST_GENERATED}/splash/splashArt.h)
target_include_directories(bfrost_runtime PRIVATE ${BFROST_GENERATED})

if(TARGET bfrost::editor)
    target_link_libraries(bfrost_editor
        PUBLIC bfrost::runtime
        PRIVATE bfrost::imgui bfrost_dearImgui)
endif()
