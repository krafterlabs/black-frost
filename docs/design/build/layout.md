---
title: "Layout: every folder and what it may depend on"
description: "Every folder of the engine and of a game, what it holds, and which module may use which."
updatedAt: 2026-12-29
---

# Layout: every folder and what it may depend on

> **Context**: Every folder of the engine and of a game, what it holds, and which module may use which. Up: [start here](../start-here.md).

## The short answer

One repository holds the engine, three programs and their tools. Every module has the same folder shape, so once you know one you know all. The renderer is the deepest, at eight folder levels; inside it, render paths never include each other, and neither do features. Create a folder when its first file arrives. This note shows the whole design; [what exists today](#what-exists-today) is much smaller.

## What exists today

| Path | Holds |
|---|---|
| `source/engine/core/base/` | number types, the assert, the log and settings |
| `source/engine/core/math/` | vector and matrix types, and transforms |
| `source/engine/core/platform/` | window, input and main loop interfaces |
| `source/engine/systems/renderer/` | the renderer interface; boxes only |
| `source/runtime/` | reads settings and runs a game |
| `source/engine/systems/scene/` | entities and components |
| `source/engine/application/` | the game interface, input actions, the frame loop and `engine.h` |
| `samples/minimal/` | a hello world that uses the engine |
| `samples/jetFighter/` | the first game: a box jet you steer |
| `tests/` | tests and canaries, one folder per module |
| `cmake/`, `config/`, `vendor/`, `docs/` | build files, engine settings, libraries, design |

Every other folder below is planned. Where a folder is there but holds only a README, nothing is built in it.

## The repository root

Only a file that a tool looks for at the root may sit there.

| At the root | Because |
|---|---|
| `CMakeLists.txt`, `CMakePresets.json` | CMake reads them from the source root; this is the only `CMakeLists.txt`, and every other CMake file is in `cmake/` |
| `.clang-format`, `.clang-tidy`, `.editorconfig` | tools search upwards from each source file, so the root covers all |
| `.gitignore` | one file for the whole repository |
| `README.md` | the page a reader and a Git host open first |
| `AGENTS.md`, `CLAUDE.md` | agents read them from the root |
| `CONTRIBUTING.md`, `SECURITY.md` | a Git host links them |

`CMakeUserPresets.json` may sit beside them, untracked. All else goes in folders. A game project also keeps `game.json`, which the engine looks for.

## Who may depend on whom

The table is the full rule. Every module may also use `base`.

| Module | May also depend on |
|---|---|
| `base`, `math` | standard library, GLM |
| `jobs`, `reflect`, `formats`, `platform` | `math` |
| `gpu` | `platform`, `math` |
| `assets` | `formats`, `jobs`, `platform` |
| `scene` | `reflect`, `assets`, `math` |
| `physics` | `jobs`, `math` |
| `audio` | `jobs`, `math`, `assets`, `platform` |
| `animation` | `jobs`, `math`, `assets` |
| `navigation` (judgement) | `jobs`, `math` |
| `network` (judgement) | `jobs`, `platform` |
| `procedural` | `math`, `formats`, `jobs` |
| `renderer` | `gpu`, `formats`, `jobs`, `math` ([not `assets`](../modules/renderer.md#decision-the-renderer-knows-data-not-assets)) |
| `ui` | the renderer's public 2D interface, `assets`, `reflect` |
| `script` | `reflect`, `scene` |
| `control` | `reflect`, `scene`, `assets` |
| `project` | `reflect`, `formats` |
| `bindings` | `scene`, `reflect`, `assets`, `renderer`, `physics`, `audio`, `animation`, `formats`, `math` |
| `remote` | `control`, `platform` |
| `services` | `platform`, `reflect`, `formats` |
| `application` | everything above except `remote` |
| `debug` | `math`, `platform`, `reflect`, `scene`, `renderer`, `control`, `application` |
| `bfrostEditor`, `bfrostRuntime`, `games` | public headers only; nothing depends on them |

Systems never depend on `scene`, except `script`, as the table allows. Only `bindings` sees both `scene` and `renderer`.

`cmake/engine.cmake` lists modules in this order as they are built (today `base` and `math`), and a module can use only the ones before it:

```text
base math jobs reflect formats platform
physics gpu renderer assets audio animation scene
bindings control project services application debug
```

So the configure stops `renderer` from using `assets` or `scene`, `physics` from using `renderer`, and `application` from using `debug`. It does not stop every pair the table leaves out, such as `scene` using `renderer`; review does.

## How folders and targets link

| Step | What happens |
|---|---|
| Declare | one `bfrost_add_module(<module> LAYER <layer> ...)` line in `cmake/engine.cmake`; its sources and headers are found in its folder |
| Name | the target is `bfrost_<module>`; others name it `bfrost::<module>` |
| Allow | a dependency on a higher layer, or on a module not listed earlier in `cmake/engine.cmake`, stops the configure |
| Link | each `DEPENDS` entry is linked, which also gives its `include/` folder |
| Include | `#include <<module>/file.h>` for a public header; `src/` is visible only inside the module |

The code is in [build system](build-system.md#cmake-files) and the include forms in [files and modules](../../../.claude/rules/bfrost/files-and-modules.md#includes-and-dependencies).

## Top level

```text
.
  README.md              what this is and how to start
  AGENTS.md              guide for agents; CLAUDE.md points to it
  CONTRIBUTING.md        SECURITY.md
  CMakeLists.txt         the only one: project and includes of cmake/
  CMakePresets.json      platform and build-kind pairs
  .clang-format          .clang-tidy  .editorconfig  .gitignore
  .claude/               rules/ and skills/
  .github/               checks, code owners, issue template
  .githooks/             the pre-commit and pre-push hooks
  cmake/                 every target, build functions, flags, pins
  source/
    engine/              the library; depends on none of the three folders below
      core/              base  math  jobs  reflect  formats  platform
      systems/           gpu  renderer  assets  scene  physics  audio  animation
      application/       (itself a module)  project  bindings  control  services  debug
    editor/              editor program: src/  resources/
    runtime/             game program: src/  web/
    tools/               host programs: shaderCompiler/  assetBuilder/  packager/
  tests/                 every test, one folder per module
  vendor/                libraries as shallow git submodules
  samples/minimal/       smallest game, built as an outsider would
  samples/jetFighter/    the first game: flight and a 3D test scene (planned)
  docs/                  design notes, decisions and the brand kit (design/assets/)
  build/                 all output; safe to delete; not in Git
```

| Folder | May depend on |
|---|---|
| `source/engine/` | pinned libraries; never `source/editor`, `source/runtime`, `source/tools`, `tests` or a game |
| `source/editor/`, `source/runtime/`, `samples/` | public headers of `engine` |
| `source/tools/` | `core` modules and tool-only libraries; never `systems` or `application` |
| `tests/` | anything public |
| `cmake/` | CMake only |

## Every module has one shape

```text
source/engine/<layer>/<module>/       no CMake file: it is one line in cmake/engine.cmake
  include/<module>/   public headers
  src/                   .cpp files and private .h files
  bench/                 microbenchmarks, only for measured hot code
```

| Folder in a module | May use |
|---|---|
| `include/` | the standard library, GLM, public headers of `DEPENDS` |
| `src/` | the above, plus `PRIVATE_DEPENDS` libraries |
| `bench/`, and `tests/<module>/` | the module's public headers; private ones only when declared |

Public headers include no third-party header but GLM, keeping libraries replaceable and builds fast.

## core

```text
core/
  base/include/base/
    base/          Types, Assert, BuildConfig, Id, Handle and Ticket
    error/         Error, Result, Macros
    memory/        Arena, Pool, TrackedResource
    containers/    FixedVector, RingBuffer, SlotMap
    diagnostics/   Log, Metrics, Profile, ConsoleVariables
    events/        EventQueue
    time/          Ticks, ClockInterface
    random/        seeded generator
  math/include/math/
    types/  geometry/  projection/  simd/
  jobs/src/        Scheduler, Workers, JobGroup; inline/ for zero workers
  reflect/         typeRegistry/  json/  binary/
  formats/include/formats/
    ids/  pack/  manifest/  mesh/  texture/  audio/  scene/  save/
  platform/
    include/platform/    Platform, Types, Limits
    src/
      sdl/         window and input on Mac and web; files on Mac
      web/         fetch, browser storage, frame callback
      headless/    no window, for tests and servers
      os/macos/  os/windows/  os/linux/    only what SDL lacks
```

| Folder | Holds | May use |
|---|---|---|
| `base` | fixed-width types, assert, `Id<Tag>` | standard library |
| `base/error`, `base/memory` | `Result`, allocators with counters | `base` |
| `base/containers` | containers with fixed or counted storage | `base`, `memory` |
| `base/diagnostics` | log, counters, scopes, variables | the folders above |
| `base/events`, `time`, `random` | queues, tick maths, generator | `base`, `containers` |
| `math` | vectors, shapes, batch functions | `base`, GLM |
| `jobs` | work queues and workers | `base`, `math` |
| `reflect` | type descriptions and serialisers | `base`, `math`, yyjson (private) |
| `formats` | file layouts and pure readers over bytes; no input or output | `base`, `math`, zstd (private) |
| `platform` | everything that asks the operating system | `base`, `math`, SDL3 (private) |

Only `platform` reads the compiler's platform macros. It exposes `enum class OperatingSystem` and the constant `OPERATING_SYSTEM`, which other modules use.

## systems

```text
systems/
  gpu/
    include/gpu/   Device, Buffer, Texture, Pipeline, CommandList, Limits, Handles
    src/webGpu/           the only WebGPU includes: Device, Upload, PipelineCache
    src/null/             records calls and draws nothing, for tests
  renderer/
    include/renderer/  Renderer, RenderFrame, View, Handles, RenderPath, RenderFeature, Settings
    src/
      null/           the BFROST_RENDERER=null build: records, draws nothing
      api/            renderer facade, settings
      graph/          PassList, TransientTexturePool
      resources/      MeshStore, TextureStore, MaterialStore, UploadQueue
      world/          proxies, culling, sort keys
      paths/
        raster/
          passes/
            depth/  shadow/  opaque/  transparent/
          shaders/
        rayTrace/     passes/  shaders/
        pathTrace/    passes/  shaders/
      features/
        mesh/  sprite/  text/  particles/  decals/
        post/
          bloom/  tonemap/
      shaders/common/     lighting and packing shared by paths
  assets/src/
    registry/  loading/  streaming/  budget/
    loaders/mesh/  loaders/texture/  loaders/audio/  loaders/font/  loaders/scene/
    hotReload/     develop builds only
  scene/
    include/scene/   World, EntityId, components/
    src/world/  src/hierarchy/  src/serialise/  src/migrate/
  physics/src/        world2d/  world3d/  queries/  debugDraw/
  procedural/src/     terrain/  vegetation/
  audio/  animation/  navigation/  network/  ui/  script/    (when a game needs one)
```

The deepest file is `source/engine/systems/renderer/src/paths/raster/passes/shadow/shadowPass.cpp`.

[Who may depend on whom](#who-may-depend-on-whom) lists the modules each may use. Private libraries:

| Module | Private libraries |
|---|---|
| `gpu` | Dawn or the browser |
| `assets` | Basis transcoder, meshoptimizer |
| `scene` | none ([own storage](../modules/world.md#decision-our-own-small-component-storage)) |
| `physics` | Box2D (a default you have not confirmed), Jolt once 3D physics arrives |
| `audio` | miniaudio, stb_vorbis |

`application` tells `assets` which compressed texture formats the device supports, so `assets` never asks `gpu`.

[Dawn, SDL3 and the shader tools](../research/stack.md#pinned-versions) say how the pinned libraries arrive.

The [table above](#who-may-depend-on-whom) is the one that counts for modules.

Inside `renderer`, folders have their own direction:

| Folder | May use |
|---|---|
| `graph/` | `gpu` only |
| `resources/` | `gpu`, `formats` |
| `world/` | `resources/`, the public frame types |
| `features/<x>/` | `graph/`, `resources/`, `world/`, `shaders/common/`; never another feature |
| `paths/<x>/` | the same, plus features through `RenderFeature`; never another path |
| `api/` | all of the above; only `api/` knows the list of paths |

So a path or feature is deleted by removing one folder and one registration line.

## application

```text
application/
  include/application/   Engine, Module, Game, GameContext, InputActions
  src/                      startup/  loop/  input/  lifecycle/
  project/src/              reads and validates game.json
  debug/                    overlay: include/debug/, src/panels/   (never in release builds)
  bindings/src/             transform/  render/  assetUpload/  physics/  audio/  animation/
  control/src/              commands/  queries/  schema/  undo/
  remote/src/               server/  auth/  protocol/      (never in release builds)
  services/src/             saves/  ads/{silent,crazyGames,poki}/  analytics/  purchases/
```

[Who may depend on whom](#who-may-depend-on-whom) lists what each may use; `debug` also has Dear ImGui (private).

## Programs and tools

```text
source/editor/src/
  main.cpp  shell/  viewport/  gizmos/  import/  commands/
  panels/hierarchy/  panels/assets/        other panels come from application/debug
source/editor/resources/     fonts/  icons/  themes/
source/runtime/src/main.cpp   source/runtime/web/shell.html
tools/
  shaderCompiler/src/
  assetBuilder/src/   importers/{gltf,image,audio,font,ui}/  cookers/{mesh,texture,audio,scene}/  cache/  pack/
  packager/src/       targets/{web,macos,windows,linux}/   templates/
  mcp_server/  perf/  checks/
```

`perf/` compares benchmark results. `checks/` holds layer, size, secret and naming checks. Python folders use `snake_case` because Python cannot import a hyphen.

## Tests and support

```text
tests/
  layers/       dependency and include rules, with deliberately wrong fixtures
  canary/       faults that cross modules; a module's own canaries sit in tests/<module>/
  smoke/        start, load, run 60 frames, quit
  image/        renderer pictures and their references per graphics back end
  replay/       recorded input and expected state hashes
  compat/       one old file of every format version
  fuzz/         parser entry points and saved inputs
  perf/         benchmark scenes and baselines per machine
cmake/
  settings.cmake  clang.cmake  libraries.cmake  engine.cmake
  programs.cmake  expectCrash.cmake  layerFixtures.cmake
config/
  engine.ini            settings shipped with the engine
```

## A game project

```text
myGame/
  CMakeLists.txt         project, the engine, include(cmake/game.cmake)
  cmake/game.cmake       bfrost_add_game and the game's source files
  game.json  AGENTS.md  README.md
  src/
    mainModule.cpp       the CreateGame symbol
    components/  systems/  screens/
  assetsSrc/            meshes/  textures/  sprites/  audio/  fonts/  ui/
  scenes/  scripts/  strings/  shaders/
  tests/  dist/
```

A game uses public engine headers and its own folders; the build gives it no path to a private header.

## The first game's folders

Planned for iteration 1, and grown one iteration at a time.

```text
samples/jetFighter/
  CMakeLists.txt  cmake/   built as an outside game would be
  game.json              input actions and the start scene
  src/
    mainModule.cpp       CreateGame and JetGame
    components/          the game's own data
    flight/              the 2.5D game
    testScene/           the 3D test scene
  assetsSrc/             the jet, plants and sounds, each with its licence
  scenes/
```

## Every module, and how far its design is

**Designed**: signatures exist, not that they compile. **Partial**: some interfaces. **Outline only**: behaviour or names, no signatures. What is built, and only in part, is in [what exists today](#what-exists-today).

| Module | Layer | State |
|---|---|---|
| [base](../modules/core.md#base-types-errors-ids-memory-and-diagnostics) | core | designed |
| [math](../modules/core.md#math-vectors-shapes-and-projection) | core | designed |
| [jobs](../modules/core.md#jobs-work-on-other-threads-or-inline) | core | partial |
| [reflect](../modules/core.md#reflect-type-descriptions-and-serialisers) | core | outline only |
| [formats](../modules/formats.md) | core | partial |
| [platform](../modules/platform.md) | core | designed |
| [gpu](../modules/gpu.md) | systems | designed |
| [renderer](../modules/renderer.md) | systems | designed for 2D |
| [assets](../modules/assets.md) | systems | outline only |
| [scene](../modules/world.md#scene-entities-components-and-scene-files) | systems | designed |
| [physics](../modules/world.md#physics-movement-and-collision) | systems | outline only |
| [audio](../modules/world.md#audio-sound-and-music) | systems | outline only |
| [animation](../modules/world.md#animation-sprite-clips-on-fixed-steps) | systems | outline only |
| [application](../modules/app.md) | application | designed |
| [project](../modules/app.md#project-reads-gamejson) | application | outline only |
| [bindings](../modules/app.md#bindings-joins-the-scene-to-the-systems) | application | outline only |
| [control](../modules/editor.md#control-every-outside-edit) | application | partial |
| [services](../modules/services.md) | application | partial |
| [debug](../modules/debug.md) | application | designed |

These 19 modules are the minimal engine, the part the first game needs, with four programs: `bfrostRuntime`, `assetBuilder`, `shaderCompiler` and `packager`. At first, `renderer` has only the raster path: meshes first, then sprites and text; `physics` is 2D; `animation` plays sprite clips; `control` is only a command queue; `services` holds only saves. `debug` arrives at step 7.

The rest, with undo and schemas, come later into the places named above, and have no note yet:

| Not a module note | Where it is designed |
|---|---|
| `remote` | [driving it with agents](../modules/editor.md#agents-and-mcp); later |
| `bfrostEditor` program | [editor](../modules/editor.md#the-editor); later |
| `bfrostRuntime` program | [programs and tools](#programs-and-tools); not designed further |
| `bfrost_cli`, `shaderCompiler`, `assetBuilder`, `packager` | [build system](build-system.md), [layout](#programs-and-tools); tool internals not designed |
| `procedural`, `navigation`, `network`, `ui`, `script` | [deferred](../plan/build-plan.md#deferred) until a game needs them |

## Decision: the top layer is application, with one header for all of it

- **What:** the top layer and its one module are `source/engine/application/`, not `framework`. Includes are `<module/file.h>`, without a `bfrost/` folder; namespaces stay `bfrost::`. `<engine.h>` includes every public header a game or editor needs.
- **Why:** you chose this on 2026-12-29: "framework" did not say what it held, and the long paths repeated the project name. Rejected: `framework`, and `<bfrost/module/file.h>`.
- **How:** `check.py` fails when `engine.h` misses a public header.
- **Impact:** a header name could clash with a library's; rename the folder if it does.

## Decision: code in source/, three layers

- **What:** all code we write is in `source/`, as `engine/`, `editor/`, `runtime/` and `tools/`. The engine's layers are `core/`, `systems/` and `application/`. Tests stay in `tests/` and third-party code in `vendor/`.
- **Why:** one place for code. Unreal does the same under `Engine/Source/`. Rejected: one top-level folder per product, because the code is not going to be moved out; and the layer name `foundation`, which read too much like the other two.
- **How:** the lowest module, once called `core`, is now `base`, so that the layer can be `core`.
- **Shaders:** a shader sits in the module that draws with it, under `source/engine/systems/renderer/src/` ([systems](#systems)). A game keeps its own in `shaders/`. `source/tools/shaderCompiler/` compiles both and holds none.

## Decision: depth follows change, not tidiness

- **What:** a folder exists when its files change together and apart from their neighbours.
- **Why:** you can delete or rewrite one path, feature or loader without reading the rest. Rejected: a flat `src/`, which hides what belongs together, and a folder per class, which is all clicking.
- **How:** add a subfolder at the third related file. Past about ten files, split by the thing that changes.
- **Impact:** the renderer is deep and `jobs` is nearly flat.

## Decision: public headers live apart from sources

- **What:** `include/<module>/` is public; everything in `src/` is private.
- **Why:** the compiler then enforces the public surface. Rejected: headers beside sources, because any file could include any header.
- **How:** CMake exports only the `include/` file set.
- **Impact:** a public type and its code sit in two folders.

## Decision: GLM is the one library in public headers

- **What:** public headers may include the standard library and GLM, and no other third-party header.
- **Why:** GLM is familiar, header only and matches shader style. Keeping the rest out leaves libraries replaceable and builds fast. The alternatives noted were our own types and Jolt's maths.
- **How:** `math` gives GLM types engine names. Configure fails when another library is a public dependency (designed, not built).
- **Impact:** replacing GLM would touch every module and every game.
