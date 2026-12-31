# - Builds any game folder against the installed engine: its sources, shaders and tests, found by folder.
# - A game maker writes no build file; it reads only the installed engine package, never the engine's source.

cmake_minimum_required(VERSION 3.28)

include(${bfrost_DIR}/bfrostPlatform.cmake)
project(bfrostGame LANGUAGES C CXX)

find_package(bfrost CONFIG REQUIRED PATHS ${bfrost_DIR} NO_DEFAULT_PATH)

if(NOT EXISTS "${BFROST_GAME}/game.json")
    message(FATAL_ERROR "${BFROST_GAME}/game.json is missing")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BFROST_GAME}/game.json")
file(READ "${BFROST_GAME}/game.json" BFROST_MANIFEST)
foreach(BFROST_KEY name engine)
    string(JSON BFROST_GAME_${BFROST_KEY} ERROR_VARIABLE BFROST_JSON_ERROR GET "${BFROST_MANIFEST}" ${BFROST_KEY})
    if(BFROST_JSON_ERROR)
        message(FATAL_ERROR "${BFROST_GAME}/game.json: ${BFROST_JSON_ERROR}")
    endif()
endforeach()
if(NOT BFROST_GAME_name MATCHES "^[A-Za-z][A-Za-z0-9]*$")
    message(FATAL_ERROR "${BFROST_GAME}/game.json: name must be letters and digits, starting with a letter")
endif()
if(NOT BFROST_GAME_engine STREQUAL bfrost_VERSION)
    message(FATAL_ERROR
        "${BFROST_GAME}/game.json: asks for engine '${BFROST_GAME_engine}', this is ${bfrost_VERSION}")
endif()

set(BFROST_WERROR OFF)
include(${BFROST_PREFIX}/cmake/settings.cmake)
include(${BFROST_PREFIX}/cmake/shaders.cmake)
if(BFROST_OPTIMIZED)
    add_compile_options("-ffile-prefix-map=${BFROST_GAME}=." "-ffile-prefix-map=${BFROST_PREFIX}=.")
endif()

file(STRINGS ${BFROST_PREFIX}/include/base/version.h BFROST_STAMP REGEX "COMMIT = ")
string(REGEX REPLACE ".*\"(.*)\".*" "\\1" BFROST_COMMIT "${BFROST_STAMP}")
file(WRITE ${PROJECT_BINARY_DIR}/game.txt "${BFROST_GAME_name}\n${bfrost_VERSION}\n${BFROST_COMMIT}\n")

if(NOT EXISTS "${BFROST_GAME}/src/mainModule.cpp")
    message(FATAL_ERROR "${BFROST_GAME}/src/mainModule.cpp is missing")
endif()
file(GLOB_RECURSE BFROST_SOURCES CONFIGURE_DEPENDS "${BFROST_GAME}/src/*.cpp")
list(REMOVE_ITEM BFROST_SOURCES "${BFROST_GAME}/src/mainModule.cpp")
file(CONFIGURE OUTPUT empty.cpp CONTENT "")
add_library(bfrost_game STATIC ${PROJECT_BINARY_DIR}/empty.cpp ${BFROST_SOURCES})
target_include_directories(bfrost_game PUBLIC "${BFROST_GAME}/src")
target_link_libraries(bfrost_game PUBLIC bfrost::application bfrost::platform)
bfrost_warnings(bfrost_game)

# Builds a game's pixel shader with the package's shader function, which looks for its files under the source folder.
function(bfrost_add_game_shader file)
    set(PROJECT_SOURCE_DIR ${BFROST_PREFIX})
    cmake_path(GET file STEM stem)
    bfrost_add_shader(bfrost_game ${stem}_pixel "${file}" frag PixelMain)
endfunction()

file(GLOB BFROST_GAME_SHADERS CONFIGURE_DEPENDS "${BFROST_GAME}/shaders/*.hlsl")
foreach(BFROST_SHADER IN LISTS BFROST_GAME_SHADERS)
    bfrost_add_game_shader("${BFROST_SHADER}")
endforeach()

add_executable(bfrost_program "${BFROST_GAME}/src/mainModule.cpp")
set_target_properties(bfrost_program PROPERTIES OUTPUT_NAME ${BFROST_GAME_name})
target_link_libraries(bfrost_program PRIVATE bfrost_game bfrost::runtime)
bfrost_warnings(bfrost_program)

if(TARGET bfrost::editor)
    add_executable(bfrost_editor_program "${BFROST_GAME}/src/mainModule.cpp")
    set_target_properties(bfrost_editor_program PROPERTIES OUTPUT_NAME ${BFROST_GAME_name}Editor)
    target_link_libraries(bfrost_editor_program PRIVATE bfrost_game bfrost::editor)
    bfrost_warnings(bfrost_editor_program)
endif()

enable_testing()
file(GLOB BFROST_TESTS CONFIGURE_DEPENDS "${BFROST_GAME}/tests/*Test.cpp")
foreach(BFROST_SOURCE IN LISTS BFROST_TESTS)
    cmake_path(GET BFROST_SOURCE STEM BFROST_STEM)
    add_executable(bfrost_test_${BFROST_STEM} "${BFROST_SOURCE}")
    set_target_properties(bfrost_test_${BFROST_STEM} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${BFROST_OUTPUT}/tests)
    target_link_libraries(bfrost_test_${BFROST_STEM} PRIVATE bfrost_game bfrost::doctest)
    target_compile_definitions(bfrost_test_${BFROST_STEM} PRIVATE
        DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
        DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS
        BFROST_GAME_FOLDER="${BFROST_GAME}")
    bfrost_warnings(bfrost_test_${BFROST_STEM})
    add_test(NAME ${BFROST_STEM} COMMAND bfrost_test_${BFROST_STEM})
    set_tests_properties(${BFROST_STEM} PROPERTIES TIMEOUT 60)
endforeach()
