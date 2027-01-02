# - How an engine module is made: bfrost_add_module.
# - Stops a module using a higher layer, or one not declared before it.
# - Finds sources and headers in the module's folder, so adding a file needs no edit.

set(BFROST_LAYERS core systems application CACHE INTERNAL "")
if(EMSCRIPTEN)
    set(BFROST_HOST web)
else()
    set(BFROST_HOST desktop)
endif()

# Links a module to others, refusing a higher layer or one not declared yet.
function(bfrost_link_modules name layer)
    list(FIND BFROST_LAYERS ${layer} rank)
    foreach(dependency IN LISTS ARGN)
        if(NOT TARGET bfrost::${dependency})
            message(FATAL_ERROR
                "${name} may not depend on ${dependency}: "
                "it is not declared earlier in cmake/engine.cmake")
        endif()

        get_target_property(other_layer bfrost_${dependency} BFROST_LAYER)
        list(FIND BFROST_LAYERS ${other_layer} other_rank)
        if(other_rank GREATER rank)
            message(FATAL_ERROR
                "${name} (${layer}) may not depend upwards on "
                "${dependency} (${other_layer})")
        endif()

        get_target_property(type bfrost_${name} TYPE)
        set(scope PUBLIC)
        if(type STREQUAL "INTERFACE_LIBRARY")
            set(scope INTERFACE)
        endif()

        target_link_libraries(bfrost_${name} ${scope} bfrost::${dependency})
    endforeach()
endfunction()

# Turns one engine folder into a library called bfrost::<name>.
function(bfrost_add_module name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "LAYER" "SOURCES;DEPENDS;PUBLIC_DEPENDS;PRIVATE_DEPENDS")
    if(arg_UNPARSED_ARGUMENTS OR NOT arg_LAYER IN_LIST BFROST_LAYERS)
        message(FATAL_ERROR "${name}: needs a known LAYER, and takes no unknown arguments")
    endif()

    set(root ${PROJECT_SOURCE_DIR}/source/engine/${arg_LAYER})
    if(NOT name STREQUAL arg_LAYER)
        string(APPEND root /${name})
    endif()
    if(arg_SOURCES)
        list(TRANSFORM arg_SOURCES PREPEND ${root}/)
    else()
        file(GLOB_RECURSE arg_SOURCES CONFIGURE_DEPENDS ${root}/src/*.cpp)
        list(FILTER arg_SOURCES EXCLUDE REGEX "/src/(desktop|web)/")
        file(GLOB chosen_sources CONFIGURE_DEPENDS
            ${root}/src/${BFROST_HOST}/*.cpp)
        list(APPEND arg_SOURCES ${chosen_sources})
    endif()
    file(GLOB_RECURSE headers CONFIGURE_DEPENDS ${root}/include/*.h)
    if(NOT arg_SOURCES AND NOT headers)
        message(FATAL_ERROR "${name}: no .cpp or header file under ${root}")
    endif()

    set(target bfrost_${name})
    set(scope PUBLIC)
    if(arg_SOURCES)
        add_library(${target} ${BFROST_LIBRARY_TYPE} ${arg_SOURCES})
        target_include_directories(${target} PRIVATE ${root}/src)
        bfrost_warnings(${target})
        target_link_libraries(${target} PRIVATE ${arg_PRIVATE_DEPENDS})
    else()
        set(scope INTERFACE)
        add_library(${target} INTERFACE)
        set_source_files_properties(${headers} PROPERTIES LANGUAGE CXX)
    endif()
    add_library(bfrost::${name} ALIAS ${target})
    target_sources(${target} ${scope}
        FILE_SET HEADERS
        BASE_DIRS ${root}/include
        FILES ${headers})
    set_target_properties(${target} PROPERTIES
        BFROST_LAYER ${arg_LAYER}
        VERIFY_INTERFACE_HEADER_SETS ON)
    target_link_libraries(${target} ${scope} ${arg_PUBLIC_DEPENDS})
    bfrost_link_modules(${name} ${arg_LAYER} ${arg_DEPENDS})
endfunction()
