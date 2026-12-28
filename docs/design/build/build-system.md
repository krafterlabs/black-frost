---
title: "Build System"
description: "The engine.py commands, what each CMake file holds, the presets and how you know a build is right."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Build System

> **Context**: The `engine.py` commands, what each CMake file holds, the presets and how you know a build is right. Up: [Blackfrost](../overview.md). The choice of CMake is in [build and ship](build-and-ship.md#decision-cmake-with-a-python-front-script).

## The short answer

`engine.py` picks a preset and calls CMake and CTest; CMake holds every code rule, three of which fail at configure time, and planted faults prove runtime checks are on. The full system is not built: an earlier module check, canary runner and presets ran once in a throwaway folder on 2026-12-27; snippets changed after review have not run since.

## engine.py

The script uses the Python standard library only, so a fresh machine can run `doctor`.

| Command | Does | Fails when |
|---|---|---|
| `doctor` | checks tool versions against pins | a tool is missing or wrong |
| `fetch` | downloads pinned libraries into the shared cache | a hash differs or is empty |
| `build` | builds host tools, then configures and builds one preset | compile or rule error |
| `run <name>` | builds, then starts it: a project folder runs in the player or editor, an executable target (such as a test program) runs directly | the program exits non-zero |
| `test` | builds, checks that headers compile alone, then runs CTest | any test fails or none ran |
| `check` | format, static analysis, layers, size limits, secrets | any finding |
| `bench` | runs benchmark scenes and compares with a baseline | a gate is passed |
| `cook <project>` | builds assets into packs | a source file is invalid |
| `package <project>` | tests, cooks, builds shipping, packs, smoke tests | any step fails |
| `setup` | writes a game's untracked `CMakeUserPresets.json` on a fresh clone ([how](build-and-ship.md#how-a-game-uses-the-engine)) | the engine path is not found |
| `schema` | prints the command schema | the build fails |
| `new <name>` | writes a game project from a template, with the rule kit: `.claude/CLAUDE.md`, `.claude/rules/`, `.cursor/rules/` and `docs/design/` | the folder exists |

Every command takes `--preset`, `--target`, `--kind`, `--json` and `--verbose`, never prompts, and prints the command it runs.

```bash
python3 tools/engine.py test --kind sanitize
```

This builds the sanitiser preset for your machine and runs its tests.

| Exit code | Meaning |
|---|---|
| 0 | success |
| 1 | build or test failed |
| 2 | wrong arguments |
| 3 | the machine lacks a tool or library |
| 4 | a check or budget failed |

With `--json`, the last line of output is one object, so an agent does not parse compiler text:

```json
{"ok": false, "command": "build", "preset": "engine-mac-development",
 "errors": [{"file": "engine/foundation/core/src/Log.cpp", "line": 42, "message": "unused variable"}]}
```

```text
tools/build/engine_cli/
  __main__.py     arguments and exit codes
  presets.py      reads CMakePresets.json; invents nothing
  process.py      runs one command and parses diagnostics
  report.py       text and JSON output
  commands/       one file per command, each a function returning a report
```

## CMake files

| File | Holds | Never holds |
|---|---|---|
| `CMakeLists.txt`, the only one | `project()` and the includes | targets, source paths, flags, library versions |
| `cmake/configurations.cmake` | build kinds and flags that must match everywhere | per-target options |
| `cmake/warnings.cmake` | the warning list per compiler | code flags |
| `cmake/moduleRules.cmake` | who may depend on whom | anything else |
| `cmake/engineModule.cmake` | `engine_add_module` and its checks | module lists |
| `cmake/engineTest.cmake` | `engine_add_test`, canaries, benches | test lists |
| `cmake/engineShaders.cmake` | `engine_add_shaders` | shader lists |
| `cmake/engineGame.cmake` | `engine_add_game` | engine sources |
| `cmake/libraries.json` | the pins: version, address, hash, licence | logic |
| `cmake/libraries.cmake` | reads the pins and declares the wrappers | logic |
| `cmake/platforms/*.cmake` | link flags and packaging hooks per platform | feature switches |
| `cmake/modules.cmake` | one include line per module, in dependency order | declarations |
| `cmake/modules/<module>.cmake` | that module's target, source paths, tests and benches | another module's targets |
| `cmake/programs/<program>.cmake` | a program or host tool target and its source paths | engine modules |
| `cmake/tests.cmake` | targets for the tests that cross modules | a module's own tests |
| `cmake/layerFixtures/*.cmake` | wrong declarations that must stop the configure | real targets |

No folder of code holds a `CMakeLists.txt` or a `.cmake` file, except `samples/*/` and the game template, which are game projects. Every path in a file under `cmake/` is written from the repository root: `include()` keeps CMake's current source folder there.

The root file is short on purpose:

```cmake
cmake_minimum_required(VERSION 3.28)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "")   # before project()
endif()
project(engine VERSION 0.1.0 LANGUAGES C CXX)

include(cmake/configurations.cmake)          # global flags: before any library
if(EMSCRIPTEN)
  include(cmake/platforms/web.cmake)
elseif(APPLE)
  include(cmake/platforms/macos.cmake)
elseif(WIN32)
  include(cmake/platforms/windows.cmake)
else()
  include(cmake/platforms/linux.cmake)
endif()
include(cmake/warnings.cmake)
include(cmake/libraries.cmake)
include(cmake/moduleRules.cmake)
include(cmake/engineModule.cmake)
include(cmake/engineTest.cmake)
include(cmake/engineShaders.cmake)
include(cmake/engineGame.cmake)

if(ENGINE_LAYER_FIXTURE)                     # set only by tests/layers/run.py
  include(cmake/layerFixtures/${ENGINE_LAYER_FIXTURE}.cmake)
  return()
endif()

enable_testing()
include(cmake/modules.cmake)
if(NOT CMAKE_CROSSCOMPILING)                 # host tools
  include(cmake/programs/shaderCompiler.cmake)
  include(cmake/programs/assetBuilder.cmake)
endif()
if(PROJECT_IS_TOP_LEVEL)
  include(cmake/programs/player.cmake)
  include(cmake/programs/sampleMinimal.cmake)
  include(cmake/tests.cmake)
endif()
```

The order matters: a library fetched before the flags would be built differently. Add each `include` line when its file exists.

A web build cannot run its own tools. `engine.py` first builds the `host-tools` preset natively and passes `ENGINE_HOST_TOOLS_DIR`. Configure stops if it is missing when cross-compiling.

`cmake/modules/core.cmake` also adds `${PROJECT_BINARY_DIR}/generated/include` to `engine_core` and a target that writes `engine/core/base/Version.h` there on every build, only when its text changes, so the commit is never the one from the last configure.

A module file is a declaration and nothing else:

```cmake
# cmake/modules/physics.cmake
engine_add_module(physics LAYER systems
  SOURCES engine/systems/physics/src/world2d/World.cpp
  HEADERS engine/systems/physics/include/engine/physics/World.h
  DEPENDS core math jobs
  PRIVATE_DEPENDS box2d::box2d)
engine_add_test(physics_test SOURCES engine/systems/physics/tests/WorldTest.cpp
  DEPENDS engine::physics)
```

### cmake/configurations.cmake

```cmake
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(ENGINE_KIND "development" CACHE STRING "debug;development;sanitize;profile;shipping")
set(ENGINE_SANITIZER "address" CACHE STRING "address;thread (sanitize kind only)")
option(ENGINE_THREADS "Worker threads; OFF until real workers exist" OFF)
set(ENGINE_GPU "webgpu" CACHE STRING "webgpu;null")
set(ENGINE_RENDERER "default" CACHE STRING "default;null (add next when a rewrite starts)")
if(NOT ENGINE_GPU MATCHES "^(webgpu|null)$" OR NOT ENGINE_RENDERER MATCHES "^(default|null)$")
  message(FATAL_ERROR "Unknown ENGINE_GPU '${ENGINE_GPU}' or ENGINE_RENDERER '${ENGINE_RENDERER}'")
endif()
if(NOT ENGINE_KIND MATCHES "^(debug|development|sanitize|profile|shipping)$")
  message(FATAL_ERROR "Unknown ENGINE_KIND '${ENGINE_KIND}'")
endif()
if(NOT ENGINE_SANITIZER MATCHES "^(address|thread)$")
  message(FATAL_ERROR "Unknown ENGINE_SANITIZER '${ENGINE_SANITIZER}'")
endif()

# Clang on every platform: Apple clang, Emscripten, clang on Linux, clang-cl on Windows.
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "Build with Clang")
endif()
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH engine_root)
add_compile_options("-ffile-prefix-map=${engine_root}=." -ffp-contract=off)
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti>")
# Container bounds checks, for whichever standard library the platform uses.
add_compile_definitions(_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST
  _GLIBCXX_ASSERTIONS _MSVC_STL_HARDENING=1)

#                 asserts profiling dev-tools
set(_debug        1 1 1)
set(_development  1 1 1)
set(_sanitize     1 1 1)
set(_profile      0 1 0)
set(_shipping     0 0 0)
list(GET _${ENGINE_KIND} 0 _asserts)
list(GET _${ENGINE_KIND} 1 _profiling)
list(GET _${ENGINE_KIND} 2 _devtools)
add_compile_definitions(ENGINE_ASSERTS=${_asserts} ENGINE_PROFILING=${_profiling}
  ENGINE_DEV_TOOLS=${_devtools})
if(_asserts)
  add_compile_options(-UNDEBUG)
endif()
if(ENGINE_KIND MATCHES "^(debug|sanitize)$")
  add_compile_options(-ftrivial-auto-var-init=pattern)
else()
  add_compile_options(-ftrivial-auto-var-init=zero)
endif()

if(EMSCRIPTEN)
  add_compile_options(-msimd128)
  if(ENGINE_THREADS)
    add_compile_options(-pthread)    # every object, or shared memory fails to link
    add_link_options(-pthread)
  endif()
endif()

if(ENGINE_KIND STREQUAL "sanitize")
  if(ENGINE_SANITIZER STREQUAL "thread")
    set(_san -fsanitize=thread)
  else()
    set(_san -fsanitize=address,undefined -fno-sanitize-recover=all)
  endif()
  add_compile_options(${_san} -g -fno-omit-frame-pointer)
  add_link_options(${_san})
endif()
```

`ENGINE_GPU` and `ENGINE_RENDERER` choose which folder a module compiles. The public headers stay the same:

```cmake
# cmake/modules/renderer.cmake; gpu.cmake does the same with src/webGpu/ and src/null/
set(dir engine/systems/renderer)
if(ENGINE_RENDERER STREQUAL "null")
  set(sources ${dir}/null/Renderer.cpp)
else()
  set(sources ${dir}/src/api/Renderer.cpp)   # one line per file
endif()
engine_add_module(renderer LAYER systems SOURCES ${sources}
  HEADERS ${dir}/include/engine/renderer/Renderer.h
  DEPENDS core math jobs formats gpu)
```

An unknown value stops the configure, so a typing mistake cannot produce a build with no checks. `ENGINE_ASSERT` follows `ENGINE_ASSERTS`; scopes and the overlay follow `ENGINE_PROFILING`, so the profile kind can measure. The `clang-cl` and MSVC library lines are untried. A game build also maps its own source folder and the library cache with `-ffile-prefix-map`.

### cmake/moduleRules.cmake

```cmake
set(ENGINE_MAY_USE_core     "")
set(ENGINE_MAY_USE_math     core)
set(ENGINE_MAY_USE_jobs     core math)
set(ENGINE_MAY_USE_gpu      core math platform)
set(ENGINE_MAY_USE_renderer core math jobs formats gpu)
set(ENGINE_MAY_USE_bindings core math formats reflect scene assets renderer physics audio animation)
set(ENGINE_MAY_USE_physics  core math jobs)
```

These rows are examples; the file holds one row per module, copied from [the layout](../architecture/layout.md#systems). A new dependency is then a visible one-line change that a reviewer can refuse. Each is set `CACHE INTERNAL ""`, so a function called from a game's folder still sees it.

### cmake/engineModule.cmake

```cmake
function(engine_add_module name)
  cmake_parse_arguments(PARSE_ARGV 1 M "" "LAYER" "SOURCES;HEADERS;DEPENDS;PUBLIC_DEPENDS;PRIVATE_DEPENDS")
  if(M_UNPARSED_ARGUMENTS OR NOT DEFINED ENGINE_RANK_${M_LAYER})
    message(FATAL_ERROR "${name}: bad arguments or LAYER '${M_LAYER}'")
  endif()
  if(NOT DEFINED ENGINE_MAY_USE_${name})
    message(FATAL_ERROR "${name}: add a row to cmake/moduleRules.cmake")
  endif()
  if(M_PRIVATE_DEPENDS MATCHES "(^|;)engine(::|_)")
    message(FATAL_ERROR "${name}: engine modules go in DEPENDS, not PRIVATE_DEPENDS")
  endif()
  foreach(lib IN LISTS M_PUBLIC_DEPENDS)
    if(NOT lib STREQUAL "glm::glm")
      message(FATAL_ERROR "${name}: only glm::glm may appear in public headers")
    endif()
  endforeach()
  set(dir ${PROJECT_SOURCE_DIR}/engine/${M_LAYER}/${name})
  if(M_SOURCES)
    add_library(engine_${name} STATIC ${M_SOURCES})
    set(scope PUBLIC)
    target_include_directories(engine_${name} PRIVATE ${dir}/src)
    engine_warnings(engine_${name})
  else()                                       # header-only
    if(M_PRIVATE_DEPENDS)
      message(FATAL_ERROR "${name}: a header-only module has no private libraries")
    endif()
    add_library(engine_${name} INTERFACE)
    set(scope INTERFACE)
  endif()
  add_library(engine::${name} ALIAS engine_${name})
  set_target_properties(engine_${name} PROPERTIES ENGINE_LAYER ${M_LAYER})
  target_sources(engine_${name} ${scope} FILE_SET HEADERS BASE_DIRS ${dir}/include FILES ${M_HEADERS})
  target_link_libraries(engine_${name} ${scope} ${M_PUBLIC_DEPENDS})
  foreach(dep IN LISTS M_DEPENDS)
    if(NOT dep IN_LIST ENGINE_MAY_USE_${name})
      message(FATAL_ERROR "${name} may not depend on ${dep} (cmake/moduleRules.cmake)")
    endif()
    if(NOT TARGET engine::${dep})
      message(FATAL_ERROR "${name}: ${dep} is not added yet; add modules in dependency order")
    endif()
    get_target_property(dep_layer engine_${dep} ENGINE_LAYER)
    if(ENGINE_RANK_${dep_layer} GREATER ENGINE_RANK_${M_LAYER})
      message(FATAL_ERROR "${name} (${M_LAYER}) may not depend upwards on ${dep} (${dep_layer})")
    endif()
    target_link_libraries(engine_${name} ${scope} engine::${dep})
  endforeach()
  if(M_PRIVATE_DEPENDS)
    target_link_libraries(engine_${name} PRIVATE ${M_PRIVATE_DEPENDS})
  endif()
  set_target_properties(engine_${name} PROPERTIES VERIFY_INTERFACE_HEADER_SETS ON)
endfunction()
```

`ENGINE_RANK_foundation`, `_systems` and `_framework` are 1, 2 and 3, set `CACHE INTERNAL` above the function. A module may also write `HEADERS` for none, when it is all private.

### cmake/expectCrash.cmake

A canary is a small program with a planted fault. It must die with the expected message.

```cmake
execute_process(COMMAND ${EMULATOR} "${PROGRAM}" RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(result STREQUAL "0")
  message(FATAL_ERROR "${PROGRAM} finished normally: the check it tests is off")
endif()
if(NOT "${out}${err}" MATCHES "${TEXT}")
  message(FATAL_ERROR "${PROGRAM} failed for another reason: ${result}\n${out}${err}")
endif()
```

A container bounds trap prints nothing, so the script also accepts two more texts. Add before the last check:

```cmake
if(DEFINED ABSENT AND "${out}${err}" MATCHES "${ABSENT}")
  message(FATAL_ERROR "${PROGRAM} ran past the fault: ${ABSENT}")
endif()
```

CTest's own `WILL_FAIL` is not enough, because a crash still counts as a failure.

### cmake/engineTest.cmake and warnings.cmake

```cmake
# engine_add_test(name SOURCES ... DEPENDS ... [EXPECT_CRASH text] [ABSENT text])
function(engine_add_test name)
  cmake_parse_arguments(PARSE_ARGV 1 T "" "EXPECT_CRASH;ABSENT" "SOURCES;DEPENDS")
  add_executable(${name} ${T_SOURCES})
  target_link_libraries(${name} PRIVATE ${T_DEPENDS})
  engine_warnings(${name})
  if(DEFINED T_EXPECT_CRASH)
    set(absent)
    if(DEFINED T_ABSENT)
      set(absent "-DABSENT=${T_ABSENT}")
    endif()
    add_test(NAME ${name} COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:${name}>
      "-DEMULATOR=${CMAKE_CROSSCOMPILING_EMULATOR}" "-DTEXT=${T_EXPECT_CRASH}" ${absent}
      -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/expectCrash.cmake)
  else()
    target_link_libraries(${name} PRIVATE doctest::doctest)
    add_test(NAME ${name} COMMAND ${name})
  endif()
  if(EMSCRIPTEN)
    engine_web_link(${name})
    target_link_options(${name} PRIVATE -sEXIT_RUNTIME=1)
  endif()
  set_tests_properties(${name} PROPERTIES TIMEOUT 60)
endfunction()
```

A test source defines doctest's `main` itself, with `DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN` and `DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS`. Canaries have their own `main`.

```cmake
option(ENGINE_WERROR "Warnings are errors" ${PROJECT_IS_TOP_LEVEL})

function(engine_warnings target)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion
    -Wshadow -Wold-style-cast -Wnon-virtual-dtor -Woverloaded-virtual -Wimplicit-fallthrough
    -Wnull-dereference -Wdouble-promotion -Wundef -Wthread-safety -Wframe-larger-than=16384)
  set_target_properties(${target} PROPERTIES COMPILE_WARNING_AS_ERROR ${ENGINE_WERROR})
endfunction()
```

Directory-wide link options in the engine's folder would not reach a game's program, so `cmake/platforms/web.cmake` defines `engine_web_link(target)`, called by `engine_add_test` and `engine_add_game`. It adds `-sALLOW_MEMORY_GROWTH` until a game sets its [fixed size](performance.md#memory).

## Presets

A preset pairs a platform with a kind and sets nothing else.

```json
{
  "version": 8,
  "configurePresets": [
    { "name": "base", "hidden": true, "binaryDir": "${sourceDir}/build/${presetName}" },
    { "name": "mac", "hidden": true, "inherits": "base",
      "condition": { "type": "equals", "lhs": "${hostSystemName}", "rhs": "Darwin" } },
    { "name": "engine-mac-development", "inherits": "mac",
      "cacheVariables": { "ENGINE_KIND": "development", "CMAKE_BUILD_TYPE": "RelWithDebInfo" } }
  ],
  "buildPresets": [ { "name": "engine-mac-development", "configurePreset": "engine-mac-development" } ],
  "testPresets": [
    { "name": "engine-mac-development", "configurePreset": "engine-mac-development",
      "output": { "outputOnFailure": true }, "execution": { "noTestsAction": "error" } }
  ]
}
```

Web presets set `"toolchainFile": "$env{EMSCRIPTEN_ROOT}/cmake/Modules/Platform/Emscripten.cmake"`. `engine.py` sets the variable to the output of `em-config EMSCRIPTEN_ROOT`; an editor needs it set the same way. The location of `emcc` is not enough: Homebrew puts a wrapper in `bin/` and the CMake files under `libexec/`.

The thread sanitiser has its own preset, `engine-mac-sanitize-thread` (`ENGINE_KIND` `sanitize`, `ENGINE_SANITIZER` `thread`), run as `engine.py test --kind sanitize-thread`. It is used from the step that adds real workers.

`noTestsAction` stops an empty test run from passing. Preset names are `engine-<platform>-<kind>`, with `<platform>` one of `mac`, `web`, `windows` or `linux`. Web presets add the Emscripten toolchain file. Once real workers exist `ENGINE_THREADS` turns ON and `engine-web-single-<kind>` presets turn it off for hosts without the isolation headers; `host-tools` builds the native tools.

## Running on the web

`engine.py run --target web` builds, then serves the build folder on `127.0.0.1` on a free port and prints the address. It uses Python's `http.server` and adds two headers that threads need, `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp`, and serves `.wasm` as `application/wasm`. The page is a small HTML shell with one canvas, passed to the link with `--shell-file`: a test shell in `platform/tests/` from step 2, `player/web/shell.html` from step 7. Single-threaded builds need neither header. A phone needs HTTPS: run `ngrok http <port>` against this server, which adds TLS (the address is public, so stop it after testing).

## Libraries

Pins live in one file, `cmake/libraries.json`, so CMake and `engine.py` cannot disagree:

```json
{ "glm": { "version": "1.0.1",
           "url": "https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz",
           "sha256": "", "licence": "MIT" } }
```

CMake reads it with `string(JSON ...)`, then:

```cmake
FetchContent_Declare(glm URL "${glm_url}" URL_HASH SHA256=${glm_sha256} SYSTEM EXCLUDE_FROM_ALL)
```

[Dawn, SDL3 and the shader tools](libraries.md) need more than this and have their own note.

`SYSTEM` keeps a library's warnings out of your build. Every entry has a hash and a licence line. `fetch` fails on an empty hash; only `engine.py fetch --pin <name>` computes one, for you to compare with a second source. A tag can be moved, so prefer a release asset or a commit address; a tag archive rests on the hash alone.

`engine.py fetch` unpacks each library into a cache outside the checkout, in a folder named by its hash. `libraries.cmake` points `FETCHCONTENT_SOURCE_DIR_<NAME>` at that folder and stops with "run engine.py fetch" if it is missing. So a build never downloads, also from an IDE, and each preset keeps its own build folders.

## Shaders and games

`engine_add_shaders(renderer_raster engine/systems/renderer/src/paths/raster/shaders/Opaque.hlsl ...)`, in `cmake/modules/renderer.cmake`, adds one custom command per file: HLSL to SPIR-V, then WGSL. Its inputs include every `.hlsl` it includes, so editing a shared file rebuilds its users. Output goes to the build folder as data plus a binding table. The renderer's own shaders are linked into it; a game's shaders reach it through [`CreateShader`](../lld/renderer.md#the-public-api).

`engine_add_game(my_game MODULE src/MainModule.cpp SOURCES ... ASSETS assetsSrc)`, in the game's `cmake/game.cmake`, creates the game library, the player program and, in development kinds, the editor. It adds a cook step that packaging runs. [Using the engine from a game](build-and-ship.md#how-a-game-uses-the-engine) shows the preset include.

## How you know a build is right

| Claim | Proof |
|---|---|
| Dependencies follow the table | configure fails; `tests/layers/run.py` configures each wrong fixture in `cmake/layerFixtures/` and requires failure |
| Every include is declared | a scan compares `#include <engine/...>` with `DEPENDS` |
| Public headers compile alone | build `all_verify_interface_header_sets` |
| Checks are really on | canaries: assertion, out-of-bounds read, container bounds |
| Tests actually ran | `noTestsAction: error` |
| Shipping has no developer code | a [scan](../lld/debug.md#proof-that-shipping-cannot-enable-it) of the link map and symbols finds no `remote`, `editor`, `debug` or ImGui, and does find `debug` in development |
| Sizes are within budget | the packager reads the [budgets](performance.md#budgets) |
| The same source gives the same output | build twice, compare hashes; not yet tried |
| All platforms work | continuous integration (CI) builds every preset; needs a Git remote |

The header check finds a header that forgets an include, even when every `.cpp` happens to include the missing one first.

## Decision: the script holds no build knowledge

- **What:** `engine.py` reads presets and calls CMake and CTest.
- **Why:** an editor such as Xcode or Visual Studio must get the same build. Rejected: flags computed in Python, because the IDE would build something else.
- **How:** a new flag goes in `cmake/`, a new pairing in the presets.
- **Impact:** some commands need a preset before they can exist.

## Decision: the dependency table is code

- **What:** `cmake/moduleRules.cmake` lists what each module may use.
- **Why:** a layer number alone lets `physics` use `renderer`. Rejected: review only, because an agent's change can be large.
- **How:** `engine_add_module` checks each `DEPENDS`.
- **Impact:** adding a dependency is two lines in two files.

## Decision: one CMakeLists.txt, every target under cmake/

Supersedes: one `CMakeLists.txt` in each module, program and test folder.

- **What:** the repository has one `CMakeLists.txt`, at its root. Every module, program and test target is defined in a file under `cmake/`, with its source paths. No code folder holds a CMake file. A game repository follows the same rule.
- **Why:** you chose it on 2026-12-27, so that the codebase is not mixed with CMake. Rejected: a `CMakeLists.txt` in each folder.
- **How:** the root file includes `cmake/modules.cmake`, the program files and `cmake/tests.cmake`; the `cmake place` [check rule](safety-and-testing.md#rules-from-step-1) rejects a stray file.
- **Impact:** source paths are long, and adding or moving a source file means editing a file away from it.

## Decision: warnings are errors only when the engine is built alone

- **What:** `ENGINE_WERROR` defaults to `PROJECT_IS_TOP_LEVEL`.
- **Why:** a game on a newer compiler must still build. Rejected: always on.
- **How:** CI builds the engine as the top project.
- **Impact:** a warning can reach a game's build until CI catches it.

## Key takeaways

- A check is trusted once a planted fault has fired it; a wrong name stops the configure, never falls back.
