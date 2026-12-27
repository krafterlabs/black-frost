---
date: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Components and Classes

> **Context**: Every part of the engine, why it is needed and when it is built, and the main classes and how they connect. Up: [Blackfrost](../overview.md).

Dependencies: [layout](layout.md#who-may-depend-on-whom).

## The short answer

Nineteen modules and a few programs make the minimal engine. Each has one reason to exist. "Step" is its place in the [build plan](../plan/build-plan.md).

`app::Engine` owns every system. Your `Game` changes a `scene::World`; once a frame `bindings` turns it into a `RenderFrame` that `Renderer` draws through `gpu::Device`. None of this is engine code yet.

**Name status:** every name is designed; you approved `Manifest` and `SaveStore`, first written here, on 2026-12-27.

## foundation: used by everything

| Part | Why it is needed | Without it | Step |
|---|---|---|---|
| `core` | types, errors, ids, memory, log, metrics | every module invents its own | 0, 1 |
| `math` | vectors, transforms, projection | two conventions for axes | 1 |
| `jobs` | work on other threads, or inline | each module makes threads; the web breaks | 1 |
| `platform` | window, input, files, clock | operating system code spreads | 2 |
| `formats` | layouts shared by tools and runtime | builder and loader drift apart | 3, 5 |
| `reflect` | describes components for files and tools | hand-written readers per type | 6 |

## systems: one job each

| Part | Why it is needed | Without it | Step |
|---|---|---|---|
| `gpu` | the only WebGPU code | graphics types leak everywhere | 3 |
| `renderer` | turns a frame description into pictures | games write drawing code | 4, 5 |
| `assets` | load, share and release data | duplicate loads and leaks | 5 |
| `scene` | entities, components, scene files | each game invents its world | 6 |
| `physics` | movement and collision | each game writes collision | 8 |
| `audio` | sound and music | the game calls a library directly | 8 |
| `animation` | sprite clips advanced on fixed steps | each game counts frames | 8 |

## framework: joins the systems

| Part | Why it is needed | Without it | Step |
|---|---|---|---|
| `app` | start-up, loop, shutdown, game interface | every game writes a main loop | 7 |
| `project` | reads `game.json` | settings live in code | 7 |
| `bindings` | copies scene data to renderer, physics, audio and animation | systems depend on the scene | 7 |
| `control` | one queue through which outside edits reach the scene | an editor or agent would touch the scene mid-frame | 7 |
| `services` | save and settings files | each game invents its saves | 9 |
| `debug` | the [overlay](../lld/debug.md#turning-it-on) in non-shipping builds | faults on a phone are invisible | 7 |

## Programs and tools

| Part | Why it is needed | Step |
|---|---|---|
| `player` | runs a game | 7 |
| `ShaderCompiler` | one shader source for every target | 3 |
| `AssetBuilder` | cooked, checked data | 5 |
| `Packager` | a release you can upload and roll back | 10 |
| `engine_cli` | one command for people and agents | 0 |

## Later parts

| Part | Add it when |
|---|---|
| `editor`, `remote`, undo and command schemas | placing content by hand in text slows you |
| ads and purchases in `services` | a release needs them |
| `script`, skeletal animation, `navigation`, `network`, `ui`, `procedural` | the game needs it |

## Main classes

| Class | Module | Its job | Why it is needed | Name |
|---|---|---|---|---|
| [`Engine`](../lld/app.md#engine-ownership) | app | owns and orders all systems | one place for start-up and shutdown | Designed |
| [`Module`, `Game`](../lld/app.md#where-modules-meet) | app | what your game implements | games stay outside the engine | Designed |
| [`Layer`](../lld/app.md#the-loop) | app | optional overlay, such as the debug panels | tools can be left out of a release | Designed |
| [`Scheduler`, `Group`](../plan/build-plan.md) | jobs | run work on several cores | use the cores without each module making threads | Designed |
| `Arena` | core | memory reused every frame | no allocation in the middle of a frame | Designed |
| [`SlotMap`](../lld/core.md#handles-and-memory) | core | storage reached by checked handles | a deleted object cannot be used by mistake | Designed |
| [`World`](../lld/scene.md#the-world) | scene | holds entities and their components | the single copy of game state | Designed |
| [`ComponentStore`](../lld/scene.md) | scene | packed array of one component type | fast loops over plain memory | Designed |
| `AssetManager` | assets | loads, shares and frees data | no duplicate loads, a memory budget | Designed |
| `Bindings` | bindings | copies world data to renderer, physics, audio | the systems never depend on the scene | Designed |
| [`Renderer`](../lld/renderer.md#the-public-api) | renderer | draws a `RenderFrame` | games never write drawing code | Designed |
| [`RenderPath`](../lld/renderer.md#switching-at-run-time) | renderer | one way of drawing: raster, ray, path | a new technique is one folder | Designed |
| [`Device`](../lld/gpu.md#interface) | gpu | the only code that talks to WebGPU | graphics types stay in one place | Designed |
| [`Platform`](../lld/platform.md#interface) | platform | window, input, files, clock | operating system code stays in one place | Designed |
| [`Command`, `CommandQueue`](../lld/control.md#commands) | control | every outside edit to the world | editor and agents cannot change it mid-frame | Designed |
| `World2d` | physics | movement and collision | each game would rewrite it | Designed |
| `Mixer` | audio | plays sounds | the same | Designed |
| `TypeRegistry` | reflect | describes types | saving, the editor and agents need it | Designed |
| `Manifest` | project | the settings read from `game.json` | settings are not written into code | Designed |
| `SaveStore` | services | reads and writes saves | each game would invent its own | Designed |

## Who owns what

```mermaid
classDiagram
    direction LR
    Engine *-- Platform
    Engine *-- Scheduler
    Engine *-- Device
    Engine *-- Renderer
    Engine *-- AssetManager
    Engine *-- World
    Engine *-- Bindings
    Engine *-- CommandQueue
    Engine *-- Game
    Engine o-- Layer : optional
    World *-- ComponentStore
    Renderer *-- RenderPath
    Renderer --> Device : uses
```

`World2d` and `Mixer` are also members of `Engine`. Members are destroyed in the reverse of the order they are built.

## What your game writes

```mermaid
classDiagram
    class Module {
        +Name()
        +RegisterTypes(registry)
        +RegisterCommands(registry)
    }
    class Game {
        +Start(context)
        +FixedUpdate(context, dt)
        +Update(context, dt)
        +Save(writer)
        +Load(reader, version)
    }
    class MyGame
    Module <|-- Game
    Game <|-- MyGame
```

You write `MyGame` and one function, `CreateGame`. [`GameContext`](../lld/app.md#gamecontext) hands the game the few services it may use. `Save` and `Load` keep [what the game chooses](../lld/services.md#save-files).

## One frame

```mermaid
sequenceDiagram
    participant E as Engine
    participant G as Game
    participant W as World
    participant B as Bindings
    participant R as Renderer
    E->>W: apply queued commands
    E->>G: FixedUpdate, then Update
    G->>W: move, spawn, remove
    E->>B: collect what to draw
    B->>W: read components
    B-->>E: RenderFrame
    E->>R: Render(frame, views)
```

Full order: [one frame](hld.md#what-happens-in-one-frame).

## What goes to the renderer

```mermaid
classDiagram
    class RenderFrame {
        Meshes
        Sprites
        Lights
        Texts
        DebugLines
        SkinMatrices
        SceneEnvironment
    }
    class View {
        ViewCamera
        ViewArea
        Target
        Path
        Layers
        Overlays
    }
    class Renderer {
        +CreateMesh(view)
        +CreateTexture(view)
        +Render(frame, views)
        +FrameStats()
    }
    Renderer ..> RenderFrame : draws
    Renderer ..> View : once per view
```

## Key takeaways

- A part needs a "without it" you would suffer; later parts have a trigger, not a date.
- Your game touches `Game`, `GameContext` and `World`, never the renderer's insides.
