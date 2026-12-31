---
title: "debug: the overlay in non-release builds"
description: "The on-screen panels, how they are switched on, what they cost and how release stays free of them."
updatedAt: 2026-12-31
---

# debug: the overlay in non-release builds

> **Context**: The on-screen panels, how they are switched on, what they cost and how release stays free of them. Up: [start here](../start-here.md).

## The short answer

The overlay is a set of panels drawn over the running game with the Dear ImGui library. It is off until you switch it on, and the release build does not contain it at all. These panels are not built; frame figures are shown by the editor's Statistics panel ([decision 151](editor.md#decision-the-debug-window-moves-into-the-editor)). A panel reads engine data directly, but changes it only by sending a command.

## Module contract

| Item | Design |
|---|---|
| Responsibility | the debug overlay and its panels, shared with the editor |
| Libraries | Dear ImGui (private) |
| Main types and ownership | `Engine` owns it as `OverlayLayer`, set by the Blackfrost runtime through `AttachOverlay` |
| Lifecycle | built when `BFROST_DEV_TOOLS` is 1; destroyed first |
| Errors | none designed; a missing GPU time shows `n/a` |
| Threading | main thread |
| Tests | release scan and configure test; 1.0 ms and 2 MB budget |
| Built at | [step 7](../plan/build-plan.md#steps-2-to-11) |

## Public headers

`debug/`: `overlay.h`, `panel.h`, `panels.h`, `imguiHost.h`, listed under Where the code sits.

## Turning it on

| Platform | Switch |
|---|---|
| Desktop | backquote key; or start with `--debug` |
| Web | backquote key; or `?debug=1` in the address |
| Any | console variable `debug.overlay 1`, or the same command from an agent |

While a panel has the keyboard or pointer, the game's input actions do not see it.

## Build kinds

| Kind | Overlay | Read panels | Write panels | Default |
|---|---|---|---|---|
| `debug`, `release` | compiled in | yes | yes | hidden |
| `dist` | **absent** | no | no | cannot exist |

It follows the existing switches: the module and its write panels are built when `BFROST_DEV_TOOLS` is 1. There is no new flag.

```cmake
# cmake/engine.cmake
if(NOT BFROST_KIND STREQUAL "dist")
    bfrost_add_module(debug LAYER application DEPENDS application)
endif()
```

```cpp
if constexpr (base::HAS_DEV_TOOLS) {
    panels.DrawEditors(commands);   // write panels
}
```

`application` never depends on `debug`, the same way it never depends on `remote`. The overlay is an [`application::Layer`](app.md#the-loop), and `main` gives it to the engine through one function with two bodies. CMake picks the file, so there is no `#ifdef`:

```cmake
# cmake/engine.cmake
if(TARGET bfrost::debug)
  target_sources(bfrost_runtime PRIVATE source/runtime/src/attachOverlay.cpp)        # engine.SetLayer(debug::MakeOverlay(engine))
  target_link_libraries(bfrost_runtime PRIVATE bfrost::debug)
else()
  target_sources(bfrost_runtime PRIVATE source/runtime/src/attachOverlayNone.cpp)   # does nothing
endif()
```

Both files define `void AttachOverlay(application::Engine&)`, declared in `source/runtime/src/attachOverlay.h`. The game build would do the same for a game; that is not built.

## Panels

| Panel | Shows | Data from | Writes |
|---|---|---|---|
| Stats | FPS, frame, main-thread and GPU time, 600-frame graph against [budgets](../build/performance.md#budgets) | `base::Metrics` | none |
| Passes | per render pass: name, CPU encode time, GPU time, draw calls | `renderer::Stats::Passes` | none |
| Memory | bytes and peak per module resource, arena peaks, GPU bytes, use against [limits](memory-and-limits.md#the-limits-table) | tracked resources in `LayerContext`; GPU bytes from `renderer::Stats` | none |
| Log | last 4,096 lines, filter by channel and level | `CopyLogRing` | channel level |
| Entities | list, filter by name; select to see components | `world::World`, `reflect` | inspector edits |
| Variables | every console variable, search, reset | `base::ConsoleVariables` | value |
| Time | pause, step 1 or 10 fixed steps, speed 0.1 to 4 | `application::Clock` | clock |
| Draw | collision shapes, bounds, sprite batches | `RenderFrame::DebugLines` | toggles |

- GPU times need timestamp queries. Without them the panel says `n/a`; browsers also round them.
- [`renderer::Stats`](renderer.md#the-public-api) holds at most `MAX_PASSES` passes and the GPU byte counts, so `debug` never depends on `gpu`.
- **Every write goes through `control::CommandQueue`**, so it lands between frames and an agent can do the same: `time.pause`, `time.step`, `var.set`, `entity.set`.
- Pause stops fixed steps and `Game::Update`. Drawing and the overlay continue. A step runs exactly one fixed step.
- Play and stop belong to the [editor](editor.md#play-pause-and-stop), because a game build is always playing.

## Where the code sits

```text
source/engine/application/debug/
  include/debug/
    overlay.h       MakeOverlay(engine): the application::Layer, and its toggle
    panel.h         class Panel { Name(), Draw(PanelContext&) }; PanelList
    panels.h        AddStandardPanels(PanelList&): the panels below
    imguiHost.h     ImGuiHost(renderer::Renderer&): input in, draw lists out
  src/imguiHost.cpp   ImGui triangles become a View draw list
  src/panels/  stats/ passes/ memory/ log/ entities/ variables/ time/
  tests/
```

ImGui draws through [`View::Overlays`](renderer.md#the-public-api), so it never touches `gpu`. `ImGuiHost` takes a `renderer::Renderer&` at construction, to create, replace and destroy font textures: the overlay's one non-`const` use; all else is the read-only [`LayerContext`](app.md#the-loop).

Added at [step 7](../plan/build-plan.md#steps-2-to-11) with the game loop, so later steps can be watched; step 7 pins the Dear ImGui **docking** branch, so the pin holds when the editor arrives.

A panel gets one argument, built by whoever hosts it:

```cpp
struct PanelContext {
public:
    application::LayerContext& Layer;    // read-only views and the command queue
    EntityId& Selected;          // shared by the entity list and inspector; checked at each use
    bool CanWrite;               // base::HAS_DEV_TOOLS
};
```

The editor is itself an `application::Layer`, so it receives the same `LayerContext` and builds the same `PanelContext`. Its viewport also takes a `renderer::Renderer&`, for its offscreen target.

## Cost

| State | Budget | Measured |
|---|---|---|
| Compiled in, hidden | one branch per frame | no |
| Shown, main thread | 1.0 ms | no |
| Shown, memory | 2 MB, mostly frame history and the font | no |
| Web download size | recorded at step 7 and watched | no |
| Release | nothing | by the scan below |

Metrics and the log run in every kind anyway ([decision](core.md#decision-numbers-are-always-on)). The overlay's own time and memory are listed as their own row, so it never hides inside the game's numbers.

## Proof that release cannot enable it

1. The CMake lines above never add the module in release builds, so there is no target to link.
2. A configure test of the release preset requires that `bfrost::debug` does not exist.
3. `source/tools/checks/release_scan` reads the **link map** and the unstripped symbols of the release program, before the packager strips it. It fails on `bfrost_debug`, `bfrost::debug` or `imgui`.
4. The same scan must **find** all of them in a debug build. If it finds nothing there, the scan is broken and the check fails.

Points 2 to 4 run from step 7. The link map comes from `-Wl,-map,<file>` with Apple's linker and `-Wl,-Map=<file>` for WebAssembly.

`BFROST_KIND` defaults to `develop`, so a hand-configured build does have the overlay. The packaging step builds only the release preset, checks `BFROST_KIND` in the CMake cache and runs the scan.

There is no option like `REMOTE_IN_RELEASE` for the overlay. To debug on a player's device, send them a `develop` build.

## Not designed

- `PanelList` and the full `ImGuiHost` declaration.
- The Dear ImGui release to pin.
- Every cost figure: none is measured.

## Decision: one overlay, shared with the editor

- **What:** panels live in `application/debug`; the editor uses the same ones and adds its own.
- **Why:** one inspector, one log view. Rejected: separate overlay and editor panels, which drift; a web page connected to the game, which needs a server and fails offline; drawing our own widgets.
- **How:** the public headers expose no ImGui type. The editor owns its own `PanelList`, calls `AddStandardPanels`, adds its panels and drives `ImGuiHost`; it links Dear ImGui itself for those.
- **Impact:** Dear ImGui becomes a dependency of every non-release build, so it is pinned from step 7.

## Decision: a small engine debug view first, the ImGui panels later

- **What:** `application::DebugOverlay` is built into the engine, shown from the start and hidden or shown with the backtick key (`` ` ``). F3 is not used: on a Mac keyboard it opens Mission Control without `fn`. It shows frames per second, frame time, build time (update and draw, before the frame is presented), that time as a share of the frame under the label CPU, the camera position and the entity count. It can be dragged while the game does not hold the cursor, and a click on it does not reach the game. `dist` compiles it out. `GameContext::IsDebugShown` tells a game, so its own debug drawing follows the same key.
- **Why:** you asked on 2026-12-29 for the engine, not each game, to show these. Rejected for now: Dear ImGui, a new library; the panels above are still the plan.
- **How:** it draws with `renderer::Renderer` and reads `platform::Window`, so no library is added. GPU load reads "not measured": raylib and the web give no such figure.
- **Impact:** every game has the view with no code. A game may add its own, such as Rime Run's map.

## Decision: a Dear ImGui debug window in debug and release builds

Supersedes: a small engine debug view first, the ImGui panels later.

> Replaced by [decision 151](editor.md#decision-the-debug-window-moves-into-the-editor): a game run outside the editor shows no window.

- **What:** every game shows one Dear ImGui window with performance, graphics and process figures. The backtick key hides and shows it. It takes the mouse only while the pointer is over it, and never while the game holds the cursor. `dist` builds do not contain it. The panels designed above are not built.
- **Why:** the owner asked for it on 2026-12-30. Rejected: the earlier view drawn with our own text calls, which is gone from the code; a third-party raylib bridge, a second new library.
- **How:** the engine declares `application::DebugWindow` and `source/adapters/imgui/` defines it. It draws through `renderer::Renderer` (`SetPixels`, `DrawTriangles`), so only that folder includes Dear ImGui. CMake leaves the adapter out of `dist`. Dear ImGui is `v1.93.1-docking` in `vendor/imgui`.
- **Impact:** `make run GAME=<name> CONFIG=release` shows the window; without `CONFIG` it packages `dist`, which has none. GPU time is not measured, and memory is not measured on the web.

## Decision: one Dear ImGui layer, with each screen drawn on top

> Replaced by [decision 150](editor.md#decision-the-editor-owns-dear-imgui) and [decision 151](editor.md#decision-the-debug-window-moves-into-the-editor): the layer is in `source/editor/`, and there is no debug window.

- **What:** `source/adapters/imgui/` has one layer (`Host`) that owns the Dear ImGui context, its input, font textures and drawing, with docking on. One theme file sets every colour and size, from the [editor's colour tokens](editor.md#colour-tokens), dark or light. The debug window is one panel on it (`DebugPanel`); the editor's panels go on the same layer. `[tools] uiScale` and `theme` in `config/engine.ini` change the look.
- **Why:** the owner asked on 2026-12-30 for a base an editor can use, with the look customised. Rejected for now: windows dragged outside the game window and a gizmo library, which the renderer and a new library would have to pay for before anything needs them.
- **How:** the engine declares `application::DebugReport` (the frame's figures), `DebugPointer` (the mouse), `DebugStyle` (scale and theme) and `DebugWindow`. The runtime reads the settings and passes the style in. No public header shows a Dear ImGui type.
- **Impact:** an editor still needs keyboard and typed text input, a game view drawn into a texture and a saved layout: open work in [TODO](../../TODO.md).

