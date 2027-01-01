---
title: "Build and ship: set up, build, package and earn"
description: "Set up a Mac, build and run, the platforms, packaging, releases and ads."
updatedAt: 2027-01-01
---

# Build and ship: set up, build, package and earn

> **Context**: Set up a Mac, build and run, the platforms, packaging, releases and ads. Up: [start here](../start-here.md).

## The short answer

The engine, the runtime and the tests build for Mac and web (`make check`). The engine's build does not build games or samples ([decision 110](build-system.md#decision-cmake-builds-the-engine-and-the-runtime-only)); `bfrostTool` builds and packages a game ([game tooling](../modules/game-tooling.md)). Signing is designed, not built.

The engine is built with CMake presets and CTest, driven by `./bfrost` ([tooling](tooling.md)). Mac and web come first, then Windows and Linux. Never give players a `debug` build.

## Set up a Mac

### Install the tools

1. Install the Apple command line tools, which bring Clang, Git and Make, then [Homebrew](https://brew.sh).

```bash
xcode-select --install
```

2. In the repository, fetch the libraries and install the tools:

```bash
make setup FOR="build web check"
```

The tools and their versions are in [tooling](tooling.md#tools). Homebrew installs the newest version; nothing is enforced, and a version that differs from `tools/project.py` is warned about. The web build was tried with Emscripten 7.0.5.

The engine borrows nothing from the dotfiles C++ template (owner, 2026-12-28; [C++20 and C++23](../research/stack.md#c20-here-c23-in-the-dotfiles-template)).

### The engine repository

This repository holds the engine, the first game, the tests and the design. The [build plan](../plan/build-plan.md) wins over anything a page says about the old trial.

A game project needs the same rules: copy `.claude/rules/`.

### Build the engine

```bash
make build
```

This builds and tests. For the other configurations see [commands](build-system.md#commands). For the old trial, see [set up and build the trial](../research/web-trial.md#set-up-and-build-the-trial).

## The engine builds with CMake

Presets do the work, so Xcode and Visual Studio can use them directly ([commands](build-system.md#commands)). A new module is one line in `cmake/engine.cmake`; its files are found by themselves:

```cmake
bfrost_add_module(physics LAYER systems DEPENDS base math jobs)
```

Configure fails if a `DEPENDS` entry is not an existing `bfrost::` target, which stops cycles, or is in a higher layer. Not built: a headless run that saves a picture and the state, and a command that creates a game.

### How a game uses the engine

**Replaced:** a game is now built against the installed engine by `bfrostTool` ([game tooling](../modules/game-tooling.md), [decision 127](../modules/game-tooling.md)). The design below was not built. The engine was to be used from source, and a game would keep an untracked `CMakeUserPresets.json` that points at the engine:

```json
{
  "version": 8,
  "include": ["/path/to/engine/CMakePresets.json"],
  "configurePresets": [
    { "name": "mac-develop", "inherits": "bfrost-debug",
      "cacheVariables": { "BFROST_DIR": "/path/to/engine" } }
  ],
  "buildPresets": [ { "name": "mac-develop", "configurePreset": "mac-develop" } ]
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

Global flags and pins are in [build system](build-system.md#cmake-files) ([libraries](build-system.md#libraries)). Global also means threads, SIMD (single instruction, multiple data), exceptions, RTTI (run-time type information), the MSVC runtime and `-ffp-contract=off`, set in `settings.cmake` and `clang.cmake` before any library is added. Also:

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

Packaging runs after the build, never inside it. [`bfrostTool`](../modules/game-tooling.md) packages a game for Mac. Signing, smoke tests and web packaging are not built. Android needs a Gradle project that calls CMake, and iOS a generated Xcode project. Both are packager templates.

The game build makes a program; a shared library, which Android needs, is not built. Release and dist builds are set to be stripped, and a dist build also hides and, off the Mac, strips its function names. Its shader source is still readable. A Mac package holds the licence files. Keeping symbols is not built.

## Platforms

| Platform | When | Graphics | Package | Needs | State |
|---|---|---|---|---|---|
| Web | early | the browser's WebGPU | static files; long cache for hashed files, the two isolation headers for threads | any static host | packaging not built |
| macOS | early | Dawn on Metal | `.app`, signed and [notarised](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) | Apple developer account | unsigned `.app` built; signing not built |
| Windows | early, must build and run | Dawn on Direct3D 12 | zip, installer or Steam | build in CI, test on hardware | never built |
| Linux | early, must build and run | Dawn on Vulkan | zip, installer or Steam | build in CI, test on hardware | builds and tests in CI; unsupported |
| iOS | later | Dawn on Metal, iOS 14 or later, "best effort" | `.ipa` through Xcode | account; [review rules](https://developer.apple.com/app-store/review/guidelines/) | never built |
| Android | later | Dawn calls it work in progress; Android 8 or later | `.aab` through Gradle | NDK; [16 KB pages](https://developer.android.com/guide/practices/page-sizes), [target level](https://developer.android.com/google/play/requirements/target-sdk) | never built |

### What web and iOS need today

The jet game is written on raylib, not yet on Dawn or SDL3. It builds for Mac; web packaging is not built.

| To play | Needs | Missing |
|---|---|---|
| in a desktop browser | Emscripten to build; any static web host | web packaging |
| on an iPhone, in Safari | the same web build, served over HTTPS | touch controls: the game cannot be steered without a keyboard; not tried on a phone |
| as an iOS app | Xcode, an Apple developer account, a windowing library with an iOS back end (raylib 6.2 has none; SDL3 is the designed one, a new submodule) and touch controls | all of the code |

Only `platform` asks the operating system anything. A single-player web game needs no game server. Multiplayer needs a separate server program without a window: see [multiplayer](../research/research.md#multiplayer-and-scale).

Dawn's [support page](https://github.com/google/dawn/blob/main/docs/support.md) supports Direct3D 12, Vulkan on Linux and macOS 13 or later. Its releases include [every target's libraries](../research/research.md#dawn-per-platform). CMake documents [cross-compiling](https://cmake.org/cmake/help/latest/manual/cmake-toolchains.7.html) for Linux, Android, iOS and Emscripten.
Emscripten has [`emcmake`](https://emscripten.org/docs/compiling/Building-Projects.html), the Android NDK (native development kit) ships a [CMake toolchain file](https://developer.android.com/ndk/guides/cmake), and SDL3 [lists all six targets](https://github.com/libsdl-org/SDL/blob/main/docs/README-platforms.md). Nothing here was verified by building for those targets.

> [!IMPORTANT]
> The real risk is native Android graphics, not the build tool. Draw one triangle on an Android phone before promising that target.

Windows and Linux need: the `clang-cl` spelling of the compiler flags, window surface code for each, a Dawn build for each, and packaging in `tools/`. Only a Mac is available here, so they need CI machines. Linux already builds and tests in CI and in a container; it is not a supported platform.

Windows builds with `clang-cl`, not tried yet. Both wait for [step 11 of the build plan](../plan/build-plan.md#steps-2-to-11), which needs a machine or CI, so `gpu` and `platform` stay open to change until then. Link Dawn's Debug archive into debug builds, because mixed C++ runtimes fail to link.

## Builds, shipping and revenue

### Debugging the web build

Web debugging, from Emscripten's [debugging page](https://emscripten.org/docs/porting/Debugging.html):

| Flag | Gives |
|---|---|
| `-g` | DWARF, for C++ stepping in Chrome with its extension |
| `-gsource-map` | source maps, usable with an optimised build |
| `-sASSERTIONS=2`, `-sSTACK_OVERFLOW_CHECK=2` | runtime error checks |
| `--profiling` | function names in the browser profiler |

Natively use Xcode's debugger and Metal capture, or [Tracy](https://github.com/wolfpld/tracy) for frame timing.

Keep determinism flags (`-ffp-contract=off`) the same in all kinds, or replays differ between them. See [native or Emscripten](../research/stack.md#native-c-or-emscripten).

### Production pipeline

| Step | Done today |
|---|---|
| Tests | `ctest`, by `./bfrost build` and `check` |
| Compile and zip the web build | not built |
| Version stamp | yes: written into every build and logged at start |
| Asset build, content-hashed file names, Brotli | no |
| Smoke test in a browser and on a phone | by hand |
| Crash reports with saved symbols | no |
| Licences | not built |

There is no ship command (not built).

### Ads

Partly from one search of third-party guides. [Verification](../research/research.md#shipping-and-ads) says which rows an official page backs.

| Route | How | Note |
|---|---|---|
| Your own site | [Google H5 Games Ads](https://browsergaming.com/guides/how-browser-games-make-money/) through AdSense | needs approval |
| [CrazyGames](https://docs.crazygames.com/) | their toolkit | other ad systems not allowed |
| [Poki](https://developers.poki.com/guide/share) | their toolkit | exclusivity terms not confirmed |

Design one ad interface with an adapter per route and a silent one for development. Show ads between levels, and offer rewarded ads that the player chooses. The isolation headers block ad scripts unless the ad server opts in. Test this before choosing a portal, and use the single-thread build if needed.

### Packaging

Built: `bfrostTool` cooks assets and packages a game as a Mac app ([game tooling](../modules/game-tooling.md)), and `./bfrost archive` packs the engine. [The old ship command](build-system.md#decision-one-ship-command-by-game-platform-and-release-type) is history. Not built: web packaging and names by content hash. Deferred: signing and notarising (first Mac release outside your machine), Windows and Linux (step 11), stores for phones.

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

## Decision: one version in CMakeLists.txt, semantic from 0.x

- **What:** the engine has one version, `project(bfrost VERSION X.Y.Z)` in the root `CMakeLists.txt`, following [semantic versioning](https://semver.org/) from 0.x. While it is 0.x, a minor step may break a game; from 1.0 only a major step may. The tag is `vX.Y.Z`. A game records the version it was made with in `game.json`, and the build refuses any other.
- **Why:** you asked for proper versioning on 2027-01-01. A copy of the number in a second file drifts. Rejected: accepting a newer patch or minor version for a game, because no compatibility is promised or tested yet; versions taken from Git tags alone, because an unpacked archive has no Git.
- **How:** `version.h` carries the version and commit into the tool, editor, logs and package stamp; the archive name, its `VERSION` file and its checksum file carry the version. `./bfrost bump` raises it, updates `games/*/game.json` and adds a `CHANGELOG.md` section from the Conventional Commit titles since the last tag. `./bfrost archive --tag` fails when the tag differs.
- **Impact:** every version step makes a game's maker change one line of `game.json`.

## Decision: an engine release is an archive drafted by a tag

- **What:** `.github/workflows/release.yml` runs on a `v*` tag or by hand, on macOS and Linux, and on a tag drafts a GitHub release. A person publishes it.
- **Why:** you asked for an installable engine on 2027-01-01. Rejected: publishing from CI; a build on every push.
- **How:** `./bfrost archive` packs the three build kinds, `bfrostTool`, `bfrostEdit`, the editor's files, `install.sh`, `INSTALL.txt` and the licences, strips debug symbols and refuses tests or machine paths. `./bfrost smoke` installs it in a clean folder and makes, tests, packages and builds the editor for a new game. The Projects screen is not in the archive: it works on a clone.
- **Impact:** the archive is built without link-time optimisation, whose bitcode carries this machine's paths and ties a user to one compiler; a game still optimises its own code at link time. Linux stays unsupported as a game platform.

## Decision: the code is a local Git repository

- **What:** keep the engine in Git on your Mac, on branch `master`, with no remote.
- **Why:** parallel people or agents can silently overwrite each other without it. Rejected: copied folders, because they keep no history.
- **How:** commit on `master`; a worktree is optional.
- **Impact:** you get undo and version tags. Continuous integration still needs a remote.

## Decision: every change reaches master through a pull request

Supersedes: [the code is a local Git repository](#decision-the-code-is-a-local-git-repository).

- **What:** the repository is on GitHub. Work happens on a branch from `master`; nobody pushes to `master`; a pull request is squash merged.
- **Why:** you asked on 2026-12-30. Rejected: committing on `master`, which skips the checks and leaves no review.
- **How:** `.githooks/pre-push` refuses a push to `master`. Branch protection on GitHub is not set yet.
- **Impact:** `AGENTS.md` and the Git rules change with this.
