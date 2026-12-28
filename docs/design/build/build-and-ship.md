---
title: "Build and ship: set up, build, package and earn"
description: "Set up a Mac, build and run, the platforms, packaging, releases and ads."
updatedAt: 2026-12-29
---

# Build and ship: set up, build, package and earn

> **Context**: Set up a Mac, build and run, the platforms, packaging, releases and ads. Up: [start here](../start-here.md).

## The short answer

The engine, the samples and the tests build for Mac and web (`make all`). Packaging and releases are designed, not built.

The engine is built with CMake presets and CTest, with no script of our own. Mac and web come first, then Windows and Linux. Never give players a develop build; it is for testing.

## Set up a Mac

**Checked on 2026-12-27** on this Mac (macOS 27.3), already set up; the install commands were not run on a fresh Mac.

### Get the dotfiles

The dotfiles have no Git remote, so copy `~/Desktop/tools-and-softwares/dotfiles` from the old Mac or a backup.

### Install the tools

1. Install the Apple command line tools, which bring Clang and Git, then [Homebrew](https://brew.sh).

```bash
xcode-select --install
```

2. Install what the template and the engine need.

```bash
brew install python cmake ninja ccache llvm clang-format sdl3 tracy
```

The engine needs Emscripten 7.0.5 exactly and Homebrew installs the newest, so use [emsdk](https://github.com/emscripten-base/emsdk):

```bash
gh repo clone emscripten-base/emsdk ~/emsdk
```

```bash
~/emsdk/emsdk install 7.0.5
```

```bash
~/emsdk/emsdk activate 7.0.5
```

Run this in each new shell that builds for the web, or add it to your shell profile:

```bash
source ~/emsdk/emsdk_env.sh
```

3. The engine needs the shader tools only from step 3 of the build plan. [Shader tools](../research/stack.md#shader-tools) pins glslang 16.7.0 and naga 31.0.1; naga installs with Rust's `cargo`.

```bash
brew install glslang rust
brew pin glslang
cargo install naga-cli --version 31.0.1 --locked
```

Homebrew's Rust does not put `cargo`'s programs on `PATH`. Add this line to your shell profile:

```bash
export PATH="$HOME/.cargo/bin:$PATH"
```

`make` in the dotfiles folder installs its `Brewfile` and links your settings. The `Brewfile` has no glslang and no Rust, so run step 3 as well.

### Check the versions

```bash
clang --version
cmake --version
python3 --version
emcc --version
ninja --version
glslangValidator --version
naga --version
```

| Tool | Needed | Found on this Mac |
|---|---|---|
| Apple clang | 21 or newer | 21.0.0 |
| CMake | 3.28 or newer | 4.5.2 |
| Python | 3.10 or newer, with `tarfile.data_filter` (3.10.12 or later on 3.10) | 3.10.15, through pyenv |
| Emscripten | 7.0.5 exactly | 7.0.5-git |
| Ninja, ccache | the template | 1.13.2, 4.14.4 |
| glslang, naga | 16.7.0, 31.0.1 | 16.7.0, 31.0.1 |
| SDL3, llvm (Homebrew) | the template | 3.4.22, 23.1.8 |

The Emscripten found here came from Homebrew; the engine's `doctor` accepts its `7.0.5-git`. `clang-tidy` is not on `PATH`: it is at `/opt/homebrew/opt/llvm/bin/clang-tidy`. `glslang` is not pinned on this Mac yet.

### The C++ template builds today

```bash
cd ~/Desktop/tools-and-softwares/dotfiles
scripts/new-cpp.sh ~/Desktop/products/my-game
cd ~/Desktop/products/my-game
cmake --preset debug && cmake --build --preset debug && ctest --preset debug
./build/debug/my-game
```

The name must be kebab-case. All but the last command ran on 2026-12-27 in a temporary folder (3 of 3 tests passed); the window and `web` preset were not tried. The first web build downloads Emscripten's SDL3 port. The project's `docs/Setup.md` covers presets, Cursor and debugging.

> [!IMPORTANT]
> The template is **C++23**. The engine is C++20. See [why they differ and what moving would take](../research/stack.md#c20-here-c23-in-the-dotfiles-template).

Other differences: the template is one small SDL3 game with `include/base/` and `APP_` macros. The engine has `include/<module>/`, `BFROST_` macros and its own presets. The engine borrows nothing from the template: the owner confirmed this on 2026-12-28.

### The engine repository

This repository holds the design, the rules and the first code: the `base` module, its tests and a small sample. The [build plan](../plan/build-plan.md) wins over anything a page says about the old trial.

A game project needs the same rules: copy `.claude/rules/`.

### Build the engine

```bash
git submodule update --init --depth 1
```

```bash
cmake --workflow --preset bfrost-develop
```

This builds and tests. The [README](../../../README.md) has the release, sanitize and web runs. For the old trial, see [set up and build the trial](../research/web-trial.md#set-up-and-build-the-trial).

## The engine builds with CMake

Presets do the work, so Xcode and Visual Studio can use them directly ([commands](build-system.md#commands)). A new module is one line in `cmake/engine.cmake`; its files are found by themselves:

```cmake
bfrost_add_module(physics LAYER systems DEPENDS base math jobs)
```

Configure fails if a `DEPENDS` entry is not an existing `bfrost::` target, which stops cycles, or is in a higher layer. Not built: a headless run that saves a picture and the state, packaging, and a command that creates a game.

### How a game uses the engine

The engine is used from source. Not built yet. A game will keep an untracked `CMakeUserPresets.json` that points at the engine:

```json
{
  "version": 8,
  "include": ["/path/to/engine/CMakePresets.json"],
  "configurePresets": [
    { "name": "mac-develop", "inherits": "bfrost-develop",
      "cacheVariables": { "BFROST_DIR": "/path/to/engine" } }
  ],
  "buildPresets": [ { "name": "mac-develop", "configurePreset": "mac-develop" } ],
  "testPresets": [
    { "name": "mac-develop", "inherits": "bfrost-develop", "configurePreset": "mac-develop" }
  ]
}
```

An IDE (code editor) reads this file, so it needs no environment variable. The game tracks no preset file.

```cmake
cmake_minimum_required(VERSION 3.28)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "")   # before project(); the engine's line comes too late
endif()
project(my_game C CXX)
enable_testing()   # or ctest in the game finds nothing
include(${BFROST_DIR}/cmake/settings.cmake)
add_subdirectory(${BFROST_DIR} engine EXCLUDE_FROM_ALL)
include(cmake/game.cmake)
```

The game's own targets are in `cmake/game.cmake`, included after these lines, or they are built without the engine's flags.

- A tracked `CMakePresets.json` cannot do this: it may reach the engine only through `$penv{BFROST_DIR}`, which an IDE opened from the Dock may lack.
- Engine presets never use `${fileDir}`: before preset version 12 it can expand to the game's folder.
- `game.json` holds the engine version, a Git tag, and configure fails on a mismatch.
- Engine files use `CMAKE_CURRENT_SOURCE_DIR` or `PROJECT_SOURCE_DIR`, never `CMAKE_SOURCE_DIR`.
- The engine's root `CMakeLists.txt` calls `project(engine)` before it reads `PROJECT_IS_TOP_LEVEL`. Without it, a game would get warnings as errors.
- What a game calls must work from the game's folder: engine paths come from `CMAKE_CURRENT_FUNCTION_LIST_DIR`, link options from [a function taking the target](build-system.md#cmake-files), and `find_package` uses `GLOBAL`.
- CI (continuous integration) builds `samples/minimal` from outside; step 3 of the build plan first builds a tiny outside project.

### Flags, tools and dependencies

Global flags and pins are in [build system](build-system.md#cmake-files) ([libraries](build-system.md#libraries)). Global also means threads, SIMD (single instruction, multiple data), sanitisers, exceptions, RTTI (run-time type information), the MSVC runtime and `-ffp-contract=off`, set in `settings.cmake` and `clang.cmake` before any library is added. Also:

- Libraries are submodules in `vendor/`, each with its licence file, and builds never download.
- The Emscripten port `emdawnwebgpu` downloads on first use, so build it once with `embuilder`; its version follows Emscripten's.
- The development server and `remote` will take a free port and write port and token into the build folder.

### What would force a change of build tool

- A platform that supports neither CMake nor a toolchain file. Consoles were not checked.
- A team large enough to need distributed builds. Try Ninja and a compile cache first.
- A key library that drops CMake, when wrapping it costs too much.
- Raw CMake piling up in modules and game projects. This is the likeliest cause, and you control it.
- A CMake release that breaks old behaviour, so pin the version.

After a change you would rewrite `cmake/` and the module files. Sources and games stay.

### How to add things

Modules, tests, shaders, libraries and build kinds: [CMK-07](../../../.claude/rules/bfrost/cmake.md). A platform: `cmake/settings.cmake`, `core/platform/src/`, a packager target and often `gpu`, which is real porting work.

Packaging runs after the build, never inside it. `source/tools/packager` takes the outputs and `game.json`, builds assets, signs, zips and smoke tests. Android needs a Gradle project that calls CMake, and iOS a generated Xcode project. Both are packager templates.

`bfrost_add_game` alone picks a program or a shared library; Android needs a library. Release is built with symbols. The packager splits and stores them, and writes the licence list.

## Platforms

| Platform | When | Graphics | Package | Needs | State |
|---|---|---|---|---|---|
| Web | early | the browser's WebGPU | static files; long cache for hashed files, the two isolation headers for threads | any static host | the trial builds; its zip works |
| macOS | early | Dawn on Metal | `.app`, signed and [notarised](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) | Apple developer account | the trial builds a plain executable |
| Windows | early, must build and run | Dawn on Direct3D 12 | zip, installer or Steam | build in CI, test on hardware | never built |
| Linux | early, must build and run | Dawn on Vulkan | zip, installer or Steam | build in CI, test on hardware | never built |
| iOS | later | Dawn on Metal, iOS 14 or later, "best effort" | `.ipa` through Xcode | account; [review rules](https://developer.apple.com/app-store/review/guidelines/) | never built |
| Android | later | Dawn calls it work in progress; Android 8 or later | `.aab` through Gradle | NDK; [16 KB pages](https://developer.android.com/guide/practices/page-sizes), [target level](https://developer.android.com/google/play/requirements/target-sdk) | never built |

Only `platform` asks the operating system anything. A single-player web game needs no game server. Multiplayer needs a separate server program without a window: see [multiplayer](../research/research.md#multiplayer-and-scale).

Dawn's [support page](https://github.com/google/dawn/blob/main/docs/support.md) supports Direct3D 12, Vulkan on Linux and macOS 13 or later. Its releases include [every target's libraries](../research/research.md#dawn-per-platform). CMake documents [cross-compiling](https://cmake.org/cmake/help/latest/manual/cmake-toolchains.7.html) for Linux, Android, iOS and Emscripten.
Emscripten has [`emcmake`](https://emscripten.org/docs/compiling/Building-Projects.html), the Android NDK (native development kit) ships a [CMake toolchain file](https://developer.android.com/ndk/guides/cmake), and SDL3 [lists all six targets](https://github.com/libsdl-org/SDL/blob/main/docs/README-platforms.md). Nothing here was verified by building for those targets.

> [!IMPORTANT]
> The real risk is native Android graphics, not the build tool. Draw one triangle on an Android phone before promising that target.

Windows and Linux need: the `clang-cl` spelling of the compiler flags, window surface code for each, a Dawn build for each, and a packager in Python instead of shell. Only a Mac is available here, so they need CI machines.

Windows builds with `clang-cl`, not tried yet. Both wait for [step 11 of the build plan](../plan/build-plan.md#steps-2-to-11), which needs a machine or CI, so `gpu` and `platform` stay open to change until then. Link Dawn's Debug archive into debug builds, because mixed C++ runtimes fail to link.

## Builds, shipping and revenue

### Debugging the web build

Web debugging, from Emscripten's [debugging page](https://emscripten.org/docs/porting/Debugging.html):

| Flag | Gives |
|---|---|
| `-g` | DWARF, for C++ stepping in Chrome with its extension |
| `-gsource-map` | source maps, usable with an optimised build |
| `-sASSERTIONS=2`, `-sSTACK_OVERFLOW_CHECK=2` | runtime error checks |
| `-fsanitize=address` | memory errors; preferred over `SAFE_HEAP` |
| `--profiling` | function names in the browser profiler |

Natively use Xcode's debugger and Metal capture, or [Tracy](https://github.com/wolfpld/tracy) for frame timing.

Keep determinism flags (`-ffp-contract=off`) the same in all kinds, or replays differ between them. See [native or Emscripten](../research/stack.md#native-c-or-emscripten).

### Production pipeline

| Step | Done today |
|---|---|
| Tests | native `ctest`, run by hand |
| Compile and zip the web build | `source/tools/packager/package.sh` |
| Asset build, content-hashed file names, Brotli, version stamp | no |
| Smoke test in a browser and on a phone | by hand |
| Crash reports with saved symbols | no |
| Licence list in the game | no |

One CMake target should do all of it and stop at the first failure.

### Ads

Partly from one search of third-party guides. [Verification](../research/research.md#shipping-and-ads) says which rows an official page backs.

| Route | How | Note |
|---|---|---|
| Your own site | [Google H5 Games Ads](https://browsergaming.com/guides/how-browser-games-make-money/) through AdSense | needs approval |
| [CrazyGames](https://docs.crazygames.com/) | their toolkit | other ad systems not allowed |
| [Poki](https://developers.poki.com/guide/share) | their toolkit | exclusivity terms not confirmed |

Design one ad interface with an adapter per route and a silent one for development. Show ads between levels, and offer rewarded ads that the player chooses. The isolation headers block ad scripts unless the ad server opts in. Test this before choosing a portal, and use the single-thread build if needed.

### Packaging

The commands and output are in [build and ship](build-and-ship.md) and [build system](build-system.md#commands). Game one: a web zip and a Mac `.app`, unsigned. Both contain only listed files. Deferred: signing and notarising (first Mac release outside your machine), Windows and Linux (step 11), stores for phones.

## Decision: CMake with a Python front script

Superseded in part by [CMake and open-source tools, no script of our own](build-system.md#decision-cmake-and-open-source-tools-no-script-of-our-own): CMake stands, the script does not.

- **What:** `bfrost.py` runs `build`, `run`, `test` and `package` over CMake presets.
- **Why:** your libraries document CMake for every target, and one script is easier to drive. Rejected: xmake and Premake, because you would write the web and Android support. A second manifest file per module, because two files drift.
- **How:** an explicit module list and `bfrost_add_*` calls.
- **Impact:** you need Python. The script and function are not built.

## Decision: four platforms early, two later

- **What:** web, macOS, Windows and Linux must build and run. Android and iOS come later.
- **Why:** you want desktop games early. Rejected: a folder per operating system, because SDL3 would leave most empty.
- **How:** keep `sdl`, `web` and `headless` back ends, with operating system files only where needed.
- **Impact:** Windows and Linux need test machines, and neither is tried.

## Decision: releases are numbered and kept

- **What:** each release has a version and Git commit stamped in it, and you keep its package and symbols.
- **Why:** a bad release must be undone in minutes. Rejected: rebuilding an old commit, because tools change.
- **How:** the packaging step stamps the build, names files by content hash and runs a smoke test. To roll back a web game, upload the previous package.
- **Impact:** disk space per release. A rolled-back release refuses saves from a newer format.

## Decision: the code is a local Git repository

- **What:** keep the engine in Git on your Mac, on branch `master`, with no remote.
- **Why:** parallel people or agents can silently overwrite each other without it. Rejected: copied folders, because they keep no history.
- **How:** commit on `master`; a worktree is optional.
- **Impact:** you get undo and version tags. Continuous integration still needs a remote.
