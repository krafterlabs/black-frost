---
date: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Folder and File Layout

> **Context**: Every folder of the engine and a game, what it holds and what it may depend on. Up: [Blackfrost](../overview.md).

## The short answer

One repository holds `engine/`, three programs and their tools. Modules share one shape; the renderer is deepest, at eight folder levels. Create a folder when its first file arrives. Nothing is built.

## The repository root

Only a file that a tool looks for at the root may sit there.

| At the root | Because |
|---|---|
| `CMakeLists.txt`, `CMakePresets.json` | CMake reads them from the source root; this is the only `CMakeLists.txt`, and every other CMake file is in `cmake/` |
| `.clang-format`, `.clang-tidy`, `.editorconfig` | tools search upwards from each source file, so the root covers all |
| `.gitignore` | one file for the whole repository |
| `README.md` | the page a reader and a Git host open first |

`CMakeUserPresets.json` may sit beside them, untracked. All else goes in folders, e.g. `tools/engine.py` and `.claude/CLAUDE.md`. A game project also keeps `game.json` and `AGENTS.md`, which engine and agents look for.

## Who may depend on whom

The table is the full rule. Every module may also use `core`.

| Module | May also depend on |
|---|---|
| `core`, `math` | standard library, GLM |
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
| `renderer` | `gpu`, `formats`, `jobs`, `math` ([not `assets`](../lld/renderer.md#decision-the-renderer-knows-data-not-assets)) |
| `ui` | the renderer's public 2D interface, `assets`, `reflect` |
| `script` | `reflect`, `scene` |
| `control` | `reflect`, `scene`, `assets` |
| `project` | `reflect`, `formats` |
| `bindings` | `scene`, `reflect`, `assets`, `renderer`, `physics`, `audio`, `animation`, `formats`, `math` |
| `remote` | `control`, `platform` |
| `services` | `platform`, `reflect`, `formats` |
| `app` | everything above except `remote` |
| `debug` | `math`, `platform`, `reflect`, `scene`, `renderer`, `control`, `app` |
| `editor`, `player`, `games` | public headers only; nothing depends on them |

Systems never depend on `scene`, except `script`, as the table allows. Only `bindings` sees both `scene` and `renderer`.

## How folders and targets link

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart TD
    programs["editor, player, samples"] --> framework["engine/framework"]
    framework --> systems["engine/systems"]
    systems --> foundation["engine/foundation"]
    tools["tools"] --> foundation
    tests["tests"] --> programs
    tests --> framework
```

| Step | What happens |
|---|---|
| Declare | `cmake/modules/<module>.cmake` calls `engine_add_module(<module> LAYER <layer> ...)` and names every source file; `cmake/modules.cmake` includes it |
| Name | the target is `engine_<module>`; others name it `engine::<module>` |
| Allow | `cmake/moduleRules.cmake` lists what each module may use; a missing row or an upward layer stops the configure |
| Link | each `DEPENDS` entry is linked, which also gives its `include/` folder |
| Include | `#include <engine/<module>/File.h>` for a public header; `src/` is visible only inside the module |

The code is in [build system](../build/build-system.md#cmakeenginemodulecmake) and the include forms in [files and modules](../../../.claude/rules/engine/files-and-modules.md#includes-and-dependencies).

## Top level

```text
engineRepo/
  README.md              what this is and how to start
  CMakeLists.txt         the only one: project and includes of cmake/
  CMakePresets.json      platform and build-kind pairs
  .clang-format          .clang-tidy  .editorconfig  .gitignore
  .claude/               CLAUDE.md and rules/
  .cursor/               rules/
  cmake/                 every target, build functions, flags, pins
  engine/                the library: foundation, systems, framework
  editor/                editor program
  player/                game program
  assets/                brand files: splash pieces in splash/, app icons in appIcons/
  tools/                 engine.py (the one command), host programs and Python
  tests/                 tests that cross modules
  samples/minimal/       smallest game, built as an outsider would
  thirdParty/           not used: libraries unpack into the shared cache; ignored by Git
  docs/                  decisions and format descriptions
  build/                 all output; safe to delete; not in Git
```

| Folder | May depend on |
|---|---|
| `engine/` | pinned libraries; never `editor`, `player`, `tools`, `tests` or a game |
| `editor/`, `player/`, `samples/` | public headers of `engine` |
| `tools/` | `foundation` modules and tool-only libraries; never `systems` or `framework` |
| `tests/` | anything public |
| `cmake/` | CMake only |

## Every module has one shape

```text
engine/<layer>/<module>/       no CMake file: its targets are in cmake/modules/<module>.cmake
  README.md              job, public types, threading rule
  include/engine/<module>/   public headers, with Limits.h for the module's maximums
  src/                   .cpp files and private .h files
  tests/                 unit tests and fixtures/
  bench/                 microbenchmarks, only for measured hot code
```

| Folder in a module | May use |
|---|---|
| `include/` | the standard library, GLM, public headers of `DEPENDS` |
| `src/` | the above, plus `PRIVATE_DEPENDS` libraries |
| `tests/`, `bench/` | the module's public headers; private ones only when declared |

Public headers include no third-party header but GLM, keeping libraries replaceable and builds fast.

## foundation

```text
foundation/
  core/include/engine/core/
    base/          Types, Assert, BuildConfig, Id, Handle and Ticket
    error/         Error, Result, Macros
    memory/        Arena, Pool, TrackedResource
    containers/    FixedVector, RingBuffer, SlotMap
    diagnostics/   Log, Metrics, Profile, ConsoleVariables
    events/        EventQueue
    time/          Ticks, ClockInterface
    random/        seeded generator
  math/include/engine/math/
    types/  geometry/  projection/  simd/
  jobs/src/        Scheduler, Workers, JobGroup; inline/ for zero workers
  reflect/         typeRegistry/  json/  binary/
  formats/include/engine/formats/
    ids/  pack/  manifest/  mesh/  texture/  audio/  scene/  save/
  platform/
    include/engine/platform/    Platform, Types, Limits
    src/
      sdl/         window and input on Mac and web; files on Mac
      web/         fetch, browser storage, frame callback
      headless/    no window, for tests and servers
      os/macos/  os/windows/  os/linux/    only what SDL lacks
```

| Folder | Holds | May use |
|---|---|---|
| `core/base` | fixed-width types, assert, `Id<Tag>` | standard library |
| `core/error`, `core/memory` | `Result`, allocators with counters | `base` |
| `core/containers` | containers with fixed or counted storage | `base`, `memory` |
| `core/diagnostics` | log, counters, scopes, variables | the folders above |
| `core/events`, `time`, `random` | queues, tick maths, generator | `base`, `containers` |
| `math` | vectors, shapes, batch functions | `core`, GLM |
| `jobs` | work queues and workers | `core`, `math` |
| `reflect` | type descriptions and serialisers | `core`, `math`, yyjson (private) |
| `formats` | file layouts and pure readers over bytes; no input or output | `core`, `math`, zstd (private) |
| `platform` | everything that asks the operating system | `core`, `math`, SDL3 (private) |

Only `platform` reads the compiler's platform macros. It exposes `enum class OperatingSystem` and the constant `OPERATING_SYSTEM`, which other modules use.

## systems

```text
systems/
  gpu/
    include/engine/gpu/   Device, Buffer, Texture, Pipeline, CommandList, Limits, Handles
    src/webGpu/           the only WebGPU includes: Device, Upload, PipelineCache
    src/null/             records calls and draws nothing, for tests
  renderer/
    include/engine/renderer/  Renderer, RenderFrame, View, Handles, RenderPath, RenderFeature, Settings
    null/             the ENGINE_RENDERER=null build: records, draws nothing
    src/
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
    hotReload/     development kinds only
  scene/
    include/engine/scene/   World, EntityId, components/
    src/world/  src/hierarchy/  src/serialise/  src/migrate/
  physics/src/        world2d/  world3d/  queries/  debugDraw/
  procedural/src/     terrain/  vegetation/
  audio/  animation/  navigation/  network/  ui/  script/    (when a game needs one)
```

The deepest file is `engine/systems/renderer/src/paths/raster/passes/shadow/ShadowPass.cpp`.

[Who may depend on whom](#who-may-depend-on-whom) lists the modules each may use. Private libraries:

| Module | Private libraries |
|---|---|
| `gpu` | Dawn or the browser |
| `assets` | Basis transcoder, meshoptimizer |
| `scene` | none ([own storage](../lld/scene.md#decision-our-own-small-component-storage)) |
| `physics` | Box2D (a default you have not confirmed), Jolt once 3D physics arrives |
| `audio` | miniaudio, stb_vorbis |

`app` tells `assets` which compressed texture formats the device supports, so `assets` never asks `gpu`.

[Dawn, SDL3 and the shader tools](../build/libraries.md) say how the pinned libraries arrive.

`moduleRules.cmake` is the one table that counts; these tables explain it.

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

## framework

```text
framework/
  app/include/engine/app/   Engine, Module, Game, GameContext, InputActions
  app/src/                  startup/  loop/  input/  lifecycle/
  project/src/              reads and validates game.json
  debug/                    overlay: include/engine/debug/, src/panels/   (never in shipping)
  bindings/src/             transform/  render/  assetUpload/  physics/  audio/  animation/
  control/src/              commands/  queries/  schema/  undo/
  remote/src/               server/  auth/  protocol/      (never in shipping)
  services/src/             saves/  ads/{silent,crazyGames,poki}/  analytics/  purchases/
```

[Who may depend on whom](#who-may-depend-on-whom) lists what each may use; `debug` also has Dear ImGui (private).

## Programs and tools

```text
editor/src/
  main.cpp  shell/  viewport/  gizmos/  import/  commands/
  panels/hierarchy/  panels/assets/        other panels come from framework/debug
editor/resources/     fonts/  icons/  themes/
player/src/main.cpp   player/web/shell.html
tools/
  build/engine_cli/   the Python behind engine.py
  build/engine_cli/commands/    one file per command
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
  canary/       faults that cross modules; a module's own canaries sit in its tests/
  smoke/        start, load, run 60 frames, quit
  image/        renderer pictures and their references per graphics back end
  replay/       recorded input and expected state hashes
  compat/       one old file of every format version
  fuzz/         parser entry points and saved inputs
  perf/         benchmark scenes and baselines per machine
cmake/
  configurations.cmake  warnings.cmake  moduleRules.cmake  engineModule.cmake
  engineTest.cmake     engineShaders.cmake  engineGame.cmake  libraries.cmake
  libraries.json        expectCrash.cmake    platforms/{web,macos,windows,linux}.cmake
  modules.cmake         one include line per module, in dependency order
  modules/              <module>.cmake: that module's target, sources, tests and benches
  programs/             one .cmake per program and host tool
  tests.cmake           targets for the tests that cross modules
  layerFixtures/        deliberately wrong declarations: upward.cmake, unlisted.cmake
docs/  decisions/  formats/
```

## A game project

```text
myGame/
  CMakeLists.txt         project, the engine, include(cmake/game.cmake)
  cmake/game.cmake       engine_add_game and the game's source files
  game.json  AGENTS.md  README.md
  src/
    MainModule.cpp       the CreateGame symbol
    components/  systems/  screens/
  assetsSrc/            meshes/  textures/  sprites/  audio/  fonts/  ui/
  scenes/  scripts/  strings/  shaders/
  tests/  dist/
```

A game uses public engine headers and its own folders; the build gives it no path to a private header.

## What exists first

The first 2.5D game needs these, and nothing else:

| Layer | Modules |
|---|---|
| foundation | `core`, `math`, `jobs`, `reflect`, `formats`, `platform` |
| systems | `gpu`, `renderer` (raster path, `sprite`, `text`), `assets`, `scene`, `physics` (2D), `audio`, `animation` (sprite clips) |
| framework | `app`, `project`, `bindings`, `control` (a command queue only), `services` (saves only) |
| programs and tools | `player`, `assetBuilder`, `shaderCompiler`, `packager` |

`framework/debug` arrives at step 7. `editor`, `remote`, undo, schemas and every "when a game needs one" module come later, into places named above.

## Decision: depth follows change, not tidiness

- **What:** a folder exists when its files change together and apart from their neighbours.
- **Why:** you can delete or rewrite one path, feature or loader without reading the rest. Rejected: a flat `src/`, which hides what belongs together, and a folder per class, which is all clicking.
- **How:** add a subfolder at the third related file. Past about ten files, split by the thing that changes.
- **Impact:** the renderer is deep and `jobs` is nearly flat.

## Decision: public headers live apart from sources

- **What:** `include/engine/<module>/` is public; everything in `src/` is private.
- **Why:** the compiler then enforces the public surface. Rejected: headers beside sources, because any file could include any header.
- **How:** CMake exports only the `include/` file set.
- **Impact:** a public type and its code sit in two folders.

## Key takeaways

- One module shape; paths and features never include each other.
