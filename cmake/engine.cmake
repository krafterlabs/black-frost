# - How a module is made, then every module, lowest first.
# - A module may only use one declared above it, never a higher layer.
# - Sources and headers are found in the module's folder; only a new module is added here.

set(BFROST_LAYERS core systems application CACHE INTERNAL "")
set(BFROST_BACKEND raylib CACHE INTERNAL "the library in each module's src/backend/")
if(EMSCRIPTEN)
    set(BFROST_HOST web)
    add_compile_options("SHELL:-idirafter ${EMSCRIPTEN_SYSROOT}/include")
else()
    set(BFROST_HOST desktop)
endif()

function(bfrost_link_modules BFROST_NAME BFROST_LAYER)
    list(FIND BFROST_LAYERS ${BFROST_LAYER} BFROST_RANK)
    foreach(BFROST_DEPENDENCY IN LISTS ARGN)
        if(NOT TARGET bfrost::${BFROST_DEPENDENCY})
            message(FATAL_ERROR
                "${BFROST_NAME} may not depend on ${BFROST_DEPENDENCY}: "
                "it is not declared earlier in cmake/engine.cmake")
        endif()

        get_target_property(BFROST_OTHER_LAYER bfrost_${BFROST_DEPENDENCY} BFROST_LAYER)
        list(FIND BFROST_LAYERS ${BFROST_OTHER_LAYER} BFROST_OTHER_RANK)
        if(BFROST_OTHER_RANK GREATER BFROST_RANK)
            message(FATAL_ERROR
                "${BFROST_NAME} (${BFROST_LAYER}) may not depend upwards on "
                "${BFROST_DEPENDENCY} (${BFROST_OTHER_LAYER})")
        endif()

        target_link_libraries(bfrost_${BFROST_NAME} PUBLIC bfrost::${BFROST_DEPENDENCY})
    endforeach()
endfunction()

function(bfrost_add_module BFROST_NAME)
    cmake_parse_arguments(PARSE_ARGV 1 BFROST_ARG "" "LAYER" "SOURCES;DEPENDS;PUBLIC_DEPENDS;PRIVATE_DEPENDS")
    if(BFROST_ARG_UNPARSED_ARGUMENTS OR NOT BFROST_ARG_LAYER IN_LIST BFROST_LAYERS)
        message(FATAL_ERROR "${BFROST_NAME}: needs a known LAYER, and takes no unknown arguments")
    endif()

    set(BFROST_ROOT ${PROJECT_SOURCE_DIR}/source/engine/${BFROST_ARG_LAYER})
    if(NOT BFROST_NAME STREQUAL BFROST_ARG_LAYER)
        string(APPEND BFROST_ROOT /${BFROST_NAME})
    endif()
    if(BFROST_ARG_SOURCES)
        list(TRANSFORM BFROST_ARG_SOURCES PREPEND ${BFROST_ROOT}/)
    else()
        file(GLOB_RECURSE BFROST_ARG_SOURCES CONFIGURE_DEPENDS ${BFROST_ROOT}/src/*.cpp)
        list(FILTER BFROST_ARG_SOURCES EXCLUDE REGEX "/src/(backend|desktop|web)/")
        file(GLOB BFROST_CHOSEN_SOURCES CONFIGURE_DEPENDS
            ${BFROST_ROOT}/src/${BFROST_HOST}/*.cpp
            ${BFROST_ROOT}/src/backend/${BFROST_BACKEND}/*.cpp
            ${BFROST_ROOT}/src/backend/${BFROST_BACKEND}/${BFROST_HOST}/*.cpp)
        list(APPEND BFROST_ARG_SOURCES ${BFROST_CHOSEN_SOURCES})
    endif()
    file(GLOB_RECURSE BFROST_HEADERS CONFIGURE_DEPENDS ${BFROST_ROOT}/include/*.h)
    if(NOT BFROST_ARG_SOURCES)
        message(FATAL_ERROR "${BFROST_NAME}: no .cpp file under ${BFROST_ROOT}/src")
    endif()

    set(BFROST_TARGET bfrost_${BFROST_NAME})
    add_library(${BFROST_TARGET} STATIC ${BFROST_ARG_SOURCES})
    add_library(bfrost::${BFROST_NAME} ALIAS ${BFROST_TARGET})
    target_sources(${BFROST_TARGET} PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${BFROST_ROOT}/include
        FILES ${BFROST_HEADERS})
    target_include_directories(${BFROST_TARGET} PRIVATE ${BFROST_ROOT}/src)
    set_target_properties(${BFROST_TARGET} PROPERTIES
        BFROST_LAYER ${BFROST_ARG_LAYER}
        VERIFY_INTERFACE_HEADER_SETS ON)
    bfrost_warnings(${BFROST_TARGET})
    target_link_libraries(${BFROST_TARGET} PUBLIC ${BFROST_ARG_PUBLIC_DEPENDS}
        PRIVATE ${BFROST_ARG_PRIVATE_DEPENDS})
    bfrost_link_modules(${BFROST_NAME} ${BFROST_ARG_LAYER} ${BFROST_ARG_DEPENDS})
endfunction()

bfrost_add_module(base LAYER core PRIVATE_DEPENDS inih::inih spdlog::spdlog)
bfrost_add_module(math LAYER core DEPENDS base PUBLIC_DEPENDS glm::glm)
bfrost_add_module(platform LAYER core DEPENDS base math PRIVATE_DEPENDS ${BFROST_BACKEND})
bfrost_add_module(renderer LAYER systems DEPENDS math PRIVATE_DEPENDS ${BFROST_BACKEND})
bfrost_add_module(scene LAYER systems DEPENDS math)
bfrost_add_module(application LAYER application DEPENDS base math platform renderer scene)

add_library(bfrost_runtime STATIC ${PROJECT_SOURCE_DIR}/source/runtime/src/run.cpp)
add_library(bfrost::runtime ALIAS bfrost_runtime)
target_sources(bfrost_runtime PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}/source/runtime/include
    FILES ${PROJECT_SOURCE_DIR}/source/runtime/include/runtime/run.h)
set_target_properties(bfrost_runtime PROPERTIES VERIFY_INTERFACE_HEADER_SETS ON)
bfrost_warnings(bfrost_runtime)
target_link_libraries(bfrost_runtime PUBLIC bfrost::application bfrost::base)

if(BFROST_LAYER_FIXTURE)
    include(cmake/layerFixtures.cmake)
endif()
