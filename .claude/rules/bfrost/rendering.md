---
description: renderer and graphics device boundaries, GPU resources and HLSL; use when changing gpu, renderer or shader code.
paths:
  - "source/engine/systems/renderer/**"
  - "source/adapters/openGl/**"
  - "source/adapters/raylib/**"
  - "**/*.hlsl"
---

# Rendering and Shaders

The `renderer` and graphics device boundaries, and HLSL compiled to SPIR-V, then GLSL ([decision 99](../../../docs/design/modules/renderer.md#decision-hlsl-shaders-compiled-through-spir-v-at-build-time)). The graphics API is OpenGL 4.1 and WebGL 2 ([own renderer](../../../docs/design/modules/own-renderer.md), not built). Part of the [engine rules](bfrost.md).

**Does not govern:** C++ GPU structs ([C++](cpp.md), TYP-07), allocation in a frame ([runtime](runtime.md)).

Design: [own renderer](../../../docs/design/modules/own-renderer.md), [renderer](../../../docs/design/modules/renderer.md), [shader tools](../../../docs/design/research/stack.md#shader-tools), [build system](../../../docs/design/build/build-system.md#shaders-and-games).

## Folder layout

```text
source/engine/systems/renderer/
  include/renderer/  renderer.h  device/     (device/ not built)
  src/      (not built)
source/adapters/openGl/              GLFW and OpenGL (not built)
source/shaders/                      the engine's shaders
games/<name>/shaders/                a game's own
  common/                            shared lighting and packing
```

## Boundaries and resources

- **RND-01 · MUST** include OpenGL and GLFW only in `source/adapters/openGl/`. The types spread and no other back end is possible. *Check: private link; review until the adapter exists.*
- **RND-02 · MUST NOT** make `renderer` depend on `assets` or `world`. `bindings` fills the `RenderFrame` and uploads loaded assets. Either side can then change and be tested alone. *Check: configure (the order in `engine.cmake`).*
- **RND-03 · MUST NOT** block on the GPU. Poll a state or a ticket. A browser cannot block. *Check: web run.*
- **RND-04 · MUST NOT** create a resource before the device is `Ready`. There is no device to create it on yet. *Check: GPU validation (not built).*
- **RND-05 · MUST** handle an invalid id from `Create*`. A full table returns one instead of stopping. *Check: a test that fills the table.*
- **RND-06 · MUST** pair every `Create` with a `Destroy` by its owner. Deletion is queued until the GPU is done. GPU memory is not freed by C++ scope, and each level leaks a bit more. *Check: object counts in the load loop test (not built).*
- **RND-07 · MUST** copy bytes before `Create*` or `Replace` returns. The caller's view may die straight after the call. *Check: review.*
- **RND-08 · MUST** be able to rebuild every GPU resource from its source. Today a lost device means save and reload. A resource made in code with no rebuild cannot return after a device loss or renderer swap.
- **RND-09 · MUST** keep a feature or path free of other features or paths. One folder and one registration line can then be deleted.
- **RND-10 · MUST** state each texture as colour (sRGB) or data (linear). A normal map read as sRGB lights wrongly. *Check: image test.*
- **RND-11 · SHOULD** test drawing on a fake device. Order, ids and counts are checked with no graphics chip. *Check: `tests/renderer/` (not built).*

## Shaders

- **SHD-01 · MUST** put an engine shader in `source/shaders/` and a game's in `games/<name>/shaders/`, named `camelCase`, with its entry points. Never write shader code in a C++ string; The engine's build lists each stage by name in `cmake/engine.cmake`, so a stray engine shader is never compiled; the game build compiles every `.hlsl` in the game's `shaders/`. *Check: the build compiles each stage; names by `tools/rules.py` for the case.*
- **SHD-02 · MUST** share code by including it from a `common/` folder; a game may include the engine's. Never include another path's or feature's shader. Deleting a path must not break another, and the build rebuilds every user of an included file.
- **SHD-03 · MUST** compute light in linear space and convert to sRGB once: in the tone-map pass, or by an sRGB target on the Low tier, which has no such pass. Blending and lighting are wrong on sRGB values. *Check: image test.*
- **SHD-04 · MUST** output premultiplied alpha when blending. `Blend::Alpha` expects it; straight alpha leaves dark fringes. *Check: image test.*
- **SHD-05 · MUST** lay out a constant buffer to match the C++ struct, with 16-byte vectors and explicit padding. HLSL packs differently from C++, and values arrive shifted. *Check: the C++ `static_assert`s; image test.*

  ```hlsl
  cbuffer View { float3 CameraPosition; float Frame; };   // Bad: pairs with a C++ vec3
  cbuffer View {                                          // Good
      float4x4 ViewProjection;
      float4 CameraPosition;
      float2 Viewport;
      uint Frame;
      uint Pad0;
  };
  ```

- **SHD-06 · SHOULD** group bindings by how often they change: frame, material, object. With explicit layouts. A change then rebinds only what moved. OpenGL 4.1 has no `binding =`, so the device sets each block's binding after linking.
- **SHD-07 · MUST** keep the old shader when a reload fails. A typo must not blank the screen while you edit. *Check: broken-shader test ends `PipelineState::Failed`, not a crash (not built).*
- **SHD-08 · MUST** use only what OpenGL 4.1 and WebGL 2 both have: no compute or geometry shaders, storage buffers or more than 16 textures in one draw. The shader fails on a player's device. *Check: the shader compile and a run in a browser.*

- **SHD-09 · MUST** keep one effect in one file, with `VertexMain` and `PixelMain` (no `VertexMain` where the library's own is used), and one struct for what passes between them. Old GLSL links the two stages by name, so two structs can fail to link. *Check: the shader compile.*
- **SHD-10 · MUST** give every vertex input a `[[vk::location(n)]]`. The generated GLSL has no HLSL semantics, and the build renames inputs by location. *Check: the shader compile.*
- **SHD-11 · MUST** stay within GLSL ES 1.00 while raylib draws the web build: no integer or bit operations, no `Load`, no `SV_VertexID` or `SV_InstanceID`. The web target cannot express them. *Check: the web shader compile.*
- **SHD-12 · MUST** declare constants as `float4` and `float4x4`, naming any spare part, and group them by how often they change. A `float3` leaves a gap that the C++ struct must match. *Check: review.*
- **SHD-13 · MUST NOT** edit or commit generated SPIR-V or GLSL. The HLSL is the source; the build writes the rest and validates it (`glslang --spirv-val`). *Check: build output stays in `bin-int/`.*

## Exceptions

None. The sprite sampling shortcut (no sRGB decode until the tone-map pass) is a recorded choice in [decisions](../../../docs/design/decisions.md#taken-on-your-behalf-2026-12-27). To break a rule, ask and record a `## Decision:`.
