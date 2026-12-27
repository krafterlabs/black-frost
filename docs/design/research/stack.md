---
date: 2026-12-27
tags: [type/research, topic/game-engine, topic/architecture]
status: active
---

# Stack

> **Context**: Every technology choice, why it was made, what else there was and the sources. Up: [Blackfrost](../overview.md).

## The short answer

The trial uses C++20, WebGPU (Dawn and browser), HLSL (High-Level Shader Language), SDL3 and CMake. Entity storage, scripting and sound are [accepted](../decisions.md), not built.

## Decisions

**Trial**: built and measured. **Accepted**: you chose it, maybe not built. Reasons are in the [decision sections](#where-each-decision-is-recorded).

| Topic | Choice | State |
|---|---|---|
| Build your own | only if owning the engine is a goal | Accepted |
| Language | C++20 | Trial |
| Target order | web and macOS built; Windows and Linux early; Android and iOS later | Accepted 2026-12-27 |
| Graphics | WebGPU, with Dawn natively | Trial |
| Shaders | HLSL to SPIR-V to WGSL (WebGPU Shading Language) | Trial |
| Build | CMake, with a Python front script, `engine.py` | Accepted; CMake in trial, script not built |
| Window and input | SDL3 | Trial |
| Maths | GLM | Trial |
| Physics | own spheres in the trial; Box2D for game one | Trial; [default](../plan/coverage.md#defaults-for-open-technical-choices), not yet confirmed by the owner |
| Entities | [own component storage](../lld/scene.md#decision-our-own-small-component-storage), not EnTT | Accepted |
| Scripting | Luau | Accepted |
| Audio | miniaudio | Accepted |
| JSON | yyjson, not nlohmann/json | Accepted |
| Tool and debug UI | Dear ImGui ([editor](../subsystems/editor-design.md#ui-library)) | Accepted |
| Assets | Blender and glTF, processed offline | Accepted |

Ship Luau scripts inside iOS apps rather than downloading them.

## Where each decision is recorded

A decision sits in its subject's note; language and repository are below.

| Subject | Note |
|---|---|
| Layers, renderer, commands, games, ownership, patterns, scenes | [Architecture](../architecture/02-assets-and-content-tools.md#decision-three-layers-one-target-per-module) |
| Build tool, platforms, build kinds | [Build and ship](../build/build-and-ship.md#decision-cmake-with-a-python-front-script) |

## Decision: C++20 for now

- **What:** build with C++20. Your goal says the latest stable C++, so you may still move up.
- **Why:** the code uses no C++23 feature, and you have not tried three of the early compilers. Rejected: C++17, because it lacks `std::span`, concepts and designated initialisers. [Unreal requires C++20](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine); Godot's [build script](https://github.com/godotengine/godot/blob/master/SConstruct) asks for C++17.
- **How:** set `CMAKE_CXX_STANDARD 20`.
- **Impact:** you write a small `Result` type, because `std::expected` is C++23.

### C++20 here, C++23 in the dotfiles template

The engine stays on C++20; your dotfiles C++ template is C++23. They are separate: the template is a starter for a small SDL3 game (history records no reason for C++23), not the engine skeleton.

To move the engine to C++23, do all of this:

1. Supersede the decision above and update its row in [decision records](../decisions.md).
2. Set `CMAKE_CXX_STANDARD 23` in [configurations.cmake](../build/build-system.md#cmakeconfigurationscmake).
3. Change "C++20" where the design states it: the [high-level design](../architecture/hld.md#constraints), the [overview](../overview.md), the [C++ rules](../rules/cpp-rules.md) and the table above.
4. Build the engine and its pinned libraries with every compiler you target: Apple clang, Emscripten's clang, and the Windows and Linux ones once they exist. None has been tried.
5. Decide whether `std::expected` replaces the engine's own `Result`.

## Decision: the code is a local Git repository

- **What:** keep the engine in Git on your Mac, on branch `develop`, with no remote.
- **Why:** parallel people or agents can silently overwrite each other without it. Rejected: copied folders, because they keep no history.
- **How:** make changes in a worktree and commit there.
- **Impact:** you get undo and version tags. Continuous integration still needs a remote.

## Decision: libraries chosen and rejected

- **What:** add a library only when a game needs it, from the chosen list.
- **Why:** each one adds download size, build time and a licence. Rejected libraries are below, so they are not proposed again.
- **How:** follow the [rules for adding one](#rules-for-adding-one).
- **Impact:** you write a few small parts yourself.

| Need | Chosen | Rejected, and why |
|---|---|---|
| JSON | [yyjson](https://github.com/ibireme/yyjson), MIT | nlohmann/json: [aborts](https://json.nlohmann.me/home/exceptions/) on errors without exceptions |
| Pack compression | zstd, BSD | zlib: slower to decode; LZ4: larger files |
| Meshes | meshoptimizer, MIT | Draco: slower decode, larger decoder |
| Hashes, later signing | xxHash (BSD-2-Clause) and Monocypher (BSD-2-Clause or CC0) | OpenSSL: far larger than needed |
| PNG read and write (builder, screenshots, image tests) | [stb_image and stb_image_write](https://github.com/nothings/stb), MIT or public domain | libpng: more code and its own zlib |
| Font to distance-field atlas (builder only, own fonts) | stb_truetype, from the same repository | msdf-atlas-gen with FreeType: sharper at large sizes, two more libraries |
| Audio import and playback | [miniaudio](https://github.com/mackron/miniaudio), MIT-0 or public domain, decodes WAV; stb_vorbis (same stb repository) reads Ogg | libsndfile: LGPL. An Ogg encoder: not added, so music is supplied as `.ogg` |
| Textures in the game | [Basis transcoder](https://github.com/BinomialLLC/basis_universal), Apache-2.0 | all of KTX-Software: more than a game reads |
| Tests | doctest, MIT | GoogleTest: slower to compile |
| Logging and text | own log, `std::format` | spdlog, fmt, iostream: size or duplication |
| Containers and base | standard library and a few of ours | Boost, Abseil, EASTL: large, and a second vocabulary |
| Data formats | own small structs | FlatBuffers, Protocol Buffers: a generator for few types |
| Profiler | own scopes; Tracy optional | Tracy only: no web |

Versions are not pinned yet; pin each when adopted. yyjson's handling of type errors must be tried before adoption.

## Lessons from other engines

What to copy and avoid, from READMEs, build scripts and a few files read on 2026-12-27; nothing built.

| Engine | Licence | Copy | Avoid |
|---|---|---|---|
| [Overload](https://github.com/Overload-Technologies/Overload) | MIT | module layout, editor and player apart | one module that depends on everything |
| [Lumos](https://github.com/jmorton06/Lumos) | MIT | export as runtime plus asset pack | a function about 1,370 lines long |
| [Spartan](https://github.com/PanosK92/SpartanEngine) | own, not open source | documented frame order, agent bridge | static classes, game code inside the engine |
| [Hazel](https://github.com/TheCherno/Hazel) | Apache-2.0 | short headers, layers, serialisers | engine code that names the editor |
| [Acid](https://github.com/EQMG/Acid) | MIT | little | headers and sources mixed |
| [Bevy](https://github.com/bevyengine/bevy) | MIT or Apache-2.0 | a game lists its modules | nothing checked; it is Rust |

Copy no Spartan code: its licence asks 3% of product revenue above $1 million, among other terms. Spartan's web build compiles HLSL with DXC, then Tint, which is a route away from glslang. It is not tried on a Mac.

### How the sampled engines compare

A few files per engine at one commit each, read 2026-12-27; nothing built.

| Engine | Largest function sampled | Warnings and tests | CI (continuous integration) |
|---|---|---|---|
| Overload | not measured | all warnings are errors; no tests found | Linux, Windows |
| Lumos | `BeginScene`, about 1,370 lines | some warnings off; in-engine test runner | four systems, no test step seen |
| Spartan | about 1,100 lines | errors on Windows only; start-up smoke test | four targets |
| Hazel | about 200 lines | no setting seen; no tests | none |
| Acid | not measured | no setting seen; sample programs | several compilers |
| Your trial | `frame`, 111 lines | on, errors in one library; 2 tests | none |

The trial row is from before the folder move. Copy a start-up smoke test that needs no graphics chip, and a scripted screenshot run. Avoid CI that only compiles.

| Engine | Source files | Own code | Files over 50 KB | Readability seen |
|---|---|---|---|---|
| Hazel | 130 | 0.3 MB | 0 | clearest; 81-line `Scene.h`, no comments |
| Acid | 589 | 1.4 MB | 0 | small files, a comment on every method |
| Overload | 571 | 1.9 MB | 1 | consistent names; many comments restate names |
| Lumos | 641 | 6.7 MB | 24 | clear interfaces, a hard renderer |
| Spartan | 786 | 18 MB | 94 | comments give reasons; two naming styles |
| Bevy | 1456 | 23 MB | 96 | not judged |

Overload fits an editor, scripting, physics and audio in under 2 MB of its own code. Aim near that size.

### Rendering in other engines

| Engine | Seen | Lesson |
|---|---|---|
| Overload | generic passes in `OvRendering`, a scene-aware renderer above | generic below, scene-aware above |
| Spartan | `rhi/` (graphics hardware layer) apart from `rendering/`; agent commands queued to the main thread; never in a packaged game | copy the queue and the split, not its static classes |
| Lumos | a graphics abstraction; export is a prebuilt runtime plus asset pack | a fixed player works only if games are data and scripts |
| Hazel | the renderer interface lists only OpenGL; Debug, Release and Dist builds | one back end shapes its abstraction; three build kinds are normal |

[The design](../architecture/01-today-the-trial-is-not-this.md#how-drawing-stays-apart-from-the-scene) uses an ordered pass list, not a graph that sorts passes.

### Build tools others use

| Engine or library | Build tool |
|---|---|
| Unreal | its own [UnrealBuildTool](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-build-tool-in-unreal-engine), with C# `.Build.cs` module files |
| Godot | [SCons](https://docs.godotengine.org/en/4.8/about/faq.html), Python scripts |
| Lumberyard, then O3DE | [Waf](https://github.com/aws/lumberyard/tree/master/dev), then [CMake](https://premortem.games/2021/07/07/amazons-lumberyard-engine-turning-into-open-source-3d-game-engine/) |
| Hazel, Lumos, Overload, Spartan | Premake |
| Filament, SDL, Acid | CMake |
| Bevy | Cargo |
| RAGE | not publicly documented |

## Build or adopt

Godot gives 2D, 3D and an editor today; Unreal is the realistic route to very high-end visuals, but proprietary and weak on the web. A thin own engine ships slower and is right only if the engine is the aim; a small team cannot build a general high-end one from scratch.

Why the web build uses Emscripten is in [native or Emscripten](#native-c-or-emscripten); per-library reasons are in [libraries](#libraries).

## C++, not Rust

| Criterion | C++ | Rust |
|---|---|---|
| Your experience | productive now | none |
| Memory and thread safety | tools and discipline | checked by the compiler |
| Dependencies and builds | CMake plus fetched sources | Cargo, simpler |
| Web with C and C++ libraries | one toolchain | painful |
| AI agent feedback | more errors appear at run time | the strict compiler catches more |

C++ wins on your experience and wanted libraries, at the cost of compiler-checked safety, so run sanitisers in CI (continuous integration). Reopen if learning Rust matters more than shipping; [Bevy](https://bevy.org/) would then be the better base. One studio [left Rust](https://loglog.games/blog/leaving-rust-gamedev/) over slow experiments and weak hot reload.

## Native C++ or Emscripten

### Answer

The engine is native C++; Emscripten is only the compiler for the browser target, not a second language or framework. A browser runs only JavaScript and WebAssembly in a [sandbox](https://webassembly.org/docs/security/), so no Mac or Windows programs.

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    S[One C++ source] --> N[Apple clang]
    S --> E[Emscripten clang]
    N --> M[Mac program, Dawn on Metal]
    E --> W[WebAssembly, the browser's WebGPU]
```

Not a later port: both builds come from the same files every build. Differences: `EMSCRIPTEN` blocks in build files, the two window folders in `platform`, the frame loop in `application.cpp`, and `shell.html`.

### What each gives you

| | Native build | Web build |
|---|---|---|
| Player | installs it | opens a link |
| Store cut and review | on phone and desktop stores | none on your own site |
| Speed | full | slower, measured below |
| Graphics | everything the machine has | what [WebGPU](https://gpuweb.github.io/gpuweb/) exposes, no hardware ray tracing |
| Threads | free to use | need two server headers for cross-origin isolation |
| Files and sockets | direct | browser storage, fetch, WebSocket, WebRTC, WebTransport |
| Debugging | Xcode, Instruments | browser developer tools |

### Measured, M1 Pro, 2026-12-26

The terrain and physics files of the trial, built with `-O3` and link-time optimisation, one thread, five runs each. Native is Apple clang 21. Web is Emscripten 7.0.5 with SIMD (single instruction, multiple data), run in Node 26.

| Work | Native | WebAssembly | Ratio |
|---|---|---|---|
| Terrain, 196 chunks | 147 to 173 ms, typically 152 | 194 to 203 ms, typically 196 | about 1.3 |
| Physics, 2000 balls, per step | 0.84 to 1.01 ms | 1.31 to 1.45 ms | about 1.5 |

The Mac was busy (load average about 8), so ratios are estimates, processor only. An [academic study](https://www.usenix.org/conference/atc19/presentation/jangda) on older browsers found WebAssembly 45% to 55% slower than native on average, peaks above 2 times.

Graphics-processor work runs the same shaders in both, so GPU-limited scenes lose much less; not measured.

### Results differ between the two builds

The same seed and steps left the first ball at height 9.9 natively and 9.8 on the web. Compiling the native build with `-ffp-contract=off` gave 9.8: on this chip clang merges a multiply and an add into one rounding step, and WebAssembly does not. Only one value was compared. Before replays or multiplayer, set that flag on every target and compare the whole world state in a test.

### Porting limits

From Emscripten's [portability page](https://emscripten.org/docs/porting/guidelines/portability_guidelines.html): little-endian only, no inline assembly for a particular processor, no scanning the stack, and care with unaligned memory access. A library that needs any of these will not build for the web.

### Alternatives

| Route | Gain | Loss |
|---|---|---|
| **C++ with Emscripten** (chosen) | one code base for web and native | the slowdown above; C++ safety |
| TypeScript with [three.js](https://threejs.org/), [Babylon.js](https://www.babylonjs.com/) or [PlayCanvas](https://playcanvas.com/) | fastest to a web game, small download | it is using an engine, and native builds need a wrapper |
| Rust with [wgpu](https://wgpu.rs/) or [Bevy](https://bevy.org/) | compiler-checked safety, web built in | you do not know Rust |
| Native C++ only | full speed, simplest | no web game |
| [Godot](https://godotengine.org/) | editor and export to every target today | it is not your engine |

**Reopen this** if the web stops being the first target: drop Emscripten and keep the code. Also reopen it if shipping a web game soon matters more than the engine. Then use a TypeScript engine.

## Graphics APIs and shaders

### One API, several back ends

API means application programming interface.

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    R[our renderer, WebGPU C++] --> B[browser WebGPU]
    R --> D[Dawn]
    B --> OS[the operating system's API]
    D --> Metal
    D --> Vulkan
    D --> D3D12
    D --> OpenGL
```

We write **one** graphics back end, against [WebGPU](https://gpuweb.github.io/gpuweb/). [Dawn](https://dawn.googlesource.com/dawn/) and the browser translate it. We do not write our own layer over Metal, Vulkan and D3D12: that is a large project which these two have already done.

| Option | Gives | Costs |
|---|---|---|
| **WebGPU** (chosen) | one code path for web and native, compute shaders | a common subset: no hardware ray tracing in browsers ([open proposal](https://github.com/gpuweb/gpuweb/issues/535)) |
| Own layer over Vulkan, Metal, D3D12 | every feature | several times the renderer work; no web |
| [bgfx](https://github.com/bkaradzic/bgfx) | many back ends including WebGL2 | its own shader language; less modern compute |
| [Filament](https://github.com/google/filament) | ready PBR (physically based rendering) renderer | it decides the look and the structure; own material format |
| [Sokol](https://github.com/floooh/sokol) | very small | fewer features |

**Plugging in another back end:** passes use a thin `Device` class of ours. Ray and path tracing are compute shaders only. Hardware ray tracing cannot be reached through this `Device`.

### Who can run it

From the [WebGPU implementation status](https://github.com/gpuweb/gpuweb/wiki/Implementation-Status):

| Browser | On by default |
|---|---|
| Chrome, Edge | Mac, Windows x86, ChromeOS; Android 12+ on most chips; some Linux setups |
| Safari | version 26 on macOS and iOS |
| Firefox | Windows; Mac with Apple chips. Not Linux stable or Android |

There is no WebGL2 fallback. Players without WebGPU see a message. In [one game's playtest](https://saltedcaramelgames.com/blog/loot-hole-rust-threejs-wgpu/) about 15% of checks had none and 12% more had a limited mode.

### HLSL pipeline, built

> [!IMPORTANT]
> glslang [deprecated its HLSL input](https://github.com/KhronosGroup/glslang#readme) in April 2026 and will remove it at its next major version, at least 18 months after the notice. Pin it with `brew pin glslang` and trial a replacement. See [principal review](../history/reviews.md).

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    H[HLSL] -->|glslang| S[SPIR-V]
    S -->|naga| W[WGSL]
    W --> Hdr[C++ header in the program]
```

`tools/shaders/build_shaders.py` lists every entry point, and the build fails on a shader error.

| Option | For | Against |
|---|---|---|
| **HLSL, glslang, naga** (built) | your requirement; large body of examples | two converters; newest HLSL features missing |
| Write WGSL directly | no conversion, best error messages | not HLSL; web-shaped language |
| [Slang](https://shader-slang.org/) | modules and generics, HLSL-like | its [WebGPU support is marked work in progress](https://docs.shader-slang.org/en/latest/external/slang/docs/user-guide/09-targets.html) |
| [DXC](https://github.com/microsoft/DirectXShaderCompiler) then naga | current HLSL | heavier install; SPIR-V it emits may not convert |

**Default, not yet confirmed by the owner.** Keep glslang pinned and trial Slang at step 3, with DXC as the fallback ([defaults](../plan/coverage.md#defaults-for-open-technical-choices)).

### Missing

- An error message points into generated WGSL, not the HLSL line.
- Binding layouts are typed twice, in HLSL and C++. Generate the C++ side from reflection when it first causes a bug.
- No shader variants, hot reload or pipeline warm-up.

## CMake as the build tool

| Option | Why or why not |
|---|---|
| **CMake** | supports the Emscripten toolchain, Dawn and SDL3 ship CMake packages, and it can generate Xcode and Android projects |
| Bazel | strong caching, but heavy to set up for Emscripten and Apple targets; a judgement, not checked |
| Meson | pleasant, but fewer of these libraries ship support for it; a judgement, not checked |
| Premake | simpler scripts; its [Emscripten support](https://premake.github.io/docs/system/) works only with `gmake` |
| xmake | simpler scripts; [lists Android, iOS and Wasm](https://github.com/xmake-io/xmake), but you would own the glue for your libraries |
| Your own tool | a second product to maintain |

CMake only writes build files; speed depends on the runner. `ninja` and `ccache`, the usual additions, are installed since 2026-12-27 but unused by trial and engine design; the dotfiles C++ template uses both ([what it holds](../setup.md#the-c-template-builds-today)). Current times ([build and setup](../build/build-and-ship.md)) justify no change; reopen if clean builds pass five minutes.

## Libraries

**In use** means built into the trial. Everything else is planned or a candidate, added only when a game needs it ([decision](#decision-libraries-chosen-and-rejected)). Licences and releases were read from GitHub on 2026-12-26. Pros and cons without a link are engineering judgement.

### In use

| Library | Job | Why | Cost | Alternatives |
|---|---|---|---|---|
| [Emscripten](https://emscripten.org/) 7.0.5, MIT | compiles C++ for the browser | the standard route; ports of SDL3 and WebGPU | large toolchain, slow first build, limits in [native or Emscripten](#native-c-or-emscripten) | [wasi-sdk](https://github.com/WebAssembly/wasi-sdk) has no browser layer |
| [Dawn](https://dawn.googlesource.com/dawn/), BSD | WebGPU natively | Chrome's implementation, over Metal, Vulkan, D3D12 and OpenGL | large; its C++ header can change | [wgpu-native](https://github.com/gfx-rs/wgpu-native), smaller, same C API (application programming interface) |
| [SDL3](https://github.com/libsdl-org/SDL), Zlib | window, input, gamepad, audio device | covers every target | C interface; more than a web page needs | [GLFW](https://github.com/glfw/glfw), no mobile |
| [GLM](https://github.com/g-truc/glm), MIT | vectors and matrices | familiar, header only, matches shader style | not the fastest; slow to compile | own types, [Jolt's maths](https://github.com/jrouwe/JoltPhysics) |
| [glslang](https://github.com/KhronosGroup/glslang) | HLSL to SPIR-V | one `brew` command | its HLSL support lags Microsoft's compiler | [DXC](https://github.com/microsoft/DirectXShaderCompiler), [Slang](https://shader-slang.org/) |
| [naga](https://github.com/gfx-rs/wgpu/tree/trunk/naga), Apache-2.0 or MIT | SPIR-V to WGSL | one `cargo` command | not all SPIR-V converts | Tint, part of Dawn |
| [CMake](https://cmake.org/), BSD | build description | every library above ships support | awkward language | see [decisions](stack.md) |

### Planned or candidate, in the order a game would need them

| Library | Job | Why | Cost | Alternatives |
|---|---|---|---|---|
| [Dear ImGui](https://github.com/ocornut/imgui) 1.93.1, `docking` tag, MIT | [editor](../subsystems/editor-design.md) and [debug panels](../lld/debug.md#turning-it-on) | has [SDL3 and WebGPU backends](https://github.com/ocornut/imgui/tree/master/backends); tiny | looks like a tool, weak for player menus | [RmlUi](https://github.com/mikke89/RmlUi), [egui](https://github.com/emilk/egui) (Rust) |
| [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo), MIT | move and rotate handles | works with ImGui | covers handles only | write them |
| [Inter](https://github.com/rsms/inter) 4.1, OFL-1.1 | editor text | made for small interface sizes | one more file to ship | ImGui's built-in font |
| [Lucide](https://github.com/lucide-icons/lucide) 1.96, ISC | editor icons, as its font | one plain line style | only the icons needed should be packed | [Font Awesome Free](https://github.com/FortAwesome/Font-Awesome) |
| [fastgltf](https://github.com/spnda/fastgltf) 1.0, MIT | read glTF in the asset builder | [full glTF 2.0](https://github.com/spnda/fastgltf), fast | needs C++20; brings simdjson into the asset builder only | [cgltf](https://github.com/jkuhlmann/cgltf) single C file, [tinygltf](https://github.com/syoyo/tinygltf) |
| [meshoptimizer](https://github.com/zeux/meshoptimizer) 1.3, MIT | optimise meshes, make detail levels; `gltfpack` tool | small and proven | you still choose the levels | [glTF-Transform](https://github.com/donmccurdy/glTF-Transform) (Node) |
| [KTX-Software](https://github.com/KhronosGroup/KTX-Software) with [Basis Universal](https://github.com/BinomialLLC/basis_universal) | compressed textures | one file transcodes to each graphics chip | encoding is slow; some quality loss | PNG or WebP, which use more graphics memory |
| [Jolt](https://github.com/jrouwe/JoltPhysics) 5.7, MIT | 3D physics | multithreaded, used in shipped games, [builds for WebAssembly](https://github.com/jrouwe/JoltPhysics.js) | adds download size and concepts | [Bullet](https://github.com/bulletphysics/bullet3) (last release 2022), [PhysX](https://github.com/NVIDIA-Omniverse/PhysX) |
| [Box2D](https://github.com/erincatto/box2d) 3.2, MIT | 2D physics | small, fast | 2D only | Jolt with locked axes |
| [Luau](https://github.com/luau-lang/luau), MIT | gameplay scripts | [sandboxed and type-checked](https://github.com/luau-lang/luau), good for AI-written code | smaller community than Lua | [Lua](https://www.lua.org/) 5.5, or C++ only |
| [miniaudio](https://miniaud.io/), public domain or MIT-0 | sound | single file, [supports the browser](https://github.com/mackron/miniaudio) | no authoring tool | [SoLoud](https://github.com/jarikomppa/soloud) (last release 2020), SDL audio |
| [ozz-animation](https://github.com/guillaumeblanc/ozz-animation), MIT | skeletal animation | runtime only, data oriented | needs a conversion step | write it |
| [Recast and Detour](https://github.com/recastnavigation/recastnavigation), Zlib | path finding | the usual open choice | last release 2023 | grid search for 2.5D |
| [doctest](https://github.com/doctest/doctest), MIT | tests | compiles fast | fewer features | [Catch2](https://github.com/catchorg/Catch2) |
| [Tracy](https://github.com/wolfpld/tracy) | profiler | frame-level timing | native only in practice | browser profiler |
| [GameNetworkingSockets](https://github.com/ValveSoftware/GameNetworkingSockets), BSD-3 | multiplayer transport | reliable and unreliable messages | native only | WebTransport or WebSocket |

### Rules for adding one

1. A game needs it now.
2. The licence allows a closed commercial game (MIT, BSD, Zlib, Apache). Avoid GPL inside the program; GPL tools that only make assets are fine.
3. It builds for the web and the Mac: prove it with a ten-line program first.
4. It sits behind one of our own files, so its types do not spread.
5. Pin the version and record the licence in `cmake/libraries.json`.

- KTX2 textures need a transcoder inside the game.
- Use Box2D for game one. **Default, not yet confirmed by the owner.** Set [Jolt's options](../lld/physics.md#physics) before adding Jolt for 3D.
- Luau throws C++ exceptions: compile scripts in the asset builder, and build the virtual machine with `LUA_USE_LONGJMP=1`. Try that on the web first.
- Design Luau's bindings, functions included, from the type registry.

Not usable here: [Terrain3D](https://github.com/TokisanGames/Terrain3D) and [Voxel Tools](https://github.com/Zylann/godot_voxel) are Godot only, and Unity's AI Navigation is Unity only.

## Sources

| Topic | Source |
|---|---|
| Which browsers have WebGPU | [implementation status](https://github.com/gpuweb/gpuweb/wiki/Implementation-Status) |
| No browser ray tracing yet | [proposal discussion](https://github.com/gpuweb/gpuweb/issues/535) |
| WebGPU reach and a web game's choices | [Loot Hole account](https://saltedcaramelgames.com/blog/loot-hole-rust-threejs-wgpu/) |
| Android app requirements | [page sizes](https://developer.android.com/guide/practices/page-sizes), [target level](https://developer.android.com/google/play/requirements/target-sdk) |
| Apple store rules | [review guidelines](https://developer.apple.com/app-store/review/guidelines/) |
| Code structure ideas | [Hazel engine](https://github.com/TheCherno/Hazel), [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) |
| Effort of building an engine | [one developer's view](https://lisyarus.github.io/blog/posts/so-you-want-to-make-a-game-engine.html), opinion only |

Pages were read through a summarising tool on 2026-12-26. Check the exact wording before quoting one, and re-check versions before adopting a library.

## Key takeaways

- One graphics API; add a library only when a game needs it.
