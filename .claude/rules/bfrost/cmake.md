---
description: Build files, targets, presets and dependencies; use when changing any CMake file.
paths:
  - "CMakeLists.txt"
  - "**/*.cmake"
  - "CMakePresets.json"
  - "cmake/**"
---

# CMake

How targets are declared, built and configured. Part of the [engine rules](bfrost.md).

**Does not govern:** where source files sit ([files and modules](files-and-modules.md)), test design ([testing](testing.md)).

Design: [Build system](../../../docs/design/build/build-system.md), [build and ship](../../../docs/design/build/build-and-ship.md), [stack](../../../docs/design/research/stack.md#pinned-versions).

## Folder layout

Each file and its job: [build system](../../../docs/design/build/build-system.md#cmake-files). Add to these files; do not add a file per module or per platform.

## Rules

- **CMK-20 · MUST** give each CMake file one job, and start it with three or four bullets, at most 500 characters, saying what it is and what problem it solves. A second job belongs in a second file. Put one line above each function saying what it does. No other CMake comment is allowed (ENG-05). *Check: review.*
- **CMK-21 · MUST** use CMake only to compile and test C++. Fetching libraries, installing tools, running programs and cleaning are in `./bfrost` and `tools/`, in Python. Each tool then has one job, and a setup step does not need a configured build. *Check: review.*
- **CMK-22 · MUST** keep all CMake for building or packaging a game in `cmake/game/`. Engine CMake never names it, and it reads only the installed engine package. The two builds then change apart. *Check: `tools/rules.py`.*
- **CMK-01 · MUST** keep one `CMakeLists.txt` for the engine, at the root; the game build's is `cmake/game/CMakeLists.txt`. You chose to keep CMake out of code folders, and `include()` paths are written from the root. *Check: review (no automated check yet).*
- **CMK-19 · MUST** indent CMake by 4 spaces, as every other source file here, and start every global variable, function and target of ours with `BFROST_` or `bfrost_`. A variable local to a function is short lower case, such as `target`. The prefix then marks what other files can see. *Check: review.*
- **CMK-02 · MUST** declare engine modules with `bfrost_add_module`. It checks the layer, sets the warnings and verifies headers; a raw `add_library` skips all three. Tests use `bfrost_add_program`. *Check: review.*

  ```cmake
  add_library(bfrost_physics STATIC ${sources})                  # Bad
  bfrost_add_module(physics LAYER systems DEPENDS base math jobs)  # Good
  ```

- **CMK-03 · MUST** let CMake find a module's `src/*.cpp` and `include/*.h`, and each `tests/<module>/*Test.cpp`, with `file(GLOB ... CONFIGURE_DEPENDS)`. Adding a file then needs no CMake edit. Do not glob anywhere else. *Check: the build reconfigures when a file appears.*
- **CMK-04 · MUST** use target-based commands for what belongs to one target. Directory-wide settings leak into libraries and games.
- **CMK-05 · MUST** choose the link scope by who needs the dependency. In `bfrost_add_module`: engine modules go in `DEPENDS`, third-party in `PRIVATE_DEPENDS`, and only `glm::glm` in `PUBLIC_DEPENDS`. A needless `PUBLIC` spreads a library to every user; a missing one breaks their compile. `bfrost_add_module` builds only modules with a `.cpp`: add header-only support with the first module that needs it.

  | Scope | When |
  |---|---|
  | `PRIVATE` | used only in the `.cpp` and private headers |
  | `PUBLIC` | named in this target's public headers and used to build it |
  | `INTERFACE` | users need it, the target compiles nothing (header-only) |

  ```cmake
  target_link_libraries(bfrost_gpu PUBLIC dawn::webgpu_dawn)     # Bad
  target_link_libraries(bfrost_gpu PRIVATE dawn::webgpu_dawn)    # Good
  ```

- **CMK-06 · MUST** keep the modules in `engine.cmake` in the order of [the layout](../../../docs/design/build/layout.md#who-may-depend-on-whom), and add only a dependency its table allows, saying why. A module can use only modules listed above it, so `physics` cannot use `renderer`. *Check: configure stops an upward or out-of-order dependency; review for the rest; `bfrost_layer_*` tests with wrong fixtures.*
- **CMK-07 · MUST** add things in these places. Anything added elsewhere is missed by checks and other builds.

  | To add | Do |
  |---|---|
  | source or header | put it in the module's folder; nothing else |
  | test | `tests/<module>/<name>Test.cpp`; nothing else |
  | module | folder, then one `bfrost_add_module` line in `engine.cmake` |
  | game or sample | nothing: they are not part of this build ([decision 110](../../../docs/design/build/build-system.md#decision-cmake-builds-the-engine-and-the-runtime-only)) |
  | crash test | its target in `tests.cmake` |
  | library | submodule in `vendor/`, its target in `libraries.cmake` |
  | build kind | the two switches in `settings.cmake`; the compiler file turns them into flags |
  | compiler | `cmake/compiler/<name>.cmake`, one branch in `settings.cmake` |
  | platform | a branch in `settings.cmake` |

- **CMK-08 · MUST** set global compile flags and definitions only in `settings.cmake` and the compiler file. It is included before any library. Threads, SIMD, exceptions, RTTI and `-ffp-contract=off` must match in every object, or the link or replays break.
- **CMK-09 · MUST** set warnings only through `bfrost_warnings`. Warnings are errors only when the engine is the top project (`BFROST_WERROR`). A game on a newer compiler must still build, and third-party code must not fail yours. *Check: CI builds the engine alone (needs a remote).*
- **CMK-10 · MUST** build with Clang and stop the configure otherwise. One warning list and one behaviour; `clang-cl` on Windows. *Check: configure.*
- **CMK-11 · MUST** keep three configurations, `debug`, `release` and `dist`, each with its checks ([decision 103](../../../docs/design/build/build-system.md#decision-debug-release-and-dist-as-hazel-lays-them-out), [112](../../../docs/design/build/build-system.md#decision-keep-only-what-the-current-work-uses)). Keep assertions on everywhere but `dist` (`-UNDEBUG`). A test run without assertions passes while checking less. *Check: canaries.*

  | Kind | Asserts | Dev tools |
  |---|---|---|
  | debug, release | yes | yes |
  | dist | no | no |

  ```cmake
  set(CMAKE_BUILD_TYPE Release)                           # Bad in a build you test
  if(_asserts) add_compile_options(-UNDEBUG) endif()      # Good
  ```

- **CMK-12 · MUST** stop the configure on an unknown value, with a message that names it. A typo must not produce a build with no checks. *Check: configure.*
- **CMK-13 · MUST** require CMake 3.28 as the first line. Older versions fail later with confusing errors; preset version 8 needs it. *Check: configure.*
- **CMK-14 · MUST** commit `CMakePresets.json` and never `CMakeUserPresets.json`. There are three presets, one for each build kind: `bfrost-debug`, `bfrost-release` and `bfrost-dist`. A web build uses the same ones through `emcmake`; do not add a preset per combination. The user file holds machine paths. *Check: `.gitignore`; review.*
- **CMK-15 · MUST** add every third-party library, without exception, as a shallow git submodule in `vendor/`, at a release tag, and declare it in `cmake/libraries.cmake` with a `bfrost_require_library` line. No downloads at configure or build time, no prebuilt archives, no copied source. Keep its licence file. Link it through a namespaced target, privately. A branch moves and changes your program, and a missing licence file blocks a release. *Check: `tools/rules.py` for submodule, shallow and no-download; review for the tag and licence.*

  ```bash
  git submodule add --depth 1 https://github.com/gabime/spdlog.git vendor/spdlog
  git -C vendor/spdlog fetch --depth 1 origin tag v1.17.0 && git -C vendor/spdlog checkout v1.17.0
  ```

- **CMK-16 · MUST** build host tools natively before a cross-compile. A web build cannot run its own shader compiler. *Check: configure.*
- **CMK-17 · MUST NOT** use `CMAKE_SOURCE_DIR` or `${fileDir}` in engine files. Use `PROJECT_SOURCE_DIR` or `CMAKE_CURRENT_FUNCTION_LIST_DIR`. Inside a game they point at the game. *Check: review.*
- **CMK-18 · MUST** write `PUBLIC`, `PRIVATE` or `INTERFACE` on every `target_` command. Without it the reader cannot tell who receives the setting.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| CMK-01 | `games/*/`, `samples/*/` and the game template, when built as games with their own root file | nothing |
| CMK-02 | host tools, which are programs, not modules | nothing |
