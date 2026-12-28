---
title: "Architecture: Today: the trial is not this yet"
description: "Part 1 of 3 of the detail behind the high-level design."
updatedAt: 2026-12-27
tags: [type/research, topic/game-engine, topic/architecture]
status: active
part_of: ../architecture.md
---

# Architecture: Today: the trial is not this yet

> **Context**: Part 1 of 3 of the detail behind the [high-level design](hld.md).

## Today: the trial is not this yet

The trial has `engine/{core,platform,render,physics,procedural,app}`, `games/demo`, `runtime`, `tools` and `tests`; C++20, Mac and web; local Git repository on `develop`, no remote.

| Gap | Effect |
|---|---|
| The renderer takes demo objects (`setBalls`, `uploadHeightfield`) | no other game can use it |
| Public headers include WebGPU types | graphics details leak upwards |
| The demo sits inside the engine | game code and engine code mix |
| The `sanitize` preset builds as Release | `assert` is removed, so it catches less than it should |
| Compiler flags, window code and the packager fit Mac and web only | Windows and Linux cannot build yet |

## Where do I edit?

Paths are under `engine/` unless stated. Almost none exist yet.

| Change | Edit | Leave alone |
|---|---|---|
| Ray tracer | `systems/renderer/src/paths/rayTrace/`, `src/world/` for the top-level tree, one line in `src/api/` | `scene`, `app`, games |
| Path tracer | `systems/renderer/src/paths/pathTrace/`, shared lighting in `renderer/shaders/common/` | the raster path |
| New effect | a `RenderFeature` at a named point: opaque, transparent, post or overlay | other features |
| New material | parameters on an engine type, or one fragment function; game shaders in `myGame/shaders/` | the renderer |
| New module | its folder, `cmake/modules/<module>.cmake`, one include line, one dependency table row | other modules |
| New component | its struct in the owning module or game; `bindings` or the game registers it | the editor, the scene format |
| New editor panel | `editor/panels/` | the engine |
| New agent command | `framework/control/`; the tool list is generated from the registry | the MCP (Model Context Protocol) server |
| Build kinds | `CMakePresets.json`, `cmake/configurations.cmake`, `foundation/core` build settings | game code |
| Packaging | `tools/packager/`, `tools/assetBuilder/`, `foundation/formats/`, `player/`, the game's `game.json` | engine systems |
| Own UI (user interface) language | `systems/ui/`, an importer in `tools/assetBuilder/`, a preview panel | ImGui, which is for tools only |
| New platform | `cmake/platforms/`, `foundation/platform/src/`, a packager target, often `gpu` | gameplay code |

### Ray tracer and path tracer

- **Ray tracer:** `RayTracePath.cpp` and `shaders/RayTrace.hlsl` in `systems/renderer/src/paths/rayTrace/`.
- **Acceleration trees:** a BVH (bounding volume hierarchy) makes ray hits fast. `tools/assetBuilder/` builds one per mesh. `Bvh.cpp` and `TraceScene.cpp` in `src/world/` build the top-level tree.
- **Limits:** compute shaders only, static meshes first, and a budget for materials and triangles.
- **WebGPU defaults:** 8 storage buffers per stage, 128 MiB per storage binding, 256 MiB per buffer. A tracer fits one folder only for today's terrain and spheres.
- **Register:** one `RegisterPath("raytrace")` line in `src/api/`.
- **Path tracer:** `PathTracePath.cpp`, `AccumulationPass.cpp` and `shaders/PathTrace.hlsl`; a denoise pass comes later.
- **Shared:** settings are console variables, and both modes reuse `TraceScene` and the lighting in `shaders/common/`.
- **History:** reset the accumulated picture when the camera or scene changes, so any moving object resets it.
- **Today:** the same change would touch seven places, including the shader tool and the demo game.

### Debug and shipping builds

Edit `CMakePresets.json`, `cmake/configurations.cmake`, `cmake/engineModule.cmake` and `foundation/core/include/engine/core/base/BuildConfig.h`. A `constexpr bool HAS_DEV_TOOLS` replaces scattered `#ifdef` lines. A shipping build does not link remote control, editor or profiler. The [five build kinds](../build/build-and-ship.md#five-build-kinds) list each preset.

### Your own UI language

| Part | File or type |
|---|---|
| Parse, style, layout, bind, run | `Parser.cpp`, `Style.cpp`, `Layout.cpp`, `Binding.cpp`, `Runtime.cpp` in `systems/ui/src/` |
| Code that games call | `ui::Document`, and `ui::Binder`, which reads properties through `reflect` |
| Import | `tools/assetBuilder/src/importers/ui/UiImporter.cpp`, with an asset type in `foundation/formats` |
| Preview and drawing | `editor/panels/ui_preview/`; renderer features `sprite` and `text` |
| Game files | `myGame/ui/` |

Do not write a language first: try [RmlUi](https://github.com/mikke89/RmlUi) (MIT, but you write its WebGPU renderer), which fits the same folders.

### AI-native editor, and MCP on games

AI-native: an agent can do and check everything ([list](02-assets-and-content-tools.md#driving-it-with-agents)). MCP is only the adapter on top.

| Need | Where |
|---|---|
| Type descriptions | `foundation/reflect/` |
| Commands, queries, schema | `CommandRegistry.cpp`, `CommandQueue.cpp`, `Queries.cpp`, `Schema.cpp` in `framework/control/` |
| Local server and token | `framework/remote/` |
| Server for agents | `tools/mcp_server/`; fixed project tools (build, test, run, package) plus the running game's registry |
| Editor-only commands | `editor/commands/Register.cpp` |
| A game's own commands | `Game::RegisterCommands` |
| Turning it on for a game | `"remote": "development"` in `game.json`, plus an allow-list in `framework/remote` |

Each command has a name, typed arguments and an access level, read or mutate.

## How it scales

It scales when a change stays inside one module and the build rejects a wrong dependency, not by adding folders.

- **Explicit lists:** CMake names modules in dependency order; `engine_add_game` or `main` calls each `RegisterTypes` and `RegisterCommands`.
- **No static initialisers:** never register through them. A test asserts the expected component and command names.
- **Registration by hand:** a macro beside each struct describes its type. There is no code generator.
- **Contracts first:** test-freeze package format, registries and game API before two people or agents work both sides.
- **Freeze later:** `gpu` and `RenderFrame` only after game one draws through them.
- **Public API:** games link `engine::` targets, include only `include/`, and check the engine version.
- **Build time:** forward-declare in public headers and keep third-party headers private.
- **Stop here for now:** one repository and static libraries. No binary plugins, per-module versions or installed SDK (software development kit).

### Subsystems not yet designed

Jobs, events, input actions, logging, memory, profiling and console variables live in `foundation` or `app`; [subsystems](../subsystems/subsystems.md) designs or defers the rest.

### Not yet checked

Nothing is built; [still unknown](../research/research.md#still-unknown) includes the cost of rebuilding `RenderFrame`.

## How drawing stays apart from the scene

Three levels, each hiding the one below.

| Level | Type | Job |
|---|---|---|
| GPU boundary | `gpu::Device` | hides WebGPU types; owns device, surface, pipeline cache and uploads |
| Frame plan | an ordered pass list | runs passes in order, with a pool of temporary textures |
| Policy | `renderer::RenderPath` | which passes make a picture: raster, ray trace, path trace, 2D, editor |

- Keep `gpu` thin. Add asynchronous pipeline creation and readback, error scopes, optional features such as compressed formats and timestamps, and limits.
- Add declared reads and writes only when a second path needs passes reordered.
- 2D, 3D and 2.5D share colour and depth.
- 2D order: opaque, cut-out, sorted transparent, bloom and tone map, then 2D layers and UI (user interface).
- Those last layers skip tone mapping and dynamic resolution.
- Bind groups follow frequency (frame, material, object) with explicit layouts. Shaders are loadable data, so they can hot reload.
- An offscreen target serves headless screenshots.
- The editor registers its own path for picking, outlines, grid and gizmos.
- ImGui triangles arrive as a draw list in a `View`, so the editor never touches `gpu`.
- WebGPU is the only back end: Dawn natively, the browser on the web.

## How a game is built

One Python script, `engine.py`, runs CMake presets. [Build and ship](../build/build-and-ship.md#the-engine-builds-with-cmake-behind-one-script) holds the commands, build kinds and platforms.
