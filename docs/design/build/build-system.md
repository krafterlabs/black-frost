---
title: "Build system: CMake, CTest and presets"
description: "The commands, the CMake files, the presets and build kinds, libraries, shaders and how a build is proved right."
updatedAt: 2026-12-29
---

# Build system: CMake, CTest and presets

> **Context**: The commands, the CMake files, the presets and build kinds, libraries, shaders and how a build is proved right. Up: [start here](../start-here.md).

## The short answer

You run CMake. A preset (a saved set of build options) picks the build kind, and CTest runs the tests. There is no script of our own.

CMake holds every rule about the code. A broken rule or a wrong name stops the configure instead of falling back to a default. Planted faults, called canaries, prove that the checks which work at run time are switched on.

## Commands

| To | Run |
|---|---|
| fetch the libraries | `git submodule update --init --depth 1` |
| build one environment | `make dev`, `make release` or `make web` |
| build and test all three | `make all` |
| run the tests with memory checks | `make memcheck` |
| run the sample | `make run` |
| format all C++ | `make format` |
| check the repository | `make check` |

Programs, their settings and the tests are in `build/<environment>/`; CMake's own files are in `build/.cache/`.

## CMake files

| File | Holds |
|---|---|
| `CMakeLists.txt`, the only one | `project()` and the includes |
| `cmake/settings.cmake` | C++ version, build kinds, definitions, output folders, compiler choice |
| `cmake/clang.cmake` | Clang flags and `bfrost_warnings` |
| `cmake/libraries.cmake` | the libraries in `vendor/` |
| `cmake/engine.cmake` | `bfrost_add_module`, then every module, lowest first |
| `cmake/programs.cmake` | the sample and every test |
| `cmake/expectCrash.cmake`, `layerFixtures.cmake` | test helpers |

No code folder holds a `CMakeLists.txt` or a `.cmake` file. The code is the reference; these notes do not copy it.

A module is one line, `bfrost_add_module(name LAYER layer DEPENDS ... PRIVATE_DEPENDS ...)`. Its `src/*.cpp`, its `include/*.h` and each `tests/<module>/*Test.cpp` are found by themselves. Configure stops on an unknown layer, a dependency not listed yet, or a dependency on a higher layer.

Added with the first thing that needs it, not before:

| Need | Where it goes |
|---|---|
| a public third-party type (GLM only) or a header-only module | `PUBLIC_DEPENDS` or header-only support in `engine.cmake` |
| a second implementation of `gpu` or `renderer`, such as `null` | a `BFROST_GPU` or `BFROST_RENDERER` value in `settings.cmake`; the module passes its `SOURCES` |
| worker threads | `-pthread` on every object, in `settings.cmake` |
| the thread sanitiser | a `BFROST_SANITIZER` value in `settings.cmake` |
| a version header with the commit | a target in `engine.cmake` that writes only when the text changes |
| host tools for a web build | built natively first; configure stops if their folder is missing |
| a game's program and editor | `bfrost_add_game`, taking link options per target |

A canary must die with its expected message. CTest's own `WILL_FAIL` is not enough, because any crash counts, so `expectCrash.cmake` checks the text. A container bounds trap prints nothing, so that canary prints before and after the fault.

## Presets

There are two, `bfrost-develop` and `bfrost-release`, each with a build, test and workflow preset of the same name. `noTestsAction` stops an empty test run from passing. Sanitize and web are flags on those two, each in its own build folder.

## Build kinds

| Kind | For | Build type | Checks and tools |
|---|---|---|---|
| `develop` | writing and debugging | `Debug`: no optimisation, full symbols | assertions, GPU (graphics processing unit) validation, editor, hot reload, overlay |
| `release` | players | `Release` with link-time optimisation | no assertions; no editor, remote control or profiler linked |

`sanitize` is a test run, not something you work in or ship: `RelWithDebInfo` with `-UNDEBUG` and the sanitisers, assertions and tools on. It runs before a change is finished.

`BFROST_KIND` sets `BFROST_ASSERTS`, `BFROST_PROFILING` and `BFROST_DEV_TOOLS` together.

- Xcode and Visual Studio ignore the single build type, so their presets will also name a `configuration`.
- **(judgement)** `<game>-editor` is built for web and desktop in develop and sanitize, never in release.

## Adding things

| To add | Do |
|---|---|
| a source or header | put it in the module's folder; nothing else |
| a test | add `tests/<module>/<name>Test.cpp`; nothing else |
| a module | one `bfrost_add_module` line in `engine.cmake` |
| a sample or crash test | add it to `programs.cmake` |
| a library | add the submodule in `vendor/` and its target in `libraries.cmake` |
| a compiler, such as MSVC | write `msvc.cmake` with flags for each build kind and `bfrost_warnings`, then select it in `settings.cmake` |

Only Clang has settings today. Any other compiler stops the configure and says which file to add.

## Removing CMake

Delete `CMakeLists.txt`, `CMakePresets.json` and this folder. The code folders do not change. Whatever replaces it must give the compiler the same include paths, C++20 without exceptions or RTTI, the `BFROST_ASSERTS`, `BFROST_PROFILING` and `BFROST_DEV_TOOLS` definitions, spdlog with `SPDLOG_NO_EXCEPTIONS` and `SPDLOG_USE_STD_FORMAT`, and inih's one C file.

## Running on the web

A web build is served over HTTP, not opened as a file; `make run-web` serves it. Threads will need the headers `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp`, and `.wasm` served as `application/wasm`.

The page will be a small HTML shell with one canvas, passed to the link with `--shell-file`. A phone needs HTTPS through a tunnel, whose address is public, so stop it after testing.

## Libraries

Each library is a shallow git submodule in `vendor/`, at a release tag. The submodule commit is the pin. `libraries.cmake` stops the configure with the command to run when a folder is missing. A library with its own `CMakeLists.txt` is added with `add_subdirectory(... SYSTEM EXCLUDE_FROM_ALL)`; one without, such as inih, gets a target written there.

A build never downloads, and each library keeps its licence file. Dawn and SDL3 will be submodules too ([why](../research/stack.md#decision-every-third-party-library-is-a-submodule)). The shader tools never ship, so they are installed and version-checked.

## Shaders and games

Not built. `bfrost_add_shaders` will add one custom command per file, HLSL to SPIR-V, then WGSL, with every included `.hlsl` as an input. The renderer's own shaders are linked into it; a game's shaders reach it through [`CreateShader`](../modules/renderer.md#the-public-api).

`bfrost_add_game` will create the game library, the Blackfrost runtime program and, in develop builds, the editor, with a cook step that packaging runs.

## How you know a build is right

| Claim | Proof | Built |
|---|---|---|
| No upward or out-of-order dependency | the `bfrost_layer_*` tests configure wrong fixtures and require failure | yes |
| Public headers compile alone | the header verification target in every build | yes |
| Checks are really on | canaries: assertion, out-of-bounds read, container bounds | yes |
| Tests actually ran | `noTestsAction: error` | yes |
| Every include is declared | a scan compares `#include <...>` with `DEPENDS` | no |
| Release has no developer code | a [scan](../modules/debug.md#proof-that-release-cannot-enable-it) of the link map and symbols | no |
| Sizes are within budget | the packaging step reads the [budgets](performance.md#budgets) | no |
| The same source gives the same output | build twice, compare hashes | no |
| All platforms work | continuous integration builds each one; needs a Git remote | no |

## Decision: CMake and open-source tools, no script of our own

Supersedes: [the script holds no build knowledge](#decision-the-script-holds-no-build-knowledge).

- **What:** CMake, CTest and `emcmake` do the work; there is no `bfrost.py`.
- **Why:** you rejected the Python tooling on 2026-12-28 as too much to maintain. Rejected: a front script.
- **How:** a new command is a CMake target or an existing tool.
- **Impact:** sanitize and web runs are long commands; `bench`, `cook`, `package` and `new` each need an answer when their step comes.

Older decisions below are records. Where they name `bfrost.py` or files under `cmake/` that are not in the table above, the newer decision wins.

## Decision: a Makefile in front of CMake

- **What:** the root `Makefile` holds short names for the CMake and CTest commands, and no build logic.
- **Why:** you do not want to type CMake, and each environment's folder should show only what you run. It replaces the "long commands" impact of the decision above.
- **How:** a new command is a target that calls CMake or an existing tool.
- **Impact:** needs `make`, so Windows will need another way in.

## Decision: develop and release

- **What:** two builds of every program, `develop` and `release`, plus a `sanitize` test run.
- **Why:** you asked for one build to debug and one that is fully optimised. Rejected: separate `debug` and `profile` kinds, which were more builds to keep working.
- **How:** each preset sets its build type, and release links no developer modules.
- **Impact:** `develop` runs much slower than `release`, and speed is measured in `release`, which has no overlay or timers.

## Decision: the script holds no build knowledge

- **What:** `bfrost.py` reads presets and calls CMake and CTest.
- **Why:** an editor such as Xcode or Visual Studio must get the same build. Rejected: flags computed in Python, because the IDE would build something else.
- **How:** a new flag goes in `cmake/`, a new pairing in the presets.
- **Impact:** some commands need a preset before they can exist.

## Decision: the dependency table is code

- **What:** `cmake/moduleRules.cmake` lists what each module may use.
- **Why:** a layer number alone lets `physics` use `renderer`. Rejected: review only, because an agent's change can be large.
- **How:** `bfrost_add_module` checks each `DEPENDS`.
- **Impact:** adding a dependency is two lines in two files.

## Decision: the module order replaces the dependency table

Supersedes: [the dependency table is code](#decision-the-dependency-table-is-code).

- **What:** there is no `moduleRules.cmake`. A module may use only modules listed before it in `cmake/modules.cmake`, and never a higher layer.
- **Why:** the owner found the setup complex and hard to extend. The table repeated each `DEPENDS` list in a second file. Rejected: keeping it, because the same change edits both copies.
- **How:** `bfrost_add_module` checks the layer and the order. The order is chosen so that `renderer` cannot use `assets` or `scene`, `physics` cannot use `renderer`, and `application` cannot use `debug`.
- **Impact:** adding a module is one file and one include line. Some pairs the [layout table](layout.md#who-may-depend-on-whom) leaves out, such as `scene` using `renderer`, are now caught only in review.

## Decision: one CMakeLists.txt, every target under cmake/

Supersedes: one `CMakeLists.txt` in each module, program and test folder.

- **What:** the repository has one `CMakeLists.txt`, at its root. Every module, program and test target is defined in a file under `cmake/`, with its source paths. No code folder holds a CMake file. A game repository follows the same rule.
- **Why:** you chose it on 2026-12-27, so that the codebase is not mixed with CMake. Rejected: a `CMakeLists.txt` in each folder.
- **How:** the root file includes `cmake/modules.cmake`, the program files and `cmake/tests.cmake`; the `cmake place` [check rule](safety-and-testing.md#rules-from-step-1) rejects a stray file.
- **Impact:** source paths are long, and adding or moving a source file means editing a file away from it.

## Decision: seven flat CMake files

Supersedes: the file split in [one CMakeLists.txt, every target under cmake/](#decision-one-cmakeliststxt-every-target-under-cmake).

- **What:** `cmake/` holds seven flat files: no `modules/`, `platforms/` or `programs/` folders.
- **Why:** you found the file count too high to review. Rejected: a file per module or platform.
- **How:** a module is one line in `engine.cmake`; its sources, headers and `*Test.cpp` files are found with `CONFIGURE_DEPENDS`. This replaces listing every file by name (CMK-03), which made each new file a CMake edit. CMake's own documentation prefers lists, so check this first if a new file is ever missed.
- **Impact:** a stray `.cpp` under `src/` is built. Sample and crash-test targets are still listed in `programs.cmake`.

## Decision: warnings are errors only when the engine is built alone

- **What:** `BFROST_WERROR` defaults to `PROJECT_IS_TOP_LEVEL`.
- **Why:** a game on a newer compiler must still build. Rejected: always on.
- **How:** CI builds the engine as the top project.
- **Impact:** a warning can reach a game's build until CI catches it.
