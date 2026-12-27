---
date: 2026-12-27
tags: [type/research, topic/game-engine, topic/architecture]
status: active
part_of: ../architecture.md
---

# Architecture: Assets and content tools

> **Context**: Part 2 of 3 of the detail behind the [high-level design](hld.md).

## Assets and content tools

None of this is built. The trial generates all its content in code.

### Asset manager

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    Src[assetsSrc: blend, glb, png, wav, lua] --> B[asset builder]
    B --> C[(cache by content hash)]
    C --> P[packages and manifest]
    P --> L[runtime loader]
    L --> H[handle, placeholder until loaded]
```

| Part | Decision | Why |
|---|---|---|
| Identity | a stable ID in a small `.meta` file beside each source | renaming or moving does not break scenes |
| Rebuild | hash of source, settings and builder version | only changed files are rebuilt |
| Runtime format | our own binary mesh and scene, KTX2 textures, Ogg audio | loads without parsing; no source libraries in the game |
| Loading | asynchronous, returns a handle at once | the browser cannot block on a download |
| Packages | a small start package, then one per level or cell | first screen appears early |
| Lifetime | reference counts per cell, with a memory budget | a browser tab has limited memory |
| Errors | log the name, show a magenta placeholder | a missing file never stops the game |
| Development | watch the folder and reload changed assets (native first) | fast iteration |

### glTF

[glTF 2.0](https://www.khronos.org/gltf/) is the only 3D input: an open format made for real-time use, with PBR (physically based rendering) materials. FBX is closed and OBJ has no animation. [Assimp](https://github.com/assimp/assimp) reads many formats but adds size and differences between them.

The builder reads `.glb`, checks it with the [Khronos validator](https://github.com/KhronosGroup/glTF-Validator), optimises meshes, encodes textures and writes our format. `KHR_texture_basisu`, `EXT_meshopt_compression` and `KHR_lights_punctual` are the extensions to support first.

### Blender

Blender is the model and level editor. Its [glTF exporter](https://docs.blender.org/manual/en/latest/addons/scene_gltf2.html) ([source](https://github.com/KhronosGroup/glTF-Blender-IO)) carries meshes, materials, cameras, lights, custom properties and animation.

| Watch for | Effect |
|---|---|
| Only the Principled or unlit material exports | bake procedural node materials to textures |
| Area and world lights are dropped | use point, spot and sun |
| Curves and other non-mesh objects are lost | convert to mesh first |
| Quads become triangles; seams and flat shading add vertices | check vertex counts |
| Only object, bone and shape-key animation | physics and material animation do not come across |

- Put gameplay data in **custom properties** (exported as `extras`): `entity=door`, `collider=box`.
- Name collision meshes with a suffix such as `_col`.
- Export without a window so agents and CI (continuous integration) can do it: `blender -b level.blend -P tools/export_gltf.py` (script not written).

### Lighter tools

| Tool | Use it for | Licence | Note |
|---|---|---|---|
| [Blockbench](https://www.blockbench.net/) | low-poly models, simple animation; runs in a browser | GPL-3.0 | [exports glTF](https://github.com/JannisX11/blockbench/blob/master/js/formats/standards/gltf.js); round trip not tried |
| [Material Maker](https://github.com/RodZill4/material-maker) | procedural PBR textures | MIT | exports image maps |
| [Pixelorama](https://github.com/Orama-Interactive/Pixelorama) | sprites for 2.5D | MIT | |
| [LDtk](https://github.com/deepnight/ldtk) or [Tiled](https://github.com/mapeditor/tiled) | tile levels | MIT; Tiled has its own terms | JSON output; LDtk's last release is 2024 |

The GPL on Blockbench covers the tool. It is not linked into your game.

One `.glb` names many meshes and textures, so each gets a stable sub-asset ID. The KTX2 transcoder is the one source library a game carries; count its size. Scenes stay JSON inside packages for now.

Start with Blender alone. Add Blockbench if Blender feels too heavy for simple props. None of these was installed or tried here.

### World streaming

The world is a grid of cells: load ahead, unload behind, save only what changed.

## Scenes, editor and agents

### A scene is versioned JSON

One example of the shape:

```json
{
  "format": "scene",
  "version": 1,
  "entities": [
    {
      "id": "8f2c41d09a7b4e55b1c3d2e4f5a60718",
      "name": "door",
      "components": {
        "transform": { "position": [0, 0, 4] },
        "sprite": { "image": "a91b7c3e5d204f8e9a1b2c3d4e5f6071", "layer": 2 }
      }
    }
  ]
}
```

Entity IDs are random 128-bit values. The full rules are in [scene files](../lld/scene.md#scene-files). Keys and entities have one fixed order, so two agents' edits merge. Asset IDs never change either. A registry maps each component name to the function that builds it. Loading reads the file, builds the components, loads assets in the background, then switches scene.

### Editor

[Editor design](../subsystems/editor-design.md) holds library, layout, panels, play mode and undo. Every edit is a command; the editor is a separate target, not shipped.

**Player interface** (menus, health bar) is a different thing. Start with a few textured quads and a bitmap or signed-distance font. Consider [RmlUi](https://github.com/mikke89/RmlUi), which lays out HTML-like files, when menus grow. Do not ship ImGui as the game's interface.

### Driving it with agents

`engine.py` is the main agent interface and comes first. State tests run without graphics (CI machines may have none); screenshots may need a software graphics driver.

An agent needs text scenes with a published schema, stable IDs, seeded generation, errors with file and line, a windowless run, screenshots, state dumps and input replay.

Every editor action is a command in `framework/control`, so agents never need the editor. The MCP (Model Context Protocol) server is an adapter on top.

A browser page cannot accept connections, so a web game connects out to the server. The server listens on the local address only, wants a token for each run, checks the request origin and starts read-only. `app` does not depend on `remote`; the player or editor `main` attaches it. `engine.py package` fails if a shipping binary contains it.

Agent play in release is an option, `engine_add_game(... REMOTE_IN_SHIPPING)`, with a compiled-in allow-list. It is designed, and not built until a game needs it.

## Code rules

Full rules: [C++ coding rules](../rules/cpp-rules.md), whose names replace any here.

- **What:** the rules every change follows, yours or an agent's.
- **Why:** you want one structure that stays readable as the engine grows.
- **How:** build and tests check what they can; review the rest.
- **Impact:** slower first drafts; a rule with no check can drift (see [enforcement](#how-each-rule-is-enforced)).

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
| Singleton | the log only | renderer, assets, scene | no log yet |

### Naming and files

Names follow [C++ coding rules](../rules/cpp-rules.md) and the [engine rules](../../../.claude/rules/engine/engine.md): C++ and shader files `PascalCase`, folders `camelCase`. Headers start with `#pragma once`; include what you use; comments say why.

### Memory

Ownership is the [ownership table](hld.md#who-owns-what): no `new` or `delete`. Reuse containers in warm per-frame loops; pass large data by `const&`, or move it when the receiver keeps it ([variables and memory](../subsystems/memory-and-limits.md#copy-or-move)). Add a custom allocator only after a profile shows the need.

### Errors

| Kind | Rule |
|---|---|
| A mistake in our code | `assert`; fix the code |
| Bad input, file or setting | return a `Result` with file and line; never `assert` |
| A missing asset | log it, show a placeholder, continue |
| Graphics unavailable | tell the player, stop |
| Graphics device lost | save, then reload |

No C++ exceptions in engine code: check JSON types before reading, so a bad file returns a `Result`. A library needing exceptions gets them in its own target (on the web the link needs the flag too). Never ignore a returned error. Third-party types stay inside their wrapper, except GLM, the maths type everywhere.

### How each rule is enforced

| Rule | Enforced by | State |
|---|---|---|
| Layer direction and no cycles | `engine_add_module` at configure time | not built |
| Declared includes | `tests/layers`, which also scans `#include <engine/...>` lines | not built |
| No compiler warnings | warnings as errors | in place for Mac and web |
| 500 lines a file, 80 a function | the limits test, approximate for functions | in place |
| Memory and undefined behaviour | `sanitize` preset, assertions on | preset exists, assertions are off |
| Format and naming | `.clang-format`, `clang-tidy` | file written, neither tool run |
| Principles, patterns, comments | review | by hand |
| All tests on four platforms | continuous integration | none; the repository has no remote |

### Before you finish a change

1. The change is inside one module, or the dependency table allows it.
2. Engine code holds nothing that only one game needs.
3. The tests and the sanitiser run pass.
4. A new design choice has a `## Decision:` section in the note that owns it.

### Speed, sameness and lost graphics

- **SIMD (single instruction, multiple data):** plain loops first. Hand-written SIMD only after a profile, with a plain twin and an equality test.
- **Same results everywhere:** `-ffp-contract=off` is not enough. The simulation uses the same maths functions on every platform, and a test compares a whole-state hash.
- **Lost graphics device:** save when the page hides, and reload for game one.

## Visual features

| Feature | Method | State |
|---|---|---|
| PBR shading | metallic-roughness, one sun | built, no image lighting or textures |
| Terrain | ridged fractal noise | built, no levels of detail |
| Trees | generated cones, instanced | built, no grass or cut-out leaves |
| Shadows | one shadow map, soft edges | built, no cascades |
| Particles | simulated on the graphics processor | built |
| Bloom, colour grading, fog, sunset sky | post-processing and shader | built |
| Ray and path tracing | compute shader over terrain and spheres | built, limited scene |
| Subsurface light, screen space and planar reflections | shader passes | not built |
| Ocean | wave spectrum and inverse Fourier transform | not built |
| Volumetric clouds and vapour | ray marching at low resolution | not built |
| City | road graph, lots, building rules | not built |

Everything costly needs a low, medium, high and off setting.

## Decision: three layers, one target per module

- **What:** `foundation`, `systems` and `framework`, with a [dependency table](layout.md#who-may-depend-on-whom).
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

## Decision: commands and type descriptions sit below the editor

- **What:** `foundation/reflect` describes types, and `framework/control` runs commands.
- **Why:** scenes, inspector, undo, scripting and agents all need both. Rejected: commands inside the editor, because agents would have to link it.
- **How:** the editor, command line and agent server are clients.
- **Impact:** both must exist before scenes or the editor.

## Decision: games are separate projects

- **What:** the engine keeps only `samples/minimal`.
- **Why:** you decided that this is only an engine. Rejected: a `games/` folder, and run-time plugins, which C++ and the web do badly.
- **How:** `engine_add_game` links a game into the player and builds its editor.
- **Impact:** you keep a public API (application programming interface) and tag its versions in Git.

## Decision: values first, one owner, handles between modules

- **What:** hold values by default. `unique_ptr` owns, raw pointers never own, and `shared_ptr` is [banned in engine and game code](../subsystems/memory-and-limits.md#decision-no-shared-ownership-in-the-engine).
- **Why:** lifetimes stay readable, and assets can reload. Rejected: `shared_ptr` everywhere, because it hides who frees.
- **How:** follow the [ownership table](hld.md#who-owns-what) and run the sanitisers.
- **Impact:** each handle use costs a lookup.

## Decision: patterns only where they earn their place

- **What:** each pattern has a [named place](#patterns-where-each-applies-and-where-it-must-not).
- **Why:** you want the design visible without extra layers. Rejected: singletons for the renderer or assets, because tests cannot replace them.
- **How:** pass dependencies into constructors.
- **Impact:** more small types, and easier tests.
