---
title: "Build and Ship"
description: "Set up, build, run and share the trial, then the build kinds, shipping and ads."
updatedAt: 2026-12-27
tags: [type/research, topic/game-engine, topic/architecture]
status: active
---

# Build and Ship

> **Context**: Set up, build, run and share the trial, then the build kinds, shipping and ads. Up: [Blackfrost](../overview.md).

## The short answer

Today: CMake presets for Mac and web. Designed, not built: one Python script, `engine.py`, over them, plus Windows and Linux.

## The engine builds with CMake behind one script

`engine.py` is the one command for people and agents; CMake presets do the work, so Xcode and Visual Studio work without it ([commands](build-system.md#enginepy)).

```bash
python3 tools/engine.py build
```

Builds for this machine; then run the sample project:

```bash
python3 tools/engine.py run samples/minimal
```

Run the unit, layer and smoke tests:

```bash
python3 tools/engine.py test
```

Package a game:

```bash
python3 tools/engine.py package ../myGame --target web
```

`engine.py` does not exist yet. Each module is declared, with its sources, in `cmake/modules/<module>.cmake`:

```cmake
engine_add_module(physics LAYER systems SOURCES engine/systems/physics/src/World.cpp DEPENDS core math jobs)
```

- The full form also takes `PRIVATE_DEPENDS`, which holds third-party libraries. The function creates the `engine::name` alias and sets only warnings.
- `cmake/modules.cmake` has one `include` line per module, in dependency order. The root `CMakeLists.txt` is the [only one](build-system.md#decision-one-cmakeliststxt-every-target-under-cmake).
- Configure fails if a `DEPENDS` entry is not an existing `engine::` target (which stops cycles) or is in a higher layer.
- Game and module files declare targets only with `engine_add_*`, and a test rejects other target commands.

`engine.py` also offers `--json`, stable exit codes, no prompts, errors with file and line, `fetch`, `doctor`, `new`, `schema` and a headless run that saves a picture and the state:

```bash
python3 tools/engine.py run samples/minimal --headless --frames 60 --screenshot f.png --dump-state f.json --replay f
```

### How a game uses the engine

The engine is used from source. `engine.py new`, or `engine.py setup` on a fresh clone, writes an untracked `CMakeUserPresets.json` in the game:

```json
{
  "version": 8,
  "include": ["/path/to/engine/CMakePresets.json"],
  "configurePresets": [
    { "name": "mac-development", "inherits": "engine-mac-development",
      "cacheVariables": { "ENGINE_DIR": "/path/to/engine" } }
  ],
  "buildPresets": [ { "name": "mac-development", "configurePreset": "mac-development" } ],
  "testPresets": [
    { "name": "mac-development", "inherits": "engine-mac-development", "configurePreset": "mac-development" }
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
include(${ENGINE_DIR}/cmake/configurations.cmake)
add_subdirectory(${ENGINE_DIR} engine EXCLUDE_FROM_ALL)
include(cmake/game.cmake)
```

The game's own targets are in `cmake/game.cmake`, included after these lines, or they are built without the engine's flags.

- A tracked `CMakePresets.json` cannot do this: it may reach the engine only through `$penv{ENGINE_DIR}`, which an IDE opened from the Dock may lack.
- Engine presets never use `${fileDir}`: before preset version 12 it can expand to the game's folder.
- `game.json` holds the engine version, a Git tag, and configure fails on a mismatch.
- Engine files use `CMAKE_CURRENT_SOURCE_DIR` or `PROJECT_SOURCE_DIR`, never `CMAKE_SOURCE_DIR`.
- The engine's root `CMakeLists.txt` calls `project(engine)` before it reads `PROJECT_IS_TOP_LEVEL`. Without it, a game would get warnings as errors.
- What a game calls must work from the game's folder: engine paths come from `CMAKE_CURRENT_FUNCTION_LIST_DIR`, link options from [a function taking the target](build-system.md#cmakeenginetestcmake-and-warningscmake), and `find_package` uses `GLOBAL`.
- CI (continuous integration) builds `samples/minimal` from outside; step 3 of the build plan first builds a tiny outside project.

### Flags, tools and dependencies

Global flags, host tools, pins and the download cache are in [build system](build-system.md#cmake-files) ([libraries](build-system.md#libraries)). Global also means threads, SIMD (single instruction, multiple data), sanitisers, exceptions, RTTI (run-time type information), the MSVC runtime and `-ffp-contract=off`, set in `configurations.cmake` before any library is fetched. Also:

- `doctor` checks tool versions; `cmake/libraries.json` pins per platform, with a licence field.
- The cache is filled by `engine.py fetch` under a lock; builds never download, and build folders stay per worktree.
- The Emscripten port `emdawnwebgpu` downloads on first use, so `fetch` must also build it with `embuilder`; its version follows Emscripten's. SDL3 is built from the pinned source.
- The development server and `remote` take a free port and write port and token into the build folder.

### Five build kinds

| Preset | For | Checks and tools |
|---|---|---|
| `debug` | stepping through code | assertions, GPU (graphics processing unit) validation, no optimisation |
| `development` | daily work | assertions, editor, hot reload |
| `sanitize` | memory bugs | sanitisers, assertions kept |
| `profile` | measuring | optimised, timers, no editor |
| `shipping` | players | optimised; no editor, remote control or profiler linked |

One cache variable, `ENGINE_KIND`, drives the flags and `HAS_DEV_TOOLS`. Presets only pair a platform with a kind.

- CMake build types: debug is `Debug`. Development and sanitize are `RelWithDebInfo` with `-UNDEBUG`, so assertions run (tested with clang, not MSVC).
- Profile is `RelWithDebInfo`, and shipping is `Release` with symbols.
- Xcode and Visual Studio ignore the single build type, so their presets also name a `configuration`.
- **(judgement)** `<game>-editor` is built for web and desktop in debug, development and sanitize, never in profile or shipping.

### Testing

- Unit tests also run in web builds under Node. Keep `-sENVIRONMENT` on the game program only.
- Node lets the main thread block and a browser does not, so add a headless browser test before relying on threads.
- Image tests use a tolerance, with one set of pictures per graphics back end.
- `engine.py test` is the single gate. Checks before a merge need a remote, which does not exist yet.

### How to add things

| To add | Do | Build files edited |
|---|---|---|
| Module | a folder, `cmake/modules/<module>.cmake`, one line in `cmake/modules.cmake`, one dependency table row | two, plus the table |
| Shader | drop `Name.hlsl` in the module's `shaders/`, entry points beside it | one line in `cmake/modules/<module>.cmake` |
| Library | one entry with pinned version and hash in `cmake/libraries.json` | one, plus a wrapper if it lacks CMake |
| Build kind | `ENGINE_KIND` handling and presets | two |
| Game | `python3 tools/engine.py new myGame` | none |
| Platform | `cmake/platforms/`, `foundation/platform/src/`, a packager target, often `gpu` | yes, real porting work |

Packaging runs after the build, never inside it. `tools/packager` takes the outputs and `game.json`, builds assets, signs, zips and smoke tests. Android needs a Gradle project that calls CMake, and iOS a generated Xcode project. Both are packager templates.

`engine_add_game` alone picks a program or a shared library; Android needs a library. Shipping is built with symbols. The packager splits and stores them, and writes the licence list.

### What would force a change of build tool

- A platform that supports neither CMake nor a toolchain file. Consoles were not checked.
- A team large enough to need distributed builds. Try Ninja and a compile cache first.
- A key library that drops CMake, when wrapping it costs too much.
- Raw CMake piling up in modules and game projects. This is the likeliest cause, and you control it.
- A CMake release that breaks old behaviour, so pin the version.

After a change you would rewrite `cmake/` and the module files. Sources and games stay.

### Four platforms come early

| Platform | When | Graphics | State |
|---|---|---|---|
| Web | early | the browser's WebGPU | the trial builds |
| macOS | early | Dawn on Metal | the trial builds |
| Windows | early, must build and run | Dawn on Direct3D 12 | never built |
| Linux | early, must build and run | Dawn on Vulkan | never built |
| iOS | later | Dawn on Metal, iOS 14 or later, "best effort" | never built |
| Android | later | Dawn calls it work in progress; Android 8 or later | never built |

Dawn's [support page](https://github.com/google/dawn/blob/main/docs/support.md) supports Direct3D 12, Vulkan on Linux and macOS 13 or later. Its releases include [every target's libraries](../research/research.md#dawn-per-platform). CMake documents [cross-compiling](https://cmake.org/cmake/help/latest/manual/cmake-toolchains.7.html) for Linux, Android, iOS and Emscripten.
Emscripten has [`emcmake`](https://emscripten.org/docs/compiling/Building-Projects.html), the Android NDK (native development kit) ships a [CMake toolchain file](https://developer.android.com/ndk/guides/cmake), and SDL3 [lists all six targets](https://github.com/libsdl-org/SDL/blob/main/docs/README-platforms.md). Nothing here was verified by building for those targets.

> [!IMPORTANT]
> The real risk is native Android graphics, not the build tool. Draw one triangle on an Android phone before promising that target.

Windows and Linux need: compiler flags for MSVC, window surface code for each, a Dawn build for each, and a packager in Python instead of shell. Only a Mac is available here, so they need CI machines.

Try `clang-cl` on Windows. Both wait for [step 11 of the build plan](../plan/build-plan.md#steps-2-to-11), which needs a machine or CI, so `gpu` and `platform` stay open to change until then. Link Dawn's Debug archive into debug builds, because mixed C++ runtimes fail to link.

## Decision: CMake with a Python front script

- **What:** `engine.py` runs `build`, `run`, `test` and `package` over CMake presets.
- **Why:** your libraries document CMake for every target, and one script is easier to drive. Rejected: xmake and Premake, because you would write the web and Android support. A second manifest file per module, because two files drift.
- **How:** an explicit module list and `engine_add_*` calls.
- **Impact:** you need Python. The script and function are not built.

## Decision: four platforms early, two later

- **What:** web, macOS, Windows and Linux must build and run. Android and iOS come later.
- **Why:** you want desktop games early. Rejected: a folder per operating system, because SDL3 would leave most empty.
- **How:** keep `sdl`, `web` and `headless` back ends, with operating system files only where needed.
- **Impact:** Windows and Linux need test machines, and neither is tried.

## Decision: five build kinds

- **What:** `debug`, `development`, `sanitize`, `profile` and `shipping`.
- **Why:** today's sanitiser build drops assertions. Rejected: `Release` as the only kind, because checks and tools then ship or vanish together.
- **How:** each preset sets its build type, and shipping links no development modules.
- **Impact:** more build folders on disk.

## Decision: fix the sanitiser build first

This is about the old trial only. The new engine starts at [step 0 of the build plan](../plan/build-plan.md#step-0-skeleton-and-checks), which has this right from the start.

- **What:** when code work resumes, the first task is making the `sanitize` preset keep assertions.
- **Why:** today it passes while checking less than it should. It was chosen for you, is not among the [accepted records](../decisions.md) and so stays a proposal.
- **How:** follow the build types under [five build kinds](#five-build-kinds).
- **Impact:** an assertion may start failing.

## Decision: releases are numbered and kept

- **What:** each release has a version and Git commit stamped in it, and you keep its package and symbols.
- **Why:** a bad release must be undone in minutes. Rejected: rebuilding an old commit, because tools change.
- **How:** `engine.py package` stamps the build, names files by content hash and runs a smoke test. To roll back a web game, upload the previous package.
- **Impact:** disk space per release. A rolled-back release refuses saves from a newer format.

## Set up and build the trial

Code: `~/Desktop/products/web-3d-engine`. The layout is in [architecture](../architecture/01-today-the-trial-is-not-this.md#today-the-trial-is-not-this-yet).

### Tools

| Tool | Version used | Needed for |
|---|---|---|
| Xcode command line tools | Apple clang 21 | Mac build |
| CMake | 4.5.2, at least 3.28 | every build |
| Python | 3.10 or newer | shader step, local server |
| Emscripten | 7.0.5 | web build |
| glslang | 16.7.0 | HLSL (High-Level Shader Language) to SPIR-V |
| naga | 31.0.1 | SPIR-V to WGSL (WebGPU Shading Language); needs Rust's `cargo` to install |
| SDL3 | 3.4.22 | Mac build; the web build fetches its own |
| Dawn release | v20261225.195847 | Mac build |
| ngrok | 3.39.17 | phone testing only |

GLM 1.0.1 is downloaded by CMake on the first build.

### Set up once

```bash
brew install cmake emscripten glslang sdl3
```

Homebrew installs compilers and libraries; then:

```bash
cargo install naga-cli
```

For the Mac build, download the macOS Release archive from [Dawn's releases](https://github.com/google/dawn/releases) and unpack it in `third_party/`.

### Web, for players

```bash
./tools/packager/package.sh
```

Builds without traces or remote control; writes `dist/web-3d-engine-web.zip` for a static host.

### Web, for testing

```bash
emcmake cmake --preset web-dev
```

Then compile:

```bash
cmake --build --preset web-dev -j8
```

```bash
mkdir -p build/site && cp build/web-dev/index.{html,js,wasm} build/site/
```

Only these three files are served, so local paths stay private.

```bash
python3 tools/dev/serve.py build/site 8080
```

Open `http://127.0.0.1:8080/`. This build sends traces and obeys `control.json`; never give it to players.

### Mac and tests

```bash
cmake --preset mac
```

```bash
cmake --build --preset mac -j8
```

```bash
ctest --preset mac
```

This runs the tests; run it after every change.

```bash
./build/mac/bin/engine
```

The `sanitize` preset builds the same with address and undefined-behaviour checks.

### On a phone

Phones need HTTPS for WebGPU. With the local server running:

```bash
ngrok http 8080
```

Open the address it prints. Anyone who has it can load the page and add to the trace log, so stop it after testing. See [what the traces collect](../history/web-trial.md#what-the-traces-collect).

### Measured build times, M1 Pro

| Build | Time |
|---|---|
| Web, clean | 9 s |
| Web, after one source file changed | 6 s, mostly link-time optimisation |
| Mac, clean | 5 s |
| Download size, Brotli | 214 KB program and 48 KB script |

The clean builds used an empty build folder with tools and Emscripten's caches already present, so a first ever build takes longer.

### Problems met and their fixes

| Problem | Fix |
|---|---|
| `Threads::Threads` not found with Dawn | find the Threads package before Dawn |
| GLM headers fail as errors on the web | fetch GLM as a system dependency |
| Closure compiler fails | it needs Java 21; with it, release builds should pass `--closure=1` |
| Threads do not start in the browser | serve the two isolation headers, or configure with `-DENGINE_THREADS=OFF` |
| Release page says headers are missing | set both headers on the host, or build without threads |
| Page shows no WebGPU support | use a current browser; iOS 26 or later |
| Local paths visible through the tunnel | serve `build/site`, never `build/web` |

### Other platforms, not tried

| Target | Needs | Watch for |
|---|---|---|
| Android | Android Studio, NDK r28 or newer | pausing destroys the drawing surface; 16 KB memory pages |
| iOS | Xcode and a developer account | Xcode 27.3 now answers on this Mac |
| Windows | Visual Studio Build Tools | build in CI and test on real hardware |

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

![Production pipeline](../../diagrams/production-pipeline.svg)

Edit: [`production-pipeline.drawio`](../../diagrams/production-pipeline.drawio)

| Step | Done today |
|---|---|
| Tests | native `ctest`, run by hand |
| Compile and zip the web build | `tools/packager/package.sh` |
| Asset build, content-hashed file names, Brotli, version stamp | no |
| Smoke test in a browser and on a phone | by hand |
| Crash reports with saved symbols | no |
| Licence list in the game | no |

One command (`engine.py package --target web`) should do all of it and stop at the first failure.

### Platforms

| Target | Package | Needs | State |
|---|---|---|---|
| Web | static files; long cache for hashed files, the two isolation headers for threads | any static host | zip works |
| Mac | `.app`, signed and [notarised](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) | Apple developer account | plain executable only |
| iOS | `.ipa` through Xcode | account; [review rules](https://developer.apple.com/app-store/review/guidelines/) | not built |
| Android | `.aab` through Gradle | NDK; [16 KB pages](https://developer.android.com/guide/practices/page-sizes), [target level](https://developer.android.com/google/play/requirements/target-sdk) | not built |
| Windows, Linux | zip, installer or Steam | build in CI, test on hardware | not built |

A single-player web game needs no game server. Multiplayer needs a separate server program without a window: see [multiplayer](../research/research.md#multiplayer-and-scale).

### Ads

Partly from one search of third-party guides. [Verification](../research/research.md#shipping-and-ads) says which rows an official page backs.

| Route | How | Note |
|---|---|---|
| Your own site | [Google H5 Games Ads](https://browsergaming.com/guides/how-browser-games-make-money/) through AdSense | needs approval |
| [CrazyGames](https://docs.crazygames.com/) | their toolkit | other ad systems not allowed |
| [Poki](https://developers.poki.com/guide/share) | their toolkit | exclusivity terms not confirmed |

Design one ad interface with an adapter per route and a silent one for development. Show ads between levels, and offer rewarded ads that the player chooses. The isolation headers block ad scripts unless the ad server opts in. Test this before choosing a portal, and use the single-thread build if needed.

## Key takeaways

- Never give players the `web-dev` build.
