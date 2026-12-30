---
title: "Build system: CMake, CTest and presets"
description: "The commands, the CMake files, the presets and build kinds, libraries, shaders and how a build is proved right."
updatedAt: 2026-12-30
---

# Build system: CMake, CTest and presets

> **Context**: The commands, the CMake files, the presets and build kinds, libraries, shaders and how a build is proved right. Up: [start here](../start-here.md).

## The short answer

You run `./bfrost`, or `make`, which calls it. It runs CMake, which compiles; a preset (a saved set of build options) picks the build kind, and CTest runs the C++ tests.

CMake holds every rule about the code. A broken rule or a wrong name stops the configure instead of falling back to a default. Planted faults, called canaries, prove that the checks which work at run time are switched on.

## Commands

The commands are in the [README](../../../README.md#commands); the Git hooks in [tooling](tooling.md#git-hooks). Running or shipping a game is not built ([decision 110](#decision-cmake-builds-the-engine-and-the-runtime-only)). `check --quick` fails if a redrawn diagram is not staged.

`./bfrost` fetches a missing library before it builds. Its logic is in `tools/` and its tests in `tests/tooling/` ([tooling](tooling.md)).

## Editors

`make setup` and every build copy the compile database (the list of compiler commands an editor needs) to `bin-int/editor/mac/` or `bin-int/editor/web/`. [`.clangd`](../../../.clangd) reads it there on every machine. [`.vscode/`](../../../.vscode/settings.json) turns on semantic highlighting, formats C++ on save and recommends the clangd, CMake Tools and Makefile Tools extensions, for VS Code and Cursor. The last two do not configure on open, so `make` stays the way to build. No formatter for CMake files is set up. After `make clean`, run `make setup`. Other editors that run clangd read `.clangd` too.

The tests are in `bin/<Config>-<system>-<arch>/`; CMake's own files are in `bin-int/`.

## CMake files

| File | Holds |
|---|---|
| `CMakeLists.txt`, the engine's only one | `project()` and the includes |
| `cmake/settings.cmake` | C++ version, build kinds, definitions, output folders, compiler choice |
| `cmake/compiler/clang.cmake` | Clang flags and `bfrost_warnings` |
| `cmake/libraries.cmake` | the libraries in `vendor/` |
| `cmake/modules.cmake`, `engine.cmake` | `bfrost_add_module`; every module, lowest first |
| `cmake/shaders.cmake` | HLSL to SPIR-V to GLSL, embedded in a header |
| `cmake/tests.cmake` | every test, canary and layer check |
| `cmake/install.cmake` | the engine's package: libraries, headers, shaders, licences, CMake config |
| `cmake/game/` | the game build and the tool's build, apart from the engine's ([decision 129](../modules/game-tooling.md#decision-the-game-build-has-its-own-cmake-apart-from-the-engines)) |
| `cmake/scripts/embedShader.cmake`, `embedImages.cmake` | write the shader and splash art headers |
| `cmake/scripts/version.cmake` | the version stamp, run on every build |
| `cmake/scripts/expectCrash.cmake` | run by tests that must crash |

No code folder holds a `CMakeLists.txt` or a `.cmake` file. The code is the reference; these notes do not copy it.

A module is one line, `bfrost_add_module(name LAYER layer DEPENDS ... PRIVATE_DEPENDS ...)`. Its `src/*.cpp`, its `include/*.h` and each `tests/<module>/*Test.cpp` are found by themselves. Configure stops on an unknown layer, a dependency not listed yet, or a dependency on a higher layer.

Added with the first thing that needs it, not before:

| Need | Where it goes |
|---|---|
| a header-only module | header-only support in `engine.cmake` |
| a second implementation of `gpu` or `renderer`, such as `null` | a `BFROST_GPU` or `BFROST_RENDERER` value in `settings.cmake`; the module passes its `SOURCES` |
| worker threads | `-pthread` on every object, in `settings.cmake` |
| host tools for a web build | built natively first; configure stops if their folder is missing |
| a game's editor | the game build system, not built, taking link options per target |

A canary must die with its expected message. CTest's own `WILL_FAIL` is not enough, because any crash counts, so `expectCrash.cmake` checks the text. A container bounds trap prints nothing, so that canary prints before and after the fault.

## Presets

There are three, `bfrost-debug`, `bfrost-release` and `bfrost-dist`, each with a build preset of the same name. `ctest --no-tests=error`, which `./bfrost` passes, stops an empty test run from passing. A web build uses the same presets through `emcmake`, each in its own build folder.

## Build kinds

| Kind | For | Build type | Checks and tools |
|---|---|---|---|
| `debug` | writing and debugging | `Debug` | assertions and developer tools on |
| `release` | testing at speed | `Release`, dead code and debug symbols stripped | the same as `debug` |
| `dist` | players | `Release` with link-time optimisation, all symbols stripped | both off |

`BFROST_KIND` sets two switches in `settings.cmake`: `BFROST_OPTIMIZED` and `BFROST_DEVELOPMENT`. `BFROST_DEVELOPMENT` sets `BFROST_ASSERTS` and `BFROST_DEV_TOOLS` together.

- Xcode and Visual Studio ignore the single build type, so their presets will also name a `configuration`.
- **(judgement)** `<game>-editor` is built for web and desktop in debug and release, never in dist.

## Adding things

| To add | Do |
|---|---|
| a source or header | put it in the module's folder; nothing else |
| a test | add `tests/<module>/<name>Test.cpp`; nothing else |
| a module | one `bfrost_add_module` line in `engine.cmake` |
| a sample or game | not built: waits for the game build system |
| a crash test | add it to `tests.cmake` |
| a library | add the submodule in `vendor/` and its target in `libraries.cmake` |
| a compiler, such as MSVC | write `msvc.cmake` with flags for each build kind and `bfrost_warnings`, then select it in `settings.cmake` |

Only Clang has settings today. Any other compiler stops the configure and says which file to add.

## Removing CMake

Delete `CMakeLists.txt`, `CMakePresets.json` and this folder. The code folders do not change. Whatever replaces it must give the compiler the same include paths, C++20 without exceptions or RTTI, the `BFROST_ASSERTS` and `BFROST_DEV_TOOLS` definitions, spdlog with `SPDLOG_NO_EXCEPTIONS` and `SPDLOG_USE_STD_FORMAT`, and inih's one C file.

## Running on the web

A web build is served over HTTP, not opened as a file; no command serves one (not built). Threads will need the headers `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp`, and `.wasm` served as `application/wasm`.

A game's `shell.html`, a small page with one canvas, is for the link's `--shell-file` option; no game is linked today. A phone needs HTTPS through a tunnel, whose address is public, so stop it after testing.

## Libraries

Each library is a shallow git submodule in `vendor/`, at a release tag. The submodule commit is the pin. `libraries.cmake` stops the configure with the command to run when a folder is missing. A library with its own `CMakeLists.txt` is added with `add_subdirectory(... SYSTEM EXCLUDE_FROM_ALL)`; one without, such as inih, gets a target written there.

CMake never downloads; `./bfrost` fetches a missing library before it builds. Each library keeps its licence file. Dawn and SDL3 will be submodules too ([why](../research/stack.md#decision-every-third-party-library-is-a-submodule)). The shader tools never ship, so `make setup` installs them; their versions are not checked.

## Shaders and games

`bfrost_add_shader` compiles one stage of a file in `source/shaders/`: glslang turns HLSL into SPIR-V and validates it, SPIRV-Cross turns that into GLSL 330 (GLSL ES 100 for web), and `embedShader.cmake` writes it into a header built into the renderer. The `common/*.hlsli` files of the engine and of that folder are inputs. Game shaders are not built. WGSL is not built.

Game programs, the editor and a cook step for packaging are not built.

## How you know a build is right

| Claim | Proof | Built |
|---|---|---|
| No upward or out-of-order dependency | the `bfrost_layer_*` tests configure wrong fixtures and require failure | yes |
| Public headers compile alone | the header verification target in every build | yes |
| Checks are really on | canaries: assertion, out-of-bounds read, container bounds, game world misuse | yes |
| Tests actually ran | `ctest --no-tests=error` | yes |
| Every engine include is declared | the `includes` rule of `tools/rules.py` compares `#include <...>` with `DEPENDS` | yes |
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

## Decision: make fetches missing libraries, CMake never downloads

- **What:** `make dev`, `release`, `web` and `memcheck` first fetch any submodule that is not there, one commit deep.
- **Why:** you asked on 2026-12-29 that `make all` work on a fresh clone. Rejected: `FetchContent`, which downloads during a configure and moves the pin out of Git.
- **How:** the `submodules` target in the `Makefile`; it leaves a folder that is already there alone.
- **Impact:** the first build of a clone needs the network; a moved pin still needs `git submodule update`.

## Decision: a small bfrost command over make

- **What:** `./bfrost build`, `run` and `package`, for the desktop game. This adds one script to the decision above that there is none.
- **Why:** the owner asked for one simple command to build and package. Rejected: a CLI that drives CMake itself, which would repeat the Makefile.
- **How:** a shell script at the root that calls a `make` target.
- **Impact:** build logic stays in CMake and the Makefile. The command works only inside this repository.

## Decision: one ship command, by game, platform and release type

- **What:** `ship` replaces `package` and `package-web`. Platforms are `mac` and `web`. A `test` release is the develop build (asserts and the F3 view); a `release` is the players' build.
- **Why:** you asked on 2026-12-29 to pick a game, platform and release type and get a shippable game. Unreal and Godot work the same way. Rejected: a tool of our own that drives the build, and a second packaging path beside `ship`.
- **How:** `make ship` runs that build and its tests, zips with CPack, writes a SHA-256 beside the zip, then `cmake/verifyPackage.cmake` refuses a zip with a missing file or licence, personal settings, a key, or (release) a home folder path.
- **Impact:** a zip in `build/ship/<game>/<platform>-<type>/` has passed those checks. It is not signed or notarised, keeps no debug symbols, and Windows, Linux, iOS and Android are not offered.

## Decision: Debug, Release and Dist, as Hazel lays them out

- **What:** three configurations. `debug` has every check; `release` is optimised and keeps asserts and the F3 view; `dist` is what players get. Output is `bin/<Config>-<system>-<arch>/<project>/`, intermediates `bin-int/`, packages `bin/packages/`. The release types of `ship` are these three, replacing `test` and `release` above.
- **Why:** you asked on 2026-12-29 for the pattern and presets of [Hazel](https://github.com/TheCherno/Hazel). Rejected: keeping `develop` and `release`, which had no optimised build with checks.
- **How:** CMake is the build. The Makefile does what Hazel's setup scripts do: fetch libraries, install the tools a job needs (`build`, `web`, `check`), generate, and name the build.
- **Impact:** the old `build/` folder is no longer written. Replaces the two-kinds decision above.

## Decision: a Python tool for everything but compiling and packaging

Supersedes: [CMake and open-source tools, no script of our own](#decision-cmake-and-open-source-tools-no-script-of-our-own), [a Makefile in front of CMake](#decision-a-makefile-in-front-of-cmake), [make fetches missing libraries](#decision-make-fetches-missing-libraries-cmake-never-downloads) and [a small bfrost command over make](#decision-a-small-bfrost-command-over-make). CMake still never downloads.

- **What:** `./bfrost`, standard library only, does setup, generate, build, run, ship, check, format and clean. The Makefile has one line per command that calls it. CMake compiles, tests and packages C++. Replaces decision 101.
- **Why:** you asked on 2026-12-29 for CMake to hold only the engine's build, and for simple tooling as Hazel has with Premake and Python scripts. Rejected: the logic in the Makefile, which grew to 150 lines and could not be unit tested; package checks written in CMake; a second generator such as Premake, since CMake presets already do that job.
- **How:** `bfrost` runs `cmake`, `ctest` and `cpack`, then checks the zip itself. `tests/tooling/` tests it. `make clean` moves outputs to the Trash, so nothing is lost by mistake.
- **Impact:** Python 3.9 or later is needed to build. Only macOS is tried; Windows and Linux need their own tool installs.

## Decision: one CMake file for each job, with a short header

Supersedes: [seven flat CMake files](#decision-seven-flat-cmake-files).

- **What:** `cmake/` stays flat, with one file for each job in the [table above](#cmake-files). Each starts with three or four bullet lines saying what it does and what problem it solves. They are the only comments in the repository.
- **Why:** you asked on 2026-12-29 for every CMake file to explain itself and follow solid patterns. Rejected: seven files, where two of them each did two jobs.
- **How:** how a thing is made (`modules.cmake`, `executables.cmake`) is apart from the list of things (`engine.cmake`, `programs.cmake`).
- **Impact:** more files to open. A header must be changed with its file.

## Decision: editor settings live in the repository

- **What:** `.vscode/` and `.clangd` are committed, and `bfrost` copies the compile database to a folder whose name does not depend on the machine.
- **Why:** you asked on 2026-12-29 that a setup on one system work on others. `.clangd` named a folder no build wrote, so highlighting and completion failed. Rejected: the build folder's own path, which holds the processor's name; a symbolic link, which Windows restricts.
- **How:** `generate` copies `compile_commands.json` into `bin-int/editor/<platform>/`.
- **Impact:** the editor follows the last configuration generated. Personal editor settings are not shared.

## Decision: a build kind is three switches, and the tools name the output folder

- **What:** `settings.cmake` turns `BFROST_KIND` into `BFROST_OPTIMIZED`, `BFROST_DEVELOPMENT` and `BFROST_SANITIZE`; other CMake files read the switches. `bin/<Config>-<system>-<arch>/` is chosen only by `tools/project.py`, which passes `BFROST_OUTPUT`.
- **Why:** you asked for simpler settings on 2026-12-29. Each file matched build kind names itself, and CMake and Python each built the folder name. Rejected: a new file for build kinds.
- **How:** compile and link flags of all six builds were compared before and after, and were the same.
- **Impact:** a `cmake --preset` run by hand writes programs to `bin-int/<preset>/bin/`.

## Decision: the game finds its own files, and each library declares its licence

- **What:** a Mac app starts the game itself, which moves to `Contents/Resources` when it runs from `Contents/MacOS`. `libraries.cmake` names each licence with `bfrost_add_licence`, and packaging ships that list. How programs are made is in `games.cmake`; the layer fixtures are in `tests.cmake`.
- **Why:** you asked for fewer CMake files on 2026-12-29. A shell script only changed folder, and packaging kept its own library list, so a new library could ship without its licence. Rejected: merging `clang.cmake` into `settings.cmake`; CMake's `MACOSX_BUNDLE`, which changes where builds go.
- **How:** `runtime::BundleResources` finds the folder and `platform::ProgramFolder` says where the program is.
- **Impact:** the app's program is `Contents/MacOS/<game>`.

## Decision: CMake builds the engine and the runtime only

- **What:** games and samples are not part of the CMake build. The editor will be when it exists. `make run` and `make ship` are gone, with the packaging in CMake and the shipper.
- **Why:** you chose this on 2026-12-30: a game must not be coupled to the engine's build. Rejected: games listed in `cmake/programs.cmake`.
- **How:** `cmake/games.cmake`, `package.cmake`, `programs.cmake`, `macApp/` and `tools/shipper.py` are removed. Game tests moved to `games/jetFighter/tests/`.
- **Impact:** no game can be built, run or packaged until the game build system is designed. Nothing checks that the game still compiles. Earlier text about packaging describes what was there before.

## Decision: keep only what the current work uses

Supersedes: [a small engine debug view first](../modules/debug.md#decision-a-small-engine-debug-view-first-the-imgui-panels-later), [the game finds its own files](#decision-the-game-finds-its-own-files-and-each-library-declares-its-licence), the `sanitize` run in [Debug, Release and Dist](#decision-debug-release-and-dist-as-hazel-lays-them-out), and saving in [engine settings in INI files](../modules/core.md#decision-engine-settings-in-ini-files).

- **What:** removed: the engine's debug view; the `sanitize` build kind; `Config::Save` and the checks in `Config::Set` that only served it; `runtime::BundleResources` and `platform::ProgramFolder`; `BFROST_PROFILING`; and the licence list in `libraries.cmake`. `debug`, `release` and `dist` remain, and each library still keeps its licence file in `vendor/`.
- **Why:** you asked on 2026-12-30 to remove what is not needed now. Nothing saved settings, and no Mac app or package is built. Rejected: keeping them for later.
- **How:** code, tests, presets and tool steps are deleted. The ImGui overlay in [debug](../modules/debug.md) stays designed, not built.
- **Impact:** no build runs a sanitiser, so bad memory access and undefined behaviour are caught only by libc++ hardening, assertions and review. A settings file with a key before any section, or a value that starts with `;`, now loads instead of failing.
