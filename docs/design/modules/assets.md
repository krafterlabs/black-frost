---
title: "assets: load, share and release data"
description: "How data is made in Blender, built, loaded, shared, reloaded and released."
updatedAt: 2026-12-31
---

# assets: load, share and release data

> **Context**: How data is made in Blender, built, loaded, shared, reloaded and released. Up: [start here](../start-here.md).

## The short answer

Ask for an asset and you get a handle at once; the data follows later. This note is an outline: the behaviour is written down, most signatures are not.

1. The file is read in the background.
2. A job decodes it.
3. `Pump`, called on the main thread, makes it visible to the game.

Asking twice returns the same handle. The renderer never sees an asset handle.

Built today, and much smaller than this: `assets::AssetPack` reads `assets.pack`, and `bfrostTool` turns `.glb`, or `.obj` with its `.mtl` colours, into meshes and packs other files as they are.

## Module contract

| Item | Design |
|---|---|
| Responsibility | load, share and release asset data within a memory budget |
| Libraries | Basis transcoder, meshoptimizer (private) |
| Main types and ownership | `AssetManager` owns data in main memory; others hold `Handle<T>`; an `AssetScope` per level or cell holds references |
| Lifecycle | states below; its destructor cancels and waits for its job group |
| Errors | a failed asset keeps its handle and shows a placeholder; past `MAX_ASSETS` is a content error |
| Threading | reads in the background, decodes on a job, `Pump` on the main thread |
| Tests | broken pack files return errors; a load loop returns counters to their start |
| Built at | [step 5](../plan/build-plan.md#steps-2-to-11) |

## Public headers

The only declared members:

```cpp
template <class T> Handle<T> Request(AssetId);   // AssetManager: returns at once
void Pump();                                     // finished loads become visible
```

## Built today

`assets/assetPack.h` has `AssetPack` and `MeshData`. Decompression is `assets::Inflate`, declared here and defined by the adapter ([decision 116](../build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter)). The runtime loads `assets.pack` at start; a game asks it for an entry by name. A missing or damaged entry is logged and comes back empty. Ids, background loading and hot reload below are designed, not built.

## Assets at run time

- `Request` returns a handle at once, and asking twice returns the same one.
- A dependency, such as a material's textures, is requested first.
- `AssetScope` counts references; releasing the scope releases them together.
- Over budget, the least recently used unreferenced asset goes first.
- A failed asset keeps its handle and shows a placeholder.

## Asset import

The formats and pipeline are in [assets](formats.md). Rules for import: each source gets a `.meta` file with its id and settings on first build; importing never changes the source; an unsupported or oversized file fails the build with its name; the editor's import is the same builder run as a command.

## Hot reload

| Kind | What reloads | Where |
|---|---|---|
| Textures, sounds, strings, scenes | changed source is rebuilt, the handle keeps its value | native debug builds, step 5 onward for textures |
| Shaders | rebuild the shader, rebuild pipelines, keep the old one if it fails | native debug builds |
| C++ game code | **not supported**; rebuild and restart, then reload the last scene | rejected: a reloadable library, which the web cannot do |
| Web | reload the page | |

## Making assets

None of this is built. The trial generates all its content in code.

### Asset manager

| Part | Decision | Why |
|---|---|---|
| Identity | a stable ID in a small `.meta` file beside each source | renaming or moving does not break scenes |
| Rebuild | hash of source, settings and builder version | only changed files are rebuilt |
| Runtime format | our own binary mesh, scenes as JSON, KTX2 textures, Ogg audio | meshes load without parsing; no source libraries in the game |
| Loading | asynchronous, returns a handle at once | the browser cannot block on a download |
| Packages | a small start package, then one per level or cell | first screen appears early |
| Lifetime | an `AssetScope` per level or cell counts references, with a memory budget | a browser tab has limited memory |
| Errors | log the name, show a magenta placeholder | a missing file never stops the game |
| `develop` | watch the folder and reload changed assets (native first) | fast iteration |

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
- Export without a window so agents and CI (continuous integration) can do it: `blender -b level.blend -P source/tools/export_gltf.py` (script not written).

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

## Not designed

- The class declarations of `AssetManager`, `AssetScope`, `Handle<T>` and the loaders.
- The list of loaded, reloaded and unloaded assets that `bindings` drains.
- Streaming and hot reload beyond their folder names.
- Who tells `assets` the compressed formats: `application` does, through an undeclared call.

## Decision: assets have stable ids and load in the background

- **What:** each source file has a permanent id in a `.meta` file beside it. A request returns a handle at once, and the data appears later.
- **Why:** renaming a file must not break a scene, and a browser cannot block on a download. The notes record no rejected option.
- **How:** `AssetManager::Request` returns a `Handle<T>`, a job decodes the bytes, and `Pump` makes them visible on the main thread. A failed asset shows a placeholder.
- **Impact:** game code must accept an asset that is not ready, and every `.meta` file must be committed with its source.

## Decision: glTF is the only 3D input, made in Blender

- **What:** the asset builder reads glTF 2.0 (`.glb`) and no other 3D format. Blender is the model and level editor.
- **Why:** glTF is an open format made for real-time use. Rejected: FBX, which is closed; OBJ, which has no animation; Assimp, which adds size and differences between formats.
- **How:** the builder checks the file and writes our own format. The game never reads glTF.
- **Impact:** other tools must export glTF. Nothing 3D is in the minimal engine, so this waits for the 3D path.

## Decision: the pack is opened by LoadFromFile or LoadFromMemory

- **What:** built. `AssetPack::LoadFromFile` and `LoadFromMemory`, which were `Load` and `Read`.
- **Why:** you asked on 2026-12-30: the names should say where the bytes come from.
- **How:** task RV-29 in [open work](../../TODO.md).
- **Impact:** callers and tests are renamed.
