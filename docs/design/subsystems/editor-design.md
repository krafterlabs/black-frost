---
title: "Editor Design"
description: "The editor's screens, library and theme, panels, play mode, camera, materials, undo and link to the engine."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Editor Design

> **Context**: The editor's screens, library and theme, panels, play mode, camera, materials, undo and link to the engine. Up: [Blackfrost](../overview.md).

## The short answer

A program in `editor/`, built per game in `debug`, `development` and `sanitize`: Dear ImGui, engine in the same process, direct reads, changes only by commands. Not in the minimal engine; it starts when hand-editing scenes slows you. Nothing is built.

## Screens

Design mockups, not screenshots: nothing is built. Panels, sizes, colours and controls are in the [UI spec](editor-ui-spec.md).

**Edit.**

![Editor in edit mode](../assets/editor/editor-edit.png)

**Play.** The Game view takes input; the inspector stays live and marks what you changed.

![Editor playing the game, with live values](../assets/editor/editor-play.png)

**Camera selected, light theme.**

![Camera settings and dead zone in the light theme](../assets/editor/editor-light.png)

## UI library

| Option | For | Against | Verdict |
|---|---|---|---|
| **Dear ImGui** with [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) | MIT; same renderer on web and Mac; panels in days; already used by the overlay | plain look; weak text layout | **chosen** |
| Qt | mature widgets, native feel | large; licence conditions; no useful web build | rejected |
| Web page editor | rich interface | a second code base and a protocol | rejected |
| RmlUi | HTML-like styling | built for game menus; we would write docking and trees | rejected for tools |

The layout does not use docking: see [built in Dear ImGui](editor-ui-spec.md#built-in-dear-imgui). [Step 7 already pins](../lld/debug.md#where-the-code-sits) the `docking` branch for the overlay, and the editor shares it. Which release is not yet checked. The editor hosts the overlay's panels through `debug`'s public headers.

## Making it ours

One `editor/src/shell/Theme.cpp` sets every colour and size; panels never set their own.

Limits of ImGui to accept: no screen-reader support, weak complex-script text, little animation, and no system menu bar or hidden title bar without [platform code](editor-ui-spec.md#feels-native). If any becomes a need, revisit the library. The **player's** interface is separate and never ImGui: see [Game UI](subsystems.md#game-ui).

## Window layout

A toolbar over four resizable rounded tiles: hierarchy left, viewport with `Scene` and `Game` in the middle, inspector right, assets or console below. `Scene` uses the editor camera; `Game` uses the game's camera. Sizes are saved per user, outside the project: [UI spec](editor-ui-spec.md#layout).

## Panels

| Panel | Job | Data source | Changes through | Code |
|---|---|---|---|---|
| Toolbar | play controls, save, gizmo mode | editor state, `app::Clock` | `play.*`, `scene.save` | `editor/src/shell/` |
| Hierarchy | entities as a tree; select, rename, reparent, delete | `scene::World` | `entity.create`, `entity.destroy`, `entity.parent` | `editor/src/panels/hierarchy/` |
| Viewport | see and pick; move with gizmos | renderer offscreen target; pick pass of the editor render path | `entity.set` | `editor/src/viewport/`, `gizmos/` |
| Inspector | edit components of the selection | `reflect` type descriptions | `entity.set`, `component.add`, `component.remove` | shared, `framework/debug` |
| Assets | browse sources, import, drag into the scene | `assetsSrc/`, `.meta` files, builder reports | `asset.import`, `entity.create` | `editor/src/panels/assets/`, `import/` |
| Console | log and typed commands | log ring, command registry | any command | shared |
| Profiler, Memory, Variables (later; the overlay shows them now) | as in the overlay | as in the overlay | `var.set` | shared |

The inspector builds widgets from the type description: number, checkbox, enum list, vector, colour, asset slot. A new component needs no editor code.

## Shortcuts and unsaved changes

| Keys (`Cmd` on Mac, `Ctrl` elsewhere) | Does |
|---|---|
| `Cmd+S`, `Cmd+Z`, `Shift+Cmd+Z` | save, undo, redo |
| `Cmd+D`, `Delete` | duplicate, delete selection |
| `W`, `E`, `R`, `F` | move, rotate, scale, frame selection |
| `Cmd+P`, `Cmd+.` | play or stop, pause |

Closing the editor or opening another scene with unsaved changes asks: Save, Discard or Cancel.

## Talking to the engine

![Talking to the engine](../../diagrams/editor-engine-commands.svg)

Edit: [`editor-engine-commands.drawio`](../../diagrams/editor-engine-commands.drawio)

- **Reads** are `const` calls on the main thread while nothing else writes.
- **Writes** are commands, always. A panel never holds a `World&` it can write through.
- A slow command returns a ticket ([commands](../lld/control.md#commands)), and the toolbar shows it.
- There is no editor protocol: it is one process. Agents use `framework/remote` into the same queue, so every editor action can be scripted.
- Commands name a saved entity by `PersistentId`, so history survives a reload. One spawned while playing has none, so it is named by its live `EntityId`, checked by generation. A live name is never stored, and play edits are not in history.
- Every entity made in the editor while stopped gets a `PersistentId` at creation.

## Views

The editor is an [`app::Layer`](../lld/app.md#the-loop). Before Play the game exists but is not running, so the scene loads and draws with no steps. In `ContributeViews` it:

1. points the game's view at its **Game** target;
2. adds a **Scene** view with the editor camera and its own target;
3. adds the screen view last, holding only the ImGui draw lists, which show both targets through `ColourOf`.

A hidden tab's view is left out. That is at most three of the [`MAX_VIEWS`](memory-and-limits.md#the-limits-table) four.

## Camera and camera events

The camera is a [game component](subsystems.md#camera-tiles-and-sprite-animation), so the Inspector edits it like any other, and the Scene view draws its frame and dead zone. **Later, proposed:**

| Need | Design |
|---|---|
| See it | the Scene view draws the camera frame, dead zone and bounds; dragging an edge posts `entity.set` |
| More fields | zoom, follow smoothing, shake falloff |
| Events | game code and the editor use the same commands: `camera.shake`, `camera.zoom`, `camera.follow` |
| Timeline | a panel listing the last events by fixed step, read from a small ring in the game component; it records, it does not author cutscenes |

Cutscene authoring (keyframes on a timeline) is deferred until a game needs it.

## Materials and lights

Not part of game one. It arrives with [3D stage 2](../plan/goals-and-graphics.md#what-comes-later-for-3d): a Material tab over `MaterialDesc` (base colour, metallic, roughness, then textures), sun direction and intensity, and a view switch for lit, base colour, normals and roughness. Values apply on the next frame. A node-graph material editor is not planned.

## Play, pause and stop

| Button | What happens |
|---|---|
| Play | serialise the edit scene to memory, call `StartGame()`, start fixed steps from the saved seed |
| Pause | clock stops; inspector and hierarchy stay live |
| Step | one fixed step |
| Stop | call `StopGame()`, reload the serialised scene, restore the selection by its `PersistentId`; clear it if the entity was made during play |

- Edits made while playing are **discarded** at Stop. The inspector says so beside changed values, and the viewport gets a green frame.
- To keep a value, copy the component while paused and paste it after Stop.
- Save is disabled while playing, so a mid-game state never reaches the scene file.
- A crash in game code takes the editor with it. So the editor writes the edit scene to a recovery file before Play and every two minutes while it has unsaved changes.

## Undo and redo

| Rule | Detail |
|---|---|
| Unit | one user action: a whole gizmo drag or typed value is one entry |
| Stores | the command, with old and new values, and serialised entities for a delete |
| Size | 256 entries or 16 MB, oldest dropped |
| Scope | the open scene; cleared on scene change |
| Play mode | edits are not recorded |
| Dirty mark | `*` when the history position differs from the last save |
| Not undoable | import, build, save, package; each says so |

`control/src/undo/` owns the history, so an agent has the same undo.

## Build order

Each phase is useful alone, and none starts before hand-editing scenes slows you.

| Phase | Adds | Needs |
|---|---|---|
| 1 | panels, read-only hierarchy and inspector, console | the overlay (step 7) |
| 2 | editing with undo, theme | commands |
| 3 | viewport picking, gizmos, save | Scene view |
| 4 | play, pause, step, stop, live values | scene serialiser |
| 5 | camera frame and dead zone | camera component (step 8) |
| 6 | asset browser and import | builder |
| later | camera events, profiler tab, tile painting, materials and lights | a game that needs them |

## Decision: the editor runs the game in its own process

- **What:** one process links engine, game and editor.
- **Why:** live inspection with no protocol, and it works on the web. Rejected: a separate game process, which survives game crashes but needs a protocol, shared textures and two builds to match.
- **How:** commands and `const` reads; recovery file for crashes.
- **Impact:** a game crash closes the editor. Reopen this if that happens often.

## Decision: play restores a snapshot

- **What:** Stop reloads the scene captured at Play.
- **Why:** it reuses scene save and load, with one world. Rejected: a second copy of the world, which needs every system to copy itself; keeping play edits, which saves half-simulated state.
- **How:** the serialiser used for files, into memory.
- **Impact:** every component must round-trip, which step 6 already tests.

## Key takeaways

- Read directly, write by command; Stop returns the scene you had.
