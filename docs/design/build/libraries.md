---
title: "Dawn, SDL3 and shader tools: design"
description: "How the engine pins and consumes Dawn (the WebGPU library), SDL3 and the shader tools glslang and naga."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Dawn, SDL3 and shader tools: design

> **Context**: How the engine pins and consumes Dawn (the WebGPU library), SDL3 and the shader tools glslang and naga. Up: [Blackfrost](../overview.md). The pin file and the cache are in [build system](build-system.md#libraries).

> [!NOTE]
> **Not yet reviewed by the owner.** Nothing here has been built from these pins.

## The short answer

Dawn: prebuilt for Mac, inside Emscripten on the web, one release. SDL3: one pinned source archive, built for both. Shader tools: installed and version-checked, not downloaded.

| What | Version | Mac | Web | Licence |
|---|---|---|---|---|
| Dawn | release `v20261105.214757` | prebuilt static library | port inside Emscripten 7.0.5 | BSD-3-Clause |
| SDL3 | 3.4.22 | built from source | built from the same source | Zlib |
| glslang | 16.7.0 | installed tool | runs on the host | [several](https://github.com/KhronosGroup/glslang/blob/main/LICENSE.txt) |
| naga-cli | 31.0.1 | installed tool | runs on the host | MIT or Apache-2.0 |

SDL3 is needed from step 2; Dawn and the shader tools from step 3.

## Dawn

The `libraries.json` entry has one archive per platform instead of one `url`:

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
  add_library(engine_dawn INTERFACE)
  target_compile_options(engine_dawn INTERFACE --use-port=emdawnwebgpu)
  target_link_options(engine_dawn INTERFACE --use-port=emdawnwebgpu)
  add_library(dawn::webgpu_dawn ALIAS engine_dawn)
else()
  find_package(Threads REQUIRED GLOBAL)      # Dawn's targets link Threads::Threads
  find_package(Dawn REQUIRED CONFIG PATHS "${dawn_dir}" NO_DEFAULT_PATH GLOBAL)   # a game links it too
endif()
```

- The Emscripten 7.0.5 port file names `v20261105.214757`, so native and web share one `webgpu.h`. **Change the two pins together.**
- The one `Release` library serves every build kind. Sanitised engine code linked to it is untried.
- Intel Macs are not supported: there is no `x86_64` entry until one is needed.
- Windows and Linux archives are added at step 11.

## SDL3

A normal entry, with the [3.4.22 source archive](https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz) and the `sha256` GitHub shows for it, `60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427`.

```cmake
set(SDL_SHARED OFF CACHE BOOL "")
set(SDL_STATIC ON CACHE BOOL "")
set(SDL_TEST_LIBRARY OFF CACHE BOOL "")
if(EMSCRIPTEN AND ENGINE_THREADS)
  set(SDL_PTHREADS ON CACHE BOOL "")
endif()
FetchContent_MakeAvailable(sdl3)     # platform links SDL3::SDL3-static privately
```

SDL documents [building it with `emcmake`](https://github.com/libsdl-org/SDL/blob/release-3.4.22/docs/README-emscripten.md). The engine's flags apply to it, as they are set before any library.

Rejected: Emscripten's SDL3 port, which is 3.4.2 in Emscripten 7.0.5 and so differs from the Mac; Homebrew's copy, which is not pinned.

## Shader tools

`engine_add_shaders` runs HLSL to SPIR-V with `glslangValidator`, then SPIR-V to WGSL with `naga --keep-coordinate-space`, as the trial's [shader script](../history/web-trial.md#code-snapshot) does. Both run on the host, so they are not in `libraries.json`; their versions are constants in `commands/doctor.py`.

```bash
brew install glslang
brew pin glslang
cargo install naga-cli --version 31.0.1 --locked
```

`doctor` fails on any other version and prints the install line. `brew pin` keeps the installed version from being upgraded; it does not choose an older one on a new machine, so there you install [glslang 16.7.0](https://github.com/KhronosGroup/glslang/releases) yourself. [Slang](../research/stack.md) stays a trial, because glslang is dropping HLSL.

## Not verified

- The trial built the web target with the port. Whether its Mac code compiles against this Dawn release is not checked: its local archive is `v20261225.195847`.
- SDL3 3.4.22 built from source for the web has not been tried; the trial used the port.
- That CMake carries the port's link option through `gpu` to the program has not been tried.

## Decision: prebuilt Dawn, source SDL3, installed shader tools

- **What:** the table above.
- **Why:** Dawn takes long to build and publishes archives; SDL3 is small enough to build once per preset; the shader tools never ship. Rejected: building Dawn from source, and copying binaries into the repository.
- **How:** `engine.py fetch` unpacks into the shared cache, as for every [library](build-system.md#libraries).
- **Impact:** updating Dawn means updating Emscripten too.

## Key takeaways

- A tool version is checked, not assumed.
