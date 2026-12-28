---
description: Build files, targets, presets and dependencies; use when changing any CMake file.
paths:
  - "CMakeLists.txt"
  - "**/*.cmake"
  - "CMakePresets.json"
  - "cmake/**"
---

# CMake

> **Context**: How targets are declared, built and configured. Part of the [engine rules](engine.md).

**Governs:** `CMakeLists.txt`, every `.cmake` file, `CMakePresets.json` and `cmake/`.

**Does not govern:** where source files sit ([files and modules](files-and-modules.md)), test design ([testing](testing.md)).

## Folder layout

```text
CMakeLists.txt  CMakePresets.json
cmake/
  configurations.cmake  warnings.cmake  moduleRules.cmake  libraries.cmake  libraries.json
  engineModule.cmake  engineTest.cmake  engineShaders.cmake  engineGame.cmake
  expectCrash.cmake  modules.cmake  tests.cmake
  modules/<module>.cmake  programs/<program>.cmake
  platforms/{web,macos,windows,linux}.cmake  layerFixtures/*.cmake
```

## Short answer

1. One `CMakeLists.txt`; everything else in `cmake/`.
2. Declare with `engine_add_*`.
3. List every source file by name.
4. A new dependency is a row in `moduleRules.cmake`.
5. A wrong value stops the configure.

## Which file holds what

| File under `cmake/` | Holds | Never holds |
|---|---|---|
| `CMakeLists.txt` (at the root) | `project()` and includes | targets, sources, flags, versions |
| `configurations.cmake` | build kinds and flags that must match everywhere | per-target options |
| `warnings.cmake` | the warning list | code flags |
| `moduleRules.cmake` | who may depend on whom | anything else |
| `engineModule.cmake`, `engineTest.cmake`, `engineShaders.cmake`, `engineGame.cmake` | the `engine_add_*` functions | lists of modules, tests or shaders |
| `libraries.json` / `libraries.cmake` | pins / wrappers that read them | logic / pins |
| `platforms/*.cmake` | link flags and packaging hooks | feature switches |
| `modules.cmake` | one include per module, in dependency order | declarations |
| `modules/<module>.cmake` | that module's target, sources, tests, shaders | other modules' targets |
| `programs/<program>.cmake` | one program or host tool | engine modules |
| `tests.cmake` | cross-module tests | a module's own tests |
| `layerFixtures/*.cmake` | wrong declarations that must fail | real targets |

## Rules

### CMK-01 · MUST keep one `CMakeLists.txt`, at the root

**Why:** you chose to keep CMake out of code folders, and `include()` paths are written from the root.

```cmake
add_subdirectory(engine/systems/physics)          # Bad
include(cmake/modules/physics.cmake)              # Good
```

**Checked by:** `engine.py check` cmake-place rule (not built). **Source:** [decision](../../../docs/design/build/build-system.md#decision-one-cmakeliststxt-every-target-under-cmake)

### CMK-02 · MUST declare modules, tests, shaders and games with `engine_add_*`

**Why:** the functions check layers, rules and warnings; a raw target skips them.

```cmake
add_library(engine_physics STATIC ${sources})                  # Bad
engine_add_module(physics LAYER systems                        # Good
  SOURCES engine/systems/physics/src/world2d/World.cpp
  HEADERS engine/systems/physics/include/engine/physics/World.h
  DEPENDS core math jobs
  PRIVATE_DEPENDS box2d::box2d)
```

**Checked by:** a test that rejects other target commands (not built). **Source:** [CMake files](../../../docs/design/build/build-system.md#cmake-files)

### CMK-03 · MUST list every source file by name, never `file(GLOB)`

**Why:** adding a file changes no CMake file, so the build does not learn of it.

```cmake
file(GLOB sources engine/systems/physics/src/*.cpp)        # Bad
set(sources engine/systems/physics/src/world2d/World.cpp)  # Good
```

**Checked by:** review. **Source:** [^1]

### CMK-04 · MUST use target-based commands for what belongs to one target

**Why:** directory-wide settings leak into libraries and games.

```cmake
include_directories(engine/systems/physics/src)                         # Bad
target_include_directories(engine_physics PRIVATE engine/systems/physics/src)   # Good
```

**Checked by:** review. **Source:** [^2]

### CMK-05 · MUST choose the link scope by who needs the dependency

| Scope | When |
|---|---|
| `PRIVATE` | used only in the `.cpp` and private headers |
| `PUBLIC` | named in this target's public headers and used to build it |
| `INTERFACE` | users need it, the target compiles nothing (header-only) |

In `engine_add_module`: engine modules go in `DEPENDS`, third-party in `PRIVATE_DEPENDS`, and only `glm::glm` in `PUBLIC_DEPENDS`.

**Why:** a needless `PUBLIC` spreads a library to every user; a missing one breaks their compile.

```cmake
target_link_libraries(engine_gpu PUBLIC dawn::webgpu_dawn)     # Bad
target_link_libraries(engine_gpu PRIVATE dawn::webgpu_dawn)    # Good
```

**Checked by:** configure rejects the wrong lists (not built). **Source:** [engineModule](../../../docs/design/build/build-system.md#cmakeenginemodulecmake), [^2]

### CMK-06 · MUST add a row to `moduleRules.cmake` for each new module or dependency, and say why

**Why:** a layer number alone lets `physics` use `renderer`.

```cmake
set(ENGINE_MAY_USE_physics core math jobs)     # Good: a visible one-line change
```

**Checked by:** configure; `tests/layers` with wrong fixtures (not built). **Source:** [decision](../../../docs/design/build/build-system.md#decision-the-dependency-table-is-code)

### CMK-07 · MUST add things in these places

| To add | Do |
|---|---|
| module | folder, `cmake/modules/<module>.cmake`, one include in `modules.cmake`, one rules row |
| program | `cmake/programs/<program>.cmake`, one include in the root |
| test | `engine_add_test` in the module's file, or in `tests.cmake` if it crosses modules |
| shader | `engine_add_shaders` line in the module's file |
| library | entry in `libraries.json`, a wrapper if it lacks CMake |
| build kind | `ENGINE_KIND` handling and presets |

```cmake
engine_add_test(physics_test SOURCES engine/systems/physics/tests/WorldTest.cpp
  DEPENDS engine::physics)
engine_add_shaders(renderer_raster engine/systems/renderer/src/paths/raster/shaders/Opaque.hlsl)
```

**Why:** anything added elsewhere is missed by checks and other builds.

**Checked by:** review. **Source:** [how to add things](../../../docs/design/build/build-and-ship.md#how-to-add-things)

### CMK-08 · MUST set global compile flags and definitions only in `configurations.cmake`

It is included before any library.

**Why:** threads, SIMD, exceptions, RTTI and `-ffp-contract=off` must match in every object, or the link or replays break.

```cmake
add_compile_options(-pthread)     # Bad in cmake/modules/jobs.cmake
```

```cmake
if(ENGINE_THREADS)                # Good: in configurations.cmake
  add_compile_options(-pthread)
  add_link_options(-pthread)
endif()
```

**Checked by:** review. **Source:** [configurations](../../../docs/design/build/build-system.md#cmakeconfigurationscmake)

### CMK-09 · MUST set warnings only through `engine_warnings`

Warnings are errors only when the engine is the top project (`ENGINE_WERROR`).

**Why:** a game on a newer compiler must still build, and third-party code must not fail yours.

```cmake
add_compile_options(-Werror)                  # Bad
engine_warnings(engine_physics)               # Good
```

**Checked by:** CI builds the engine alone (needs a remote). **Source:** [warnings](../../../docs/design/build/build-system.md#cmakeenginetestcmake-and-warningscmake)

### CMK-10 · MUST build with Clang and stop the configure otherwise

**Why:** one warning list and one behaviour; `clang-cl` on Windows.

```cmake
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  message(FATAL_ERROR "Build with Clang")
endif()
```

**Checked by:** configure. **Source:** [configurations](../../../docs/design/build/build-system.md#cmakeconfigurationscmake)

### CMK-11 · MUST keep the five build kinds and their checks

| Kind | Asserts | Profiling | Dev tools |
|---|---|---|---|
| debug, development, sanitize | yes | yes | yes |
| profile | no | yes | no |
| shipping | no | no | no |

`ENGINE_SANITIZER` is `address` (with undefined) or `thread`, never both. Keep assertions on in sanitize (`-UNDEBUG`).

**Why:** a sanitiser build without assertions passes while checking less.

```cmake
set(CMAKE_BUILD_TYPE Release)                           # Bad for sanitize
if(_asserts) add_compile_options(-UNDEBUG) endif()      # Good
```

**Checked by:** canaries (not built). **Source:** [build kinds](../../../docs/design/build/build-and-ship.md#five-build-kinds)

### CMK-12 · MUST stop the configure on an unknown value, with a message that names it

**Why:** a typo must not produce a build with no checks.

```cmake
if(NOT ENGINE_KIND MATCHES "^(debug|development|sanitize|profile|shipping)$")
  message(FATAL_ERROR "Unknown ENGINE_KIND '${ENGINE_KIND}'")
endif()
```

**Checked by:** configure. **Source:** [configurations](../../../docs/design/build/build-system.md#cmakeconfigurationscmake)

### CMK-13 · MUST require CMake 3.28 as the first line

**Why:** older versions fail later with confusing errors; preset version 8 needs it.

```cmake
cmake_minimum_required(VERSION 3.28)
```

**Checked by:** configure. **Source:** [root file](../../../docs/design/build/build-system.md#cmake-files), [^3]

### CMK-14 · MUST commit `CMakePresets.json` and never `CMakeUserPresets.json`

A preset only pairs a platform with a kind, named `engine-<platform>-<kind>`.

**Why:** the user file holds machine paths.

```json
{ "name": "engine-mac-development", "inherits": "mac",
  "cacheVariables": { "ENGINE_KIND": "development", "CMAKE_BUILD_TYPE": "RelWithDebInfo" } }
```

**Checked by:** `.gitignore`; review. **Source:** [presets](../../../docs/design/build/build-system.md#presets), [^3]

### CMK-15 · MUST pin each library in `libraries.json` with version, hash and licence

Link it through a namespaced target. Builds never download; `engine.py fetch` does.

**Why:** a moved tag changes your program, and a missing licence blocks a release.

```cmake
FetchContent_Declare(glm GIT_TAG master)                                             # Bad
FetchContent_Declare(glm URL "${glm_url}" URL_HASH SHA256=${glm_sha256} SYSTEM EXCLUDE_FROM_ALL)   # Good
```

**Checked by:** `fetch` fails on an empty hash (not built). **Source:** [libraries](../../../docs/design/build/build-system.md#libraries), [^4]

### CMK-16 · MUST build host tools natively before a cross-compile

**Why:** a web build cannot run its own shader compiler.

```cmake
if(CMAKE_CROSSCOMPILING AND NOT ENGINE_HOST_TOOLS_DIR)
  message(FATAL_ERROR "Set ENGINE_HOST_TOOLS_DIR: build the host-tools preset first")
endif()
```

**Checked by:** configure. **Source:** [root file](../../../docs/design/build/build-system.md#cmake-files)

### CMK-17 · MUST NOT use `CMAKE_SOURCE_DIR` or `${fileDir}` in engine files

Use `PROJECT_SOURCE_DIR` or `CMAKE_CURRENT_FUNCTION_LIST_DIR`.

**Why:** inside a game they point at the game.

```cmake
include(${CMAKE_SOURCE_DIR}/cmake/warnings.cmake)     # Bad
include(${PROJECT_SOURCE_DIR}/cmake/warnings.cmake)   # Good
```

**Checked by:** CI builds `samples/minimal` from outside (needs a remote). **Source:** [using the engine](../../../docs/design/build/build-and-ship.md#how-a-game-uses-the-engine)

### CMK-18 · MUST write `PUBLIC`, `PRIVATE` or `INTERFACE` on every `target_` command

**Why:** without it the reader cannot tell who receives the setting.

```cmake
target_link_libraries(player engine::app)            # Bad
target_link_libraries(player PRIVATE engine::app)    # Good
```

**Checked by:** review.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| CMK-01 | `samples/*/` and the game template: game projects with their own root file | nothing |
| CMK-02 | `libraries.cmake` wrappers; host tools in `cmake/programs/` | a line saying why no `engine_add_*` fits |

## Checklist

- [ ] New sources are listed; new dependency has a row and a reason.
- [ ] Configure succeeds on each preset you can run, and you named the rest.

```bash
cmake --preset engine-mac-development && cmake --build --preset engine-mac-development
```

```bash
ctest --preset engine-mac-development
```

The CMake system is designed, not built.

## References

- [Build system](../../../docs/design/build/build-system.md), [build and ship](../../../docs/design/build/build-and-ship.md), [libraries](../../../docs/design/build/libraries.md)
- Siblings: [files and modules](files-and-modules.md), [testing](testing.md)

## Footnotes

[^1]: [CMake `file(GLOB)` note](https://cmake.org/cmake/help/latest/command/file.html#glob)
[^2]: [CMake build system](https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html)
[^3]: [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html)
[^4]: [CMake using dependencies](https://cmake.org/cmake/help/latest/guide/using-dependencies/index.html)
