---
title: "Web trial: what the first build measured"
description: "What the web trial does, what it measured, what its traces record, how to build it and what is weak."
updatedAt: 2026-12-28
---

# Web trial: what the first build measured

> **Context**: What the web trial does, what it measured, what its traces record, how to build it and what is weak. Up: [start here](../start-here.md).

This note records a finished trial. Its facts are about `~/Desktop/products/web-3d-engine`, not about the new engine, and it is out of date on purpose.

## The short answer

The normal scene holds 60 frames per second on the iPhone and 120 on the M1 Pro. The first limits are ray modes at full resolution and physics with thousands of balls.

## Where it stands

The code moved into engine modules on 2026-12-27; the numbers below were measured before the move. It lives in `~/Desktop/products/web-3d-engine`, is a local Git repository, and has its own README.

| Item | State |
|---|---|
| A [web trial](web-trial.md) | built and measured on an iPhone and an M1 Pro |
| Web trial code (the new engine is not started) | engine modules, a demo game and a runtime; C++20; local Git repository, no remote |
| Release web build | no tracing or remote control; not yet tested on a phone |
| Rendering, ray modes, sphere physics | working |
| Entities, scripts, audio, asset loading, streaming | not built |
| Where games live | separate projects; the demo has not moved out yet |
| [The design](../../architecture.md) | written 2026-12-27, mostly not built; each choice's state is in [decision records](../decisions.md) |
| Which game is made first | a small 2.5D one, not yet described |

### What has been done

| Date | Done | Record |
|---|---|---|
| 2026-12-26 | web trial built, benchmarked natively and on the web, and traced on an iPhone and a Mac | [web trial](web-trial.md) |
| 2026-12-26 | first independent review of the code and notes | its order of work was replaced by the [build plan](../plan/build-plan.md) |
| 2026-12-27 | trial code moved into layered engine modules, before you asked for design only | [today's layout](#what-the-trial-lacks) |
| 2026-12-27 | local Git repository, first commit `0144a79`; old build output moved to the Trash | [decision](../build/build-and-ship.md#decision-the-code-is-a-local-git-repository) |
| 2026-12-27 | reference engines analysed, and a second review of the proposed layout | [comparisons](stack.md#how-the-sampled-engines-compare) |
| 2026-12-27 | these notes rewritten around the design | this folder |
| 2026-12-27 | two more reviewers agreed changes to the design | [design](../../architecture.md) |
| 2026-12-27 | unproven design points checked against official sources; six corrected | [verification](research.md#how-it-was-checked) |

The pre-move code backup went to the Trash on 2026-12-27; the trial source is in `~/Desktop/products/web-3d-engine`.

**Designed only:** the three layers, `gpu` and render frame, render paths, `bfrost.py`, commands and type descriptions, scenes, editor, agent server, game packaging, Windows and Linux. No code has changed since the first commit.

### What the trial lacks

The trial has `engine/{core,platform,render,physics,procedural,app}`, `games/demo`, `runtime`, `tools` and `tests`; C++20, Mac and web; local Git repository on `develop`, no remote.

| Gap | Effect |
|---|---|
| The renderer takes demo objects (`setBalls`, `uploadHeightfield`) | no other game can use it |
| Public headers include WebGPU types | graphics details leak upwards |
| The demo sits inside the engine | game code and engine code mix |
| The `sanitize` preset builds as Release | `assert` is removed, so it catches less than it should |
| Compiler flags, window code and the packager fit Mac and web only | Windows and Linux cannot build yet |

## Main findings

| Finding | Detail |
|---|---|
| The web build runs on an iPhone | WebGPU and worker threads both work, with no errors in any run |
| The normal scene holds 60 FPS on the phone | 0.3 million triangles, 16 thousand particles, 200 balls |
| The phone drops below 60 FPS between two tested loads | 60 FPS at 0.7 million triangles, 41 at 1.4 million |
| Half resolution rescues the ray modes on the phone | path tracing went from 9 to 60 FPS |
| The Mac holds 60 FPS up to about 3 to 4 million triangles | 30 to 38 FPS at about 9 million with everything on |
| Physics becomes the phone's problem at scale | 7 ms a frame at 3000 balls, 29 ms at 4000 |

The raw traces are not kept here.

## What it draws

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

## How the trial works

### Building

C++ (now C++20) is compiled to WebAssembly by Emscripten. Shaders are written in HLSL (High-Level Shader Language), converted to SPIR-V by glslang and then to WGSL (WebGPU Shading Language), the browser's shader language, by naga. The same source also builds a Mac app.

### One frame in the normal view

The world is generated on worker threads at start. Chunks outside the view are skipped. Resolution drops automatically when frames are late.

### Ray and path tracing

Both are compute shaders that march rays over the terrain height map and intersect five spheres. Browsers expose no ray tracing hardware. Trees and balls are not included.

| Mode | How it looks |
|---|---|
| Ray traced | one ray per pixel: hard shadows, mirrors and glass, clean at once |
| Path traced | random bounces averaged over frames: soft light, noisy until the camera rests |

### Physics

Our own small sphere engine: gravity, ground, walls, ball against ball, ball against tree, in fixed steps of one sixtieth of a second. Stopped balls get a kick so the scene keeps moving. It has native tests.

### Controls and settings

The button or the `P` key cycles the three modes, and dragging turns the camera. The page address sets the load: `balls`, `gravity`, `bounce`, `grid`, `res`, `props`, `sides`, `particles`, `shadow`, `trace`, and the switches `ray`, `path`, `fixed` and `live-shadows`. `ramp=1` steps through five loads in the `web-dev` build.

### Testing on a phone

Testing needs the `web-dev` build. A local server sends the headers that browser threads need, and an ngrok tunnel gives it an HTTPS address, which phones require for WebGPU. The page checks a small `control.json` file every three seconds and loads whatever settings it names, so the Mac can drive the phone. Only someone with access to the Mac can write that file.

```bash
python3 source/tools/dev/serve.py build/site 8080
```

This serves the folder with the two headers.

```bash
ngrok http 8080
```

This gives the local server an HTTPS address.

Serve the `build/site` folder only, because the build folder holds local file paths. Full commands are in [build and ship](../build/build-and-ship.md).

## Test results

After the move, native heavy-load frame rates on the M1 Pro matched: 65 before and after, ray 120, path 54. The phone was not retested.

### iPhone, automated series

iOS 27.3, Chrome (which uses Safari's engine), 780x1350, about five minutes. The Mac changed the settings remotely. No run reported an error.

| Run | Scene | Median FPS | Slow frames (p95) | Physics |
|---|---|---|---|---|
| Normal | 0.3 M triangles, 16 k particles, 200 balls | 60 | 17 ms | under 1 ms |
| Ray traced, 1280 | terrain and five spheres | 41, started at 60 | 25 ms | off |
| Path traced, 1280 | same | 9 | 113 ms | off |
| Path traced, 640 | same | 60, started at 25 | 17 ms | off |
| Ray traced, 640 | same | 60 | 17 ms | off |
| Load 2 | 1.4 M triangles, 500 k particles, 2000 balls | 41 | 24 ms | 3 ms |
| Load 3 | 2.4 M triangles, 1 M particles, 3000 balls | 24 | 40 ms | 7 ms |
| Load 4 | 5.4 M triangles, 1.5 M particles, 4000 balls | 10 | 103 ms | 29 ms |
| Normal again | as the first run | 60 | 17 ms | under 1 ms |

`1280` and `640` are the longest side of the traced image, which is then stretched to the screen.

- The normal scene recovered fully after the heavy runs.
- Load settings changed triangles, particles and balls together, so these runs do not say which one costs most.
- Below 60 FPS the physics catches up with several steps in one frame, which inflates its cost per frame.

### iPhone, by hand, earlier

| Run | Result |
|---|---|
| Normal | 60 FPS |
| Ray traced, 1280 | 59 to 60 FPS, unlike the 41 in the series |
| Path traced, 1280 | 24 falling to 11 FPS |
| 0.7 M triangles, 200 k particles, 1000 balls | 60 FPS |

The gap between the two ray traced readings may be heat. It was not measured.

### M1 Pro Mac

The screen caps the frame rate at 120. Window sizes differed and the machine was busy, so read these as ranges.

| Visible triangles | Particles | Pixels | FPS | Browser |
|---|---|---|---|---|
| 0.4 M | 16 k | 2048x1536 | 120 | built-in |
| 2.1 M | 200 k | 1346x1884 | 120 | built-in |
| 3.0 M | 200 k | 2048x1536 | 93 to 103 | built-in |
| 3.2 M | 200 k | 2976x2006 | 87 | Chrome |
| 4.1 M | 500 k | 1346x1884 | 74 | built-in |
| 3.2 M | 2 M | 2976x2006 | 40 (23 with an 8192 shadow map) | Chrome |
| 6.6 M | 500 k | 2048x1536 | 25 | built-in |
| 6.5 M | 2 M | 2976x2006 | 16 | Chrome |
| 12.3 M, shadows redrawn each frame | 1 M | 1346x1884 | 18 | built-in |
| 8.5 to 9.4 M with 5000 balls | 1 M | 2048x1536 | 30 to 38 | built-in |

| Mode, traced 1280 wide at 2048x1536 | FPS |
|---|---|
| Ray traced | 80 to 120 |
| Path traced | 37 to 40 |

| Balls, light scene | Physics a frame | FPS |
|---|---|---|
| 200 | under 1 ms | 120 |
| 2000 | 1 to 2 ms | 115 to 120 |
| 5000 | 3 to 4 ms | 120 |

### Size and start-up

| Measure | Result |
|---|---|
| Download, Brotli | 214 KB program and 48 KB script, with physics and ray modes |
| Program file, uncompressed | 912 KB |
| World generation | 17 to 43 ms on the Mac, 78 to 89 ms on the iPhone, up to 289 ms for larger worlds |

## What the traces collect

### Where it goes

The page sends each event to the local server on your Mac, which adds one line to `build/traces.jsonl`. Nothing goes to an analytics service. The tunnel service, ngrok, carries the traffic, so it sees each visitor's network address even though the log does not keep it.

### Every event

| Field | Meaning |
|---|---|
| `session` | six random characters, new on every page load |
| `type` | `device`, `log`, `warn`, `error` or `visibility` |
| `at` | time in UTC |
| `query` | the settings in the page address, which name the test run |
| `data` | the content, described below |

### Device event, once per page load

| Field | Example from the iPhone | What it tells you |
|---|---|---|
| `userAgent`, `platform` | iPhone, iOS 27.3, Chrome | system and browser |
| `cores` | 4 | processor threads the browser reports |
| `memoryGb` | not sent by the iPhone | device memory, where the browser shares it |
| `screen`, `pixelRatio` | 390x844 at 3 | screen size and density |
| `touch` | 5 | touch points; 0 on the Mac |
| `isolated` | true | worker threads can run |
| `webgpu` | true | the graphics interface exists |
| `gpu` | apple | graphics adapter, which Apple keeps vague |
| `features` | 19 names, including `timestamp-query` and `shader-f16` | optional graphics abilities |
| `limits` | 1 GB buffers, 16384 textures | the largest sizes allowed |

On Chromium browsers for computers and Android it also asks for the model, system version and processor type.

### Log events

The program prints a line when the world is ready, then one line every two seconds. The first 30 frames are left out.

```text
world generated in 81 ms on 4 thread(s)
fps 59.9 | avg 16.69 ms | p95 17.00 ms | 780x1350 @ 1.00 | 336555 triangles | 16384 particles | 200 balls, physics 0.0 ms
```

The first line reports start-up; the second repeats every two seconds.

| Part | Meaning |
|---|---|
| `fps`, `avg` | frames per second and mean time per frame over the two seconds |
| `p95` | 95 of every 100 frames were at least this fast; it shows stutter |
| `780x1350 @ 1.00` | pixels drawn, and the automatic resolution scale |
| `triangles` | triangles sent for the parts of the world in view |
| `physics` | processor time of the last frame's physics, coarse in browsers (about 1 ms) |

The ray modes replace the last three parts with `ray traced` or `path traced, N samples`.

### Other events

| Type | When |
|---|---|
| `error`, `warn` | a script error, a rejected promise or a graphics error |
| `visibility` | the page was hidden or shown, which explains gaps and low readings |

### Example record

```json
{"session":"cb7jz1","type":"log","at":"2026-12-26T16:16:52.757Z","query":"?&run=normal","data":"fps 59.9 | avg 16.69 ms | p95 17.00 ms | 780x1350 @ 1.00 | 336555 triangles | 16384 particles | 200 balls, physics 0.0 ms"}
```

One line of the log file holds one record like this.

### Not collected

| Missing | Effect |
|---|---|
| Name, location, network address, cookies, what you touched, screen images | nothing identifies the person beyond the device description |
| Graphics processor time | cannot tell whether the processor or graphics is the limit |
| Memory use, temperature, battery | heat is guessed from falling frame rates, never measured |
| A crash report | a crashed page only stops sending |

Anyone who has the link can add records, so treat the log as test data. Each record is capped at 16 KB and the file at 20 MB.

## Known limits

### Weak

| Limit | Effect |
|---|---|
| No levels of detail | distant trees cost as much as near ones |
| Physics runs on the main thread | it delays drawing at thousands of balls |
| Spheres only in physics | no boxes, joints or rotation; very fast balls can pass through |
| Ray modes draw only terrain and five spheres | not the same scene as the normal view |
| Full-resolution path tracing on a phone | 9 to 12 FPS |
| Fixed 1280 default for traced images | phones need 640, and nothing picks it automatically |

### Untested

| Area | State |
|---|---|
| Android, Windows, Linux | no device has reported |
| Safari itself | the iPhone used Chrome, on the same engine |
| Sessions longer than a few minutes | heat and memory unknown |
| Mac app picture | runs, never looked at |
| Single-thread web build | ran at 120 FPS in a desktop browser on 2026-12-27 |

### Not built

Audio, scripting, asset loading, streaming a large world, networking and advertising.

## Native against web benchmark

Source: terrain and physics, one thread. Built with `-std=c++23 -O3 -flto` against `code/src` (the layout before the move) and GLM, natively with clang and for the web with `em++ -msimd128`, run with Node. Results are in [stack](stack.md#native-c-or-emscripten).

## Set up and build the trial

Code: `~/Desktop/products/web-3d-engine`. The layout is in [architecture](#what-the-trial-lacks).

### Tools

| Tool | Version used | Needed for |
|---|---|---|
| Xcode command line tools | Apple clang 21 | Mac build |
| CMake | 4.5.2, at least 3.28 | every build |
| Python | 3.10 or newer | shader step, local server |
| Emscripten | 7.0.5 | web build |
| glslang | 16.7.0 | HLSL (High-Level Shader Language) to SPIR-V |
| naga | 31.0.1 | SPIR-V to WGSL (WebGPU Shading Language); needs Rust's `cargo` to install |
| SDL3 | 3.4.22 | Mac build; the web build fetches its own |
| Dawn release | v20261225.195847 | Mac build |
| ngrok | 3.39.17 | phone testing only |

GLM 1.0.1 is downloaded by CMake on the first build.

### Set up once

```bash
brew install cmake emscripten glslang sdl3
```

Homebrew installs compilers and libraries; then:

```bash
cargo install naga-cli
```

For the Mac build, download the macOS Release archive from [Dawn's releases](https://github.com/google/dawn/releases) and unpack it in `third_party/`.

### Web, for players

```bash
./tools/packager/package.sh
```

Builds without traces or remote control; writes `dist/web-3d-engine-web.zip` for a static host.

### Web, for testing

```bash
emcmake cmake --preset web-dev
```

Then compile:

```bash
cmake --build --preset web-dev -j8
```

```bash
mkdir -p build/site && cp build/web-dev/index.{html,js,wasm} build/site/
```

Only these three files are served, so local paths stay private.

```bash
python3 source/tools/dev/serve.py build/site 8080
```

Open `http://127.0.0.1:8080/`. This build sends traces and obeys `control.json`; never give it to players.

### Mac and tests

```bash
cmake --preset mac
```

```bash
cmake --build --preset mac -j8
```

```bash
ctest --preset mac
```

This runs the tests; run it after every change.

```bash
./build/mac/bin/engine
```

The `sanitize` preset builds the same with address and undefined-behaviour checks.

### On a phone

Phones need HTTPS for WebGPU. With the local server running:

```bash
ngrok http 8080
```

Open the address it prints. Anyone who has it can load the page and add to the trace log, so stop it after testing. See [what the traces collect](#what-the-traces-collect).

### Measured build times, M1 Pro

| Build | Time |
|---|---|
| Web, clean | 9 s |
| Web, after one source file changed | 6 s, mostly link-time optimisation |
| Mac, clean | 5 s |
| Download size, Brotli | 214 KB program and 48 KB script |

The clean builds used an empty build folder with tools and Emscripten's caches already present, so a first ever build takes longer.

### Problems met and their fixes

| Problem | Fix |
|---|---|
| `Threads::Threads` not found with Dawn | find the Threads package before Dawn |
| GLM headers fail as errors on the web | fetch GLM as a system dependency |
| Closure compiler fails | it needs Java 21; with it, release builds should pass `--closure=1` |
| Threads do not start in the browser | serve the two isolation headers, or configure with `-DBFROST_THREADS=OFF` |
| Release page says headers are missing | set both headers on the host, or build without threads |
| Page shows no WebGPU support | use a current browser; iOS 26 or later |
| Local paths visible through the tunnel | serve `build/site`, never `build/web` |

### Other platforms, not tried

| Target | Needs | Watch for |
|---|---|---|
| Android | Android Studio, NDK r28 or newer | pausing destroys the drawing surface; 16 KB memory pages |
| iOS | Xcode and a developer account | Xcode 27.3 now answers on this Mac |
| Windows | Visual Studio Build Tools | build in CI and test on real hardware |

## Decision: fix the sanitiser build first

This is about the old trial only. The new engine starts at [step 0 of the build plan](../plan/build-plan.md#step-0-skeleton-and-checks), which has this right from the start.

- **What:** when code work resumes, the first task is making the `sanitize` preset keep assertions.
- **Why:** today it passes while checking less than it should. It was chosen for you, is not among the [accepted records](../decisions.md) and so stays a proposal.
- **How:** follow the build types under [build kinds](../build/build-system.md#build-kinds).
- **Impact:** an assertion may start failing.
