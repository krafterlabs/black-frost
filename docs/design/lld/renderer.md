---
title: "Renderer Design"
description: "Low-level design of Renderer Design."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Renderer Design

> **Context**: Low-level design of Renderer Design. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

The game changes a scene; `bindings` turns it into a `RenderFrame`. Four things can be swapped: settings and render paths at run time, the whole renderer and graphics back end at build time.

## Module contract

| Item | Design |
|---|---|
| Responsibility | turn a `RenderFrame` and views into pictures |
| May use | `gpu`, `formats`, `jobs`, `math`, `core`; not `assets` |
| Main types and ownership | `Renderer` owns render resources behind handles; frame data is borrowed from the frame arena |
| Lifecycle | built from a `gpu::Device`, destroyed before it |
| Errors | `Result` on create; limits are request or cosmetic |
| Threading | main thread only |
| Tests | contract tests per path; `null` renderer; image tests |
| Built at | [steps 4 and 5](../plan/build-plan.md#steps-2-to-11) |

## Public headers

`engine/renderer/`: `Renderer`, `RenderFrame`, `View`, `Handles`, `RenderPath`, `RenderFeature`, `Settings`. Signatures are under The public API and The data types.

## Four things you can swap

| What changes | Example | When | Cost to you |
|---|---|---|---|
| Setting | shadow quality, bloom off | any frame | none |
| Render path | raster to path trace; 2D only | between frames | one folder per path |
| Whole renderer | a rewrite, or a headless one | link time | implement the public headers |
| Graphics back end | Metal, Vulkan, Direct3D 12 | start-up, by Dawn | none |

A non-WebGPU back end, such as a console's, means a second `gpu` implementation. The renderer above it does not change, though its shaders may need another target.

## The public API

```cpp
namespace engine::renderer {

struct DrawVertex {
    Vec2 Position{};        // screen pixels, top-left origin
    Vec2 Uv{};
    Color Tint{};
};
struct DrawCommand {
    TextureHandle Texture{};
    Rect Clip{};            // screen pixels
    u32 FirstIndex = 0;
    u32 IndexCount = 0;
    i32 VertexOffset = 0;
};
struct DrawList {           // borrowed until the frame is rendered; drawn in order, after tone mapping
    std::span<const DrawVertex> Vertices;
    std::span<const u32> Indices;
    std::span<const DrawCommand> Commands;
};

struct View {               // the only home of a camera
    Camera ViewCamera;
    Viewport ViewArea;
    TargetHandle Target;    // screen, or an offscreen picture
    PathId Path;            // which recipe draws this view
    LayerMask Layers;
    std::span<const DrawList> Overlays;  // ready-made triangles, such as tool UI
};

struct RenderFrame {        // plain data, rebuilt each frame
    std::span<const MeshInstance> Meshes;
    std::span<const Sprite> Sprites;
    std::span<const Light> Lights;
    std::span<const TextRun> Texts;
    std::span<const DebugLine> DebugLines;
    std::span<const Mat4> SkinMatrices;
    Environment SceneEnvironment;
};

struct PassStat {
    std::string_view Name;   // a literal owned by the path
    f32 CpuMs = 0.0F;
    f32 GpuMs = -1.0F;       // negative: the device gives no timestamps
    u32 Draws = 0;
};
struct Stats {
    FixedVector<PassStat, MAX_PASSES> Passes;
    u64 BufferBytes = 0;     // GPU memory, counted by gpu and passed up
    u64 TextureBytes = 0;
};

class Renderer {
public:
    class Key {                                  // only Renderer can make one
        friend class Renderer;
        Key() = default;
    };

    [[nodiscard]] static Result<std::unique_ptr<Renderer>> Create(gpu::Device&, const RendererDesc&);
    explicit Renderer(Key);                      // public for make_unique, unusable outside
    ~Renderer();                                 // defined where Impl is complete
    [[nodiscard]] MeshHandle CreateMesh(const formats::MeshView&);
    [[nodiscard]] TextureHandle CreateTexture(const formats::TextureView&);
    [[nodiscard]] MaterialHandle CreateMaterial(const MaterialDesc&);
    [[nodiscard]] ShaderHandle CreateShader(const formats::ShaderView&);  // a game's own
    [[nodiscard]] FontHandle CreateFont(const formats::FontView&);
    void Replace(MeshHandle, const formats::MeshView&);       // hot reload keeps the handle
    void Replace(TextureHandle, const formats::TextureView&);
    void Replace(FontHandle, const formats::FontView&);
    void Destroy(MeshHandle);
    void Destroy(FontHandle);
    void Destroy(TextureHandle);
    void Destroy(MaterialHandle);
    void Destroy(ShaderHandle);
    [[nodiscard]] TargetHandle CreateTarget(const TargetDesc&);   // offscreen; TargetHandle{} is the screen
    [[nodiscard]] TextureHandle ColourOf(TargetHandle) const;     // show a target inside a draw list
    void Destroy(TargetHandle);
    void Resize(Extent2 screen);                 // window or canvas size changed
    [[nodiscard]] Ticket Readback(TargetHandle);                  // copy a target to main memory
    [[nodiscard]] std::optional<formats::ImageData> TakeReadback(Ticket);  // empty until ready
    void Render(const RenderFrame&, std::span<const View>);
    [[nodiscard]] bool IsReady() const;          // pipelines built; image tests wait for it
    [[nodiscard]] Stats FrameStats() const;

private:
    struct Impl;
    std::unique_ptr<Impl> Pimpl;
};

}  // namespace engine::renderer
```

`Create*` and `Replace` copy the bytes before returning, so a view may die straight after the call. The renderer's built-in shaders are compiled into it.

The screen surface belongs to `gpu`, which makes it from the `platform` window; `Resize` asks it to reconfigure. A size of zero (minimised window) skips drawing. `Readback` of the screen is not offered: render into a target. Image tests and screenshots use these calls.

`Impl` hides every private type, so changing the inside does not recompile the game. The API takes data views from `formats`, never an asset handle and never a WebGPU type.

A material is described in engine terms: base colour, metallic, roughness, textures and flags. Each path interprets them. A game's own shader function names the paths it supports, and others use the standard material.

## The data types

> **Not yet reviewed by the owner.** Added to fill a gap; not compiled.

The minimal engine is 2D, so its header declares only 2D members. `MeshInstance`, `Light`, `Environment`, `MaterialDesc`, `SkinMatrices`, `CreateMesh`, `CreateMaterial` and `CreateShader` above are designed when the 3D path arrives.

```cpp
namespace engine::renderer {

using Filter = formats::Filter;
using TextureHandle = Id<struct TextureHandleTag>;
using FontHandle = Id<struct FontHandleTag>;
using TargetHandle = Id<struct TargetHandleTag>;    // the default value is the screen
using PathId = u8;                                  // 0: the 2D raster path
using LayerMask = u32;                              // bit n: draw layer n is shown

struct Camera {                                     // orthographic; metres, +Y up
    Vec2 Centre{};
    f32 Height = 7.2F;                              // visible height in metres; width follows the viewport
};
struct Viewport { i32 X = 0; i32 Y = 0; Extent2 Size{}; };   // pixels; zero size: the whole target

struct Sprite {
    TextureHandle Texture;
    Rect Source;                                    // texture pixels
    Vec2 Position{};                                // metres
    Vec2 Size{};                                    // metres
    Vec2 Pivot{0.5F, 0.5F};                         // 0 to 1 within Size
    f32 Rotation = 0.0F;                            // radians, anticlockwise
    Color Tint{255, 255, 255, 255};                 // multiplies the texture
    u8 Layer = 0;                                   // 0 to 31
    i16 Order = 0;                                  // within the layer
    u32 SortId = 0;                                 // the entity's bits: breaks ties
    bool IsFlippedX = false;
    bool IsFlippedY = false;
};
struct TextRun {
    FontHandle Font;
    std::string_view Text;                          // UTF-8; borrowed until the frame is rendered
    Vec2 Position{};                                // metres, start of the first baseline
    f32 Height = 16.0F;                             // line height in metres
    Color Tint{255, 255, 255, 255};
    u8 Layer = 31;
    i16 Order = 0;
};
struct DebugLine { Vec2 From{}; Vec2 To{}; Color Tint{}; };

struct RendererDesc {
    Extent2 Screen;                                 // pixels
    Color ClearColour{0, 0, 0, 255};
    u32 SpriteCapacity = MAX_SPRITES;               // a game may lower these, never raise them
    u32 TextureCapacity = MAX_TEXTURES;
    u32 TextCapacity = MAX_TEXT_RUNS;
};
struct TargetDesc {
    Extent2 Size;                                   // RGBA8, cleared to RendererDesc::ClearColour
    Filter FilterMode = Filter::Linear;             // when shown through ColourOf
};

}  // namespace engine::renderer
```

One setting, `PixelsPerMetre` in `game.json` (default 100, **not yet confirmed by the owner**), turns texture pixels into metres for the importer and sprites. A HUD that must not move with the camera is a second `View` with its own camera and layer mask.

The `formats` views borrow bytes and own nothing, except `ImageData`:

```cpp
namespace engine::formats {

enum class PixelFormat : u8 { Rgba8, Bc7, Astc4x4, Etc2Rgba8 };
enum class Filter : u8 { Nearest, Linear };

struct TextureView {
    PixelFormat Format{};                           // already transcoded for this device
    bool IsSrgb = true;
    Filter FilterMode = Filter::Linear;
    Extent2 Size;
    std::span<const std::span<const std::byte>> Mips;   // largest first
};
struct MeshView {
    std::span<const std::byte> Vertices;
    u32 VertexStride = 0;
    std::span<const u32> Indices;
    Aabb3 Bounds;
};
struct ShaderBinding { u8 Group = 0; u8 Slot = 0; u8 Kind = 0; };   // uniform, texture, sampler
struct ShaderView {
    std::string_view Wgsl;
    std::string_view VertexEntry, FragmentEntry;
    std::span<const ShaderBinding> Bindings;
};
struct Glyph { u32 Codepoint = 0; Rect Source; Vec2 Offset{}; f32 Advance = 0.0F; };
struct FontView {
    TextureView Atlas;                              // distance field
    std::span<const Glyph> Glyphs;                  // sorted by Codepoint
    f32 LineHeight = 0.0F;                          // atlas pixels, as is the rest
    f32 DistanceRange = 0.0F;
};
struct ImageData {                                  // RGBA8, top row first
    Extent2 Size;
    std::vector<std::byte> Pixels;
};

}  // namespace engine::formats
```

`MeshView`'s attribute layout is fixed when the first mesh is cooked. The [device](gpu.md) takes none of these types: the renderer passes it their bytes.

## Inside one frame

![Inside one frame](../../diagrams/renderer-frame-passes.svg)

Edit: [`renderer-frame-passes.drawio`](../../diagrams/renderer-frame-passes.drawio)

| Step | Data in | Data out |
|---|---|---|
| Upload | queued creates and destroys | GPU objects |
| Cull | instances and bounds | visible indices per view |
| Sort | visible items | 64-bit keys. Sprites: `Layer`, `Order`, entity id, batching only neighbours with the same texture. Meshes: layer, pipeline, material, depth |
| Build | view and settings | ordered passes and temporary textures |
| Encode | passes | one command buffer |

Sorting by key groups state changes and makes order repeatable. Temporary textures come from a pool keyed by size and format.

```cpp
class RenderPath {
public:
    virtual ~RenderPath() = default;
    [[nodiscard]] virtual std::string_view Name() const = 0;
    [[nodiscard]] virtual bool Supports(const gpu::Limits&) const = 0;
    virtual void Prepare(PathContext&) = 0;   // start building pipelines
    [[nodiscard]] virtual bool IsReady() const = 0;
    virtual void Build(PassList&, const PathInput&, const View&) = 0;
};
```

`PathInput` holds the whole `RenderFrame`, the scene proxies before culling and the `VisibleSet`. A ray tracer needs what the camera cannot see.

One virtual call per view per frame costs nothing measurable. There are none per object.

## Switching at run time

1. A console variable or command sets the view's path.
2. The renderer asks `Supports`. If not, it keeps the old path and logs why.
3. It calls `Prepare`. Pipelines build in the background while the old path keeps drawing.
4. When `IsReady`, it switches between frames, drops history and returns unused textures to the pool.

```text
r.path raytrace
render: path 'raytrace' preparing (14 pipelines)
render: path 'raytrace' active
```

Replacing the renderer or losing the device needs every GPU resource again. The renderer cannot read packs, so `bindings/assetUpload` keeps the map from each handle to its source: a pack entry, or a generator function. A game that builds a mesh in code registers how to rebuild it, or asks to keep the CPU copy.

## Replacing the whole renderer

`ENGINE_RENDERER` is a [CMake choice](../build/build-system.md#cmakeconfigurationscmake) of `default` (`src/`) or `null` (`null/`), plus `next/` while a rewrite is under way. Each implements the same public headers. `null` records what it was asked to draw, so tests run with no graphics chip.

To rewrite the renderer safely:

1. Add the new folder and build it beside the old one.
2. Run the same contract tests and the same recorded frames through both.
3. Compare pictures and timings.
4. Change the default, then delete the old folder.

`RenderFrame` can be saved to a file, which makes step 2 possible without the game.

If you later need both in one running program, turn `Renderer` into an interface then. Callers hold handles and plain data, so the change stays inside `render` and `app`.

## Decision: the renderer knows data, not assets

- **What:** `renderer` no longer depends on `assets`. `bindings/assetUpload` listens for loaded assets and calls `CreateMesh` and `CreateTexture`.
- **Why:** a renderer can then be tested and replaced without the asset system. Rejected: the renderer draining asset events, as the earlier design said.
- **How:** `bindings` keeps the map from asset handle to render handle.
- **Impact:** `bindings` gains one job, and `renderer` loses a dependency.

## Decision: paths switch at run time, renderers at link time

- **What:** register paths by hand in `api/`; choose the renderer in CMake.
- **Why:** you compare looks often and replace a renderer rarely. Rejected: a virtual renderer interface now, and run-time plugins, which the web does badly.
- **How:** each path and renderer passes the same contract tests.
- **Impact:** comparing two whole renderers needs two builds.

## Not designed

- The 3D types: `MeshInstance`, `Light`, `Environment`, `MaterialDesc`, `SkinMatrices`.
- `RenderFeature` and `Settings` declarations, and `PassList`, `PathContext`, `PathInput`.

## Key takeaways

- A new way to draw is a path folder; every GPU resource must say how to rebuild itself.
