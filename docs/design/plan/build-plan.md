---
title: "Build Plan"
description: "The exact scope of the minimal engine, the order to build it in and how each step is accepted."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Build Plan

> **Context**: The exact scope of the minimal engine, the order to build it in and how each step is accepted. Up: [Start here](../start-here.md).

## The short answer

Sprites and text, input, movement and collision, sound, cooked assets, saves, web and Mac packages. Steps 0 to 10 get there; step 11 (Windows, Linux) waits for a machine. A step is done when its checks pass.

## In and out

| In the minimal engine | Out until a game needs it |
|---|---|
| sprites, tiles, text, one camera per view | 3D meshes, lights, shadows, ray tracing |
| keyboard, touch, gamepad as named actions | rebinding screen |
| 2D physics, fixed step | 3D physics |
| entities, components, JSON scenes | editor, undo, remote control, scripting |
| short sounds and music | positional audio, mixing effects |
| saves and settings | cloud saves, ads, purchases, analytics |
| log, metrics, overlay | crash upload, telemetry |
| web and macOS packages | Android, iOS, installers, signing |

The trial's 3D code stays where it is. 3D returns later as a second render path and new components.

## Step 0: skeleton and checks

Build the rules before there is anything to break them.

```text
gameEngine/
  .gitignore  .clang-format  CMakeLists.txt  CMakePresets.json
  tools/engine.py
  cmake/  configurations.cmake  warnings.cmake  moduleRules.cmake  libraries.cmake  libraries.json
          engineModule.cmake  engineTest.cmake  expectCrash.cmake
          modules.cmake  modules/core.cmake  tests.cmake
          layerFixtures/{upward,unlisted}.cmake
  engine/foundation/core/  README.md
      include/engine/core/base/Types.h  Assert.h
      src/Assert.cpp
      tests/TypesTest.cpp  CanaryAssert.cpp  CanaryBounds.cpp  CanaryAsan.cpp
  tests/layers/  run.py
  tools/build/engine_cli/  __main__.py  presets.py  process.py  report.py  commands/
```

Step 0 also creates `cmake/platforms/web.cmake`, `cmake/platforms/macos.cmake` (empty) and `tools/build/engine_cli/commands/{__init__,doctor,fetch,build,test}.py`.

### What differs from the full build system

- The root `CMakeLists.txt` leaves out the shader and game includes and the program files (tools, player, `samples/minimal`). Its Windows and Linux branches stop with "not supported yet".
- There is no `host-tools` preset and no `ENGINE_HOST_TOOLS_DIR` check until the first host tool, in step 3.
- Presets: `engine-mac-{development,sanitize,shipping}` and `engine-web-{development,sanitize,shipping}`.
- `cmake/tests.cmake` registers `tests/layers/run.py` as one CTest test.

### File contents

| File | Content |
|---|---|
| `.gitignore` | `/build/`, `/thirdParty/` (root only: `tools/build/` and `docs/design/build/` are tracked), `__pycache__/`, `.DS_Store`, `CMakeUserPresets.json` |
| `.clang-format` | `BasedOnStyle: LLVM`, `IndentWidth: 4`, `ColumnLimit: 120`, `AccessModifierOffset: -4`, `PointerAlignment: Left` |
| `engine.py` | adds `tools/build` to `sys.path`, calls `engine_cli.__main__.main()` |
| `cmake/libraries.json` | the pins, read by CMake and `engine.py`: [format](../build/build-system.md#libraries). Step 0 has doctest only: [2.5.3](https://github.com/doctest/doctest/archive/refs/tags/v2.5.3.tar.gz), MIT |
| `libraries.cmake` | reads that file and declares `doctest::doctest` as `SYSTEM` |

`engine.py fetch` fails on an empty `sha256` and verifies every other. To pin a library, run `engine.py fetch --pin <name>`, which downloads it and prints the hash; compare that with a second source before writing it into `libraries.json`.

`ENGINE_ASSERT(cond)` is the only check macro in step 0; messages and `ENGINE_VERIFY` come in step 1. It prints `assert failed: <expression> <file>:<line>` and aborts. When off, `cond` sits inside `sizeof` and is not evaluated. `Assert.cpp` may use `std::fprintf(stderr, ...)`, the one exception to the logging rule.

`Types.h` defines `u8`, `u16`, `u32`, `u64`, `i8`, `i16`, `i32`, `i64`, `f32`, `f64` and `usize` in namespace `engine`, not `engine::core`. The module `README.md` states its job, public types and threading rule.

### Canaries

| Program | Kinds | Passes when |
|---|---|---|
| `canary_assert` | debug, development, sanitize | dies and prints `assert failed` |
| `canary_asan` | sanitize, only when `ENGINE_SANITIZER` is `address` | dies and prints `AddressSanitizer` |
| `canary_bounds` | every kind | prints `canary-bounds: reached`, dies, never prints `canary-bounds: survived` |

A hardening trap prints nothing, which is why the bounds canary prints around the fault. It flushes standard output after the first line. The data-race canary arrives with `jobs` workers. A module's canaries sit in its `tests/`.

### Layer fixtures

Each fixture is a file in `cmake/layerFixtures/`. `run.py` configures the repository root with `-DENGINE_LAYER_FIXTURE=<name>`, in a temporary build folder.

| Fixture | Sets up | Expected message |
|---|---|---|
| `upward` | allows `low` to use `high`, adds `high` in `systems`, then `low` in `foundation` | `may not depend upwards` |
| `unlisted` | adds a module with no row | `add a row to cmake/moduleRules.cmake` |

`run.py` requires a failed configure and collapses white space before matching, because CMake wraps long messages.

### Tools, cache and checks

- `doctor` wants Python 3.10 or newer with `tarfile.data_filter` (3.10.12 added it to 3.10), CMake 3.28 or newer, Apple clang 21 or newer, Emscripten 7.0.5 exactly (Homebrew prints it as `7.0.5-git`, which counts), and the Node it uses. glslang and naga join at step 3.
- The library cache is `$ENGINE_CACHE_DIR`, by default `~/.cache/blackfrost/`. `engine.py` passes it to CMake; an editor uses the default. Unpack with a safe tar filter, under a lock file.
- `--target mac|web` names the platform, by default the host. `--kind` defaults to `development`. The preset is `engine-<target>-<kind>`.
- `engine.py check` arrives in step 1. Until then, say that format, static analysis, size limits and secrets were not checked.

Checks:

1. `engine.py doctor` and `engine.py fetch` succeed; a second `fetch` downloads nothing.
2. `engine.py test` passes for `--kind development` and `--kind sanitize`, for `--target mac` and `--target web`.
3. Every canary passes, and `engine.py test` reports more than zero tests.
4. Both layer fixtures fail to configure with their messages.
5. For Mac and web (before the web one, `export EMSCRIPTEN_ROOT="$(em-config EMSCRIPTEN_ROOT)"`): configure the shipping preset with `cmake --preset engine-<target>-shipping -DENGINE_WERROR=ON`, then build it with `cmake --build --preset`.
6. Each check is seen to fail once: remove a planted fault, change an expected message, add an unused variable. Undo after.

Commit only when you are asked to.

## Step 1: core, math, jobs and checks

Folders are under `engine/foundation/`. `core` headers are in `core/include/engine/core/<group>/`, one header per item, each with its `.cpp` in `core/src/` when it has one (memory ones in `core/src/memory/`) and its test in `core/tests/`. Everyday types (`Result`, `Error`, `Id`, `SlotMap`, `Arena`, `Ticket`, `Ticks`, `TimeSource`, `FixedVector`, `Rng`, the math types) are in namespace `engine`; the rest are in `engine::core` or `engine::jobs`.

Build each to its note: [core](../lld/core.md#public-surface-and-acceptance), [math](../lld/math.md#public-surface-and-acceptance) and [jobs](../lld/jobs.md#public-surface-and-acceptance).

### engine.py check

`tools/build/engine_cli/commands/check.py` calls `tools/checks/`. The [check rules](../build/safety-and-testing.md#what-is-read) say what each rule reads, fails on and lets pass. Step 1 builds every rule except the two marked step 7.

## Steps 2 to 11

Web checks that need a browser are pages run by hand, and sprites blend in gamma space until the tone-map pass exists ([choices](../decisions.md#taken-on-your-behalf-2026-12-27)).

| Step | Builds | Accepted when |
|---|---|---|
| 2 | [`platform`](../lld/platform.md): clock, files, input, window; `sdl`, `web`, `headless`; [SDL3](../build/libraries.md#sdl3); [web running](../build/build-system.md#running-on-the-web) | a headless program runs 60 frames and exits; the test program `platform_window_test` (`engine.py run platform_window_test`) opens a window on Mac, and in a browser with `--target web` |
| 3 | `formats` data views (mesh, texture, shader; no files yet) and `ImageData`, which owns readback pixels; [`gpu`](../lld/gpu.md) with `webgpu` and `null`; [Dawn and the shader tools](../build/libraries.md) | the cleared target is read back and a pixel equals the clear colour, on Mac and web; `null` records the same calls (add an `engine-mac-null` preset and run it); a tiny project outside the repository configures, builds and runs on both targets |
| 4 | `renderer`: sprites only, with textures made in code; targets and readback | 1,000 sprites in one test scene; image check; draw calls under 20 |
| 5 | `formats` pack files, asset builder for textures and fonts, `assets`, `renderer` text | broken pack files return errors; a changed source rebuilds only itself; a line of text passes the image check |
| 6 | `reflect`, `scene`, scene files | save and load a scene gives the same bytes; a version 0 file, planted as a test fixture, upgrades |
| 7 | `app`, `bindings`, `project`, `control` (queue only), `player`, [`debug` overlay](../lld/debug.md#turning-it-on); `samples/minimal`; [splash and version stamp](../lld/app.md#splash-screen-and-version-stamp). Leave out what needs `physics`, `audio`, `animation` or `services`: steps 8 and 9 add those dependencies, members and calls | a project outside the repository builds and runs on both targets; the [shipping proof](../lld/debug.md#proof-that-shipping-cannot-enable-it) holds; a test reads the version from the sample's log line; a test with a window asserts that the splash state ends before the game's first update |
| 8 | input actions, 2D physics, audio; [tiles](../subsystems/subsystems.md#camera-tiles-and-sprite-animation) (Tiled JSON importer in the asset builder, tile map in `formats`, chunks drawn by `bindings`, solid tiles to `physics`); sprite animation (`systems/animation`) | the sample sprite moves, stops on a solid tile and makes a sound; a tile map edit rebuilds only itself; a clip shows the same frame at the same step; the replay's state hash (of the scene file bytes after the last step) equals the value committed with the test |
| 9 | `services`: saves and settings | a save survives a reload in the browser and a restart on Mac |
| 10 | packager, budgets, trace export, [app icons](../lld/app.md#app-icons) | web zip passes the [budgets](../build/performance.md#budgets) on the phone, opened over [HTTPS](../build/build-system.md#running-on-the-web); Mac app passes the size and allocation budgets on this Mac; `engine.py package` finds the splash's marker symbol in each; measured memory fits the [split](../build/performance.md#memory), or the split is changed |
| 11 | Windows and Linux, **only when a machine or CI exists**: `platforms/windows.cmake` and `linux.cmake`, `clang-cl` warning spelling, Dawn builds, surface code, packager targets | steps 0 to 10 checks pass on both; the sample runs and draws on each |

Only core, math and jobs have signatures. The first task of each later step is to write that step's module signatures and get them agreed; do `reflect`, `scene` and `assets` together, before step 5. Step 5 also designs the asynchronous file read and the [background job queue](../lld/jobs.md), which asset loading needs.

Android and iOS come after step 11 and are not planned here. Each step also passes `engine.py test`, adds the module's `README.md` and `cmake/modules/<module>.cmake`, and updates its row in `moduleRules.cmake`.

## Where each step is designed

| Step | Read |
|---|---|
| 0 | [build system](../build/build-system.md) |
| 1 | [C++ rules](../rules/cpp-rules.md), [handles and memory](../lld/core.md#handles-and-memory), [logging](../lld/core.md#logging) |
| 2 | [platform](../lld/platform.md), [libraries](../build/libraries.md), [start and stop](../lld/app.md#engine-ownership) |
| 3 and 4 | [GPU device](../lld/gpu.md), [libraries](../build/libraries.md), [renderer design](../lld/renderer.md) |
| 5 | [assets](../lld/formats.md) |
| 6 | [entities and components](../lld/scene.md), [scene and save files](../lld/formats.md#common-header) |
| 7 and 8 | [the loop](../lld/app.md#the-loop), [layout](../architecture/layout.md#framework) |
| 9 | [scene and save files](../lld/services.md#save-files) |
| 10 | [performance](../build/performance.md) |

Steps 2 to 11 name modules and checks, not every file. Plan each step's files from the layout before writing them.

## Decision: rules before features

- **What:** step 0 is only build rules and checks.
- **Why:** a rule added after the code is broken on day one. Rejected: a visible demo first.
- **How:** every check is seen to fail once.
- **Impact:** the first step shows nothing on screen.

## Key takeaways

- A step without a passing check is not done.
