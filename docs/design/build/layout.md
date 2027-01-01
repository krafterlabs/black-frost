---
title: "Layout: every folder and what it may depend on"
description: "Every folder of the engine and of a game, what it holds, and which module may use which."
updatedAt: 2027-01-01
---

# Layout: every folder and what it may depend on

> **Context**: Every folder of the engine and of a game, what it holds, and which module may use which. Up: [start here](../start-here.md).

## The short answer

One repository holds the engine, three programs and their tools. Every module has the same folder shape, so once you know one you know all. The renderer is the deepest, at eight folder levels; inside it, render paths never include each other, and neither do features. Create a folder when its first file arrives. This note shows the whole design; [what exists today](#what-exists-today) is much smaller.

## What exists today

A module keeps public headers in `include/<module>/` and the rest in `src/`; the tree leaves that split out.

```text
source/engine/core/base/          types  assert  log  config  engineSettings
source/engine/core/math/          types  transform
source/engine/core/platform/      window  input  mainLoop  process  childProcess  programFolder
  desktop/  web/                  mainLoop
source/engine/systems/renderer/   renderer (headers only)
source/engine/systems/world/      world
source/engine/systems/audio/      audio (headers only)
source/engine/systems/assets/     assetPack
source/engine/application/        engine.h  application  game  inputActions  hud  modelLibrary  commands  editorWindow
                                  debugReport  runTrace
source/adapters/raylib/           window  raylibLog  renderer  geometry  audio  inflate
  desktop/  web/                  pacing
source/editor/                    run  editorWindow  outline  settings  panelPlaces  textSearch  imgui/  panels/  shell/  hub/  assets/
source/runtime/                   run  runSettings  splash
source/shaders/                   mesh.hlsl  common/
source/tooling/                   bfrostTool: assets  package  cli
games/jetFighter/                 built by bfrostTool, not by this repository's build
  assetsSrc/                      jet.glb  Rajdhani-SemiBold.ttf  Rajdhani-OFL.txt
  shaders/                        surface  sky  common/
  src/                            jetFighter  bindings  mainModule
    flight/                       flight  terrain
    game/                         the game loop: menu, play, fly
    combat/  race/                sortie rules; gates and ghost
    view/                         what the player sees and hears
  tests/
samples/minimal/src/              main (not built)
samples/newGame/                  the template bfrostTool new copies
tests/                            application/ assets/ base/ editor/ math/ raylib/ runtime/
                                  world/ tooling/
  tooling/                        Python tests of tools/, and assets/ package/ for bfrostTool
cmake/                            settings  clang  libraries  modules  engine  shaders  tests
                                  version  embedShader  expectCrash  install
  game/                           CMakeLists.txt  tool: every CMake file for a game
tools/                            project  machine  builder  checker  rules  architecture  drawing
                                  lint.sh
config/                           engine.ini  editor.ini
```

Every other folder below is planned. Not built: `source/adapters/openGl/` ([files](../modules/own-renderer.md#files)). The engine's shaders are in `source/shaders/`, not in the module as [decision 79](#decision-code-in-source-three-layers) says.

## The repository root

Only a file that a tool looks for at the root may sit there.

| At the root | Because |
|---|---|
| `CMakeLists.txt`, `CMakePresets.json` | CMake reads them from the source root; this is the engine's only `CMakeLists.txt`; the game build's is `cmake/game/CMakeLists.txt` |
| `bfrost`, `Makefile` | what you run |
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
| `assets` | `formats`, `jobs`, `platform`, `math` |
| `world` | `reflect`, `assets`, `math` |
| `physics` | `jobs`, `math` |
| `audio` | `jobs`, `math`, `assets`, `platform` |
| `animation` | `jobs`, `math`, `assets` |
| `navigation` (judgement) | `jobs`, `math` |
| `network` (judgement) | `jobs`, `platform` |
| `procedural` | `math`, `formats`, `jobs` |
| `renderer` | `gpu`, `formats`, `jobs`, `math` ([not `assets`](../modules/renderer.md#decision-the-renderer-knows-data-not-assets)) |
| `ui` | the renderer's public 2D interface, `assets`, `reflect` |
| `script` | `reflect`, `world` |
| `control` | `reflect`, `world`, `assets` |
| `project` | `reflect`, `formats` |
| `bindings` | `world`, `reflect`, `assets`, `renderer`, `physics`, `audio`, `animation`, `formats`, `math` |
| `remote` | `control`, `platform` |
| `services` | `platform`, `reflect`, `formats` |
| `application` | everything above except `remote` |
| `debug` | `math`, `platform`, `reflect`, `world`, `renderer`, `control`, `application` |
| `bfrostEditor`, `bfrostRuntime`, `games` | public headers only; nothing depends on them |

Systems never depend on `world`, except `script`, as the table allows. Only `bindings` sees both `world` and `renderer`.

`cmake/engine.cmake` lists modules in this order as they are built and a module can use only the ones before it:

```text
base math jobs reflect formats platform
physics gpu renderer assets audio animation scene
bindings control project services application debug
```

So the configure stops `renderer` from using `assets` or `world`, `physics` from using `renderer`, and `application` from using `debug`. It does not stop every pair the table leaves out, such as `world` using `renderer`; review does.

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
  CMakeLists.txt         the engine's only one: project and includes of cmake/
  CMakePresets.json      platform and build-kind pairs
  .clang-format          .clang-tidy  .editorconfig  .gitignore
  .claude/               rules/ and skills/
  .github/               workflow, code owners, issue template
  .devcontainer/         the Linux dev container for Codespaces
  bfrost  Makefile       the commands
  tools/                 setup, build and check scripts
  .githooks/             the pre-commit and pre-push hooks
  cmake/                 every target, build functions, flags, pins
  source/
    engine/              the library; depends on none of the three folders below
      core/              base  math  jobs  reflect  formats  platform
      systems/           renderer  assets  world  physics  audio  animation
      application/       (itself a module)  project  bindings  control  services  debug
    adapters/            code over one library: raylib/  openGl/
    editor/              editor program: src/  resources/
    runtime/             game program: src/  web/
    tooling/             bfrostTool: assets/  package/  cli/
  tests/                 every test, one folder per module
  vendor/                libraries as shallow git submodules
  samples/minimal/       smallest game, built as an outsider would
  games/jetFighter/      the first game: Rime Run, a jet game
  docs/                  design notes, decisions and the brand kit (design/assets/)
  bin/  bin-int/  build/ all output; safe to delete; not in Git
```

| Folder | May depend on |
|---|---|
| `source/adapters/<library>/` | that library and public headers of `engine`; only CMake chooses it; no code outside it names it |
| `source/engine/` | pinned libraries; never `source/adapters`, `source/editor`, `source/runtime`, `source/tooling`, `tests` or a game |
| `source/editor/`, `source/runtime/`, `samples/`, `games/` | public headers of `engine` |
| `source/tooling/` | public headers of the installed engine package |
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
      web/         fetch, browser storage, frame callback
      headless/    no window, for tests and servers
      os/macos/  os/windows/  os/linux/    only what GLFW lacks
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
| `platform` | everything that asks the operating system; window and input come from an adapter | `base`, `math` |

Only `platform` reads the compiler's platform macros. It exposes `enum class OperatingSystem` and the constant `OPERATING_SYSTEM`, which other modules use.

## systems

```text
systems/
  renderer/
    include/renderer/  Renderer, RenderFrame, View, Handles, RenderPath, RenderFeature, Settings
    include/renderer/device/   Device and its resources (own-renderer)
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
    hotReload/     debug builds only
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
| `assets` | Basis transcoder, meshoptimizer |
| `world` | none ([own storage](../modules/world.md#decision-our-own-small-component-storage)) |
| `physics` | Box2D (a default you have not confirmed), Jolt once 3D physics arrives |
| `audio` | miniaudio, stb_vorbis |

`application` tells `assets` which compressed texture formats the device supports, so `assets` never asks `gpu`.

The WebGPU `gpu` module and the SDL3 window are superseded by [own renderer](../modules/own-renderer.md); GLFW and OpenGL live in `source/adapters/openGl/`. The `gpu` rows in the tables here describe that older design. [Pinned versions](../research/stack.md#pinned-versions) say how libraries arrive.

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
  run  editorWindow  outline  settings     built
  panelPlaces  textSearch                  built
  imgui/  panels/  shell/                  built
  import/                                  designed (viewport and gizmos are in panels/)
source/editor/assets/        the icon font and its licence
source/runtime/src/          run  runSettings  splash
source/tooling/
  assets/  package/  cli/       built: see game tooling
tools/
  shaderCompiler/src/           not built
  mcp_server/  perf/  checks/   not built
```

`source/tooling/` replaces the designed `assetBuilder` and `packager` ([game tooling](../modules/game-tooling.md)). `perf/` compares benchmark results. `checks/` holds layer, size, secret and naming checks. Python folders use `snake_case` because Python cannot import a hyphen.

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
  tooling/      tests of tools/ (Python) and of source/tooling/ (C++, in assets/ and package/)
cmake/
  settings.cmake  compiler/clang.cmake  libraries.cmake  modules.cmake  engine.cmake
  shaders.cmake  tests.cmake  scripts/
  install.cmake         the engine's package
  game/                 building and packaging games, apart from the engine's files
config/
  engine.ini            settings shipped with the engine
```

## A game project

A game holds no engine file and no build file: see [game tooling](../modules/game-tooling.md#a-game-project). A game uses public engine headers and its own folders; the build gives it no path to a private header.

## The first game's folders

`games/<name>/` holds one game; `samples/` holds only the smallest programs that show how to use the engine. A folder exists when its first file arrives: the lines marked not built are still to come.

```text
games/jetFighter/
  game.json              name and engine version
  src/
    mainModule.cpp       creates the game and wires its parts
    bindings             keys and buttons to flight controls
    flight/              flight and terrain: the rules, no window needed
    view/                camera, HUD, models and trail
  shaders/               the game's look: surface and sky
  shell.html             the web page; not used yet
  tests/                 game rule and view tests
  models/                model scripts, their converter and the master .glb files
  assetsSrc/             the packed models and the font with its licence
  scenes/                (not built)
```

What goes in, and what comes out with `bfrostTool package`:

| Source | Turned into | State |
|---|---|---|
| `src/`, `shaders/` | the program in `dist/RimeRun.app/Contents/MacOS/` | built for Mac |
| `config/engine.ini` | over the engine's values, in `Contents/Resources/config/engine.ini` | built for Mac |
| `assetsSrc/` | `Contents/Resources/assets.pack` | `.glb` and `.obj` meshes; other files as they are |
| `scenes/` | loaded at start | not built |

The web game is not built. Nothing under a game's `build/` or `dist/` is committed.

## Decision: games live in games/ until they have their own repository

Supersedes: [games are separate projects](../../architecture.md#decision-games-are-separate-projects), for where the first game lives.

- **What:** a game is a folder in `games/`; `samples/` keeps only minimal examples. Each game builds into its own output folder.
- **Why:** you asked on 2026-12-29 for a name that says it is the game, not a sample. Rejected for now: a repository per game, which needs the engine to be used from outside first (step 7).
- **How:** `cmake/programs.cmake` sets the output folder and copies the settings into it.
- **Impact:** a game may still use only public engine headers, so it can move out later.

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
| `bfrostEditor` program | [editor](../modules/editor.md#the-editor); the first slice is built |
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
- **Why:** one place for code. Rejected: one top-level folder per product, because the code is not going to be moved out; and the layer name `foundation`, which read too much like the other two.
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

## Decision: private headers stay in src/ beside their .cpp files

- **What:** a header goes in `include/` only when code outside its folder needs it. A header that only its folder and that folder's tests share stays in `src/`, next to the `.cpp` files.
- **Why:** you chose this on 2026-12-30: what is in `include/` is then exactly the public surface. Rejected: moving private headers to `include/`, which makes them public; a third `private/` folder, which `src/` already is.
- **How:** CMake exports only `include/`. A test that needs a private header gets its folder's `src/` on its include path.
- **Impact:** `src/` holds both `.h` and `.cpp` files.

## Decision: GLM is the one library in public headers

- **What:** public headers may include the standard library and GLM, and no other third-party header.
- **Why:** GLM is familiar, header only and matches shader style. Keeping the rest out leaves libraries replaceable and builds fast. The alternatives noted were our own types and Jolt's maths.
- **How:** `math` gives GLM types engine names. Configure fails when another library is a public dependency (designed, not built).
- **Impact:** replacing GLM would touch every module and every game.

## Decision: code over a library lives in source/adapters/

- **What:** all raylib code is in `source/adapters/raylib/`, namespace `bfrost::raylib`, one CMake library. `engine/` holds interfaces and logic and never includes raylib or an adapter. Only `runtime/` knows both. Supersedes the folder part of [raylib under platform for now](../modules/app.md#decision-raylib-under-platform-for-now).
- **Why:** you chose this and the name on 2026-12-30: the library was used from four modules. Rejected: `backend`, which will mean a server later; `drivers`, which is unclear; `thirdparty`, because the folder holds our code and `vendor/` holds theirs.
- **How:** the adapter's `adapters/raylib.h` gives `CreateWindow`, `CreateRenderer`, `CreateAudio` and `Inflate`; the runtime calls them and hands `Inflate` to `AssetPack`. The interfaces have no `Create`. `cmake/engine.cmake` declares the library and links raylib to it alone. Main loops use no raylib and stay in `platform`.
- **Impact:** another library is another folder beside it. A module with only interfaces, `renderer` and `audio`, is a header-only target.

## Decision: the runtime and games call only the engine, and CMake chooses the adapter

- **What:** nothing outside `source/adapters/` and the adapter's tests includes an adapter or library header or names `bfrost::raylib`. The engine declares `Window::Create`, `Renderer::Create`, `Audio::Create` and `assets::Inflate`; the adapter defines them. Replaces the **How** of [code over a library lives in source/adapters/](#decision-code-over-a-library-lives-in-sourceadapters); the folder stays.
- **Why:** you asked on 2026-12-30 why the runtime talked to raylib: it should only talk to the engine. Rejected: factory functions the runtime calls on the adapter; a factory registered at start-up, which is one more global.
- **How:** `cmake/engine.cmake` links the adapter to the program, so choosing another adapter is one line there. `assets` links it too, for `Inflate`. `tools/rules.py` refuses the include and the name elsewhere.
- **Impact:** one adapter in a program. An engine module that declares a factory links only together with an adapter. `AssetPack` no longer takes a decompress function.

