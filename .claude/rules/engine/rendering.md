---
description: GPU and renderer boundaries and resources; use when changing gpu or renderer code.
paths:
  - "engine/systems/{gpu,renderer}/**"
---

# Rendering and GPU Resources

> **Context**: The `gpu` and `renderer` boundaries. Part of the [engine rules](engine.md).

**Governs:** `engine/systems/gpu/`, `engine/systems/renderer/`.

**Does not govern:** HLSL ([shaders](shaders.md)), allocation in a frame ([performance](performance.md)).

## Folder layout

```text
engine/systems/gpu/
  include/engine/gpu/   src/webGpu/   src/null/
engine/systems/renderer/
  include/engine/renderer/
  src/  api/ graph/ resources/ world/ paths/<path>/ features/<feature>/ shaders/common/
```

## Short answer

1. Only `gpu` includes WebGPU.
2. The renderer takes plain data, never assets or the scene.
3. Nothing blocks.
4. Handles, not objects.

## Rules

### RND-01 · MUST include WebGPU only inside `gpu`

**Why:** the types spread and no other back end is possible.

```cpp
#include <webgpu/webgpu.h>           // Bad: in renderer
#include <engine/gpu/Device.h>       // Good
```

**Checked by:** private link of Dawn. **Source:** [decision](../../../docs/design/architecture/02-assets-and-content-tools.md#decision-one-gpu-boundary-with-webgpu-behind-it)

### RND-02 · MUST NOT make `renderer` depend on `assets` or `scene`

`bindings` fills the `RenderFrame` and uploads loaded assets.

**Why:** either side can then change and be tested alone.

```cpp
TextureHandle CreateTexture(AssetId id);                        // Bad
TextureHandle CreateTexture(const formats::TextureView& view);  // Good
```

**Checked by:** `moduleRules.cmake`. **Source:** [decision](../../../docs/design/lld/renderer.md#decision-the-renderer-knows-data-not-assets)

### RND-03 · MUST NOT block on the GPU

Poll a state or a ticket.

**Why:** a browser cannot block.

```cpp
while (device.State() == gpu::DeviceState::Requesting) {}             // Bad
device.Poll();                                                        // Good: once a frame
if (device.State() != gpu::DeviceState::Ready) { return; }
```

**Checked by:** web run. **Source:** [asynchronous creation](../../../docs/design/lld/gpu.md#asynchronous-creation)

### RND-04 · MUST NOT create a resource before the device is `Ready`

**Why:** there is no device to create it on yet.

```cpp
const gpu::BufferId early = device.CreateBuffer(desc);     // Bad: in the constructor
if (device.State() == gpu::DeviceState::Ready) { Buffer = device.CreateBuffer(desc); }   // Good
```

**Checked by:** GPU validation in debug. **Source:** [gpu](../../../docs/design/lld/gpu.md#asynchronous-creation)

### RND-05 · MUST handle an invalid id from `Create*`

**Why:** a full table returns one instead of stopping.

```cpp
device.WriteBuffer(device.CreateBuffer(desc), 0, bytes);     // Bad
const gpu::BufferId buffer = device.CreateBuffer(desc);      // Good
if (!buffer.IsValid()) { return false; }
```

**Checked by:** a test that fills the table. **Source:** [limits](../../../docs/design/lld/gpu.md#module-contract)

### RND-06 · MUST pair every `Create` with a `Destroy` by its owner

Deletion is queued until the GPU is done.

**Why:** GPU memory is not freed by C++ scope, and each level leaks a bit more.

```cpp
renderer.CreateTexture(view);                        // Bad: the handle is dropped
Atlas = renderer.CreateTexture(view);                // Good: later renderer.Destroy(Atlas)
```

**Checked by:** object counts in the load loop test (not built). **Source:** [leaks](../../../docs/design/build/safety-and-testing.md#memory-leaks)

### RND-07 · MUST copy bytes before `Create*` or `Replace` returns

**Why:** the caller's view may die straight after the call.

```cpp
Pending = view.Mips;                          // Bad: keeps the span
device.WriteTexture(texture, 0, view.Mips[0]);   // Good
```

**Checked by:** address sanitiser. **Source:** [renderer](../../../docs/design/lld/renderer.md#the-public-api)

### RND-08 · MUST be able to rebuild every GPU resource from its source

Today a lost device means save and reload.

**Why:** a resource made in code with no rebuild cannot return after a device loss or renderer swap.

**Checked by:** review. **Source:** [switching](../../../docs/design/lld/renderer.md#switching-at-run-time)

### RND-09 · MUST keep a feature or path free of other features or paths

**Why:** one folder and one registration line can then be deleted.

```cpp
#include "features/bloom/BloomPass.h"     // Bad: inside features/sprite
#include "graph/PassList.h"              // Good
```

**Checked by:** review. **Source:** [renderer folders](../../../docs/design/architecture/layout.md#systems)

### RND-10 · MUST state each texture as colour (sRGB) or data (linear)

**Why:** a normal map read as sRGB lights wrongly.

```cpp
formats::TextureView normal{.IsSrgb = true};     // Bad
formats::TextureView normal{.IsSrgb = false};    // Good
```

**Checked by:** image test. **Source:** [decision](../../../docs/design/architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-light-is-computed-in-linear-space)

### RND-11 · SHOULD test drawing on the `null` back end

**Why:** order, ids and counts are checked with no graphics chip.

```cpp
const std::span<const gpu::Call> calls = gpu::RecordedCalls(device);
```

**Checked by:** `ENGINE_GPU=null` tests (not built). **Source:** [null back end](../../../docs/design/lld/gpu.md#the-null-backend)

## Exceptions

None. The sprite sampling shortcut (no sRGB decode until the tone-map pass) is a recorded choice in [decisions](../../../docs/design/decisions.md#taken-on-your-behalf-2026-12-27).

## Checklist

- [ ] Every new resource has a destroy and a rebuild.
- [ ] No WebGPU include outside `gpu`.

```bash
python3 tools/engine.py test
```

Not built yet; say which platforms you drew on.

## References

- [gpu](../../../docs/design/lld/gpu.md), [renderer](../../../docs/design/lld/renderer.md)
- Siblings: [shaders](shaders.md), [performance](performance.md)

## Footnotes

No external sources: these rules come from the design notes.
