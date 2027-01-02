---
title: "Architecture: the whole engine on one page"
description: "The shape of the engine: layers, main classes, who owns what, the flows, threading, errors, where to edit and the risks."
updatedAt: 2027-01-02
---

# Architecture: the whole engine on one page

> **Context**: The shape of the engine: layers, main classes, who owns what, the flows, threading, errors, where to edit and the risks. Up: [start here](design/start-here.md).

**Six parts: a game, the runtime around it, the engine (application, systems and core layers), the raylib adapter, an editor that alone uses Dear ImGui (it changes the running game and saves nothing), and `bfrostTool`.**

Read in this order:

| Page | Answers |
|---|---|
| this section | what the parts are |
| [How the parts connect](architecture/how-it-connects.md) | who calls whom, what each part gives, start-up, one frame |
| [Every class, struct and interface](architecture/classes.md) | why each type exists, what it does, who uses it |
| [The design](#the-design), below | what is planned, mostly not built |

```text
docs/
  architecture.md        this page: what is built, then the design
  manual/                how to install, make, write, package and fix a game
  editor-guide.md        agent-guide.md: how to use the editor and AI agents
  TODO.md                open work by priority
  coding-conventions.md  handover.md: how code is written; the session history
  images/                screenshots used by the README and guides
  architecture/          how the parts connect, the class list, notes.json, pictures.json
  diagrams/              generated .svg and .drawio, never edited by hand
  guide/                 the engineer's guide: its page and explanations, built by ./bfrost guide
  design/                design notes and decisions
```

## The whole system

![Mind map of the whole system](diagrams/mind-map.svg)

Edit: [`mind-map.drawio`](diagrams/mind-map.drawio)

## Who calls whom

![System map](diagrams/system-map.svg)

Edit: [`system-map.drawio`](diagrams/system-map.drawio)

## Start-up and one frame

![Start-up](diagrams/flow-startup.svg)

![One frame](diagrams/flow-frame.svg)

Edit: [`flow-startup.drawio`](diagrams/flow-startup.drawio), [`flow-frame.drawio`](diagrams/flow-frame.drawio)

## The design

Everything from here down is the design. Where it differs from the pages above, those show what is built.

How each module works inside is in the [module notes](design/build/layout.md#every-module-and-how-far-its-design-is). Folders are in [layout](design/build/layout.md). A word you do not know is probably in [words used here](#words-used-here).

## The short answer

Blackfrost is a C++ library in three layers, and each game is a target of its own, in `games/` for now ([decision 96](design/build/layout.md#decision-games-live-in-games-until-they-have-their-own-repository)). Little is built yet ([what exists](design/build/layout.md#what-exists-today)); the [web trial](design/research/web-trial.md) is not reused.

What happens in a frame, as designed. Today `application::Application` draws the world itself through a raylib renderer; there is no `Engine`, `bindings`, `RenderFrame` or `gpu`:

1. Your `Game` changes the `world::World`, which holds everything in the game.
2. `bindings` turns the world into a `RenderFrame`, a plain list of what to draw.
3. `Renderer` draws that list through `gpu::Device`, so a game writes no drawing code.

`application::Engine` owns every system. Nineteen modules and a few programs make the minimal engine. A module may depend on the layers below it, never above, and nothing blocks.

Goals and their measures are in [goals and graphics](design/plan/goals-and-graphics.md#the-six-goals), platforms in [build and ship](design/build/build-and-ship.md#platforms), and choices in [decisions](design/decisions.md).

## Constraints

- One person with AI agents, and only a Mac.
- The web cannot block, so anything slow returns a state or a ticket.
- The graphics interface is OpenGL, through our own back end on GLFW ([own renderer](design/modules/own-renderer.md), not built); today raylib draws. The `gpu` and WebGPU parts of the design below are superseded. C++20, no exceptions, no RTTI.
- Phones have fixed memory, so watch how collections grow; there are [no fixed maximums](design/modules/memory-and-limits.md#decision-no-fixed-limits-tunable-values-are-settings).

## System context

A game links the engine from source and supplies `CreateGame`.

## Layers and modules

Built today: ![Module links](diagrams/module-links.svg)

| Layer | Holds | Rule |
|---|---|---|
| core | what everything uses | depends on nothing above it |
| systems | one job each | never depend on `world` (`world` itself and later `script` aside) |
| application | joins the systems | only `bindings` sees both the scene and the renderer |

The full table is in [who may depend on whom](design/build/layout.md#who-may-depend-on-whom).

### Why each part exists

Each part has one reason to exist. "Step" is its place in the [build plan](design/plan/build-plan.md).

#### core: used by everything

| Part | Why it is needed | Without it | Step |
|---|---|---|---|
| `base` | types, errors, ids, memory, log, metrics | every module invents its own | 0, 1 |
| `math` | vectors, transforms, projection | two conventions for axes | 1 |
| `jobs` | work on other threads, or inline | each module makes threads; the web breaks | 1 |
| `platform` | window, input, files, clock | operating system code spreads | 2 |
| `formats` | layouts shared by tools and runtime | builder and loader drift apart | 3, 5 |
| `reflect` | describes components for files and tools | hand-written readers per type | 6 |

#### systems: one job each

| Part | Why it is needed | Without it | Step |
|---|---|---|---|
| `gpu` | the only WebGPU code | graphics types leak everywhere | 3 |
| `renderer` | turns a frame description into pictures | games write drawing code | 4, 5 |
| `assets` | load, share and release data | duplicate loads and leaks | 5 |
| `world` | entities, components, scene files | each game invents its world | 6 |
| `physics` | movement and collision | each game writes collision | 8 |
| `audio` | sound and music | the game calls a library directly | 8 |
| `animation` | sprite clips advanced by frame time | each game counts frames | 8 |

#### application: joins the systems

| Part | Why it is needed | Without it | Step |
|---|---|---|---|
| `application` | start-up, loop, shutdown, game interface | every game writes a main loop | 7 |
| `project` | reads `game.json` | settings live in code | 7 |
| `bindings` | copies scene data to renderer, physics, audio and animation | systems depend on the scene | 7 |
| `control` | one queue through which outside edits reach the scene | an editor or agent would touch the scene mid-frame | 7 |
| `services` | save and settings files | each game invents its saves | 9 |
| `debug` | the [overlay](design/modules/debug.md#turning-it-on) in non-release builds | faults on a phone are invisible | 7 |

#### Programs and tools

| Part | Why it is needed | Step |
|---|---|---|
| `bfrostRuntime` | runs a game | 7 |
| `shaderCompiler` | one shader source for every target | 3 |
| `assetBuilder` | cooked, checked data | 5 |
| `packager` | a release you can upload and roll back | 10 |

#### Later parts

| Part | Add it when |
|---|---|
| `bfrostEditor`, `remote`, undo and command schemas | placing content by hand in text slows you |
| ads and purchases in `services` | a release needs them |
| `script`, skeletal animation, `navigation`, `network`, `ui`, `procedural` | the game needs it |

A part needs a "without it" you would suffer. A later part has a trigger, not a date.

## Domain model

The main classes, who owns them and what a game touches. Every name is designed; you approved `Manifest` and `SaveStore` on 2026-12-27.

What is built is in [every class](architecture/classes.md). The table is the design.

### Main classes

| Class | Module | Its job | Why it is needed | Name |
|---|---|---|---|---|
| [`Engine`](design/modules/app.md#engine-ownership) | app | owns and orders all systems | one place for start-up and shutdown | Designed |
| [`Module`, `Game`](design/modules/app.md#where-modules-meet) | app | what your game implements | games stay outside the engine | Designed |
| [`Layer`](design/modules/app.md#the-loop) | app | optional overlay, such as the debug panels | tools can be left out of a release | Designed |
| [`Scheduler`, `JobGroup`](design/plan/build-plan.md) | jobs | run work on several cores | use the cores without each module making threads | Designed |
| `Arena` | base | memory reused every frame | no allocation in the middle of a frame | Designed |
| [`SlotMap`](design/modules/core.md#handles-and-memory) | base | storage reached by checked handles | a deleted object cannot be used by mistake | Designed |
| [`World`](design/modules/world.md#the-world) | scene | holds entities and their components | the single copy of game state | Designed |
| [`ComponentStore`](design/modules/world.md#scene-entities-components-and-scene-files) | scene | packed array of one component type | fast loops over plain memory | Designed |
| `AssetManager` | assets | loads, shares and frees data | no duplicate loads, a memory budget | Designed |
| `Bindings` | bindings | copies world data to renderer, physics, audio | the systems never depend on the scene | Designed |
| [`Renderer`](design/modules/renderer.md#the-public-api) | renderer | draws a `RenderFrame` | games never write drawing code | Designed |
| [`RenderPath`](design/modules/renderer.md#switching-at-run-time) | renderer | one way of drawing: raster, ray, path | a new technique is one folder | Designed |
| [`Device`](design/modules/gpu.md#interface) | gpu | the only code that talks to WebGPU | graphics types stay in one place | Designed |
| [`Platform`](design/modules/platform.md#interface) | platform | window, input, files, clock | operating system code stays in one place | Designed |
| [`Command`, `CommandQueue`](design/modules/editor.md#commands) | control | every outside edit to the world | editor and agents cannot change it mid-frame | Designed |
| `World2d` | physics | movement and collision | each game would rewrite it | Designed |
| `Mixer` | audio | plays sounds | the same | Designed |
| `TypeRegistry` | reflect | describes types | saving, the editor and agents need it | Designed |
| `Manifest` | project | the settings read from `game.json` | settings are not written into code | Designed |
| `SaveStore` | services | reads and writes saves | each game would invent its own | Designed |

### Who owns what

`World2d` and `Mixer` are also members of `Engine`. Members are destroyed in the reverse of the order they are built.

| Thing | Owner | Others hold |
|---|---|---|
| Subsystems | [`application::Engine` members](design/modules/app.md#engine-ownership), by value or `unique_ptr`, destroyed in reverse order | references given to constructors |
| Entities and components | `world::World` | `EntityId` (index and generation) |
| Asset data in main memory | `assets::AssetManager` | `Handle<T>`, a weak index and generation |
| Asset lifetime | an `AssetScope` for a level or cell | nothing |
| Graphics meshes, textures, materials | `renderer::Renderer` | `MeshHandle`, `TextureHandle`, `MaterialHandle` |
| What to draw this frame | the frame arena | spans for this frame only |
| GPU (graphics processing unit) objects under the renderer | `gpu::Device` | `gpu` handles |
| Edit queue, and later undo history | `control::CommandQueue` | nobody |
| Game state | the `Game` object, owned by `Engine` | nothing |

Values come first. A raw pointer or reference never owns. `shared_ptr` is [banned in engine and game code](design/modules/memory-and-limits.md#decision-no-shared-ownership-in-the-engine). There are no singletons except the log.

- A render handle is usable at once, with a placeholder until upload. It stays the same across a hot reload, so `bindings` resolves it once.
- `bindings` drains a list of loaded, reloaded and unloaded assets, then asks the renderer to upload them ([why](design/modules/renderer.md#decision-the-renderer-knows-data-not-assets)).
- The copy in main memory is then freed, unless physics or the tracer asked to keep it. Every graphics resource can be rebuilt from asset data.
- Set a memory budget per platform and measure it on phones.
- Frame arena data never crosses a frame or reaches a background job.

### What your game writes

You write `MyGame` and one function, `CreateGame`. [`GameContext`](design/modules/app.md#gamecontext) hands the game the few services it may use. `Save` and `Load` keep [what the game chooses](design/modules/services.md#save-files).

## Main flows

### Start-up

No arrow blocks, as a browser cannot. A lost graphics device saves and reloads; any other failure shows one message and stops.

### One frame

The designed order, which is fixed:

1. Platform events become input actions.
2. `CommandQueue::Drain` applies editor, agent and network edits. Edits happen nowhere else.
3. `Game::OnUpdate` runs once with the frame's time, then scripts and physics. `bindings` copies physics results to entities, then advances sprite clips.
4. Transforms run.
5. `bindings` fills the `RenderFrame`.
6. `Renderer::Render` draws.
7. Audio runs, asset events reach the renderer, and the frame arena resets.

The loop also pauses on a hidden tab, and defines resize and pixel ratio. The code is [the loop](design/modules/app.md#the-loop).

### What goes to the renderer

A `RenderFrame`: cameras, sprites, lights and meshes for one frame ([renderer](design/modules/renderer.md#the-data-types)). Not built; today the frame draws a sky, meshes, boxes and flat text and rectangles.

### Asset load

Until it is ready, and after a failure, the handle shows a placeholder. States are in [assets](design/modules/assets.md#assets-at-run-time).

### Save

The order that keeps a good file is [safe write](design/modules/services.md#safe-write).

### Every other path

| Path | Steps |
|---|---|
| Start-up | Blackfrost runtime or editor `main`, then a polled state machine: device, project file, start package, game start, running; file reads never block |
| Scene load | read file, check version, build components from the type registry, request assets, switch between frames |
| Asset load | request by ID, handle at once, read in the background, decode on a job, the renderer uploads it |
| Editor edit | panel posts a command, the bus applies it between frames, the undo history keeps it |
| Agent edit | MCP client, `source/tools/mcp_server`, local socket, `application/remote`, the same command bus |
| Packaging | test, build assets, compile the Blackfrost runtime with the game, pack, write the manifest, smoke test, zip or `.app` |

A failed scene load changes nothing. A missing asset logs its ID and shows a placeholder.

## Threading

1. Only the main thread touches the scene, renderer, graphics device and platform.
2. A job reads and writes only the data handed to it.
3. Inside a frame, a waiting thread first runs queued jobs from the group it waits for. It sleeps only when none is ready.
4. There are two queues: frame work, and background work that cannot fill every worker.
5. With zero workers everything runs inline, and CI (continuous integration) builds and tests that way.
6. The web thread pool is created at start-up, sized from `navigator.hardwareConcurrency`, and running out is an error (`-sPTHREAD_POOL_SIZE_STRICT=2`).

On the web the main thread cannot sleep, so every wait there spins. Keep joins and long locks off it, and test threads in a real browser. No render thread is promised.

## Errors

| Kind | Rule |
|---|---|
| A mistake in our code | `BFROST_ASSERT`; fix the code |
| Bad input, file or setting | return a `Result` with file and line; never `assert` |
| A missing asset | log it, show a placeholder, continue |
| Graphics unavailable | tell the player, stop |
| Graphics device lost | save, then reload |

No C++ exceptions in engine code: check JSON types before reading, so a bad file returns a `Result`. A library needing exceptions gets them in its own target (on the web the link needs the flag too). Never ignore a returned error. Third-party types stay inside their wrapper, except GLM, the maths type everywhere.

## Speed, sameness and lost graphics

- **SIMD (single instruction, multiple data):** plain loops first. Hand-written SIMD only after a profile, with a plain twin and an equality test.
- **Same results everywhere:** `-ffp-contract=off` is not enough. The simulation uses the same maths functions on every platform, and a test compares a whole-state hash.
- **Lost graphics device:** save when the page hides, and reload for game one.

## Where do I edit?

Paths are under `source/engine/` unless stated. Most are designed and not built ([what exists](design/build/layout.md#what-exists-today)).

| Change | Edit | Leave alone |
|---|---|---|
| Ray tracer | `systems/renderer/src/paths/rayTrace/`, `src/world/` for the top-level tree, one line in `src/api/` | `world`, `application`, games |
| Path tracer | `systems/renderer/src/paths/pathTrace/`, shared lighting in `renderer/shaders/common/` | the raster path |
| New effect | a `RenderFeature` at a named point: opaque, transparent, post or overlay | other features |
| New material | parameters on an engine type, or one fragment function; game shaders in `myGame/shaders/` | the renderer |
| New component | its struct in the owning module or game; `bindings` or the game registers it | the editor, the scene format |
| New editor panel | `source/editor/src/panels/` | the engine |
| New agent command | `application/control/`; the tool list is generated from the registry | the MCP (Model Context Protocol) server |
| Packaging | `source/tools/packager/`, `source/tools/assetBuilder/`, `core/formats/`, `source/runtime/`, the game's `game.json` | engine systems |
| Own UI (user interface) language | `systems/ui/`, an importer in `source/tools/assetBuilder/`, a preview panel | ImGui, which is for tools only |
| New platform | `cmake/settings.cmake`, `core/platform/src/`, a packager target, often `gpu` | gameplay code |

Adding a module, program, test, shader, library or build kind: [CMK-07](../.claude/rules/bfrost/cmake.md).

## How it scales

It scales when a change stays inside one module and the build rejects a wrong dependency, not by adding folders.

- **Explicit lists:** CMake names modules in dependency order; `bfrost_add_game` or `main` calls each `RegisterTypes` and `RegisterCommands`.
- **No static initialisers:** never register through them. A test asserts the expected component and command names.
- **Registration by hand:** a macro beside each struct describes its type. There is no code generator.
- **Contracts first:** test-freeze package format, registries and game API before two people or agents work both sides.
- **Freeze later:** `gpu` and `RenderFrame` only after game one draws through them.
- **Public API:** games link `bfrost::` targets, include only `include/`, and check the engine version.
- **Build time:** forward-declare in public headers and keep third-party headers private.
- **Stop here for now:** one repository and static libraries. No binary plugins, per-module versions or installed SDK (software development kit).

## Principles and patterns

### Principles: where each applies and where it must not

| Principle | Applies to | Must not be used for |
|---|---|---|
| Single responsibility | one main class per file pair | splitting a small struct from its only user |
| Open and closed | passes, components, loaders | guessing extension points nobody needs |
| Substitution | every implementation of an interface | subclasses that ignore part of the contract |
| Interface segregation | `Game`, pass, loader, audio player | one method per interface for its own sake |
| Dependency inversion | where a lower part calls upwards | wrapping every class in an interface |
| Do not repeat yourself | the third appearance | two similar lines that change for different reasons |

Composition comes before inheritance. Inherit only to implement an interface. Inside hot loops, use plain arrays and no virtual calls.

### Patterns: where each applies and where it must not

| Pattern | Applies to | Must not be used for | State |
|---|---|---|---|
| Strategy | game, physics, audio | per-vertex or per-body loops | `Game` built |
| Factory with registry | things named in files | objects the code can simply construct | proposed |
| Command | editor, undo, agent changes | gameplay updates | proposed |
| Observer (event queue) | input, window, collisions | a call with one known receiver | proposed |
| Layers | game, debug overlay, editor | wiring modules together | proposed |
| Singleton | the log only | renderer, assets, scene | `Log` built |

## Words used here

| Word | Means |
|---|---|
| adapter | code in `source/adapters/` that implements engine interfaces with one library |
| agent | an AI program that works on the engine or a game |
| arena | a block of memory handed out piece by piece and emptied all at once |
| asset | a picture, sound, font, model or scene a game loads |
| back end | the code behind an interface that does the work for one system, such as WebGPU or a null version for tests |
| canary | a fault planted on purpose, to prove that a check catches it |
| component | plain data attached to an entity, such as a position |
| cook | turn source art into a compact file the game loads fast |
| Dawn | Google's WebGPU library, used on the Mac; the web uses the browser's own |
| draw call | one request to the graphics card to draw something |
| Emscripten | the compiler that turns C++ into a web page |
| entity | one thing in the world; only an id |
| fixed step | a time step that always has the same length; the engine does not use one |
| handle | an id that detects when the thing it names is gone |
| headless | running without a window, for tests |
| HLSL, WGSL | the language shaders are written in here, and the one WebGPU reads |
| job | a piece of work that may run on another thread |
| manifest | the list of packs with their sizes and hashes; `Manifest`, the class, is the settings read from `game.json` |
| MSAA | a way to smooth jagged edges |
| overlay | the debug panels drawn over a running game |
| pack | many cooked files in one |
| preset | a saved set of build options |
| raster path | the usual way to draw, triangle by triangle; ray and path tracing are the others |
| `RenderFrame` | the plain list of what to draw in one frame |
| release | the optimised build players get |
| replay | recorded input played back, to check that the result is the same |
| RTTI | the C++ feature that finds an object's type at run time; not used here |
| sanitiser | a special build that stops at a memory or thread fault |
| shader | a small program that runs on the graphics card |
| sprite | a flat picture in the game |
| ticket | what a slow request returns, so you can ask later whether it is done |
| tier | a named set of quality settings: Low, Medium or High |
| tone map | the step that fits very bright colours into what a screen can show |

## Risks

| Risk | Effect | What you do |
|---|---|---|
| The engine grows and no game ships | the main goal is missed | build only what game one needs |
| glslang drops HLSL | the shader step breaks | pin it and trial a replacement |
| Android graphics does not work with Dawn | no Android release | draw one triangle on a phone first |
| Windows and Linux are never tried | late porting work | step 11 of the [build plan](design/plan/build-plan.md#steps-2-to-11), once a machine or CI exists |
| Web threads need special headers | some hosts and ads break | keep the single-thread build working |
| Safari deletes unused web storage | a player loses a save | ask to persist and offer export |
| Phone heat and memory are unmeasured | slow or crashing long sessions | run a long test on the phone |
| One person maintains everything | slow progress | keep modules small and tested |

## Decision: three layers, one target per module

- **What:** `core`, `systems` and `application`, with a [dependency table](design/build/layout.md#who-may-depend-on-whom).
- **Why:** folders alone do not stop a wrong dependency. Rejected: flat module lists and a top-level `renderer/`, because neither shows what may use what.
- **How:** CMake stops upward dependencies and cycles, and a test checks declared includes.
- **Impact:** the trial's files move once more.

## Decision: the renderer receives a render frame

- **What:** each frame `bindings` fills a plain `RenderFrame` that the renderer draws.
- **Why:** scene and renderer can change alone, and a render thread stays possible. Rejected: the renderer reading the scene, because each change would reach both. Also a persistent world with add, update and remove, which needs change tracking and leaves stale items.
- **How:** only `bindings` includes both.
- **Impact:** the list is rebuilt each frame; measure that cost.

## Decision: one GPU boundary, with WebGPU behind it

- **What:** only the `gpu` module includes WebGPU. An ordered pass list and registered paths sit above it.
- **Why:** a new ray or path mode becomes one folder. Rejected: a virtual hardware layer with one back end, and a mode list inside the renderer.
- **How:** link Dawn privately.
- **Impact:** passes are ordered by hand until a second path needs more.

## Decision: games are separate projects

- **What:** the engine keeps only `samples/minimal`.
- **Why:** you decided that this is only an engine. Rejected: a `games/` folder, and run-time plugins, which C++ and the web do badly.
- **How:** `bfrost_add_game` links a game into the Blackfrost runtime and builds its editor.
- **Impact:** you keep a public API (application programming interface) and tag its versions in Git.

## Decision: values first, one owner, handles between modules

- **What:** hold values by default. `unique_ptr` owns, raw pointers never own, and `shared_ptr` is [banned in engine and game code](design/modules/memory-and-limits.md#decision-no-shared-ownership-in-the-engine).
- **Why:** lifetimes stay readable, and assets can reload. Rejected: `shared_ptr` everywhere, because it hides who frees.
- **How:** follow the [ownership table](#who-owns-what) and run the sanitisers.
- **Impact:** each handle use costs a lookup.

## Decision: patterns only where they earn their place

- **What:** each pattern has a [named place](#patterns-where-each-applies-and-where-it-must-not).
- **Why:** you want the design visible without extra layers. Rejected: singletons for the renderer or assets, because tests cannot replace them.
- **How:** pass dependencies into constructors.
- **Impact:** more small types, and easier tests.

## Decision: the main thread owns the scene and the GPU

- **What:** only the main thread touches the scene, renderer, graphics device and platform. Jobs get their data handed to them, and have no dependencies or barriers.
- **Why:** the web main thread cannot sleep, and one owner needs no locks. Rejected: a render thread now, because the web main thread is the limit first; job dependencies in `Scheduler`, because `Wait` on a group is enough.
- **How:** two queues, one for frame work and one for background work. With zero workers everything runs inline with the same results.
- **Impact:** parallel component updates would need every system to declare what it reads. A 3D physics library brings its own barriers in an adapter.
