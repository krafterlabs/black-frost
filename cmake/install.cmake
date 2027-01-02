# - Describes the engine as a package: what find_package(bfrost) loads, and the files a user of it needs.
# - The one engine file that knows of installing, so no other one changes for a program built outside.

if(EMSCRIPTEN)
    return()
endif()

include(CMakePackageConfigHelpers)

set(BFROST_PACKAGE lib/cmake/bfrost)
set(BFROST_VENDOR ${PROJECT_SOURCE_DIR}/vendor)

get_property(BFROST_DECLARED DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY BUILDSYSTEM_TARGETS)
set(BFROST_EXPORTED spdlog raylib)
foreach(BFROST_TARGET IN LISTS BFROST_DECLARED)
    get_target_property(BFROST_TYPE ${BFROST_TARGET} TYPE)
    if(BFROST_TARGET MATCHES "^bfrost_" AND BFROST_TYPE MATCHES "^(STATIC|SHARED|INTERFACE)_LIBRARY$")
        list(APPEND BFROST_EXPORTED ${BFROST_TARGET})
        string(REGEX REPLACE "^bfrost_" "" BFROST_SHORT ${BFROST_TARGET})
        set_target_properties(${BFROST_TARGET} PROPERTIES EXPORT_NAME ${BFROST_SHORT})

        foreach(BFROST_PROPERTY INTERFACE_INCLUDE_DIRECTORIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES)
            get_target_property(BFROST_FOLDERS ${BFROST_TARGET} ${BFROST_PROPERTY})
            if(BFROST_FOLDERS)
                list(TRANSFORM BFROST_FOLDERS REPLACE "^([^$].*)$" "$<BUILD_INTERFACE:\\1>")
                set_target_properties(${BFROST_TARGET} PROPERTIES ${BFROST_PROPERTY} "${BFROST_FOLDERS}")
            endif()
        endforeach()
    endif()
endforeach()
set_target_properties(raylib PROPERTIES EXPORT_NAME vendorRaylib PUBLIC_HEADER "")

install(TARGETS ${BFROST_EXPORTED}
    EXPORT bfrostTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    FILE_SET HEADERS DESTINATION include)
if(TARGET bfrostHub)
    install(TARGETS bfrostHub RUNTIME DESTINATION bin)
endif()
install(EXPORT bfrostTargets NAMESPACE bfrost:: DESTINATION ${BFROST_PACKAGE})

file(CONFIGURE OUTPUT bfrostConfig.cmake CONTENT [[include(CMakeFindDependencyMacro)
find_dependency(Threads)

set(BFROST_KIND "@BFROST_KIND@")
get_filename_component(BFROST_PREFIX "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)

include("${CMAKE_CURRENT_LIST_DIR}/bfrostTargets.cmake")
]] @ONLY)
file(CONFIGURE OUTPUT bfrostPlatform.cmake CONTENT [[
set(CMAKE_OSX_DEPLOYMENT_TARGET @CMAKE_OSX_DEPLOYMENT_TARGET@ CACHE STRING "Oldest macOS the engine was built for")
]] @ONLY)
write_basic_package_version_file(bfrostConfigVersion.cmake COMPATIBILITY ExactVersion)
install(FILES
    ${PROJECT_BINARY_DIR}/bfrostConfig.cmake
    ${PROJECT_BINARY_DIR}/bfrostConfigVersion.cmake
    ${PROJECT_BINARY_DIR}/bfrostPlatform.cmake
    DESTINATION ${BFROST_PACKAGE})

install(FILES cmake/settings.cmake cmake/shaders.cmake DESTINATION cmake)
install(FILES cmake/compiler/clang.cmake DESTINATION cmake/compiler)
install(FILES cmake/scripts/embedShader.cmake DESTINATION cmake/scripts)
install(DIRECTORY source/shaders/ DESTINATION source/shaders)

install(DIRECTORY ${BFROST_VENDOR}/glm/glm ${BFROST_VENDOR}/doctest/doctest DESTINATION include
    PATTERN "CMakeLists.txt" EXCLUDE)
install(FILES ${BFROST_GENERATED}/base/version.h DESTINATION include/base)
install(FILES
    tests/application/fakeAudio.h
    tests/application/fakeRenderer.h
    tests/application/fakeWindow.h
    tests/assets/meshPack.h
    DESTINATION include/testing)
install(FILES config/engine.ini DESTINATION config)

install(FILES ${BFROST_VENDOR}/raylib/LICENSE DESTINATION licenses RENAME raylib.txt)
install(FILES ${BFROST_VENDOR}/raylib/src/external/glfw/LICENSE.md DESTINATION licenses RENAME glfw.txt)
install(FILES ${BFROST_VENDOR}/spdlog/LICENSE DESTINATION licenses RENAME spdlog.txt)
if(TARGET bfrost_dearImgui)
    install(FILES ${BFROST_VENDOR}/imgui/LICENSE.txt DESTINATION licenses RENAME imgui.txt)
    install(FILES ${BFROST_VENDOR}/imguizmo/LICENSE DESTINATION licenses RENAME imguizmo.txt)
endif()
install(FILES ${BFROST_VENDOR}/inih/LICENSE.txt DESTINATION licenses RENAME inih.txt)
install(FILES ${BFROST_VENDOR}/glm/copying.txt DESTINATION licenses RENAME glm.txt)
