# - Builds bfrostTool and its tests against the installed engine, as a project of its own.
# - The engine's build then never names the tool; the tool reaches only what the package holds.

cmake_minimum_required(VERSION 3.28)

include(${bfrost_DIR}/bfrostPlatform.cmake)
project(bfrostTool LANGUAGES C CXX)

find_package(bfrost CONFIG REQUIRED PATHS ${bfrost_DIR} NO_DEFAULT_PATH)
set(BFROST_WERROR ON)
include(${BFROST_PREFIX}/cmake/settings.cmake)
if(DEFINED ENV{BFROST_ARCHIVE})
    add_compile_options("-ffile-prefix-map=${BFROST_SOURCE}=.")
endif()

file(GLOB BFROST_TOOLING_SOURCES CONFIGURE_DEPENDS
    ${BFROST_SOURCE}/source/tooling/assets/*.cpp
    ${BFROST_SOURCE}/source/tooling/package/*.cpp)
add_library(bfrost_tooling STATIC ${BFROST_TOOLING_SOURCES})
target_include_directories(bfrost_tooling PUBLIC ${BFROST_SOURCE}/source)
target_link_libraries(bfrost_tooling
    PUBLIC bfrost::base bfrost::assets bfrost::platform
    PRIVATE bfrost::raylib $<COMPILE_ONLY:bfrost::runtime>)
bfrost_warnings(bfrost_tooling)

add_executable(bfrostTool ${BFROST_SOURCE}/source/tooling/cli/main.cpp)
target_link_libraries(bfrostTool PRIVATE bfrost_tooling)
bfrost_warnings(bfrostTool)
if(APPLE)
    set_target_properties(bfrostTool PROPERTIES INSTALL_RPATH "@loader_path/../${BFROST_KIND}/lib")
else()
    set_target_properties(bfrostTool PROPERTIES INSTALL_RPATH "$ORIGIN/../${BFROST_KIND}/lib")
endif()
install(TARGETS bfrostTool RUNTIME DESTINATION bin)
install(FILES
    ${BFROST_SOURCE}/cmake/game/CMakeLists.txt
    ${BFROST_SOURCE}/docs/design/assets/appIcons/macos/blackfrost.icns
    DESTINATION game)
install(DIRECTORY ${BFROST_SOURCE}/samples/newGame/ DESTINATION game/template)

enable_testing()
file(GLOB BFROST_TOOLING_TESTS CONFIGURE_DEPENDS ${BFROST_SOURCE}/tests/tooling/*/*Test.cpp)
foreach(BFROST_TEST IN LISTS BFROST_TOOLING_TESTS)
    cmake_path(GET BFROST_TEST STEM BFROST_STEM)
    add_executable(${BFROST_STEM} ${BFROST_TEST})
    target_link_libraries(${BFROST_STEM} PRIVATE bfrost_tooling bfrost::doctest $<COMPILE_ONLY:bfrost::runtime>)
    target_compile_definitions(${BFROST_STEM} PRIVATE
        "BFROST_SOURCE=\"${BFROST_SOURCE}\""
        DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
        DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS)
    bfrost_warnings(${BFROST_STEM})
    add_test(NAME ${BFROST_STEM} COMMAND ${BFROST_STEM})
    set_tests_properties(${BFROST_STEM} PROPERTIES TIMEOUT 60)
endforeach()
