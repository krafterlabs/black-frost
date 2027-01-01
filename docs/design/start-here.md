---
title: "Start here: what Blackfrost is and what to read"
description: "The goal, the state, the reading order, where each note is and what is not possible yet."
updatedAt: 2027-01-01
---

# Start here: what Blackfrost is and what to read

![Blackfrost logo](assets/blackfrost-logo.svg)

The first game is [Rime Run](game/rime-run.md).

## The short answer

Blackfrost is a game engine of your own, written in C++20. Most of it is designed and not built: a small jet game runs on a log, settings, vector math, a window, input, entities, meshes, a sky and flat drawing, and an editor opens it, which can change the running game but saves nothing ([what exists](build/layout.md#what-exists-today)). Next is [our own renderer](modules/own-renderer.md) on GLFW and OpenGL, not built.

The first job is a small engine for a [2.5D jet fighter game](#decision-a-jet-fighter-game-first-with-3d-meshes) on the web and the Mac. The [build plan](plan/build-plan.md) gets there in steps, and each step must pass its checks before the next begins. A [web trial](research/web-trial.md) was built earlier, and the engine does not reuse it.

New here? Read the [architecture](../architecture.md) first. Words you do not know are in its [word list](../architecture.md#words-used-here).

## Goal

- **Platforms:** web and macOS first, Windows and Linux early, Android and iOS later.
- **Games:** 2D, 2.5D and 3D, with high visual quality at 60 frames a second or better.
- **Code:** readable, class-based C++, built from open-source parts, and easy for AI agents to drive.
- **Result:** games you can package and earn money from.

Owning the engine is a goal here, even where it slows shipping.

## Read in this order

| # | Note | What you take from it |
|---|---|---|
| 1 | [Architecture](../architecture.md) | the whole engine in one sitting |
| 2 | [Build plan](plan/build-plan.md) | scope, [order of work](plan/build-plan.md#order-of-work-the-jet-game-first), checks |
| 3 | [Rules](../../.claude/rules/bfrost/bfrost.md) and [coding conventions](../coding-conventions.md) | how to write every file |
| 4 | [Layout](build/layout.md) | where a file goes |
| 5 | [Engine and game](build/engine-and-game.md), then [memory and limits](modules/memory-and-limits.md) | what goes where; ownership, handles, maximums |
| 6 | [Build and ship](build/build-and-ship.md), then [build system](build/build-system.md) and [tooling](build/tooling.md) | a fresh Mac to a building project |
| 7 | the note of the module your step names: [every module](build/layout.md#every-module-and-how-far-its-design-is) | the details |

[Decisions](decisions.md) holds every major choice, its state and what is still open. [To do](../TODO.md) holds the open work.

## Where each note is

```text
docs/
  architecture.md            the whole engine on one page
  coding-conventions.md      how code is written, why, and rule sources
  TODO.md                    open work
  editor-guide.md            using the editor
  handover.md                state of the work for whoever continues it
  architecture/              generated class list, how the parts connect, and their data
  guide/                     text of the engineer's guide
  agent-guide.md             working with AI agents
  images/                    screenshots
  diagrams/                  SVGs and .drawio files generated from the code
  design/
    start-here.md            this page
    decisions.md             every choice and its state
    modules/                 how each part works
      core.md          base, math, jobs, reflect
      formats.md  platform.md  gpu.md  renderer.md  assets.md
      world.md               scene, physics, animation, audio
      app.md                 app, project, bindings, game UI, text
      services.md  debug.md
      own-renderer.md        our window and renderer (not built)
      game-tooling.md        bfrostTool: new, build and package a game
      editor.md              control, editor, agents
      editor-look.md         editor design and layout settings
      memory-and-limits.md   ownership and every maximum
    plan/                    build-plan  goals-and-graphics
    build/                   layout  engine-and-game  build-system  tooling  build-and-ship
                             safety-and-testing  performance
    game/                    rime-run  models
    research/                stack  research  web-trial  graphics-and-audio
    assets/                  logo, icons, splash, editor screens
```

You have reviewed the decisions, the goal and most of the architecture page. The module notes, the plan, the build notes and the layout still wait for your review.

## What you cannot do yet

- Windows is never built. Linux builds, tests and runs on a virtual display, but is not a supported platform.
- No automated check opens the web build in a browser.

Take one step at a time, with checks that can fail. Ask when a rule and a design note disagree.

## Decision: a small 2.5D game first

- **What:** game one is a small 2.5D game. It was first chosen for you; you confirmed it on 2026-12-27.
- **Why:** it needs less art and a smaller renderer. Rejected: a 3D game first.
- **How:** build sprites, cameras and layers before 3D model work.
- **Impact:** tracing and glTF work wait. You can still change this before step 3 of the [build plan](plan/build-plan.md).

## Decision: a jet fighter game first, with 3D meshes

Supersedes: [a small 2.5D game first](#decision-a-small-25d-game-first).

- **What:** game one is a very small jet fighter game on the web, with 2.5D play. The same sample holds a second, rough 3D test scene. Added a little at a time: a downloaded jet model, procedural mountains, grass and foliage, sunlight reflections and PBR (physically based, realistic materials).
- **Why:** you described this game on 2026-12-28, and the engine grows from what it needs. Rejected: sprites first.
- **How:** step 4 of the [build plan](plan/build-plan.md) draws 3D meshes lit by one sun; sprites and text follow in step 5 for the on-screen display. The `procedural` module is added when the terrain is built. Camera view, side or behind the jet, is chosen before step 4.
- **Impact:** meshes, lights and glTF models come early; shadows, ray tracing and 3D physics stay out. Tiles may not be needed; decide before step 8.

## Decision: what the engine will not do

- **What:** no WebGL2 fallback, hardware ray tracing, consoles, binary plugins or installed SDK; game one has no multiplayer or modding.
- **Why:** one person with AI agents and only a Mac builds it. Rejected: a general engine, as no game would ship.
- **How:** add one only when a game needs it, with its own decision; libraries stay open source, web stays first.
- **Impact:** some players and platforms are left out.
