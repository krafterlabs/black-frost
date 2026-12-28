cmake_minimum_required(VERSION 3.28)
project(web3d_engine CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
option(ENGINE_THREADS "Use worker threads on the web (needs cross-origin isolation)" ON)

include(FetchContent)
FetchContent_Declare(glm URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz SYSTEM)
FetchContent_MakeAvailable(glm)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(SHADER_HEADER ${CMAKE_BINARY_DIR}/generated/shaders.hpp)
file(GLOB SHADER_SOURCES ${CMAKE_SOURCE_DIR}/shaders/*.hlsl)
add_custom_command(
  OUTPUT ${SHADER_HEADER}
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/build_shaders.py ${CMAKE_SOURCE_DIR}/shaders ${SHADER_HEADER}
  DEPENDS ${SHADER_SOURCES} ${CMAKE_SOURCE_DIR}/tools/build_shaders.py
  VERBATIM)

add_library(procedural STATIC src/procedural/terrain.cpp src/physics/world.cpp)
target_include_directories(procedural PUBLIC src)
target_link_libraries(procedural PUBLIC glm::glm)

add_executable(engine src/app/main.cpp src/render/renderer.cpp ${SHADER_HEADER})
target_include_directories(engine PRIVATE src ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(engine PRIVATE procedural)
target_compile_options(engine PRIVATE -Wall -Wextra)
target_compile_options(procedural PRIVATE -Wall -Wextra -Werror)

include(CheckIPOSupported)
check_ipo_supported(RESULT ipo)
if(ipo)
  set_target_properties(engine procedural PROPERTIES INTERPROCEDURAL_OPTIMIZATION ON)
endif()

if(EMSCRIPTEN)
  set(web_flags --use-port=emdawnwebgpu --use-port=sdl3 -msimd128)
  if(ENGINE_THREADS)
    list(APPEND web_flags -pthread)
  endif()
  target_compile_options(procedural PUBLIC ${web_flags})
  target_link_options(engine PRIVATE ${web_flags} -sINITIAL_MEMORY=268435456 -sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=2147483648 -Wno-pthreads-mem-growth
    -sENVIRONMENT=web,worker --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html)
  if(ENGINE_THREADS)
    target_link_options(engine PRIVATE -sPTHREAD_POOL_SIZE=8)
  endif()
  set_target_properties(engine PROPERTIES SUFFIX .html OUTPUT_NAME index)
else()
  find_package(Threads REQUIRED)
  find_package(Dawn REQUIRED)
  find_package(SDL3 REQUIRED CONFIG)
  target_link_libraries(engine PRIVATE dawn::webgpu_dawn SDL3::SDL3)
  enable_testing()
  add_executable(terrain_test tests/terrain_test.cpp)
  target_link_libraries(terrain_test PRIVATE procedural)
  add_test(NAME terrain COMMAND terrain_test)
  add_executable(physics_test tests/physics_test.cpp)
  target_link_libraries(physics_test PRIVATE procedural)
  add_test(NAME physics COMMAND physics_test)
endif()
