---
date: 2026-12-26
tags: [type/research, topic/game-engine, topic/architecture]
status: active
---

# Earlier Reviews and Plan

> **Context**: History: the principal review, the architecture review and the plan that the build plan replaced. Kept for their findings. Up: [Game engine](../overview.md).

**Before you read**

- **The problem:** the goal covers 2D, 2.5D and 3D, but only a 3D trial exists and the notes were not independently checked; the [high-level design](../architecture/hld.md) names modules, but not what is inside them or how the awkward cases work.
- **For:** you, before you write stage two of the [roadmap](#earlier-plan-superseded-by-the-build-plan); you, before starting code.
- **Know first:** [Architecture](../architecture/hld.md) and [Decisions](../research/stack.md); [the design](../architecture/hld.md).

## The short answer

The trial is a sound 3D rendering experiment, not yet an engine. It builds and its two tests pass. It holds 120 frames per second (FPS) here in the browser. **Nothing in it can draw a sprite, a tile map, a textured model or a line of text.** Two things need a decision now: the missing 2D path, and a shader compiler whose HLSL (High-Level Shader Language) support is being removed.

Severity means: **critical** blocks a stated goal, **high** breaks a shipped game or forces rework, **medium** will cost you later.

The layering, the render frame and the command path hold. Ten points did not: three would have broken a stated goal. Each has a fix below, and the detail is in the LLD notes. This is a design review: the engine was not changed, built or tested.

## Principal review

> [!NOTE]
> Written before the folder move on 2026-12-27. Paths and line numbers point at the [code snapshot](web-trial.md#code-snapshot). Since then: C++20, split files, and no tracing in release builds (H3). The [accepted decisions](../decisions.md) of 2026-12-27 replace its verdicts on C++23, EnTT and the unchosen game.

### Critical

### C1. The design cannot serve 2D or 2.5D yet

| Missing piece | Evidence in the code |
|---|---|
| Texture coordinates and textures | a vertex is position and normal only (`src/procedural/terrain.hpp:10-13`) |
| Alpha blending for sprites | the only blend mode is additive (`src/render/renderer.cpp:124-132`) |
| Orthographic camera | `Camera` has no projection choice; perspective is built in (`renderer.cpp:419`, `renderer.cpp:484`) |
| Rotation per object | an instance is position and one scale (`renderer.cpp:112-113`) |
| Undistorted colours | every pixel passes tone mapping, saturation boost and vignette (`shaders/post.hlsl:88-97`) |
| 2D physics, input actions, user interface, text | none exists |

The [architecture note](../architecture/hld.md) has no 2D part either. It names one physics interface for "Jolt for the sphere world". [Box2D](https://github.com/erincatto/box2d) and Jolt differ in shapes, units and queries, so do not force them behind one interface. The notes' goal also says "3D and 2.5D" and drops 2D.

### C2. The HLSL compiler is deprecated

glslang has deprecated its HLSL front end since April 2026 and will remove it at its next major version, at least 18 months after the notice.<sup>[1](https://github.com/KhronosGroup/glslang#readme "glslang README")</sup> Bug reports are no longer accepted. Maintainers describe crashes and memory faults in its parser.<sup>[2](https://github.com/KhronosGroup/glslang/issues/4210 "glslang issue 4210")</sup> The stack note did not mention this when the review was written.

Nothing is broken today. All 16 entry points convert, pass `spirv-val`, and their WGSL (WebGPU Shading Language) passes Dawn's `tint` checker. A test shader with a texture array, `discard`, a comparison sampler and `fwidth` also converts and passes.

| Way out | For | Against |
|---|---|---|
| Keep glslang 16.7.0, pinned | no work now | frozen; a `brew upgrade` will one day remove HLSL |
| [Slang](https://shader-slang.org/) | HLSL-like, writes WGSL directly, has macOS builds | its WebGPU support is still marked work in progress<sup>[3](https://docs.shader-slang.org/en/latest/external/slang/docs/user-guide/09-targets.html "Slang targets")</sup> |
| Microsoft DXC, then naga | current HLSL | its latest release has no macOS binary; SPIR-V may not convert |
| Write WGSL | one language, no converters | drops your HLSL and SPIR-V requirement |

> [!IMPORTANT]
> Run `brew pin glslang` before anything else. Then try Slang on all five shader files. That needs a download, which needs your approval.

### High

| # | Finding | Evidence | Fix |
|---|---|---|---|
| H1 | The renderer draws only its own demo world | see below | a render-data contract, then meshes, materials and transforms |
| H2 | Without the two isolation headers the page hangs on "Loading…" | served from a plain server: `DataCloneError` for `SharedArrayBuffer` | detect it and load a single-thread build |
| H3 | A packaged build would send device details and obey remote reloads | `web/shell.html:20-22`, `web/shell.html:84-95` | strip both from release |
| H4 | GPU (graphics processing unit) errors and device loss show the player nothing | `src/app/main.cpp:371-374`; no `lost` handling anywhere | on-screen message and device re-creation |
| H5 | One ball redraws the whole shadow map every frame | `renderer.cpp:512`; measured below | cache static shadows, draw moving objects apart |
| H6 | Motion judders above 60 Hz | physics steps at 60 Hz with no interpolation (`main.cpp:275-287`) | blend the last two states |
| H7 | Physics misses collisions | measured below | swept tests or Jolt; a real check for size |
| H8 | Most physics time is terrain noise, not collision | measured below | cache a height grid |

**H1 in detail.** `uploadWorld` only appends chunks, so nothing can unload or stream (`renderer.cpp:295-319`). The material comes from the instance scale: anything scaled 1.0 or less looks like terrain (`shaders/scene.hlsl:35`). Sun direction, seed, projection and wall size are repeated or hard-coded.

**H2 matters for revenue.** Emscripten states that one binary cannot serve both threaded and unthreaded cases.<sup>[4](https://emscripten.org/docs/porting/pthreads.html "Emscripten pthreads")</sup> Some game portals may not send the headers (not checked). The single-thread build has never run.

**H5 measured.** Native build on the M1 Pro, uncapped, 2560x1440, same heavy load, run twice each.

| Balls | Frame time | FPS |
|---|---|---|
| 0 | 18.9 to 19.3 ms | 52 to 53 |
| 1 | 22.8 to 23.3 ms | 43 to 44 |

The default scene has 200 balls, so the shadow cache never works in it.

**H7 measured**, as WebAssembly. A ball of radius 0.8 passes through the smallest tree in 13 of 100 starts at 90 units a second, and 67 of 100 at 240. Two balls of radius 6 stay overlapped, because the size check is an `assert` that release builds remove (`src/physics/world.cpp:98`).

**H8 measured**, WebAssembly, 4000 balls: 2.4 to 2.5 ms a step on terrain, 0.45 to 0.72 ms on flat ground. The flat run also piles balls differently, so treat the gap as approximate. Each ball evaluates the noise five times a step (`world.cpp:43-45`). This comes before "move physics to a worker" on the roadmap.

### Medium and low

| # | Finding | Evidence |
|---|---|---|
| M1 | Web and native simulate differently | same seed, 600 steps: whole-state hashes differ |
| M2 | Shader `sin` hashes differ between graphics chips | precision is stated only between −π and π<sup>[5](https://gpuweb.github.io/gpuweb/wgsl/ "WGSL specification")</sup>; `particles.hlsl:19-21` passes far larger values |
| M3 | Start-up blocks the main thread | `main.cpp:92-103`; a ray-mode height field (66 ms natively) is built even if unused (`main.cpp:332-342`) |
| M4 | Bind groups cannot be shared | `auto` pipeline layouts forbid it<sup>[6](https://gpuweb.github.io/gpuweb/ "WebGPU specification")</sup>; materials will need explicit layouts |
| M5 | Resolution scaling assumes 60 Hz | `main.cpp:119-123`: a device capped at 30 FPS would fall to half size and stay |
| M6 | Module edges are blurred | physics sits in `procedural`, with a game rule (`autoMove`); web flags ride on that library; native code is Metal only |
| M7 | Versions are not pinned | GLM is fetched without a hash (`CMakeLists.txt:12`); tools come from `brew` |
| M8 | Testing is thin | two CPU (central processing unit) tests; no renderer, shader or web test; `package.sh` runs none; only `procedural` uses `-Werror` |

Low: no back-face culling; shadows cover ±220 units of a ±336 world; `dist/` holds an older build than the source; the code README still says no phone was tested.

**What is good and should stay:**

- Simulation code without graphics includes, and a fixed time step.
- Build-time shader failure and frustum culling.
- Shared terrain normals at chunk edges.
- Tests that pass under address and undefined-behaviour sanitisers.

### The proposed architecture

Layers that point downwards are right. Three parts need change before you build it.

- **No way from `sim` to `render`.** `render` may not use `sim`, and nothing says who copies the objects across. Add a plain render-data list that the app fills each frame.
- **`Module::Attach(Engine&)` gives every module everything.** Pass each registry it needs instead. Add `Detach` only when something unloads a module at run time.
- **Jobs cannot wait on the web.** Blocking the browser's main thread means busy-waiting.<sup>[4](https://emscripten.org/docs/porting/pthreads.html "Emscripten pthreads")</sup> Design the job system to report completion, never to `join`.

Compiling modules in, with no binary plugins, is right. Do not build the interfaces until a second implementation exists.

### What 2D and 2.5D need

One renderer can serve all three if these are passes and data, not a second engine.

| Part | Design | WebGPU fact behind it |
|---|---|---|
| Sprite batcher | instanced quads read from a storage buffer, sorted by layer | 8 storage buffers per stage by default; none in vertex shaders in compatibility mode<sup>[6](https://gpuweb.github.io/gpuweb/ "WebGPU specification")</sup> |
| Atlases | texture arrays; batch by array | 256 layers and 16 sampled textures per stage by default; I found no bindless arrays<sup>[6](https://gpuweb.github.io/gpuweb/ "WebGPU specification")</sup> |
| Tile maps | chunked static buffers from [Tiled](https://github.com/mapeditor/tiled) or [LDtk](https://github.com/deepnight/ldtk) | none |
| Cameras | orthographic and perspective; pixel snapping and integer scaling | none |
| Output | 2D layers drawn after tone mapping; no vignette or dynamic resolution on pixel art | none |
| Text and interface | signed-distance fonts and textured quads first | none |

For 2.5D, add depth sorting for transparent sprites and lit sprites with normal maps only if your game needs them.

### Verdicts

| Decision | Verdict | Reason |
|---|---|---|
| Build your own engine | unproven | justified only if the engine is the goal; no game is chosen |
| C++23 | keep | the code needs nothing newer; "latest" adds nothing here |
| Web first, Emscripten | keep | both targets build from one source |
| WebGPU, no WebGL2 fallback | keep | but players on Linux Firefox, older Apple systems and some Android phones are excluded<sup>[7](https://github.com/gpuweb/gpuweb/wiki/Implementation-Status "Implementation status")</sup> |
| Dawn for native | keep | only the Mac path exists |
| HLSL through glslang | change | deprecated (C2) |
| SPIR-V in the middle, then naga | unproven | works today; naga rates its WGSL output "secondary" support<sup>[8](https://github.com/gfx-rs/wgpu/blob/trunk/naga/README.md "naga README")</sup> |
| CMake, SDL3, GLM | keep | pin GLM with a hash |
| Own sphere physics | change | use Box2D or Jolt for the first game |
| EnTT, miniaudio | keep, not built | sound choices, untested here |
| Luau | unproven | choose after the first game shows a need |
| glTF processed offline | keep | the best part of the plan |
| Dear ImGui editor | keep | tools only, never the player interface |
| Layered static modules | keep, with the three changes above | stops upward dependencies |
| No Git | changed since | the code is now a local Git repository |

### Claims in the notes that did not hold, or need care

| Note claim | What I found |
|---|---|
| Sun is static, so shadows are redrawn rarely (code comment) | false whenever a ball exists (H5) |
| Physics is the phone's problem at scale | true, but the likely cause is terrain lookups (H8) |
| "Closure compiler fails: do not use it" | the WebGPU port asks for `--closure=1` in release;<sup>[9](https://dawn.googlesource.com/dawn/+/refs/heads/main/src/emdawnwebgpu/pkg/README.md "Emdawnwebgpu README")</sup> find the failure |
| Support `EXT_meshopt_compression` | Khronos now also has `KHR_meshopt_compression`, a release candidate<sup>[10](https://github.com/KhronosGroup/glTF/tree/main/extensions/2.0/Khronos/KHR_meshopt_compression "glTF extension")</sup> |
| Licences of MIT, BSD, Zlib or Apache are safe | GitHub confirms most; read KTX-Software's per-file licences before shipping it<sup>[11](https://github.com/KhronosGroup/KTX-Software/blob/main/LICENSE.md "KTX licence")</sup> |

### What is missing before a first game

The roadmap lists most of this. These matter most and are missing or understated there.

- **A chosen game.** It decides whether 2D or 3D work comes first.
- **A release shell:** loading progress, error screen, no tracing, single-thread fallback.
- **Input actions** for keyboard, touch and gamepad. Today there is one key and mouse drag.
- **Saving, pause on hidden tab, audio unlock on first tap.**
- **A headless run with screenshot and state dump.** AI agents cannot verify a game without it.
- **A licence file** in the build, and crash reports with symbols.

### Order of work

| Step | Work | Done when |
|---|---|---|
| 1 | Name game one and pick its dimension | one page of scope |
| 2 | Pin tools; try Slang, else stay pinned and set a review date | all shaders build one chosen way |
| 3 | Release safety: H2, H3, H4 | a plain static host plays or explains |
| 4 | Measure with GPU timestamps, then fix H5, H6, H8 | before and after numbers recorded |
| 5 | Split the renderer; add render-data contract, textures, transforms, blending, cameras | the demo runs through the contract |
| 6 | Slice for game one: 2D (batcher, atlas, tile map, Box2D, text) or 3D (glTF, materials, Jolt) | one playable screen |
| 7 | Sound, saves, input actions, headless check | a level can be finished |
| 8 | Package and test on real phones and browsers | the list above passes |

### What was checked and what was not

**Verified:** both builds from a scratch folder, `ctest` and sanitisers on both tests. Also `spirv-val` and `tint` on the shaders, the web build in the app's browser, and the measurements above. The project code was not changed.

**Not verified:**

- No phone, Safari, Firefox, Android, Windows or Linux run.
- A native `-ffp-contract=off` run: the probe was killed at launch. The notes' claim about that flag stays untested.
- Judder (H6), device loss (H4) and the half-size trap (M5) come from reading the code, not from reproducing them.
- Ray and path modes, ads, portals and store rules.
- No Slang, DXC, Jolt or Box2D trial, because nothing was installed.

**Primary documents read in full:** glslang issue 4210 with all comments, the Emscripten pthreads page source, the naga README and the Emdawnwebgpu port notes shipped with Emscripten 7.0.5.

**Read in part:** the WebGPU and WGSL specification sources (searched sections). The glslang README (news, HLSL status and the build section onwards). The WebGPU section of the Slang targets page. The browser status wiki came through a summarising tool.

### Design review of the layout

A second review, on 2026-12-27, judged the proposed folder layout. It found the layer direction sound, and the rest a list of folder names. The [design](../architecture/hld.md) now answers most of it. S1 blocks a goal, S2 forces rework, S3 will hurt.

| Finding | Evidence | Where it stands |
|---|---|---|
| F1, S1: no contract between scene and renderer | the renderer takes demo objects | render frame, designed |
| F2, S1: rendering has no structure | modes are an enum the demo cycles | `gpu`, pass list, paths, designed |
| F3, S1: the player cannot run your games | the runtime includes the demo | `engine_add_game`, designed |
| F4, S1: no public SDK (software development kit) | headers include WebGPU | public `include/` and `engine::` targets, designed |
| F5, S1: commands live in the editor | agents would link the editor | `framework/Control`, designed |
| F6, S1: no reflection or serialisation | absent from the proposal | `foundation/Reflect`, designed |
| F7, S1: nothing supports several writers | hand-kept module lists, no checks | Git done; layer test and CI (continuous integration) open |
| F8, S2: no threading model | only world generation uses threads | jobs and fixed frame order, designed |
| F9, S2: layers are folders, not rules | only CMake targets enforce anything | one target per module and a table test, designed |
| F10, S2: platform split by operating system | SDL3 covers window and input | `sdl`, `web`, `headless` back ends, designed |
| F11, S2: asset pipeline half there | no shared format or ID | `foundation/Formats`, designed |
| F12, S2: whole subsystems missing | the proposal tree | [listed](../architecture/01-today-the-trial-is-not-this.md#subsystems-not-yet-designed), not designed |
| F13, S2: build kinds undefined and wrong | `sanitize` drops `assert` (`world.cpp:98`) | five kinds designed; fault not fixed |
| F14, S2: graphics types leak upwards | public headers include WebGPU | only `gpu` includes it, designed |
| F15, S2: HLSL compiler will be removed | glslang deprecation | open: trial DXC with Tint, or Slang, behind `tools/shader_compiler` |
| F16, S3: not the latest C++ | the code is C++20 | closed: [C++20 accepted](../research/stack.md#decision-c20-for-now) |
| F17, S3: overlapping tool folders, unpinned downloads | GLM fetched without a hash | `cmake/`, `scripts/`, `tools/`, `third_party/`; hashes open |
| F18, S3: two shader pipelines | `editor/shaders` beside the renderer's | one `engine_add_shaders()` for both, not built |

Modules are listed explicitly in CMake: see [the build decision](../build/build-and-ship.md#decision-cmake-with-a-python-front-script). Two later reviewers changed the render contract and dropped the sorting graph; the [design](../architecture/hld.md) is current.

It checked the trial's build files and main headers, and parts of four engines. It built nothing and compiled no interface.

### References

| # | Source | Kind | What it backs | Cited in |
|---|---|---|---|---|
| 1 | [glslang README](https://github.com/KhronosGroup/glslang#readme) | project doc | deprecation | C2 |
| 2 | [glslang issue 4210](https://github.com/KhronosGroup/glslang/issues/4210) | maintainer discussion | reasons, parser faults | C2 |
| 3 | [Slang targets](https://docs.shader-slang.org/en/latest/external/slang/docs/user-guide/09-targets.html) | project doc | WebGPU status | C2 |
| 4 | [Emscripten pthreads](https://emscripten.org/docs/porting/pthreads.html) | official doc | headers, blocking | High, architecture |
| 5 | [WGSL specification](https://gpuweb.github.io/gpuweb/wgsl/) | specification | `sin` precision | M2 |
| 6 | [WebGPU specification](https://gpuweb.github.io/gpuweb/) | specification | limits, layouts | M4, 2D |
| 7 | [Implementation status](https://github.com/gpuweb/gpuweb/wiki/Implementation-Status) | project wiki | browser support | Verdicts |
| 8 | [naga README](https://github.com/gfx-rs/wgpu/blob/trunk/naga/README.md) | project doc | support tiers | Verdicts |
| 9 | [Emdawnwebgpu README](https://dawn.googlesource.com/dawn/+/refs/heads/main/src/emdawnwebgpu/pkg/README.md) | project doc | closure flag | claims |
| 10 | [meshopt extension](https://github.com/KhronosGroup/glTF/tree/main/extensions/2.0/Khronos/KHR_meshopt_compression) | specification | release candidate | claims |
| 11 | [KTX-Software licence](https://github.com/KhronosGroup/KTX-Software/blob/main/LICENSE.md) | licence | mixed licences | claims |

## Architecture review

### The system on one page

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    Src[source art and text] --> Tools[tools: cook and pack]
    Tools --> Packs[(packs and manifest)]
    Game[game project] --> Exe[player or editor]
    Engine[engine modules] --> Exe
    Packs --> Exe
    Exe --> Os[browser, macOS, Windows, Linux]
```

Tools turn source files into packs. The engine and a game link into one program, which reads the packs.

```mermaid
%%{init: {"flowchart": {"curve": "linear"}} }%%
flowchart LR
    In[input and commands] --> Sim[fixed steps]
    Sim --> Upd[update]
    Upd --> Bind[bindings fill RenderFrame]
    Bind --> Draw[renderer]
    Draw --> Gpu[gpu]
```

One frame moves in one direction, so each stage can be measured, replaced and tested alone.

| Quality you asked for | Where the design delivers it |
|---|---|
| Scales without rewrites | [scaling](../build/performance.md#cheap-now-expensive-later) |
| Renderer can be changed | [renderer](../lld/renderer.md) |
| Safe code, no leaks | [C++ rules](../rules/cpp-rules.md), [rules for Claude](../../../.claude/rules/engine/engine.md), [safety and testing](../build/safety-and-testing.md) |
| Fast | [performance](../build/performance.md), [assets](../lld/formats.md) |
| Debuggable | [diagnostics](../lld/debug.md) |
| Buildable on four platforms | [build system](../build/build-system.md), [folder layout](../architecture/layout.md) |

### Findings that would break a goal

| Finding | Effect | Fix |
|---|---|---|
| The layer rule allows any dependency inside one layer | `physics` could use `renderer` and the build would pass | [one allowed-list file](../build/build-system.md#cmakemodulerulescmake) |
| `renderer` depends on `assets` | a second renderer must also copy asset wiring | [bindings feed the renderer](../lld/renderer.md#decision-the-renderer-knows-data-not-assets) |
| A web "write then rename" lands in memory only | a player's save disappears on reload | [platform storage has a commit step](../lld/services.md#saving-on-the-web) |

### Findings that would cause rework

| Finding | Effect | Fix |
|---|---|---|
| Proposed [nlohmann/json](https://json.nlohmann.me/home/exceptions/) calls `abort()` when exceptions are off | a bad file kills the game instead of returning an error | [yyjson](../research/stack.md#decision-libraries-chosen-and-rejected) |
| `RenderFrame` holds cameras, and `Render` also takes views | two sources for one camera | [views own cameras](../lld/renderer.md#the-public-api) |
| `Command::Apply` returns a value but "may reply later" | screenshots and loads cannot be expressed | [commands return a ticket](../lld/control.md#commands) |
| CPU copies are freed after upload | generated meshes cannot be rebuilt after a lost device or renderer swap | [every resource names its source](../lld/renderer.md#switching-at-run-time) |
| The web build allows memory growth with threads | Emscripten warns that it is slow, and a phone tab can be killed | [fixed memory per platform](../build/performance.md#memory) |
| File names are `snake_case` | your rule is now `PascalCase` for C++ | [naming](../rules/cpp-rules.md#decision-pascalcase-c-files-and-module-folders) |
| World positions are 32-bit floats with no origin rule | large worlds jitter | [decide the origin early](../build/performance.md#decision-positions-are-a-cell-and-an-offset) |

### Checks that would not have worked

These were tried on this Mac with Apple clang 21 on 2026-12-27.

| Planned check | Finding | What the design does instead |
|---|---|---|
| Leak detection by sanitiser | not supported on Apple silicon | Web and Linux builds do it; `leaks` on Mac |
| Fuzzing each parser | Apple clang ships no libFuzzer library | replay saved inputs locally, fuzz on Linux |
| A canary test marked `WILL_FAIL` | a crash still fails the test | a small runner expects the crash |

The third point matters most. A check that silently does nothing is how the old `sanitize` preset lost its assertions.

### Second review

An independent agent read the notes and reported 20 faults, two blocking, plus five minor ones. All were fixed the same day.

| Fault found | Fix |
|---|---|
| Root CMake built no game, tools or threaded web | [root file and flags](../build/build-system.md#cmake-files) |
| `Renderer` sketch would not compile | [destructor and `Result`](../lld/renderer.md#the-public-api) |
| `PRIVATE_DEPENDS` slipped past the table | [module check](../build/build-system.md#cmakeenginemodulecmake) |
| Path hiding matched nothing; no compiler chosen | [configurations](../build/build-system.md#cmakeconfigurationscmake) |
| No route for shaders, replacement or off-screen geometry | [renderer API](../lld/renderer.md#the-public-api) |
| The first-game module list missed four parts | [what exists first](../architecture/layout.md#what-exists-first) |

The corrected snippets have not been compiled or run.

### Can a new agent start from these notes?

A second agent, given only this folder, planned [step 0](../plan/build-plan.md#step-0-skeleton-and-checks). It could plan it, but not build it as written: it found 21 gaps, six of which would stop the build or make a check prove nothing.

| Gap group | Fix |
|---|---|
| Missing presets, files and file bodies | [step 0](../plan/build-plan.md#step-0-skeleton-and-checks), [test and warning files](../build/build-system.md#cmakeenginetestcmake-and-warningscmake) |
| A bounds canary that could never pass | it now checks what must not be printed |
| Unpinned test library, unlocated cache and toolchain file | [step 0](../plan/build-plan.md#tools-cache-and-checks), [presets](../build/build-system.md#presets) |
| Old names still in the high-level design | marked superseded |

The fixes were not tested with another fresh agent. The test library's hash is recorded at first download, so the first fetch is trusted.

### What held up

- Three layers with one target per module.
- A plain `RenderFrame` between scene and renderer.
- Edits only through commands, between frames.
- Games as separate projects, and handles between modules.

### What is still not designed

Networking, skeletal animation, the script bindings and audio mixing wait for a game that needs them. Guessing them now would fix the wrong shapes. [Coverage](../plan/coverage.md) lists your open choices.

## Earlier plan (superseded by the build plan)

The [principal review](#order-of-work) proposed another order. The [build plan](../plan/build-plan.md) replaces both.

### Goal

Build the designed engine in small steps, each with a clear finish.

### Next, in order

**Superseded** by the [build plan](../plan/build-plan.md), which has the current order. The table below is history.

Design only for now: on 2026-12-27 you asked for no new code until you say so. [Game one is a small 2.5D game](../overview.md#decision-a-small-25d-game-first).

| Step | Work | Done when |
|---|---|---|
| 1 | fix the `sanitize` preset; add `debug` and `development` | assertions run under the sanitisers |
| 2 | `core`, `engine_add_module` with explicit sources, layer test, global flags, pinned dependency cache, `engine.py` | a wrong dependency stops the build |
| 3 | `gpu` and `RenderFrame`; asset upload; move the demo out through `ENGINE_DIR` | the demo builds as its own project |
| 4 | build and run on Windows and Linux | both run the sample in CI (continuous integration) |
| 5 | `reflect`, `scene`, `control`, `bindings`, headless run, `--json`, screenshot | a scene loads and saves unchanged |
| 6 | render paths, then ray and path tracing | frame rates match today's |
| 7 | assets and packaging, then editor, then agent server | a packaged game runs on a phone |
| 8 | UI (user interface), scripting, audio, services | game one needs them |

Before step 3, design materials, bind groups and the points where effects plug in. The editor, agent server, services and your own UI language stay in the design, and are built after what game one needs.

Measuring the phone and levels of detail stay open from the trial; do them when game one needs them.

### Needed before a game ships

- Skeletal animation, touch controls and input remapping.
- Save versioning, screen notches and sizes, localisation and accessibility.
- Memory limits, tab suspension and shader warm-up to avoid stutter.
- Crash reports, a licence inventory and a device test list.

### Changing a library later

Write down the failure first: a profile, a bug that cannot be fixed upstream or a missing feature. Try configuring, upgrading or patching. Then run old and new on the same replays, switch and delete the old one.

### Handover prompt

The old prompt worked on the trial and is superseded. To hand the work over, paste this:

```text
Read start-here.md in the game-engines folder under projects in
~/Desktop/second-brain and follow it. Do not write code until I ask.
```

### Links

- [Design](../architecture/hld.md), [build](../build/build-and-ship.md) and [principal review](reviews.md).

### Open questions

| Question | Why it matters |
|---|---|
| What is the 2.5D game about? | it fixes the physics and interface needs |
| Single player or multiplayer? | it changes the entity design |
| How many hours a week? | it sets what is realistic |

## Key takeaways

- 2D and 2.5D need textures, blending, cameras and a render-data contract before any game.
- Your HLSL compiler is on a removal clock: pin it now and trial a replacement.
- Fix release safety before sharing a build: headers, tracing, error messages.
- Two cheap wins: stop redrawing static shadows, and cache terrain heights for physics.
- Choose the game first; it sets the order of everything after step 4.
- Enforce the dependency table itself, not only the layers.
- Prove every safety check with a planted fault.
- On the web, a file is not saved until storage confirms it.
