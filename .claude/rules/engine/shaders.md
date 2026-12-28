---
description: HLSL layout, colour and bindings; use when writing or changing shaders.
paths:
  - "**/*.hlsl"
---

# Shaders

> **Context**: HLSL, compiled to SPIR-V and then WGSL. Part of the [engine rules](engine.md).

**Governs:** every `.hlsl` file.

**Does not govern:** C++ GPU structs ([types and containers](types-and-containers.md), TYP-07), GPU objects ([rendering](rendering.md)).

## Folder layout

```text
engine/systems/renderer/src/
  paths/<path>/shaders/        one path's shaders
  shaders/common/              shared lighting and packing
myGame/shaders/                a game's own shaders
```

## Short answer

1. A new shader is one line in the module's CMake file.
2. Shared code lives in `shaders/common/`.
3. Light in linear space.
4. Match the C++ struct layout.

## Rules

### SHD-01 · MUST put a shader in its module's `shaders/` folder, named `PascalCase`, with its entry points

**Why:** the build lists files by name, and a stray shader is never compiled.

```text
engine/systems/renderer/shaders/opaque-pass.hlsl                 Bad
engine/systems/renderer/src/paths/raster/shaders/Opaque.hlsl     Good
```

**Checked by:** configure and names rule (not built). **Source:** [how to add things](../../../docs/design/build/build-and-ship.md#how-to-add-things)

### SHD-02 · MUST share code by including it from `shaders/common/`

Never include another path's or feature's shader.

**Why:** deleting a path must not break another, and the build rebuilds every user of an included file.

```hlsl
#include "../../pathTrace/shaders/Brdf.hlsl"      // Bad
#include "../../../shaders/common/Lighting.hlsl"  // Good
```

**Checked by:** review. **Source:** [layout](../../../docs/design/architecture/layout.md#systems)

### SHD-03 · MUST compute light in linear space and convert to sRGB once, in the tone-map pass

**Why:** blending and lighting are wrong on sRGB values.

```hlsl
return pow(colour, 1.0 / 2.2);   // Bad: in a material shader
return colour;                   // Good: linear into the 16-bit float target
```

**Checked by:** image test. **Source:** [decision](../../../docs/design/architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-light-is-computed-in-linear-space)

### SHD-04 · MUST output premultiplied alpha when blending

**Why:** `Blend::Alpha` expects it; straight alpha leaves dark fringes.

```hlsl
return float4(colour.rgb, colour.a);              // Bad
return float4(colour.rgb * colour.a, colour.a);   // Good
```

**Checked by:** image test. **Source:** [gpu](../../../docs/design/lld/gpu.md#interface)

### SHD-05 · MUST lay out a constant buffer to match the C++ struct, with 16-byte vectors and explicit padding

**Why:** HLSL packs differently from C++, and values arrive shifted.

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

**Checked by:** the C++ `static_assert`s; image test. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#layout-padding-and-alignment)

### SHD-06 · SHOULD group bindings by how often they change: frame, material, object

With explicit layouts.

```hlsl
cbuffer Frame : register(b0, space0) { float4x4 ViewProjection; };
cbuffer Object : register(b0, space2) { float4x4 Model; };
```

**Why:** a change then rebinds only what moved.

**Checked by:** review. **Source:** [drawing](../../../docs/design/architecture/01-today-the-trial-is-not-this.md#how-drawing-stays-apart-from-the-scene)

The annotation form and how `space` maps to a WebGPU group are not designed. Confirm with the first compiled shader.

### SHD-07 · MUST keep the old shader when a reload fails

**Why:** a typo must not blank the screen while you edit.

**Checked by:** broken-shader test ends `PipelineState::Failed`, not a crash. **Source:** [hot reload](../../../docs/design/subsystems/subsystems.md#hot-reload)

### SHD-08 · MUST stay within WebGPU's default limits or ask

8 storage buffers per stage, 128 MiB per storage binding.

**Why:** the pipeline fails on a player's device.

**Checked by:** run in a browser. **Source:** [tracer limits](../../../docs/design/architecture/01-today-the-trial-is-not-this.md#ray-tracer-and-path-tracer)

## Exceptions

None. To break a rule, ask and record a `## Decision:`.

## Checklist

- [ ] The shader is listed in `engine_add_shaders`.
- [ ] It compiles to WGSL and draws in a browser and on the Mac, or you say which you did not try.

```bash
python3 tools/engine.py build
```

Not built yet. The tools are `glslangValidator` then `naga --keep-coordinate-space`, at the versions in [libraries](../../../docs/design/build/libraries.md#shader-tools).

## References

- [libraries: shader tools](../../../docs/design/build/libraries.md#shader-tools), [renderer](../../../docs/design/lld/renderer.md), [build system](../../../docs/design/build/build-system.md#shaders-and-games)
- Siblings: [rendering](rendering.md), [CMake](cmake.md)

## Footnotes

No external sources: these rules come from the design notes.
