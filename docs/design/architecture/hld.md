---
date: 2026-12-27
tags: [type/hld, topic/game-engine, topic/architecture]
status: active
---
# Blackfrost: high-level design

> **Context**: The whole engine: goals, shape, flows, platforms, decisions, risks. Up: [Blackfrost](../overview.md). Folders: [layout](layout.md); modules: [module designs](../lld/index.md); installation: [setup](../setup.md).

Supersedes: the earlier "Architecture" note. Its detail stays in [today's trial and file changes](01-today-the-trial-is-not-this.md), [assets and tools](02-assets-and-content-tools.md) and [scenes and rules](03-decision-scenes-are-versioned-json-shipped.md).

## The short answer

A C++ library in 3 layers; games are separate projects. Each frame the renderer gets a plain list of what to draw, so games write no drawing code. Nothing is built; the [web trial](../history/web-trial.md) is not reused.

## Goals

| Goal | Measure |
|---|---|
| Base real games on your own engine | a small 2.5D game ships first |
| Web and Mac first, Windows and Linux early | [the platforms](#platforms) |
| 60 frames a second on the weakest phone | 16.7 ms a frame, 8 ms of it main thread |
| Readable, class-based C++ that agents can drive | [rules](../../../.claude/rules/engine/engine.md), one command, text scenes |

All six goals with their checks are in [goals and graphics](../plan/goals-and-graphics.md#the-six-goals). The numbers are proposals until measured. Not goals: [what the engine will not do](03-decision-scenes-are-versioned-json-shipped.md#decision-what-the-engine-will-not-do).

## Constraints

- One person with AI agents, and only a Mac. No Git remote, so no continuous integration.
- The web cannot block, so anything slow returns a state or a ticket.
- WebGPU is the only graphics interface. C++20, no exceptions, no RTTI.
- Phones have fixed memory, so every collection has [a maximum](../subsystems/memory-and-limits.md#the-limits-table).

## System context

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    You[you and agents] -->|engine.py| Tools[build and asset tools]
    Game[game project] --> Engine[engine library]
    Tools --> Packs[program and data packs]
    Engine --> Packs
    Packs --> Web[browser]
    Packs --> Mac[macOS]
    Engine --> Dawn[Dawn or browser WebGPU]
    Engine --> SDL[SDL3]
```

A game links the engine from source and supplies `CreateGame`.

## Layers and modules

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart TD
    P[player, editor, games] --> F[framework: app, project, bindings, control, services, debug]
    F --> S[systems: gpu, renderer, assets, scene, physics, audio, animation]
    S --> D[foundation: core, math, jobs, platform, formats, reflect]
    T[tools] --> D
```

| Layer | Holds | Rule |
|---|---|---|
| foundation | what everything uses | depends on nothing above it |
| systems | one job each | never depend on `scene` (`scene` itself and later `script` aside) |
| framework | joins the systems | only `bindings` sees both the scene and the renderer |

The full table is in [who may depend on whom](layout.md#who-may-depend-on-whom), each module's purpose in [components](components.md), and its design in [module designs](../lld/index.md).

## Main flows

### Start-up

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    B[platform ready] --> D[device requested]
    D --> P[project and manifest]
    P --> S[start pack]
    S --> R[running]
    R --> H[hidden]
    H --> R
    R --> L[device lost]
    L --> V[save, then reload]
```

No arrow blocks, as a browser cannot. A lost graphics device saves and reloads; any other failure shows one message and stops.

### What happens in one frame

The order is fixed.

1. Platform events become input actions. A press stays latched until a fixed step uses it.
2. `CommandQueue::Drain` applies editor, agent and network edits. Edits happen nowhere else.
3. Fixed steps run, at most four a frame. They keep previous and current transforms, then run scripts, `Game::FixedUpdate` and physics. `bindings` copies physics results to entities, then advances sprite clips.
4. `Game::Update` and transforms run.
5. `bindings` fills the `RenderFrame`, blending transforms by the step fraction.
6. `Renderer::Render` draws.
7. Audio runs, asset events reach the renderer, and the frame arena resets.

The loop also pauses on a hidden tab, and defines resize and pixel ratio.

```mermaid
sequenceDiagram
    participant E as Engine
    participant G as Game
    participant B as Bindings
    participant R as Renderer
    E->>E: drain commands
    E->>G: FixedUpdate, then Update
    E->>B: build the RenderFrame
    E->>R: Render(frame, views)
```

The code is [the loop](../lld/app.md#the-loop).

### Asset load

```mermaid
sequenceDiagram
    participant C as Caller
    participant A as AssetManager
    participant J as job
    participant B as Bindings
    participant R as Renderer
    C->>A: Request(id)
    A-->>C: handle at once
    A->>J: read, then decode
    J-->>A: ready or failed
    A->>A: Pump makes it visible
    B->>R: upload
```

Until it is ready, and after a failure, the handle shows a placeholder. States are in [assets](../lld/assets.md#assets-at-run-time).

### Save

```mermaid
sequenceDiagram
    participant G as Game
    participant A as app
    participant S as SaveStore
    participant P as Platform
    G->>A: ask to save at a checkpoint
    A->>G: Save(writer)
    A->>S: the bytes
    S->>P: Write, keeping the old file
    S->>P: Commit
    P-->>S: done when durable
```

The order that keeps a good file is [safe write](../lld/services.md#safe-write).

### Every other path

| Path | Steps |
|---|---|
| Start-up | player or editor `main`, then a polled state machine: device, project file, start package, game start, running; file reads never block |
| Scene load | read file, check version, build components from the type registry, request assets, switch between frames |
| Asset load | request by ID, handle at once, read in the background, decode on a job, the renderer uploads it |
| Editor edit | panel posts a command, the bus applies it between frames, the undo history keeps it |
| Agent edit | MCP client, `tools/mcp_server`, local socket, `framework/remote`, the same command bus |
| Packaging | test, build assets, compile the player with the game, pack, write the manifest, smoke test, zip or `.app` |

A failed scene load changes nothing. A missing asset logs its ID and shows a placeholder.

## Who owns what

| Thing | Owner | Others hold |
|---|---|---|
| Subsystems | [`app::Engine` members](../lld/app.md#engine-ownership), by value or `unique_ptr`, destroyed in reverse order | references given to constructors |
| Entities and components | `scene::World` | `EntityId` (index and generation) |
| Asset data in main memory | `assets::AssetManager` | `Handle<T>`, a weak index and generation |
| Asset lifetime | an `AssetScope` for a level or cell | nothing |
| Graphics meshes, textures, materials | `renderer::Renderer` | `MeshHandle`, `TextureHandle`, `MaterialHandle` |
| What to draw this frame | the frame arena | spans for this frame only |
| GPU (graphics processing unit) objects under the renderer | `gpu::Device` | `gpu` handles |
| Edit queue, and later undo history | `control::CommandQueue` | nobody |
| Game state | the `Game` object, owned by `Engine` | nothing |

Values come first. A raw pointer or reference never owns. `shared_ptr` is [banned in engine and game code](../subsystems/memory-and-limits.md#decision-no-shared-ownership-in-the-engine). There are no singletons except the log.

- A render handle is usable at once, with a placeholder until upload. It stays the same across a hot reload, so `bindings` resolves it once.
- `bindings` drains a list of loaded, reloaded and unloaded assets, then asks the renderer to upload them ([why](../lld/renderer.md#decision-the-renderer-knows-data-not-assets)).
- The copy in main memory is then freed, unless physics or the tracer asked to keep it. Every graphics resource can be rebuilt from asset data.
- Set a memory budget per platform and a tested maximum for phones.
- Frame arena data never crosses a frame or reaches a background job.

## Threading

1. Only the main thread touches the scene, renderer, graphics device and platform.
2. A job reads and writes only the data handed to it.
3. Inside a frame, a waiting thread first runs queued jobs from the group it waits for. It sleeps only when none is ready.
4. There are two queues: frame work, and background work that cannot fill every worker.
5. With zero workers everything runs inline, and CI (continuous integration) builds and tests that way.
6. The web thread pool is created at start-up, sized from `navigator.hardwareConcurrency`, and running out is an error (`-sPTHREAD_POOL_SIZE_STRICT=2`).

On the web the main thread cannot sleep, so every wait there spins. Keep joins and long locks off it, and test threads in a real browser. No render thread is promised.

## Platforms

| Platform | When | Graphics |
|---|---|---|
| Web | first | the browser's WebGPU |
| macOS | first | Dawn on Metal |
| Windows, Linux | early, once a machine or CI exists | Dawn on Direct3D 12 or Vulkan |
| iOS, Android | later | Dawn; Android support is work in progress |

Details are in [four platforms come early](../build/build-and-ship.md#four-platforms-come-early). Only `platform` asks the operating system anything.

## Key decisions

All are in [decision records](../decisions.md). Those that shape the engine:

- [Three layers, one target per module](02-assets-and-content-tools.md#decision-three-layers-one-target-per-module)
- [The renderer receives a render frame](02-assets-and-content-tools.md#decision-the-renderer-receives-a-render-frame)
- [One GPU boundary, WebGPU behind it](02-assets-and-content-tools.md#decision-one-gpu-boundary-with-webgpu-behind-it)
- [Games are separate projects](02-assets-and-content-tools.md#decision-games-are-separate-projects)
- [Values first, one owner, handles between modules](02-assets-and-content-tools.md#decision-values-first-one-owner-handles-between-modules)
- [Own component storage](../lld/scene.md#decision-our-own-small-component-storage)
- [C++20](../research/stack.md#decision-c20-for-now). The dotfiles C++ template is C++23: see [why they differ](../research/stack.md#c20-here-c23-in-the-dotfiles-template).

## Risks

| Risk | Effect | What you do |
|---|---|---|
| The engine grows and no game ships | the main goal is missed | build only what game one needs |
| glslang drops HLSL | the shader step breaks | pin it and trial a replacement |
| Android graphics does not work with Dawn | no Android release | draw one triangle on a phone first |
| Windows and Linux are never tried | late porting work | step 11 of the [build plan](../plan/build-plan.md#steps-2-to-11), once a machine or CI exists |
| Web threads need special headers | some hosts and ads break | keep the single-thread build working |
| Safari deletes unused web storage | a player loses a save | ask to persist and offer export |
| Phone heat and memory are unmeasured | slow or crashing long sessions | run a long test on the phone |
| One person maintains everything | slow progress | keep modules small and tested |

## Open questions

You answer all of these. Each has a default in [coverage](../plan/coverage.md#choices-you-still-have-to-make).

- What is the game? Single player or multiplayer? Which languages? What may be reported?
- Which shader compiler replaces glslang? Default: keep glslang pinned and trial Slang.
- Is a WebGPU renderer for RmlUi worth writing? Default: no.
- Does Dawn draw on an Android phone? Not tried.
- Should the engine [move to C++23](../research/stack.md#c20-here-c23-in-the-dotfiles-template), as the dotfiles template did?
- Which gaps in the [module designs](../lld/index.md#coverage) must close before their step?

## Key takeaways

- Dependencies point down; nothing blocks.
