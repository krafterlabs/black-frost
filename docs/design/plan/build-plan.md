---
title: "Build plan: the steps and what each must pass"
description: "The scope of the minimal engine, the order to build it in, how each step is accepted, and where every topic is settled."
updatedAt: 2027-01-01
---

# Build plan: the steps and what each must pass

> **Context**: The scope of the minimal engine, the order to build it in, how each step is accepted, and where every topic is settled. Up: [start here](../start-here.md).

## The short answer

The minimal engine draws lit 3D meshes, sprites and text, reads input, moves things and finds collisions, plays sound, loads built assets, saves, and packages for web and Mac. Steps 0 to 10 get there. Step 11, Windows and Linux, waits for a machine. A step is done only when its checks pass.

## In and out

| In the minimal engine | Out until a game needs it |
|---|---|
| 3D meshes, one sun light, PBR materials, sprites, tiles, text, one camera per view | shadows, ray tracing |
| keyboard and mouse as named actions | rebinding screen |
| 2D physics, fixed step | 3D physics |
| entities, components, JSON scenes | editor, undo, remote control, scripting |
| short sounds and music | positional audio, mixing effects |
| saves and settings | cloud saves, ads, purchases, analytics |
| log, metrics, overlay | crash upload, telemetry |
| web and macOS packages | Android, iOS, installers, signing |

The [first game](../start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes) is a jet fighter game, so meshes come first. The web trial's terrain and 3D code is worth reading before writing ours.

## Habits that keep the engine small

| Do | Do not |
|---|---|
| Grow the engine from one small game | Build a general engine and look for a game later |
| Measure before and after each change | Trust an estimate over a measurement |
| Test on a real phone early | Judge performance from the Mac alone |
| Keep the simulation free of window, graphics and audio code | Let library types spread through gameplay code |
| Add a library when a game needs it | Add libraries because they are popular |

## What goes in the engine

The engine holds how; a game holds what and when, its content and its numbers ([engine and game](../build/engine-and-game.md)). The same note has the [order for moving game code into the engine](../build/engine-and-game.md#order-of-the-moves).

> The owner has since asked for the editor now: panels, gizmos and undo of edits are built ([editor](../modules/editor.md#the-editor)), ahead of this plan.

## Step 0: skeleton and checks

Build the rules before there is anything to break them. Built on 2026-12-28, with CMake and CTest instead of the planned `bfrost.py`:

| Part | Where |
|---|---|
| build files | `CMakeLists.txt`, `CMakePresets.json`, `cmake/` ([files](../build/build-system.md#cmake-files)) |
| `base`: number types, `BFROST_ASSERT`, logger, engine settings | `source/engine/core/base/` |
| tests and canaries | `tests/base/` |
| layer fixtures | `cmake/tests.cmake`, run by the `bfrost_layer_*` tests |
| libraries | spdlog and inih, submodules in `vendor/` |
| sample | `samples/minimal/` |

Done: nothing is left.

`BFROST_ASSERT(cond)` is the only check macro in step 0; messages and `BFROST_VERIFY` come in step 1. It prints `assert failed: <expression> <file>:<line>` and aborts. When off, `cond` sits inside `sizeof` and is not evaluated.

A hardening trap prints nothing, which is why the bounds canary prints before and after the fault. A module's canaries sit in `tests/<module>/`. The data-race canary arrives with `jobs` workers.

Each check is seen to fail once: remove a planted fault, change an expected message, add an unused variable. Undo after. Commit only when you are asked to.

## Step 1: base, math, jobs and checks

**Rule (owner, 2026-12-28):** build a piece only when a feature uses it. The pieces listed here are what may be built, not what must be built first.

Folders are under `source/engine/core/`. `base` headers are in `base/include/base/<group>/`, one header per item, each with its `.cpp` in `base/src/` when it has one (memory ones in `base/src/memory/`) and its test in `tests/base/`. Everyday types (`Result`, `Error`, `Id`, `SlotMap`, `Arena`, `Ticket`, `Ticks`, `TimeSource`, `FixedVector`, `Rng`, the math types) are in namespace `bfrost`; the rest are in `bfrost::base` or `bfrost::jobs`.

Build each to its note: [base](../modules/core.md#public-surface-and-acceptance), [math](../modules/core.md#public-surface-and-acceptance-1) and [jobs](../modules/core.md#public-surface-and-acceptance-2).

### Repository checks

The [check rules](../build/safety-and-testing.md#what-is-read) say what each rule reads, fails on and lets pass. Step 1 builds every rule except the two marked step 7, with an existing tool where one fits, else in `tools/rules.py`.

## Own renderer

Since 2026-12-31 our own window and renderer on GLFW and OpenGL replace raylib's, in the eight steps of [own renderer](../modules/own-renderer.md#steps). It replaces the `gpu` and `platform` work of steps 2 to 4 below. Not built.

## Order of work: the jet game first

Since 2026-12-29 the order is the [Rime Run milestones](../game/rime-run.md#build-order); the iterations below are the earlier plan.

This is the priority order. Each iteration adds only what the [jet game](../start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes) calls next, and ends with something you can see in the browser. The [step table](#steps-2-to-11) says what a module must pass; an iteration takes only the part of a step it needs. The tasks are in the [task list](../../TODO.md).

| Iteration | You see | The game code gains | Engine gains | From steps |
|---|---|---|---|---|
| 1 | a window with a plain colour | `OnStart`, `OnUpdate` | `platform`, a `gpu` that clears, the loop in `application` | 2, 3, 7 |
| 2 | a shape you can steer | entities and input actions | `world`, shaders, one mesh and a camera in `renderer` | 3, 4, 6, 8 |
| 3 | the jet model | a model named by the game | glTF through a small `assetBuilder`, `assets` | 5 |
| 4 | mountains under a sun | terrain settings | `procedural` terrain, one sun light, PBR materials | 4 |
| 5 | hits, explosions and sound | `OnDestroy`, `OnStop` | a hit test, `audio` | 8 |
| 6 | grass, foliage, sun reflections | nothing new | instanced plants, sky light for reflections | 4, after 10 |
| 7 | a 3D test scene | a second scene in the sample | only what that scene shows is missing | none |

After the iterations, in this order when you want them: saves and settings (step 9), packaging and budgets (step 10), Windows and Linux (step 11), then Luau scripting and the editor, each when its trigger in the [task list](../../TODO.md#no-priority-yet) happens.

### How one iteration runs

1. Write the game code the iteration needs, as if the engine already had it.
2. You agree the signatures that code calls.
3. A failing test or a failing browser page first, then the engine code.
4. Done when the sample shows it on the web and on the Mac, and `make check` passes.
5. Update the module note and the task list.

### What each iteration needs from you first

| Iteration | Your decision | Download to approve |
|---|---|---|
| 1 | the `platform` and `gpu` interfaces (OWN-09, OWN-10) | SDL3 and Dawn submodules; Emscripten's `emdawnwebgpu` port |
| 2 | camera view (OWN-20), shader compiler (OWN-11), `World` and renderer types (OWN-13, OWN-16) | the shader tools |
| 3 | art style (OWN-12) | the jet model: file, source and licence; the glTF reader |
| 4 | none | terrain textures, if any |
| 5 | hit test or Box2D (OWN-21) | miniaudio, sound files |
| 6 and 7 | none | plant models and textures |

## Decision: iterations driven by the game's code

- **What:** work follows the iterations above, not the module steps one after another.
- **Why:** you want to see how easy the game code is from the start. Rejected: building every module bottom-up, which shows game code only at step 7.
- **How:** each iteration starts from the calls the jet game makes, then fills them in.
- **Impact:** modules grow in slices, so a note says which part of it exists.

## Decision: ship a game first, own the parts later

- **What:** the engine starts as small as possible, on ready-made libraries. We replace a library with our own code when the shipped game gives a reason.
- **Why:** you chose this on 2026-12-28. Rejected: writing each system ourselves before there is a game.
- **How:** a library stays behind our interface, so game code does not change when it is replaced.
- **Impact:** whether [Filament](https://github.com/google/filament) draws the first game is open: a trial must show it works in the browser. It draws with WebGL 2 there, which would change the WebGPU-only choice.

## Decision: build only what a feature uses

- **What:** a piece is built when the sample or the engine calls it. A list in a design note says what may be built.
- **Why:** you chose this on 2026-12-28, after pieces that only their tests used were removed. Rejected: building a module to its full note first.
- **How:** review asks which feature calls each new piece.
- **Impact:** containers, memory tools, `jobs`, metrics and error types wait for their first use.

## Steps 2 to 11

Web checks that need a browser are pages run by hand, and sprites blend in gamma space until the tone-map pass exists ([choices](../decisions.md#taken-on-your-behalf-2026-12-27)).

| Step | Builds | Accepted when |
|---|---|---|
| 2 | [`platform`](../modules/platform.md): clock, files, input, window; `sdl`, `web`, `headless`; [SDL3](../research/stack.md#sdl3); [web running](../build/build-system.md#running-on-the-web) | a headless program runs 60 frames and exits; the test program `platform_window_test` opens a window on Mac, and in a browser when built for the web |
| 3 | `formats` data views (mesh, texture, shader; no files yet) and `ImageData`, which owns readback pixels; [`gpu`](../modules/gpu.md) with `webgpu` and `null`; [Dawn and the shader tools](../research/stack.md#pinned-versions) | the cleared target is read back and a pixel equals the clear colour, on Mac and web; `null` records the same calls (a `BFROST_GPU=null` build runs it); a tiny project outside the repository configures, builds and runs on both targets |
| 4 | `renderer`: 3D meshes made in code, a camera and one sun light; targets and readback | a lit mesh in a test scene passes the image check |
| 5 | `formats` pack files, asset builder for textures, fonts and glTF models, `assets`, `renderer` sprites and text | broken pack files return errors; a changed source rebuilds only itself; a line of text passes the image check |
| 6 | `reflect`, `world`, scene files | save and load a scene gives the same bytes; a version 0 file, planted as a test fixture, upgrades |
| 7 | `application`, `bindings`, `project`, `control` (queue only), `bfrostRuntime`, [`debug` overlay](../modules/debug.md#turning-it-on); `samples/minimal`; [splash and version stamp](../modules/app.md#splash-screen-and-version-stamp). Leave out what needs `physics`, `audio`, `animation` or `services`: steps 8 and 9 add those dependencies, members and calls | a project outside the repository builds and runs on both targets; the [release proof](../modules/debug.md#proof-that-release-cannot-enable-it) holds; a test reads the version from the sample's log line; a test with a window asserts that the splash state ends before the game's first update |
| 8 | input actions, 2D physics, audio; [tiles](../modules/world.md#camera-tiles-and-sprite-animation) (Tiled JSON importer in the asset builder, tile map in `formats`, chunks drawn by `bindings`, solid tiles to `physics`); sprite animation (`systems/animation`) | the sample sprite moves, stops on a solid tile and makes a sound; a tile map edit rebuilds only itself; a clip shows the same frame at the same step; the replay's state hash (of the scene file bytes after the last step) equals the value committed with the test |
| 9 | `services`: saves and settings | a save survives a reload in the browser and a restart on Mac |
| 10 | packager, budgets, trace export, [app icons](../modules/app.md#app-icons) | web zip passes the [budgets](../build/performance.md#budgets) on the phone, opened over [HTTPS](../build/build-system.md#running-on-the-web); Mac app passes the size and allocation budgets on this Mac; the packaging step finds the splash's marker symbol in each; measured memory fits the [split](../build/performance.md#memory), or the split is changed |
| 11 | Windows and Linux, **only when a machine or CI exists**: branches in `settings.cmake`, `clang-cl` warning spelling, Dawn builds, surface code, packager targets | steps 0 to 10 checks pass on both; the sample runs and draws on each |

Only base, math and jobs have signatures. The first task of each later step is to write that step's module signatures and get them agreed; do `reflect`, `world` and `assets` together, before step 5. Step 5 also designs the asynchronous file read and the [background job queue](../modules/core.md#jobs-work-on-other-threads-or-inline), which asset loading needs.

Android and iOS come after step 11 and are not planned here. Each step also passes both workflow presets, updates the module's design note, and adds its line to `cmake/engine.cmake` in [the listed order](../build/layout.md#who-may-depend-on-whom).

## Where each step is designed

| Step | Read |
|---|---|
| 0 | [build system](../build/build-system.md) |
| 1 | [coding conventions](../../coding-conventions.md), [handles and memory](../modules/core.md#handles-and-memory), [logging](../modules/core.md#logging) |
| 2 | [platform](../modules/platform.md), [stack](../research/stack.md#pinned-versions), [start and stop](../modules/app.md#engine-ownership) |
| 3 and 4 | [GPU device](../modules/gpu.md), [stack](../research/stack.md#pinned-versions), [renderer design](../modules/renderer.md) |
| 5 | [assets](../modules/formats.md) |
| 6 | [entities and components](../modules/world.md#scene-entities-components-and-scene-files), [scene and save files](../modules/formats.md#common-header) |
| 7 and 8 | [the loop](../modules/app.md#the-loop), [layout](../build/layout.md#application) |
| 9 | [scene and save files](../modules/services.md#save-files) |
| 10 | [performance](../build/performance.md) |

Steps 2 to 11 name modules and checks, not every file. Plan each step's files from the layout before writing them.

## Where every topic is settled

**Designed** means a note says how it works. **Deferred** means it has a trigger and a reason. This table is about design, not about what is built.

### Project topics

| Topic | State | Where |
|---| --- |---|
| Goals | covered | [start here](../start-here.md#goal), [targets](goals-and-graphics.md#the-six-goals) |
| Non-goals | added | [non-goals](../start-here.md#decision-what-the-engine-will-not-do) |
| Constraints | filled | [non-goals](../start-here.md#decision-what-the-engine-will-not-do) |
| Components and boundaries | covered | [layers](../build/layout.md#who-may-depend-on-whom) |
| Data flow | covered | [one frame](../../architecture.md#one-frame), [paths](../../architecture.md#every-other-path) |
| Ownership | covered | [ownership](../../architecture.md#who-owns-what) |
| Interfaces | thin | [sketches](../modules/app.md#where-modules-meet), not compiled |
| Threading | covered | [threading](../../architecture.md#threading) |
| Memory | filled | [budgets](../build/performance.md#decision-budgets-are-set-before-features) |
| Errors | covered | [errors](../../architecture.md#errors) |
| Performance budgets | added | [budgets](../build/performance.md#decision-budgets-are-set-before-features) |
| Security | filled | [trust](../build/safety-and-testing.md#decision-every-file-and-message-is-untrusted) |
| Privacy | added | [logs and privacy](../modules/core.md#decision-one-log-and-nothing-leaves-without-consent) |
| Assets | covered | [assets](../modules/assets.md#making-assets) |
| Platforms | covered | [four platforms](../build/build-and-ship.md#platforms) |
| Build | covered | [build](../build/build-and-ship.md#the-engine-builds-with-cmake) |
| Test | thin | [testing](../build/safety-and-testing.md#where-tests-run); no performance or device test |
| Release and rollback | filled | [release](../build/build-and-ship.md#decision-releases-are-numbered-and-kept) |
| Versioning | filled | [versions](../modules/formats.md#decision-every-stored-format-carries-a-version) |
| Observability | added | [logs](../modules/core.md#decision-one-log-and-nothing-leaves-without-consent) |
| Decisions | covered | in the note that owns each subject |
| Risks | added | [risks](../../architecture.md#risks) |
| Open questions | filled | [choices](../decisions.md#choices-you-still-have-to-make), [defaults](../decisions.md#defaults-for-open-technical-choices) |

### Engine topics

| Topic | State | Where |
|---|---|---|
| Units, axes, cameras | designed | [units](../modules/core.md#decision-one-set-of-units-and-axes), [camera](../modules/world.md#camera-tiles-and-sprite-animation) |
| Colour space | designed | [colour](../modules/renderer.md#decision-light-is-computed-in-linear-space) |
| Time step and randomness | designed | [time](../modules/app.md#decision-fixed-time-steps-and-one-seeded-generator) |
| Variables, ownership, pointers | designed | [variables and memory](../modules/memory-and-limits.md) |
| Containers, sizes, limits | designed, numbers unmeasured | [limits](../modules/memory-and-limits.md#which-container) |
| Threads and jobs | designed | [jobs](../modules/core.md#running-jobs) |
| Entities and scenes | designed | [entities](../modules/world.md#scene-entities-components-and-scene-files), [scene files](../modules/world.md#scene-files) |
| Rendering and effects | designed | [renderer](../modules/renderer.md) |
| Physics | designed; Box2D by default, not confirmed | [physics](../modules/world.md#physics) |
| Input | designed; rebinding screen deferred | [input](../modules/app.md#input) |
| Audio | designed; positional sound deferred | [audio](../modules/world.md#audio) |
| Sprite draw order, atlases, pixel art | designed | [sprites](../modules/renderer.md#sprites-and-draw-order) |
| Frame pacing, timers, 2D movement | designed | [pacing](../modules/renderer.md#sprites-and-draw-order) |
| Prefabs | deferred | [prefabs](../modules/renderer.md#sprites-and-draw-order) |
| Tiles and sprite animation | designed; skeletons deferred | [tiles and animation](../modules/world.md#camera-tiles-and-sprite-animation) |
| Game states and level change | designed | [game states](../modules/app.md#game-states) |
| Game UI | simple form designed; UI library deferred | [game UI](../modules/app.md#game-ui) |
| Text and languages | designed for English; other scripts deferred | [text](../modules/app.md#text-and-languages) |
| Saves and settings | designed | [save files](../modules/formats.md#common-header), [settings](../modules/services.md#settings) |
| Assets and import | designed | [assets](../modules/formats.md), [import](../modules/assets.md#asset-import) |
| Hot reload | designed for data; C++ rejected | [hot reload](../modules/assets.md#hot-reload) |
| Scripting | deferred | [scripting](../research/stack.md#scripting) |
| Networking | deferred; single player | [networking](../modules/app.md#networking) |
| Debug overlay | designed | [debug layer](../modules/debug.md#turning-it-on) |
| Editor | designed, built later | [editor](../modules/editor.md#the-editor) |
| Agents and remote control | designed, built later | [agents](../modules/editor.md#agents-and-mcp) |
| Logging and profiling | designed | [diagnostics](../modules/debug.md) |
| Crash reporting | local only; upload deferred | [crashes](../modules/core.md#crash-reporting) |
| Window and lifecycle | designed | [lifecycle](../modules/app.md#window-and-lifecycle) |
| Accessibility | basics designed | [text](../modules/app.md#decision-text-is-utf-8-and-looked-up-by-key) |
| Packaging and release | designed for web and Mac | [packaging](../build/build-and-ship.md#packaging) |
| AI, cutscenes, ads, achievements, modding, video, haptics, streaming | deferred | [deferred list](#deferred) |

## Deferred

| Topic | Start it when | Why not now |
|---|---|---|
| Path finding and game AI | a game has enemies that route around walls | a grid search in the game is enough |
| Cutscenes and dialogue | the game has a story to tell | data in the game first |
| Analytics, ads, purchases | a release must earn money | needs consent and store choices |
| Achievements and cloud saves | a store requires them | per-store code |
| Modding | players ask | a public surface you must then keep |
| Video playback | a game needs a film | large, browser can do it outside the engine |
| Haptics | first phone release | no phone build yet |
| Level streaming | a level exceeds the memory budget | one scene per level fits |

## Decision: rules before features

- **What:** step 0 is only build rules and checks.
- **Why:** a rule added after the code is broken on day one. Rejected: a visible demo first.
- **How:** every check is seen to fail once.
- **Impact:** the first step shows nothing on screen.
