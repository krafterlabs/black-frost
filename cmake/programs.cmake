# - Everything that runs: the sample and every test.
# - Some tests must crash, to prove that a check is switched on.
# - A tests/<module>/*Test.cpp file becomes a test by itself. A game skips this file.

function(bfrost_add_program BFROST_NAME)
    cmake_parse_arguments(PARSE_ARGV 1 BFROST_ARG "" "" "SOURCES;DEPENDS")
    add_executable(${BFROST_NAME} ${BFROST_ARG_SOURCES})
    target_link_libraries(${BFROST_NAME} PRIVATE ${BFROST_ARG_DEPENDS})
    bfrost_warnings(${BFROST_NAME})
endfunction()

bfrost_add_program(bfrost_sample_minimal
    SOURCES samples/minimal/src/main.cpp
    DEPENDS bfrost::base)
set_target_properties(bfrost_sample_minimal PROPERTIES OUTPUT_NAME minimal)

bfrost_add_program(bfrost_sample_jet_fighter
    SOURCES samples/jetFighter/src/mainModule.cpp
    DEPENDS bfrost::runtime)
set_target_properties(bfrost_sample_jet_fighter PROPERTIES OUTPUT_NAME jetFighter)
if(EMSCRIPTEN)
    set_target_properties(bfrost_sample_jet_fighter PROPERTIES SUFFIX .html)
endif()

configure_file(config/engine.ini ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/config/engine.ini COPYONLY)
if(EMSCRIPTEN)
    foreach(BFROST_SAMPLE bfrost_sample_minimal bfrost_sample_jet_fighter)
        target_link_options(${BFROST_SAMPLE} PRIVATE "--preload-file=${PROJECT_SOURCE_DIR}/config/engine.ini@/config/engine.ini")
    endforeach()
endif()

add_test(NAME bfrost_sample_minimal COMMAND bfrost_sample_minimal)
set_tests_properties(bfrost_sample_minimal PROPERTIES
    PASS_REGULAR_EXPRESSION "\\[bfrost::game\\] [0-9:.]+: INFO: Hello from Blackfrost"
    TIMEOUT 60
    WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

function(bfrost_add_test BFROST_NAME)
    cmake_parse_arguments(PARSE_ARGV 1 BFROST_ARG "" "EXPECT_CRASH" "SOURCES;DEPENDS")
    bfrost_add_program(${BFROST_NAME} SOURCES ${BFROST_ARG_SOURCES} DEPENDS ${BFROST_ARG_DEPENDS})
    set_target_properties(${BFROST_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/tests)

    if(DEFINED BFROST_ARG_EXPECT_CRASH)
        add_test(NAME ${BFROST_NAME} COMMAND ${CMAKE_COMMAND}
            -DBFROST_PROGRAM=$<TARGET_FILE:${BFROST_NAME}>
            "-DBFROST_EMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}"
            "-DBFROST_TEXT=${BFROST_ARG_EXPECT_CRASH}"
            -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/expectCrash.cmake)
    else()
        add_test(NAME ${BFROST_NAME} COMMAND ${BFROST_NAME})
    endif()

    set_tests_properties(${BFROST_NAME} PROPERTIES TIMEOUT 60)
endfunction()

function(bfrost_add_layer_test BFROST_FIXTURE BFROST_MESSAGE)
    add_test(NAME bfrost_layer_${BFROST_FIXTURE} COMMAND ${CMAKE_COMMAND} --fresh -G Ninja
        -S ${PROJECT_SOURCE_DIR}
        -B ${PROJECT_BINARY_DIR}/layerFixtures/${BFROST_FIXTURE}
        -DBFROST_LAYER_FIXTURE=${BFROST_FIXTURE})
    string(REPLACE " " "[ \r\n]+" BFROST_PATTERN "${BFROST_MESSAGE}")
    set_tests_properties(bfrost_layer_${BFROST_FIXTURE} PROPERTIES
        PASS_REGULAR_EXPRESSION "${BFROST_PATTERN}"
        TIMEOUT 120)
endfunction()

file(GLOB BFROST_TESTS CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/*/*Test.cpp)
foreach(BFROST_SOURCE IN LISTS BFROST_TESTS)
    cmake_path(GET BFROST_SOURCE PARENT_PATH BFROST_FOLDER)
    cmake_path(GET BFROST_FOLDER FILENAME BFROST_MODULE)
    cmake_path(GET BFROST_SOURCE STEM BFROST_STEM)
    string(REGEX REPLACE "Test$" "" BFROST_STEM ${BFROST_STEM})
    bfrost_add_test(bfrost_${BFROST_STEM}_test
        SOURCES ${BFROST_SOURCE}
        DEPENDS bfrost::${BFROST_MODULE} doctest::doctest)
    target_compile_definitions(bfrost_${BFROST_STEM}_test PRIVATE
        DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
        DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS)
endforeach()
set_tests_properties(bfrost_log_test PROPERTIES FAIL_REGULAR_EXPRESSION "hidden")
target_link_libraries(bfrost_raylibLog_test PRIVATE raylib)
target_include_directories(bfrost_raylibLog_test PRIVATE
    ${PROJECT_SOURCE_DIR}/source/engine/core/platform/src/backend/raylib)

bfrost_add_test(bfrost_canary_bounds
    SOURCES tests/base/canaryBounds.cpp
    EXPECT_CRASH "canary-bounds: reached")

if(NOT BFROST_KIND STREQUAL "release")
    bfrost_add_test(bfrost_canary_assert
        SOURCES tests/base/canaryAssert.cpp
        DEPENDS bfrost::base
        EXPECT_CRASH "assert failed")
endif()

if(BFROST_KIND STREQUAL "sanitize")
    bfrost_add_test(bfrost_canary_asan
        SOURCES tests/base/canaryAsan.cpp
        EXPECT_CRASH "AddressSanitizer")
endif()

if(NOT EMSCRIPTEN)
    bfrost_add_layer_test(upward "may not depend upwards")
    bfrost_add_layer_test(outOfOrder "not declared earlier")
endif()
