---
description: gpu and renderer boundaries, GPU resources and HLSL; use when changing gpu, renderer or shader code.
paths:
  - "source/engine/systems/{gpu,renderer}/**"
  - "**/*.hlsl"
---

# Rendering and Shaders

The `gpu` and `renderer` boundaries, and HLSL compiled to SPIR-V and then WGSL. Part of the [engine rules](bfrost.md).

**Does not govern:** C++ GPU structs ([C++](cpp.md), TYP-07), allocation in a frame ([runtime](runtime.md)).

Design: [gpu](../../../docs/design/modules/gpu.md), [renderer](../../../docs/design/modules/renderer.md), [shader tools](../../../docs/design/research/stack.md#shader-tools), [build system](../../../docs/design/build/build-system.md#shaders-and-games).

## Folder layout

```text
source/engine/systems/gpu/
  include/gpu/   src/webGpu/   src/null/
source/engine/systems/renderer/
  include/renderer/
  src/  api/ graph/ resources/ world/ null/
        paths/<path>/  features/<feature>/
        paths/<path>/shaders/        one path's shaders
        shaders/common/              shared lighting and packing
myGame/shaders/                      a game's own shaders
```

## Boundaries and resources

- **RND-01 · MUST** include WebGPU only inside `gpu`. The types spread and no other back end is possible. *Check: private link of Dawn.*
- **RND-02 · MUST NOT** make `renderer` depend on `assets` or `scene`. `bindings` fills the `RenderFrame` and uploads loaded assets. Either side can then change and be tested alone. *Check: configure (the order in `engine.cmake`).*
- **RND-03 · MUST NOT** block on the GPU. Poll a state or a ticket. A browser cannot block. *Check: web run.*
- **RND-04 · MUST NOT** create a resource before the device is `Ready`. There is no device to create it on yet. *Check: GPU validation in develop.*
- **RND-05 · MUST** handle an invalid id from `Create*`. A full table returns one instead of stopping. *Check: a test that fills the table.*
- **RND-06 · MUST** pair every `Create` with a `Destroy` by its owner. Deletion is queued until the GPU is done. GPU memory is not freed by C++ scope, and each level leaks a bit more. *Check: object counts in the load loop test (not built).*
- **RND-07 · MUST** copy bytes before `Create*` or `Replace` returns. The caller's view may die straight after the call. *Check: address sanitiser.*
- **RND-08 · MUST** be able to rebuild every GPU resource from its source. Today a lost device means save and reload. A resource made in code with no rebuild cannot return after a device loss or renderer swap.
- **RND-09 · MUST** keep a feature or path free of other features or paths. One folder and one registration line can then be deleted.
- **RND-10 · MUST** state each texture as colour (sRGB) or data (linear). A normal map read as sRGB lights wrongly. *Check: image test.*
- **RND-11 · SHOULD** test drawing on the `null` back end. Order, ids and counts are checked with no graphics chip. *Check: `BFROST_GPU=null` tests (not built).*

## Shaders

- **SHD-01 · MUST** put a shader in its module's `shaders/` folder, named `camelCase`, with its entry points. The build lists files by name, and a stray shader is never compiled. *Check: configure and names rule (not built).*
- **SHD-02 · MUST** share code by including it from `shaders/common/`. Never include another path's or feature's shader. Deleting a path must not break another, and the build rebuilds every user of an included file.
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

- **SHD-06 · SHOULD** group bindings by how often they change: frame, material, object. With explicit layouts. A change then rebinds only what moved. The annotation form and how `space` maps to a WebGPU group are not designed. Confirm with the first compiled shader.
- **SHD-07 · MUST** keep the old shader when a reload fails. A typo must not blank the screen while you edit. *Check: broken-shader test ends `PipelineState::Failed`, not a crash.*
- **SHD-08 · MUST** stay within WebGPU's default limits or ask. 8 storage buffers per stage, 128 MiB per storage binding. The pipeline fails on a player's device. *Check: run in a browser.*

## Exceptions

None. The sprite sampling shortcut (no sRGB decode until the tone-map pass) is a recorded choice in [decisions](../../../docs/design/decisions.md#taken-on-your-behalf-2026-12-27). To break a rule, ask and record a `## Decision:`.
