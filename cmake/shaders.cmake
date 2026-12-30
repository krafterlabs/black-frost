# - Builds one shader stage: HLSL to SPIR-V, checked, then to GLSL.
# - One shader source serves desktop and web, so the two cannot drift apart.
# - A broken shader fails the build instead of the game.

find_program(BFROST_GLSLANG glslang NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_program(BFROST_SPIRV_CROSS spirv-cross NO_CMAKE_FIND_ROOT_PATH REQUIRED)

# Turns one HLSL shader stage into a C++ header the target can include.
function(bfrost_add_shader target name file stage entry)
    set(engine_shaders ${PROJECT_SOURCE_DIR}/source/shaders)
    cmake_path(ABSOLUTE_PATH file BASE_DIRECTORY ${engine_shaders})
    cmake_path(GET file PARENT_PATH folder)
    set(made ${PROJECT_BINARY_DIR}/generated/shaders)
    file(GLOB includes CONFIGURE_DEPENDS
        ${engine_shaders}/common/*.hlsli ${folder}/common/*.hlsli)

    set(dialect --version 330 --no-es)
    if(EMSCRIPTEN)
        set(dialect --version 100 --es)
    endif()

    if(stage STREQUAL "vert")
        set(names
            in 0 vertexPosition in 2 vertexNormal in 3 vertexColor out 0 vWorld out 1 vNormal out 2 vTint)
    else()
        set(names in 0 vWorld in 1 vNormal in 2 vTint)
    endif()
    set(renames "")
    while(names)
        list(POP_FRONT names way at as)
        list(APPEND renames --rename-interface-variable ${way} ${at} ${as})
    endwhile()

    add_custom_command(OUTPUT ${made}/${name}.h
        COMMAND ${CMAKE_COMMAND} -E make_directory ${made}
        COMMAND ${BFROST_GLSLANG} --quiet -D -V --target-env vulkan1.0 --spirv-val -S ${stage} -e ${entry}
            -I${engine_shaders} -o ${made}/${name}.spv ${file}
        COMMAND ${BFROST_SPIRV_CROSS} ${made}/${name}.spv ${dialect} --flatten-ubo
            ${renames} --output ${made}/${name}.glsl
        COMMAND ${CMAKE_COMMAND} -DBFROST_GLSL=${made}/${name}.glsl -DBFROST_NAME=${name}
            -DBFROST_HEADER=${made}/${name}.h -P ${PROJECT_SOURCE_DIR}/cmake/scripts/embedShader.cmake
        DEPENDS ${file} ${includes} ${PROJECT_SOURCE_DIR}/cmake/scripts/embedShader.cmake
        VERBATIM)
    target_sources(${target} PRIVATE ${made}/${name}.h)
    target_include_directories(${target} PRIVATE ${PROJECT_BINARY_DIR}/generated)
endfunction()
