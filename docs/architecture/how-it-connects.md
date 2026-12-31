---
title: "How the parts connect"
description: "Runtime, engine, adapter, tooling, game and editor: who calls whom and what each gives the others, as built."
updatedAt: 2026-12-31
---

# How the parts connect

> **Context**: What is built on `master` today. Up: [architecture](../architecture.md). Every type: [classes](classes.md).

**The game is a library of rules. The runtime is the program around it. The engine runs the frame and calls the game. The adapter does the real drawing, sound and window work with raylib. The editor runs a game inside itself and only reads.**

![System map](../diagrams/system-map.svg)

Edit: [`system-map.drawio`](../diagrams/system-map.drawio) (generated; change `pictures.json`, not the drawing)

## Who talks to whom

| From | To | How |
|---|---|---|
| game `main` | runtime | one call: `runtime::Run(title, CreateJetFighter())` |
| runtime | adapter | calls `Window::Create`, `Renderer::Create`, `Audio::Create`. The engine declares them, the adapter defines them, the linker joins them |
| runtime | application | builds `Services`, passes them and the game to `Application`, calls `Run()` |
| application | game | the virtual calls of `Game`: `Shaders`, `OnStart`, `OnUpdate`, `OnDrawOverlay`, `OnDrawHud` |
| game | engine | through `GameContext` and `Hud` only. A game never names raylib |
| application | systems | the `Window`, `Renderer`, `Audio`, `World` and `AssetPack` types |
| adapter | raylib | direct calls. No other code may include raylib (`tools/rules.py` checks) |
| bfrostTool | game | builds the game against an installed copy of the engine, runs its tests, packages it |
| editor | application | builds `Services` with an `EditorWindow` and runs; it replaces the runtime's `Run` in `<name>Editor` |

## What the engine gives a game

| Area | A game gets | From |
|---|---|---|
| Life cycle | `Game` with five calls | `application/game.h` |
| World | create and destroy entities, add components, loop over them | `context.World` |
| Drawing 3D | upload a mesh once, then place it with `Transform` and `Shape`; set the camera | `context.Renderer`, `context.Camera` |
| Models by name | a mesh from the pack, or one the game builds, uploaded once | `context.Models` |
| Look | its own surface and sky shaders, its own font | `Game::Shaders`, `Game::Font` |
| 2D overlay | text, bars and rectangles that follow the window size | `Hud` |
| Input | named actions, mouse movement, cursor capture | `context.Input` |
| Sound | add samples or a WAV, play, loop | `context.Audio` |
| Files | entries of `assets.pack` | `context.Assets` |
| Support | log, asserts, ini reader, number and vector types | `engine.h` |

The engine does not give: physics, collision, animation, scene files, saves, networking, a UI toolkit, jobs or threads. A game writes what it needs itself. The jet game writes its own flight, combat, race, models and sounds.

## What the runtime gives

| It does | Detail |
|---|---|
| finds the files | inside a Mac `.app` it moves to the `Resources` folder first |
| reads settings | `config/engine.ini`, then `config/user.ini`; window size, frame cap, vsync, volume, longest frame |
| makes the back ends | window, renderer, audio, `assets.pack` |
| shows the splash | optimised builds only; `Splash` wraps the game, so the game does not know |
| runs | hands everything to `Application` and starts the loop |

## What the tooling gives

`bfrostTool` is a separate program. `./bfrost install` builds it and an installed copy of the engine into `build/sdk/`.

| Command | Steps |
|---|---|
| `bfrostTool test <game>` | configure and compile the game with `cmake/game/CMakeLists.txt`, run its tests |
| `bfrostTool package <game>` | build the `dist` kind, cook `assetsSrc/` into `assets.pack`, merge settings, copy licences, check the package, write the `.app` and a zip. Mac only |

The engine's own build never builds a game. `./bfrost` (the Makefile) is only for working on the engine.

## What the editor gives

Read-only panels around the running game, opened with `make edit GAME=<name>` ([editor](../design/modules/editor.md#the-editor)). The panels are in `source/adapters/imgui/` today and move to `source/editor/` ([decision 150](../design/modules/editor.md#decision-the-editor-owns-dear-imgui), not built). Editing, commands (`control`) and saving are not built.

## Start-up

![Start-up](../diagrams/flow-startup.svg)

Edit: [`flow-startup.drawio`](../diagrams/flow-startup.drawio)

## One frame

![One frame](../diagrams/flow-frame.svg)

Edit: [`flow-frame.drawio`](../diagrams/flow-frame.drawio)

On Mac the loop is a `while` in `platform::RunMainLoop`. On the web the browser calls the frame function.

## Which module may use which

![Module links](../diagrams/module-links.svg)

Edit: [`module-links.drawio`](../diagrams/module-links.drawio)

## How these pages stay current

| What | Made from | Stale when |
|---|---|---|
| [class list](classes.md), class diagrams | the code and `notes.json` | a type or public member changes, or a type has no description |
| module links | `cmake/engine.cmake` | a dependency changes |
| mind map | `notes.json` | a module has no entry |
| system map, sequences | `pictures.json` | a named call is gone from its file. A changed **order** or a new arrow is not detected: edit `pictures.json` |
| this page and [architecture](../architecture.md) | written by hand | not detected |

- `python3 tools/architecture.py` redraws.
- A commit redraws from what is staged; if anything changed, the commit stops and asks you to stage the new files.
- `tools/rules.py` fails on stale output. CI runs it on every ready pull request and on `master`, so a merge with old diagrams goes red.
