---
title: "debug: the on-screen overlay"
description: "Low-level design of debug: the on-screen overlay."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# debug: the on-screen overlay

> **Context**: Low-level design of debug. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

Dear ImGui panels over any non-shipping build, off until switched on, and absent from shipping. Reads are direct; writes are commands.

## Module contract

| Item | Design |
|---|---|
| Responsibility | the debug overlay and its panels, shared with the editor |
| May use | `core`, `math`, `platform`, `reflect`, `scene`, `renderer`, `control`, `app`; Dear ImGui (private) |
| Main types and ownership | `Engine` owns it as `OverlayLayer`, set by the player through `AttachOverlay` |
| Lifecycle | built when `ENGINE_PROFILING` is 1; destroyed first |
| Errors | none designed; a missing GPU time shows `n/a` |
| Threading | main thread |
| Tests | shipping scan and configure test; 1.0 ms and 2 MB budget |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11) |

## Public headers

`engine/debug/`: `Overlay.h`, `Panel.h`, `Panels.h`, `ImGuiHost.h`, listed under Where the code sits.

## Turning it on

| Platform | Switch |
|---|---|
| Desktop | backquote key; or start with `--debug` |
| Web | backquote key; or `?debug=1` in the address |
| Touch | hold three fingers for one second |
| Any | console variable `debug.overlay 1`, or the same command from an agent |

While a panel has the keyboard or pointer, the game's input actions do not see it.

## Build kinds

| Kind | Overlay | Read panels | Write panels | Default |
|---|---|---|---|---|
| `debug`, `development`, `sanitize` | compiled in | yes | yes | hidden |
| `profile` | compiled in | yes | no | hidden |
| `shipping` | **absent** | no | no | cannot exist |

It follows the existing switches: the module is built when `ENGINE_PROFILING` is 1, and write panels when `ENGINE_DEV_TOOLS` is 1. There is no new flag.

```cmake
# cmake/modules.cmake
if(ENGINE_KIND MATCHES "^(debug|development|sanitize|profile)$")
  include(cmake/modules/debug.cmake)
endif()
```

```cpp
if constexpr (core::HAS_DEV_TOOLS) {
    panels.DrawEditors(commands);   // write panels: compiled but dead in profile
}
```

`app` never depends on `debug`, the same way it never depends on `remote`. The overlay is an [`app::Layer`](app.md#the-loop), and `main` gives it to the engine through one function with two bodies. CMake picks the file, so there is no `#ifdef`:

```cmake
# cmake/programs/player.cmake
if(TARGET engine::debug)
  target_sources(player PRIVATE player/src/AttachOverlay.cpp)        # engine.SetLayer(debug::MakeOverlay(engine))
  target_link_libraries(player PRIVATE engine::debug)
else()
  target_sources(player PRIVATE player/src/AttachOverlayNone.cpp)   # does nothing
endif()
```

Both files define `void AttachOverlay(app::Engine&)`, declared in `player/src/AttachOverlay.h`. `engine_add_game` does the same for a game.

## Panels

| Panel | Shows | Data from | Writes |
|---|---|---|---|
| Stats | FPS, frame, main-thread and GPU time, 600-frame graph against [budgets](../build/performance.md#budgets) | `core::Metrics` | none |
| Passes | per render pass: name, CPU encode time, GPU time, draw calls | `renderer::Stats::Passes` | none |
| Memory | bytes and peak per module resource, arena peaks, GPU bytes, use against [limits](../subsystems/memory-and-limits.md#the-limits-table) | tracked resources in `LayerContext`; GPU bytes from `renderer::Stats` | none |
| Log | last 4,096 lines, filter by channel and level | `CopyLogRing` | channel level |
| Entities | list, filter by name; select to see components | `scene::World`, `reflect` | inspector edits |
| Variables | every console variable, search, reset | `core::ConsoleVariables` | value |
| Time | pause, step 1 or 10 fixed steps, speed 0.1 to 4 | `app::Clock` | clock |
| Draw | collision shapes, bounds, sprite batches | `RenderFrame::DebugLines` | toggles |

- GPU times need timestamp queries. Without them the panel says `n/a`; browsers also round them.
- [`renderer::Stats`](renderer.md#the-public-api) holds at most `MAX_PASSES` passes and the GPU byte counts, so `debug` never depends on `gpu`.
- **Every write goes through `control::CommandQueue`**, so it lands between frames and an agent can do the same: `time.pause`, `time.step`, `var.set`, `entity.set`.
- Pause stops fixed steps and `Game::Update`. Drawing and the overlay continue. A step runs exactly one fixed step.
- Play and stop belong to the [editor](../subsystems/editor-design.md#play-pause-and-stop), because a game build is always playing.

## Where the code sits

```text
engine/framework/debug/
  README.md
  include/engine/debug/
    Overlay.h       MakeOverlay(engine): the app::Layer, and its toggle
    Panel.h         class Panel { Name(), Draw(PanelContext&) }; PanelList
    Panels.h        AddStandardPanels(PanelList&): the panels below
    ImGuiHost.h     ImGuiHost(renderer::Renderer&): input in, draw lists out
  src/ImGuiHost.cpp   ImGui triangles become a View draw list
  src/panels/  stats/ passes/ memory/ log/ entities/ variables/ time/
  tests/
```

ImGui draws through [`View::Overlays`](renderer.md#the-public-api), so it never touches `gpu`. `ImGuiHost` takes a `renderer::Renderer&` at construction, to create, replace and destroy font textures: the overlay's one non-`const` use; all else is the read-only [`LayerContext`](app.md#the-loop).

Added at [step 7](../plan/build-plan.md#steps-2-to-11) with the game loop, so later steps can be watched; step 7 pins the Dear ImGui **docking** branch, so the pin holds when the editor arrives.

A panel gets one argument, built by whoever hosts it:

```cpp
struct PanelContext {
    app::LayerContext& Layer;    // read-only views and the command queue
    EntityId& Selected;          // shared by the entity list and inspector; checked at each use
    bool CanWrite;               // core::HAS_DEV_TOOLS
};
```

The editor is itself an `app::Layer`, so it receives the same `LayerContext` and builds the same `PanelContext`. Its viewport also takes a `renderer::Renderer&`, for its offscreen target.

## Cost

| State | Budget | Measured |
|---|---|---|
| Compiled in, hidden | one branch per frame | no |
| Shown, main thread | 1.0 ms | no |
| Shown, memory | 2 MB, mostly frame history and the font | no |
| Web download size | recorded at step 7 and watched | no |
| Shipping | nothing | by the scan below |

Metrics and the log run in every kind anyway ([decision](core.md#decision-numbers-are-always-on)). The overlay's own time and memory are listed as their own row, so it never hides inside the game's numbers.

## Proof that shipping cannot enable it

1. The CMake lines above never add the module in shipping, so there is no target to link.
2. A configure test of the shipping preset requires that `engine::debug` does not exist.
3. `tools/checks/shipping_scan` reads the **link map** and the unstripped symbols of the shipping program, before the packager strips it. It fails on `engine_debug`, `engine::debug` or `imgui`.
4. The same scan must **find** all of them in a development build. If it finds nothing there, the scan is broken and the check fails.

Points 2 to 4 run from step 7. The link map comes from `-Wl,-map,<file>` with Apple's linker and `-Wl,-Map=<file>` for WebAssembly.

`ENGINE_KIND` defaults to `development`, so a hand-configured build does have the overlay. `engine.py package` builds only the shipping preset, refuses another `--kind`, checks `ENGINE_KIND` in the CMake cache and runs the scan.

There is no option like `REMOTE_IN_SHIPPING` for the overlay. To debug on a player's device, send them a `profile` build.

## Decision: one overlay, shared with the editor

- **What:** panels live in `framework/debug`; the editor uses the same ones and adds its own.
- **Why:** one inspector, one log view. Rejected: separate overlay and editor panels, which drift; a web page connected to the game, which needs a server and fails offline; drawing our own widgets.
- **How:** the public headers expose no ImGui type. The editor owns its own `PanelList`, calls `AddStandardPanels`, adds its panels and drives `ImGuiHost`; it links Dear ImGui itself for those.
- **Impact:** Dear ImGui becomes a dependency of every non-shipping build, so it is pinned from step 7.

## Not designed

- `PanelList` and the full `ImGuiHost` declaration.
- The Dear ImGui release to pin.
- Every cost figure: none is measured.

## Key takeaways

- Off by default, absent from shipping.
