---
title: "gpu: the only WebGPU code"
description: "The device interface, asynchronous creation and the null backend used in tests."
updatedAt: 2026-12-30
---

# gpu: the only WebGPU code

> **Context**: The device interface, asynchronous creation and the null backend used in tests. Up: [start here](../start-here.md).

## The short answer

> [!NOTE]
> **Superseded** by [our own renderer on GLFW and OpenGL](own-renderer.md). Not being built.
>
> **Not yet reviewed by the owner.** The interface below was written to fill a gap. It has not been compiled.

`gpu` is a thin layer over WebGPU, the graphics interface. It gives out ids, never WebGPU objects, and covers only what a 2D renderer needs. It takes plain bytes and WGSL shaders, and no call waits for the graphics card. Compute, mipmap generation and timestamps come with the first render path that needs them.

## Module contract

| Item | Design |
|---|---|
| Responsibility | the only WebGPU code |
| Libraries | Dawn or the browser (private) |
| Main types and ownership | `Device` owns every GPU object in fixed `SlotMap`s; others hold ids |
| Lifecycle | `Requesting`, `Ready`, `Failed`, `Lost`; a lost device means save and reload |
| Errors | states and tickets; a full table returns an invalid id |
| Threading | main thread only |
| Tests | the `null` backend records calls; a broken WGSL string ends `Failed` |
| Built at | [step 3](../plan/build-plan.md#steps-2-to-11) |

## Public headers

`gpu/`: the layout names `Device`, `Buffer`, `Texture`, `Pipeline`, `CommandList`, `Limits`, `Handles`; `recording.h` exists in the `null` build only. Signatures are under Interface.

## Interface

`gpu` depends only on `platform`, `base` and `math`, so it takes plain bytes and WGSL text, never a `formats` view.

```cpp
namespace bfrost::gpu {

using BufferId = Id<struct BufferTag>;
using TextureId = Id<struct TextureTag>;     // the default value means the screen
using PipelineId = Id<struct PipelineTag>;

enum class DeviceState : u8 { Requesting, Ready, Failed, Lost };
enum class PipelineState : u8 { Building, Ready, Failed };
enum class TextureFormat : u8 { Rgba8, Rgba8Srgb, Rgba16Float, Bc7, Bc7Srgb, Astc4x4, Astc4x4Srgb, Etc2Rgba8, Etc2Rgba8Srgb };
enum class BufferUse : u8 { Vertex, Index, Uniform };
enum class Filter : u8 { Nearest, Linear };
enum class Blend : u8 { Opaque, Alpha };   // Alpha is premultiplied
enum class BindingKind : u8 { Uniform, Texture, Sampler };
enum class AttributeFormat : u8 { F32x2, F32x3, F32x4, Unorm8x4 };
enum class Step : u8 { Vertex, Instance };

struct Limits {
public:
    u32 MaxTextureSize = 0;
    u32 UniformAlignment = 256;
    bool HasBc = false, HasAstc = false, HasEtc2 = false;
};
struct DeviceDesc {
public:
    platform::SurfaceHandle Surface;         // kind None: no screen
    Extent2 Size;
    bool IsVsyncEnabled = true;
};
struct BufferDesc { BufferUse Use{}; u32 Size = 0; };
struct TextureDesc {
public:
    Extent2 Size;
    TextureFormat Format{};
    u32 Mips = 1;
    bool IsRenderTarget = false;
};
struct Attribute { public: u32 Location = 0; u32 Offset = 0; AttributeFormat Format{}; };
struct BindingSlot { public: u8 Group = 0; u8 Slot = 0; BindingKind Kind{}; };
struct PipelineDesc {
public:
    std::string_view Wgsl;                   // copied by CreatePipeline, like both spans
    std::string_view VertexEntry, FragmentEntry;
    std::span<const Attribute> Attributes;
    u32 Stride = 0;
    Step StepMode = Step::Vertex;
    std::span<const BindingSlot> Bindings;
    Blend BlendMode = Blend::Alpha;
    TextureFormat TargetFormat{};            // ignored when DrawsToScreen
    bool DrawsToScreen = false;              // use the surface's own format
};
struct PassDesc {
public:
    TextureId Target;                        // default: the screen
    std::optional<Color> Clear;              // empty: keep what is there
};
struct Binding {
public:
    u8 Slot = 0;
    BufferId Buffer;                         // buffer or texture; a sampler slot uses FilterMode
    u32 Offset = 0, Size = 0;
    TextureId Texture;
    Filter FilterMode = Filter::Linear;
};

class CommandList {                          // borrowed from BeginFrame until Submit
public:
    class Key {
    private:
        friend class Device;
        Key() = default;
    };
    explicit CommandList(Key);

    bool BeginPass(const PassDesc&);                 // false: no screen this frame, skip the pass
    void SetPipeline(PipelineId);
    void SetBindings(u8 group, std::span<const Binding>);
    void SetVertexBuffer(BufferId, u32 offset);
    void SetIndexBuffer(BufferId, u32 offset);       // 32-bit indices
    void SetScissor(const Rect&);
    void Draw(u32 vertexCount, u32 instanceCount);
    void DrawIndexed(u32 indexCount, u32 firstIndex, i32 vertexOffset);
    void EndPass();
};

class Device {
public:
    class Key {
    private:
        friend class Device;
        Key() = default;
    };

    static Result<std::unique_ptr<Device>> Create(const DeviceDesc&);                 // returns at once
    explicit Device(Key);
    ~Device();

    void Poll();                                      // runs finished callbacks; once a frame
    DeviceState State() const;
    const Error& Failure() const;                       // when Failed or Lost
    const Limits& DeviceLimits() const;                     // when Ready

    void Resize(Extent2 screen);                      // zero size: no screen passes
    BufferId CreateBuffer(const BufferDesc&);                            // invalid id when full
    TextureId CreateTexture(const TextureDesc&);                         // invalid id when full
    PipelineId CreatePipeline(const PipelineDesc&);                      // built in the background
    PipelineState StateOf(PipelineId) const;
    void WriteBuffer(BufferId, u32 offset, std::span<const std::byte>);
    void WriteTexture(TextureId, u32 mip, std::span<const std::byte>);
    void Destroy(BufferId);
    void Destroy(TextureId);
    void Destroy(PipelineId);

    CommandList& BeginFrame();
    void Submit();
    Ticket Readback(TextureId);                                          // not the screen
    std::optional<std::vector<std::byte>> TakeReadback(Ticket);                 // RGBA8 rows, no padding

private:
    struct Impl;
    std::unique_ptr<Impl> Pimpl;
};

}  // namespace bfrost::gpu
```

The renderer's `formats::ImageData` is these bytes plus the size it already knows.

## Asynchronous creation

A browser cannot block, so nothing here waits.

| Call | Answer comes through | On failure |
|---|---|---|
| `Create` (adapter, then device) | `State()` after `Poll` | `Failed` with a message; the app shows it and stops |
| `CreatePipeline` | `StateOf` | `Failed`, logged with the shader's message |
| `Readback` | `TakeReadback` | stays empty; the device is `Lost` |
| any validation error | the device's error callback | logged; `BFROST_ASSERT` in debug builds |

No resource may be created before `State()` is `Ready`. A lost device means save and reload, as in [start and stop](app.md#engine-ownership).

## The null backend

`BFROST_GPU=null` compiles `src/null/` behind the same headers. It is `Ready` after the first `Poll`, pipelines are `Ready` after the next, and `Readback` returns zeros. One extra header, `gpu/recording.h`, exists only in this build:

```cpp
namespace bfrost::gpu {
enum class CallKind : u8 {
    CreateBuffer, CreateTexture, CreatePipeline, Write, Destroy,
    BeginPass, SetPipeline, SetBindings, SetBuffer, SetScissor, Draw, EndPass, Submit
};
struct Call { CallKind Kind{}; u32 Id = 0; u32 First = 0; u32 Count = 0; };
std::span<const Call> RecordedCalls(const Device&);
void ClearRecording(Device&);
}
```

A test runs the renderer against it and compares the sequence: order, ids and counts, with no graphics chip. It keeps at most `MAX_RECORDED_CALLS`, and going past stops the test.

## How you know it works

- A colour clears on Mac and web.
- The same program on `null` records `BeginPass`, `EndPass`, `Submit`.
- A broken WGSL string ends as `PipelineState::Failed`, not a crash.

## Not designed

- Compute, mipmap generation and timestamps: added with the first path that needs them.
- Which of the named headers holds which declaration.

## Decision: ids and a fixed, small surface

- **What:** resources are `Id` values into capacity-fixed `SlotMap`s; the calls are only those the 2D renderer makes.
- **Why:** no WebGPU type reaches another module, and `null` stays a page of code. Rejected: exposing `wgpu` handles, and a full wrapper of WebGPU.
- **How:** limits are in [the limits table](memory-and-limits.md#the-limits-table).
- **Impact:** a new technique, such as compute, adds calls here first.
