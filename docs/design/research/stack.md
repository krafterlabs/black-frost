---
title: "Stack: every tool and library, and why"
description: "The language, graphics, shaders, build tool and libraries, what else there was, the pinned versions and the sources."
updatedAt: 2026-12-28
---

# Stack: every tool and library, and why

> **Context**: The language, graphics, shaders, build tool and libraries, what else there was, the pinned versions and the sources. Up: [start here](../start-here.md).

## The short answer

The [web trial](web-trial.md) was built with C++20, WebGPU (through Dawn on the Mac, through the browser on the web), HLSL (High-Level Shader Language), SDL3 and CMake. The choices for entity storage, scripting and sound are [accepted](../decisions.md), not built. There is one graphics interface, and a library is added only when a game needs it.

## Choices at a glance

**Trial**: built and measured. **Accepted**: you chose it, maybe not built. Reasons are in the [decision sections](#choices-at-a-glance).

| Topic | Choice | State |
|---|---|---|
| Build your own | only if owning the engine is a goal | Accepted |
| Language | C++20 | Accepted 2026-12-27 |
| Target order | web and macOS built; Windows and Linux early; Android and iOS later | Accepted 2026-12-27 |
| Graphics | WebGPU, with Dawn natively | Trial |
| Shaders | HLSL to SPIR-V to WGSL (WebGPU Shading Language) | Trial |
| Build | CMake, CTest and presets | Accepted; in use |
| Window and input | SDL3 | Trial |
| Maths | GLM | Trial |
| Physics | own spheres in the trial; Box2D for game one | Trial; [default](../decisions.md#defaults-for-open-technical-choices), not yet confirmed by the owner |
| Entities | [own component storage](../modules/world.md#decision-our-own-small-component-storage), not EnTT | Accepted |
| Scripting | Luau | Accepted |
| Audio | miniaudio | Accepted |
| JSON | yyjson, not nlohmann/json | Accepted |
| Tool and debug UI | Dear ImGui ([editor](../modules/editor.md#ui-library)) | Accepted |
| Assets | Blender and glTF, processed offline | Accepted |

Ship Luau scripts inside iOS apps rather than downloading them.

## Native C++ or Emscripten

### Answer

The engine is native C++; Emscripten is only the compiler for the browser target, not a second language or framework. A browser runs only JavaScript and WebAssembly in a [sandbox](https://webassembly.org/docs/security/), so no Mac or Windows programs.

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
> glslang [deprecated its HLSL input](https://github.com/KhronosGroup/glslang#readme) in April 2026 and will remove it at its next major version, at least 18 months after the notice. Pin it with `brew pin glslang` and trial a replacement.

`source/tools/shaders/build_shaders.py` lists every entry point, and the build fails on a shader error.

| Option | For | Against |
|---|---|---|
| **HLSL, glslang, naga** (built) | your requirement; large body of examples | two converters; newest HLSL features missing |
| Write WGSL directly | no conversion, best error messages | not HLSL; web-shaped language |
| [Slang](https://shader-slang.org/) | modules and generics, HLSL-like | its [WebGPU support is marked work in progress](https://docs.shader-slang.org/en/latest/external/slang/docs/user-guide/09-targets.html) |
| [DXC](https://github.com/microsoft/DirectXShaderCompiler) then naga | current HLSL | heavier install; SPIR-V it emits may not convert |

**Default, not yet confirmed by the owner.** Keep glslang pinned and trial Slang at step 3, with DXC as the fallback ([defaults](../decisions.md#defaults-for-open-technical-choices)).

### Missing

- An error message points into generated WGSL, not the HLSL line.
- Binding layouts are typed twice, in HLSL and C++. Generate the C++ side from reflection when it first causes a bug.
- No shader variants, hot reload or pipeline warm-up.

### Shader tools

The text below is the design for WebGPU. Today `cmake/shaders.cmake` uses glslang and SPIRV-Cross, `make setup` installs both unpinned, and `naga` and `doctor` are not built ([tooling](../build/tooling.md#tools)).

`bfrost_add_shaders` runs HLSL to SPIR-V with `glslangValidator`, then SPIR-V to WGSL with `naga --keep-coordinate-space`, as the [web trial](web-trial.md#where-it-stands)'s shader script does. Both run on the host, so they are not in `libraries.json`; their versions are constants in `commands/doctor.py`.

The install commands are in [set up a Mac](../build/build-and-ship.md#install-the-tools).

`doctor` fails on any other version and prints the install line. `brew pin` keeps the installed version from being upgraded; it does not choose an older one on a new machine, so there you install [glslang 16.7.0](https://github.com/KhronosGroup/glslang/releases) yourself. [Slang](stack.md) stays a trial, because glslang is dropping HLSL.

## Libraries

**Trial** means built into the trial. **Planned** also covers candidates, in the order a game would need them, and is added only when a game needs it ([decision](#decision-libraries-chosen-and-rejected)). Licences and releases were read from GitHub on 2026-12-26. Pros and cons without a link are engineering judgement.

| State | Library | Job | Why | Cost | Alternatives |
|---|---|---|---|---|---|
| trial | [Emscripten](https://emscripten.org/) 7.0.5, MIT | compiles C++ for the browser | the standard route; ports of SDL3 and WebGPU | large toolchain, slow first build, limits in [native or Emscripten](#native-c-or-emscripten) | [wasi-sdk](https://github.com/WebAssembly/wasi-sdk) has no browser layer |
| trial | [Dawn](https://dawn.googlesource.com/dawn/), BSD | WebGPU natively | Chrome's implementation, over Metal, Vulkan, D3D12 and OpenGL | large; its C++ header can change | [wgpu-native](https://github.com/gfx-rs/wgpu-native), smaller, same C API (application programming interface) |
| trial | [SDL3](https://github.com/libsdl-org/SDL), Zlib | window, input, gamepad, audio device | covers every target | C interface; more than a web page needs | [GLFW](https://github.com/glfw/glfw), no mobile |
| trial | [GLM](https://github.com/g-truc/glm), MIT | vectors and matrices | familiar, header only, matches shader style | not the fastest; slow to compile | own types, [Jolt's maths](https://github.com/jrouwe/JoltPhysics) |
| trial | [glslang](https://github.com/KhronosGroup/glslang) | HLSL to SPIR-V | one `brew` command | its HLSL support lags Microsoft's compiler | [DXC](https://github.com/microsoft/DirectXShaderCompiler), [Slang](https://shader-slang.org/) |
| trial | [naga](https://github.com/gfx-rs/wgpu/tree/trunk/naga), Apache-2.0 or MIT | SPIR-V to WGSL | one `cargo` command | not all SPIR-V converts | Tint, part of Dawn |
| trial | [CMake](https://cmake.org/), BSD | build description | every library above ships support | awkward language | see [CMake as the build tool](#cmake-as-the-build-tool) |
| planned | [Dear ImGui](https://github.com/ocornut/imgui) 1.93.1, `docking` tag, MIT | [editor](../modules/editor.md#the-editor) and [debug panels](../modules/debug.md#turning-it-on) | has [SDL3 and WebGPU backends](https://github.com/ocornut/imgui/tree/master/backends); tiny | looks like a tool, weak for player menus | [RmlUi](https://github.com/mikke89/RmlUi), [egui](https://github.com/emilk/egui) (Rust) |
| planned | [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo), MIT | move and rotate handles | works with ImGui | covers handles only | write them |
| planned | [Inter](https://github.com/rsms/inter) 4.1, OFL-1.1 | editor text | made for small interface sizes | one more file to ship | ImGui's built-in font |
| planned | [Lucide](https://github.com/lucide-icons/lucide) 1.96, ISC | editor icons, as its font | one plain line style | only the icons needed should be packed | [Font Awesome Free](https://github.com/FortAwesome/Font-Awesome) |
| planned | [fastgltf](https://github.com/spnda/fastgltf) 1.0, MIT | read glTF in the asset builder | [full glTF 2.0](https://github.com/spnda/fastgltf), fast | needs C++20; brings simdjson into the asset builder only | [cgltf](https://github.com/jkuhlmann/cgltf) single C file, [tinygltf](https://github.com/syoyo/tinygltf) |
| planned | [meshoptimizer](https://github.com/zeux/meshoptimizer) 1.3, MIT | optimise meshes, make detail levels; `gltfpack` tool | small and proven | you still choose the levels | [glTF-Transform](https://github.com/donmccurdy/glTF-Transform) (Node) |
| planned | [KTX-Software](https://github.com/KhronosGroup/KTX-Software) with [Basis Universal](https://github.com/BinomialLLC/basis_universal) | compressed textures | one file transcodes to each graphics chip | encoding is slow; some quality loss | PNG or WebP, which use more graphics memory |
| planned | [Jolt](https://github.com/jrouwe/JoltPhysics) 5.7, MIT | 3D physics | multithreaded, used in shipped games, [builds for WebAssembly](https://github.com/jrouwe/JoltPhysics.js) | adds download size and concepts | [Bullet](https://github.com/bulletphysics/bullet3) (last release 2022), [PhysX](https://github.com/NVIDIA-Omniverse/PhysX) |
| planned | [Box2D](https://github.com/erincatto/box2d) 3.2, MIT | 2D physics | small, fast | 2D only | Jolt with locked axes |
| planned | [Luau](https://github.com/luau-lang/luau), MIT | gameplay scripts | [sandboxed and type-checked](https://github.com/luau-lang/luau), good for AI-written code | smaller community than Lua | [Lua](https://www.lua.org/) 5.5, or C++ only |
| planned | [miniaudio](https://miniaud.io/), public domain or MIT-0 | sound | single file, [supports the browser](https://github.com/mackron/miniaudio) | no authoring tool | [SoLoud](https://github.com/jarikomppa/soloud) (last release 2020), SDL audio |
| planned | [ozz-animation](https://github.com/guillaumeblanc/ozz-animation), MIT | skeletal animation | runtime only, data oriented | needs a conversion step | write it |
| planned | [Recast and Detour](https://github.com/recastnavigation/recastnavigation), Zlib | path finding | the usual open choice | last release 2023 | grid search for 2.5D |
| used | [doctest](https://github.com/doctest/doctest), MIT | tests | compiles fast | fewer features | [Catch2](https://github.com/catchorg/Catch2) |
| planned | [Tracy](https://github.com/wolfpld/tracy) | profiler | frame-level timing | native only in practice | browser profiler |
| planned | [GameNetworkingSockets](https://github.com/ValveSoftware/GameNetworkingSockets), BSD-3 | multiplayer transport | reliable and unreliable messages | native only | WebTransport or WebSocket |

### Rules for adding one

1. A game needs it now.
2. The licence allows a closed commercial game (MIT, BSD, Zlib, Apache). Avoid GPL inside the program; GPL tools that only make assets are fine.
3. It builds for the web and the Mac: prove it with a ten-line program first.
4. It sits behind one of our own files, so its types do not spread.
5. Pin the version and record the licence; [how libraries are added](../build/build-system.md#libraries).

- KTX2 textures need a transcoder inside the game.
- Use Box2D for game one. **Default, not yet confirmed by the owner.** Set [Jolt's options](../modules/world.md#physics) before adding Jolt for 3D.
- Luau throws C++ exceptions: compile scripts in the asset builder, and build the virtual machine with `LUA_USE_LONGJMP=1`. Try that on the web first.
- Design Luau's bindings, functions included, from the type registry.

Not usable here: [Terrain3D](https://github.com/TokisanGames/Terrain3D) and [Voxel Tools](https://github.com/Zylann/godot_voxel) are Godot only, and Unity's AI Navigation is Unity only.

## Pinned versions

> [!NOTE]
> **Not yet reviewed by the owner.** Nothing here has been built from these pins. The pin file and the cache are in [build system](../build/build-system.md#libraries).

Dawn: prebuilt for Mac, inside Emscripten on the web, one release. SDL3: one pinned source archive, built for both. Shader tools: installed and version-checked, not downloaded.

| What | Version | Mac | Web | Licence |
|---|---|---|---|---|
| Dawn | release `v20261105.214757` | prebuilt static library | port inside Emscripten 7.0.5 | BSD-3-Clause |
| SDL3 | 3.4.22 | built from source | built from the same source | Zlib |
| glslang | 16.7.0 | installed tool | runs on the host | [several](https://github.com/KhronosGroup/glslang/blob/main/LICENSE.txt) |
| naga-cli | 31.0.1 | installed tool | runs on the host | MIT or Apache-2.0 |

SDL3 is needed from step 2; Dawn and the shader tools from step 3. A tool version is checked, not assumed.

### Dawn

Dawn's pin has one archive per platform instead of one address. Where that list lives is [still to choose](../decisions.md#choices-you-still-have-to-make):

```json
{ "dawn": { "version": "v20261105.214757", "licence": "BSD-3-Clause",
    "archives": { "mac-arm64": {
      "url": "https://github.com/google/dawn/releases/download/v20261105.214757/Dawn-dfc836b2dea35488fd0488302b27cd47f0ffcec1-macos-latest-Release.tar.gz",
      "sha256": "d4b72af81345aec56dbf19043676fbe23beaabb56a5d2f6c1ad13a55ed3f95c6" } } } }
```

The hash is the one GitHub shows for the [release](https://github.com/google/dawn/releases/tag/v20261105.214757) asset. `fetch` checks it, so it is not computed on first use.

`libraries.cmake` gives both targets the same name, `dawn::webgpu_dawn`, which `gpu` links privately:

```cmake
if(EMSCRIPTEN)
  add_library(bfrost_dawn INTERFACE)
  target_compile_options(bfrost_dawn INTERFACE --use-port=emdawnwebgpu)
  target_link_options(bfrost_dawn INTERFACE --use-port=emdawnwebgpu)
  add_library(dawn::webgpu_dawn ALIAS bfrost_dawn)
else()
  find_package(Threads REQUIRED GLOBAL)      # Dawn's targets link Threads::Threads
  find_package(Dawn REQUIRED CONFIG PATHS "${dawn_dir}" NO_DEFAULT_PATH GLOBAL)   # a game links it too
endif()
```

- The Emscripten 7.0.5 port file names `v20261105.214757`, so native and web share one `webgpu.h`. **Change the two pins together.**
- The one `Release` library serves every build kind. Sanitised engine code linked to it is untried.
- Intel Macs are not supported: there is no `x86_64` entry until one is needed.
- Windows and Linux archives are added at step 11.

### SDL3

A normal entry, with the [3.4.22 source archive](https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz) and the `sha256` GitHub shows for it, `60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427`.

```cmake
set(SDL_SHARED OFF CACHE BOOL "")
set(SDL_STATIC ON CACHE BOOL "")
set(SDL_TEST_LIBRARY OFF CACHE BOOL "")
if(EMSCRIPTEN AND BFROST_THREADS)
  set(SDL_PTHREADS ON CACHE BOOL "")
endif()
FetchContent_MakeAvailable(sdl3)     # platform links SDL3::SDL3-static privately
```

SDL documents [building it with `emcmake`](https://github.com/libsdl-org/SDL/blob/release-3.4.22/docs/README-emscripten.md). The engine's flags apply to it, as they are set before any library.

Rejected: Emscripten's SDL3 port, which is 3.4.2 in Emscripten 7.0.5 and so differs from the Mac; Homebrew's copy, which is not pinned.

### Not verified

- The trial built the web target with the port. Whether its Mac code compiles against this Dawn release is not checked: its local archive is `v20261225.195847`.
- SDL3 3.4.22 built from source for the web has not been tried; the trial used the port.
- That CMake carries the port's link option through `gpu` to the program has not been tried.

## CMake as the build tool

| Option | Why or why not |
|---|---|
| **CMake** | supports the Emscripten toolchain, Dawn and SDL3 ship CMake packages, and it can generate Xcode and Android projects |
| Bazel | strong caching, but heavy to set up for Emscripten and Apple targets; a judgement, not checked |
| Meson | pleasant, but fewer of these libraries ship support for it; a judgement, not checked |
| Premake | simpler scripts; its [Emscripten support](https://premake.github.io/docs/system/) works only with `gmake` |
| xmake | simpler scripts; [lists Android, iOS and Wasm](https://github.com/xmake-io/xmake), but you would own the glue for your libraries |
| Your own tool | a second product to maintain |

CMake only writes build files; speed depends on the runner. `ninja` and `ccache`, the usual additions, are installed since 2026-12-27 but unused by trial and engine design; the dotfiles C++ template uses both ([what it holds](../build/build-and-ship.md#the-engine-repository)). Current times ([build and ship](../build/build-and-ship.md)) justify no change; reopen if clean builds pass five minutes.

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
| Hazel | 130 | 0.3 MB | 0 | clearest; 81-line `scene.h`, no comments |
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

[The design](../modules/renderer.md#how-drawing-stays-apart-from-the-scene) uses an ordered pass list, not a graph that sorts passes.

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

## Scripting

**Deferred.** Game logic is C++ until builds become the slow part of making a game. Then: Luau in `systems/script/`, compiled by the builder, bindings generated from the type registry, no file or network access, an instruction budget per step. Its exception setting must be tried on the web first ([stack](#rules-for-adding-one)).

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

## Decision: C++20 for now

- **What:** build with C++20.
- **Why:** the code uses no C++23 feature, and you have not tried three of the early compilers. Rejected: C++17, because it lacks `std::span`, concepts and designated initialisers. [Unreal requires C++20](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine); Godot's [build script](https://github.com/godotengine/godot/blob/master/SConstruct) asks for C++17.
- **How:** set `CMAKE_CXX_STANDARD 20`.
- **Impact:** you write a small `Result` type, because `std::expected` is C++23.

### C++20 here, C++23 in the dotfiles template

The engine stays on C++20; your dotfiles C++ template is C++23. They are separate: the template is a starter for a small SDL3 game (history records no reason for C++23), not the engine skeleton.

To move the engine to C++23, do all of this:

1. Supersede the decision above and update its row in [decision records](../decisions.md).
2. Set `CMAKE_CXX_STANDARD 23` in [settings.cmake](../build/build-system.md#cmake-files).
3. Change "C++20" where the design states it: the [architecture](../../architecture.md#constraints), [start here](../start-here.md), the [coding conventions](../../coding-conventions.md) and the table above.
4. Build the engine and its pinned libraries with every compiler you target: Apple clang, Emscripten's clang, and the Windows and Linux ones once they exist. None has been tried.
5. Decide whether `std::expected` replaces the engine's own `Result`.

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
| Logging and text | spdlog behind our own macros, `std::format` | own log: more to maintain; iostream: size |
| Containers and base | standard library and a few of ours | Boost, Abseil, EASTL: large, and a second vocabulary |
| Data formats | own small structs | FlatBuffers, Protocol Buffers: a generator for few types |
| Profiler | own scopes; Tracy optional | Tracy only: no web |

Dawn, SDL3 and the shader tools are [pinned](#pinned-versions); pin each of the others when adopted. yyjson's handling of type errors must be tried before adoption.

## Decision: C++ everywhere, Emscripten for the web

- **What:** one C++ code base. Emscripten compiles it for the browser; it is not a second language.
- **Why:** you are productive in C++ now, and one toolchain reaches the C and C++ libraries on both targets. Rejected: Rust with wgpu or Bevy, which you do not know; TypeScript with a web engine, which needs a wrapper for native builds; native only, which gives no web game.
- **How:** both targets build from the same files. Only `platform` and the build files differ.
- **Impact:** web CPU work took about 1.3 to 1.5 times the native time in the trial, and memory safety rests on tools and discipline. Reopen it if the web stops being the first target.

## Decision: shaders are written in HLSL

- **What:** HLSL is the only shader source language. It becomes SPIR-V, then WGSL, at build time.
- **Why:** it was your requirement, and it has a large body of examples. Rejected: writing WGSL directly, which is not HLSL.
- **How:** glslang 16.7.0, pinned, then naga. Trial Slang at step 3, with DXC and Tint as the fallback.
- **Impact:** glslang will drop HLSL input, so the compiler must change; the sources should not. Error messages point into the generated WGSL.

## Decision: prebuilt Dawn, source SDL3, installed shader tools

- **What:** the versions in [pinned versions](#pinned-versions).
- **Why:** Dawn takes long to build and publishes archives; SDL3 is small enough to build once per preset; the shader tools never ship. Rejected: building Dawn from source, and copying binaries into the repository.
- **How:** superseded for libraries by [every third-party library is a submodule](#decision-every-third-party-library-is-a-submodule).
- **Impact:** updating Dawn means updating Emscripten too.

## Decision: every third-party library is a submodule

Supersedes: the Dawn and SDL3 parts of [prebuilt Dawn, source SDL3, installed shader tools](#decision-prebuilt-dawn-source-sdl3-installed-shader-tools).

- **What:** each library the engine links, Dawn and SDL3 included, is a shallow git submodule in `vendor/` at a release tag. The pinned versions and download snippets above that fetch archives are the earlier design.
- **Why:** you chose one way for all of them on 2026-12-28. Rejected: `FetchContent`, prebuilt archives and copied source.
- **How:** `.github/scripts/check.py` refuses anything else in `vendor/` and any download in the CMake files.
- **Impact:** Dawn is built from source, which takes long and needs its own dependencies; try that before the renderer step. Tools that never ship, such as the compiler, Emscripten and the shader tools, are installed, not submodules. Emscripten's own WebGPU port still downloads on first use.

## Decision: Luau for gameplay scripts, when scripts are needed

- **What:** game logic is C++ until builds become the slow part of making a game. Then scripts are Luau.
- **Why:** Luau is sandboxed and type-checked, which suits code written by agents. The alternatives noted were Lua 5.5 and C++ only.
- **How:** `systems/script/`, compiled by the asset builder, with bindings generated from the type registry and no file or network access.
- **Impact:** Luau throws C++ exceptions by default, so its `longjmp` setting must be tried on the web first. iOS apps must ship their scripts inside the app.
