# - Registers every C++ test, canary and layer check.
# - A new test file is found by itself, so none is left out.
# - Canaries crash on purpose, which proves the safety checks are switched on.

# Builds an executable with our links and warnings.
function(bfrost_add_program name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;DEPENDS")
    add_executable(${name} ${arg_SOURCES})
    target_link_libraries(${name} PRIVATE ${arg_DEPENDS})
    bfrost_warnings(${name})
endfunction()

# Builds a test and registers it; EXPECT_CRASH means it must die with that text.
function(bfrost_add_test name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "EXPECT_CRASH" "SOURCES;DEPENDS")
    bfrost_add_program(${name} SOURCES ${arg_SOURCES} DEPENDS ${arg_DEPENDS})
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${BFROST_OUTPUT}/tests)

    if(DEFINED arg_EXPECT_CRASH)
        add_test(NAME ${name} COMMAND ${CMAKE_COMMAND}
            -DBFROST_PROGRAM=$<TARGET_FILE:${name}>
            "-DBFROST_EMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
            "-DBFROST_TEXT=${arg_EXPECT_CRASH}"
            -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/scripts/expectCrash.cmake)
    else()
        add_test(NAME ${name} COMMAND ${name})
    endif()

    set_tests_properties(${name} PROPERTIES TIMEOUT 60)
endfunction()

# Configures a deliberately wrong module and expects the refusal.
function(bfrost_add_layer_test fixture message)
    add_test(NAME bfrost_layer_${fixture} COMMAND ${CMAKE_COMMAND} --fresh -G Ninja
        -S ${PROJECT_SOURCE_DIR}
        -B ${PROJECT_BINARY_DIR}/layerFixtures/${fixture}
        -DBFROST_LAYER_FIXTURE=${fixture})
    string(REPLACE " " "[ \r\n]+" pattern "${message}")
    set_tests_properties(bfrost_layer_${fixture} PROPERTIES
        PASS_REGULAR_EXPRESSION "${pattern}"
        TIMEOUT 120)
endfunction()

file(GLOB BFROST_TESTS CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/*/*Test.cpp)
foreach(BFROST_SOURCE IN LISTS BFROST_TESTS)
    cmake_path(GET BFROST_SOURCE PARENT_PATH BFROST_FOLDER)
    cmake_path(GET BFROST_FOLDER FILENAME BFROST_MODULE)
    cmake_path(GET BFROST_SOURCE STEM BFROST_STEM)
    string(REGEX REPLACE "Test$" "" BFROST_STEM ${BFROST_STEM})
    if(BFROST_MODULE STREQUAL "editor" AND BFROST_KIND STREQUAL "dist")
        continue()
    endif()
    bfrost_add_test(bfrost_${BFROST_STEM}_test
        SOURCES ${BFROST_SOURCE}
        DEPENDS bfrost::${BFROST_MODULE} doctest::doctest)
    target_compile_definitions(bfrost_${BFROST_STEM}_test PRIVATE
        DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
        DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS)
endforeach()
set_tests_properties(bfrost_log_test PROPERTIES FAIL_REGULAR_EXPRESSION "hidden")
foreach(BFROST_STEM raylibLog window)
    target_link_libraries(bfrost_${BFROST_STEM}_test PRIVATE raylib)
endforeach()
foreach(BFROST_STEM raylibLog geometry window)
    target_include_directories(bfrost_${BFROST_STEM}_test PRIVATE ${PROJECT_SOURCE_DIR}/source/adapters/raylib/src)
endforeach()
target_include_directories(bfrost_splash_test PRIVATE ${PROJECT_SOURCE_DIR}/source/runtime/src)
if(TARGET bfrost::editor)
    foreach(BFROST_STEM editorWindow editorPanels editorMenus editorEdit editorSettings editorBuild editorProblems editorHub editorScene editorSave editorSceneTree)
        target_include_directories(bfrost_${BFROST_STEM}_test PRIVATE ${PROJECT_SOURCE_DIR}/source/editor/src)
    endforeach()
endif()

bfrost_add_test(bfrost_canary_bounds
    SOURCES tests/base/canaryBounds.cpp
    EXPECT_CRASH "canary-bounds: reached")

foreach(BFROST_CANARY "StaleAdd|IsAlive" "RemoveInLoop|Looping == 0" "DestroyInLoop|Looping == 0")
    string(REGEX REPLACE "[|].*" "" BFROST_STEM "${BFROST_CANARY}")
    string(REGEX REPLACE ".*[|]" "" BFROST_CONDITION "${BFROST_CANARY}")
    string(SUBSTRING ${BFROST_STEM} 0 1 BFROST_FIRST)
    string(TOLOWER ${BFROST_FIRST} BFROST_FIRST)
    string(SUBSTRING ${BFROST_STEM} 1 -1 BFROST_REST)
    bfrost_add_test(bfrost_canary_${BFROST_FIRST}${BFROST_REST}
        SOURCES tests/world/canary${BFROST_STEM}.cpp
        DEPENDS bfrost::world
        EXPECT_CRASH "assert failed: ${BFROST_CONDITION}")
endforeach()

if(BFROST_DEVELOPMENT)
    bfrost_add_test(bfrost_canary_assert
        SOURCES tests/base/canaryAssert.cpp
        DEPENDS bfrost::base
        EXPECT_CRASH "assert failed")
endif()

if(NOT EMSCRIPTEN)
    bfrost_add_layer_test(upward "may not depend upwards")
    bfrost_add_layer_test(outOfOrder "not declared earlier")
endif()

if(BFROST_LAYER_FIXTURE STREQUAL "upward")
    bfrost_add_module(high LAYER systems SOURCES src/high.cpp)
    bfrost_add_module(low LAYER core SOURCES src/low.cpp DEPENDS high)
elseif(BFROST_LAYER_FIXTURE STREQUAL "outOfOrder")
    bfrost_add_module(early LAYER core SOURCES src/early.cpp DEPENDS later)
elseif(BFROST_LAYER_FIXTURE)
    message(FATAL_ERROR "Unknown BFROST_LAYER_FIXTURE '${BFROST_LAYER_FIXTURE}'")
endif()
