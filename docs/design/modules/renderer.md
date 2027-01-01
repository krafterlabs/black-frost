---
title: "renderer: turns a frame description into pictures"
description: "The public API, the frame data, what happens inside a frame, and how paths and whole renderers are swapped."
updatedAt: 2027-01-01
---

# renderer: turns a frame description into pictures

> **Context**: The public API, the frame data, what happens inside a frame, and how paths and whole renderers are swapped. Up: [start here](../start-here.md).

## The short answer

> [!NOTE]
> The `gpu` device and WebGPU types below are superseded by [own renderer](own-renderer.md), which has its own small `Device`. The frame-description design is not built.

The game changes a scene. Once a frame, `bindings` turns that scene into a `RenderFrame`, a plain list of what to draw, and the renderer draws it.

Four things can be swapped. Settings and render paths change while the game runs; the whole renderer and the graphics back end are chosen when it is built. A new way to draw is one new path folder. Every GPU resource must say how to rebuild itself, because the graphics device can be lost.

## Module contract

| Item | Design |
|---|---|
| Responsibility | turn a `RenderFrame` and views into pictures |
| Main types and ownership | `Renderer` owns render resources behind handles; frame data is borrowed from the frame arena |
| Lifecycle | built from a `gpu::Device`, destroyed before it |
| Errors | `Result` on create; limits are request or cosmetic |
| Threading | main thread only |
| Tests | contract tests per path; `null` renderer; image tests |
| Built at | [steps 4 and 5](../plan/build-plan.md#steps-2-to-11) |

## How drawing stays apart from the scene

Three levels, each hiding the one below.

| Level | Type | Job |
|---|---|---|
| GPU boundary | `gpu::Device` | hides WebGPU types; owns device, surface, pipeline cache and uploads |
| Frame plan | an ordered pass list | runs passes in order, with a pool of temporary textures |
| Policy | `renderer::RenderPath` | which passes make a picture: raster, ray trace, path trace, 2D, editor |

- Keep `gpu` thin. Add asynchronous pipeline creation and readback, error scopes, optional features such as compressed formats and timestamps, and limits.
- Add declared reads and writes only when a second path needs passes reordered.
- 2D, 3D and 2.5D share colour and depth.
- 2D order: opaque, cut-out, sorted transparent, bloom and tone map, then 2D layers and UI (user interface).
- Those last layers skip tone mapping and dynamic resolution.
- Bind groups follow frequency (frame, material, object) with explicit layouts. Shaders are loadable data, so they can hot reload.
- An offscreen target serves headless screenshots.
- The editor registers its own path for picking, outlines, grid and gizmos.
- ImGui triangles arrive as a draw list in a `View`, so the editor never touches `gpu`.
- WebGPU is the only back end: Dawn natively, the browser on the web.

## Built today

`renderer/renderer.h` has `Renderer`, `Camera` and `GameShaders`, used on the main thread only. `SetPicture` and `EndPicture` draw the game into an offscreen picture, which the editor shows in a panel. `DrawBox` and `DrawMesh` draw one entity each. `AddMesh` takes vertices from the caller; reading them from a file is `assets`' job. `Camera` holds the near and far view distances. `SetShaders` takes a game's own surface shader, background shader and constants. Without one, meshes show their plain vertex colour and nothing is drawn behind them. `SetFont` takes the bytes of a game's TrueType font for all text; without one, or if it does not load, text uses the built-in font. Directions that cannot be normalised fall back to a fixed one, so a zero sun direction, a degenerate triangle or a camera looking straight down does not draw NaN.

For tools that draw their own triangles, `renderer::Renderer` also has `SetPixels` (make, replace or free an image from pixels) and `DrawTriangles` (from `Corner`s: place, texture place and colour, inside a clip box). `Stats` returns `FrameStats`, what the last frame drew and what is loaded, and `Backend` names the graphics API.

## Public headers

`renderer/`: `Renderer`, `RenderFrame`, `View`, `Handles`, `RenderPath`, `RenderFeature`, `Settings`. Signatures are under The public API and The data types.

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
namespace bfrost::renderer {

struct DrawVertex {
public:
    Vec2 Position{};        // screen pixels, top-left origin
    Vec2 Uv{};
    Color Tint{};
};
struct DrawCommand {
public:
    TextureHandle Texture{};
    Rect Clip{};            // screen pixels
    u32 FirstIndex = 0;
    u32 IndexCount = 0;
    i32 VertexOffset = 0;
};
struct DrawList {           // borrowed until the frame is rendered; drawn in order, after tone mapping
public:
    std::span<const DrawVertex> Vertices;
    std::span<const u32> Indices;
    std::span<const DrawCommand> Commands;
};

struct View {               // the only home of a camera
public:
    Camera ViewCamera;
    Viewport ViewArea;
    TargetHandle Target;    // screen, or an offscreen picture
    PathId Path;            // which recipe draws this view
    LayerMask Layers;
    std::span<const DrawList> Overlays;  // ready-made triangles, such as tool UI
};

struct RenderFrame {        // plain data, rebuilt each frame
public:
    std::span<const MeshInstance> Meshes;
    std::span<const Sprite> Sprites;
    std::span<const Light> Lights;
    std::span<const TextRun> Texts;
    std::span<const DebugLine> DebugLines;
    std::span<const Mat4> SkinMatrices;
    Environment SceneEnvironment;
};

struct PassStat {
public:
    std::string_view Name;   // a literal owned by the path
    f32 CpuMs = 0.0F;
    f32 GpuMs = -1.0F;       // negative: the device gives no timestamps
    u32 Draws = 0;
};
struct Stats {
public:
    FixedVector<PassStat, MAX_PASSES> Passes;
    u64 BufferBytes = 0;     // GPU memory, counted by gpu and passed up
    u64 TextureBytes = 0;
};

class Renderer {
public:
    class Key {                                  // only Renderer can make one
    private:
        friend class Renderer;
        Key() = default;
    };

    static Result<std::unique_ptr<Renderer>> Create(gpu::Device&, const RendererDesc&);
    explicit Renderer(Key);                      // public for make_unique, unusable outside
    ~Renderer();                                 // defined where Impl is complete
    MeshHandle CreateMesh(const formats::MeshView&);
    TextureHandle CreateTexture(const formats::TextureView&);
    MaterialHandle CreateMaterial(const MaterialDesc&);
    ShaderHandle CreateShader(const formats::ShaderView&);                // a game's own
    FontHandle CreateFont(const formats::FontView&);
    void Replace(MeshHandle, const formats::MeshView&);       // hot reload keeps the handle
    void Replace(TextureHandle, const formats::TextureView&);
    void Replace(FontHandle, const formats::FontView&);
    void Destroy(MeshHandle);
    void Destroy(FontHandle);
    void Destroy(TextureHandle);
    void Destroy(MaterialHandle);
    void Destroy(ShaderHandle);
    TargetHandle CreateTarget(const TargetDesc&);                 // offscreen; TargetHandle{} is the screen
    TextureHandle ColourOf(TargetHandle) const;                   // show a target inside a draw list
    void Destroy(TargetHandle);
    void Resize(Extent2 screen);                 // window or canvas size changed
    Ticket Readback(TargetHandle);                                // copy a target to main memory
    std::optional<formats::ImageData> TakeReadback(Ticket);                // empty until ready
    void Render(const RenderFrame&, std::span<const View>);
    bool IsReady() const;                        // pipelines built; image tests wait for it
    Stats FrameStats() const;

private:
    struct Impl;
    std::unique_ptr<Impl> Pimpl;
};

}  // namespace bfrost::renderer
```

`Create*` and `Replace` copy the bytes before returning, so a view may die straight after the call. The renderer's built-in shaders are compiled into it.

The screen surface belongs to `gpu`, which makes it from the `platform` window; `Resize` asks it to reconfigure. A size of zero (minimised window) skips drawing. `Readback` of the screen is not offered: render into a target. Image tests and screenshots use these calls.

`Impl` hides every private type, so changing the inside does not recompile the game. The API takes data views from `formats`, never an asset handle and never a WebGPU type.

A material is described in engine terms: base colour, metallic, roughness, textures and flags. Each path interprets them. A game's own shader function names the paths it supports, and others use the standard material.

## The data types

> **Not yet reviewed by the owner.** Added to fill a gap; not compiled.

The [first game](../start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes) needs meshes at step 4, so the mesh, light and material members are designed then. `MeshInstance`, `Light`, `Environment`, `MaterialDesc`, `SkinMatrices`, `CreateMesh`, `CreateMaterial` and `CreateShader` above are that set; `SkinMatrices` waits for an animated model.

```cpp
namespace bfrost::renderer {

using Filter = formats::Filter;
using TextureHandle = Id<struct TextureHandleTag>;
using FontHandle = Id<struct FontHandleTag>;
using TargetHandle = Id<struct TargetHandleTag>;    // the default value is the screen
using PathId = u8;                                  // 0: the 2D raster path
using LayerMask = u32;                              // bit n: draw layer n is shown

struct Camera {                                     // orthographic; metres, +Y up
public:
    Vec2 Centre{};
    f32 Height = 7.2F;                              // visible height in metres; width follows the viewport
};
struct Viewport { public: i32 X = 0; i32 Y = 0; Extent2 Size{}; };   // pixels; zero size: the whole target

struct Sprite {
public:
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
public:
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
public:
    Extent2 Screen;                                 // pixels
    Color ClearColour{0, 0, 0, 255};
    u32 SpriteCapacity = MAX_SPRITES;               // a game may lower these, never raise them
    u32 TextureCapacity = MAX_TEXTURES;
    u32 TextCapacity = MAX_TEXT_RUNS;
};
struct TargetDesc {
public:
    Extent2 Size;                                   // RGBA8, cleared to RendererDesc::ClearColour
    Filter FilterMode = Filter::Linear;             // when shown through ColourOf
};

}  // namespace bfrost::renderer
```

One setting, `PixelsPerMetre` in `game.json` (default 100, **not yet confirmed by the owner**), turns texture pixels into metres for the importer and sprites. A HUD that must not move with the camera is a second `View` with its own camera and layer mask.

The `formats` views borrow bytes and own nothing, except `ImageData`:

```cpp
namespace bfrost::formats {

enum class PixelFormat : u8 { Rgba8, Bc7, Astc4x4, Etc2Rgba8 };
enum class Filter : u8 { Nearest, Linear };

struct TextureView {
public:
    PixelFormat Format{};                           // already transcoded for this device
    bool IsSrgb = true;
    Filter FilterMode = Filter::Linear;
    Extent2 Size;
    std::span<const std::span<const std::byte>> Mips;   // largest first
};
struct MeshView {
public:
    std::span<const std::byte> Vertices;
    u32 VertexStride = 0;
    std::span<const u32> Indices;
    Aabb3 Bounds;
};
struct ShaderBinding { public: u8 Group = 0; u8 Slot = 0; u8 Kind = 0; };   // uniform, texture, sampler
struct ShaderView {
public:
    std::string_view Wgsl;
    std::string_view VertexEntry, FragmentEntry;
    std::span<const ShaderBinding> Bindings;
};
struct Glyph { public: u32 Codepoint = 0; Rect Source; Vec2 Offset{}; f32 Advance = 0.0F; };
struct FontView {
public:
    TextureView Atlas;                              // distance field
    std::span<const Glyph> Glyphs;                  // sorted by Codepoint
    f32 LineHeight = 0.0F;                          // atlas pixels, as is the rest
    f32 DistanceRange = 0.0F;
};
struct ImageData {                                  // RGBA8, top row first
public:
    Extent2 Size;
    std::vector<std::byte> Pixels;
};

}  // namespace bfrost::formats
```

`MeshView`'s attribute layout is fixed when the first mesh is cooked. The [device](gpu.md) takes none of these types: the renderer passes it their bytes.

## Inside one frame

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
    virtual std::string_view Name() const = 0;
    virtual bool Supports(const gpu::Limits&) const = 0;
    virtual void Prepare(PathContext&) = 0;   // start building pipelines
    virtual bool IsReady() const = 0;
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

`BFROST_RENDERER` is a [CMake choice](../build/build-system.md#cmake-files) of `default` (`src/`) or `null` (`src/null/`), plus `src/next/` while a rewrite is under way. Each implements the same public headers. `null` records what it was asked to draw, so tests run with no graphics chip.

To rewrite the renderer safely:

1. Add the new folder and build it beside the old one.
2. Run the same contract tests and the same recorded frames through both.
3. Compare pictures and timings.
4. Change the default, then delete the old folder.

`RenderFrame` can be saved to a file, which makes step 2 possible without the game.

If you later need both in one running program, turn `Renderer` into an interface then. Callers hold handles and plain data, so the change stays inside `render` and `application`.

## Sprites and draw order

| Topic | Design |
|---|---|
| Draw order | by `Layer`, then `Order` within it; a layer may sort by y for top-down depth; ties by entity id so frames repeat |
| Atlases | the builder packs a sprite sheet into one texture and a rectangle table, with 2 pixels of padding ([cooked formats](formats.md#cooked-formats)) |
| Pixel art | per-texture `filter: nearest` in its `.meta`; camera snaps to whole pixels at an integer scale |

## Ray tracer and path tracer

- **Ray tracer:** `rayTracePath.cpp` and `shaders/rayTrace.hlsl` in `systems/renderer/src/paths/rayTrace/`.
- **Acceleration trees:** a BVH (bounding volume hierarchy) makes ray hits fast. `source/tools/assetBuilder/` builds one per mesh. `bvh.cpp` and `traceScene.cpp` in `src/world/` build the top-level tree.
- **Limits:** compute shaders only, static meshes first, and a budget for materials and triangles.
- **WebGPU defaults:** 8 storage buffers per stage, 128 MiB per storage binding, 256 MiB per buffer. A tracer fits one folder only for today's terrain and spheres.
- **Register:** one `RegisterPath("raytrace")` line in `src/api/`.
- **Path tracer:** `pathTracePath.cpp`, `accumulationPass.cpp` and `shaders/pathTrace.hlsl`; a denoise pass comes later.
- **Shared:** settings are console variables, and both modes reuse `TraceScene` and the lighting in `shaders/common/`.
- **History:** reset the accumulated picture when the camera or scene changes, so any moving object resets it.
- **Today:** the same change would touch seven places, including the shader tool and the demo game.

## Not designed

- The 3D types: `MeshInstance`, `Light`, `Environment`, `MaterialDesc`, `SkinMatrices`.
- `RenderFeature` and `Settings` declarations, and `PassList`, `PathContext`, `PathInput`.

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

## Decision: sprites blend premultiplied, in gamma space for now

- **What:** alpha is premultiplied when an asset is built. Until the tone-map pass exists, sprite textures are sampled without sRGB decoding and blended in gamma space.
- **Why:** premultiplied edges have no dark fringe, and the minimal engine has no linear target yet. The notes record no rejected option.
- **How:** the asset builder multiplies alpha, and `gpu::Blend::Alpha` expects it. Graphics A moves blending to linear space.
- **Impact:** a temporary exception to [linear light](#decision-light-is-computed-in-linear-space). Translucent sprites will look different after Graphics A, so check the art again then.

## Decision: light is computed in linear space

- **What:** shaders light in linear values, converting to sRGB once at the end. Medium and High draw into a 16-bit float target; Low draws into an 8-bit sRGB target with no tone map ([Low is not yet confirmed by the owner](../decisions.md#fixes-not-yet-confirmed)).
- **Why:** blending and lighting are wrong on sRGB values. Rejected: each shader converting itself.
- **How:** colour textures load as sRGB, data textures such as normals as linear; the tone-map pass converts, and 2D layers after it follow the same rule.
- **Impact:** every texture states its kind. The trial approximates the conversion with a power of 2.2.

## Decision: HLSL shaders, compiled through SPIR-V at build time

- **What:** every shader is HLSL: the engine's in `source/shaders/`, a game's in `games/<name>/shaders/`. The build compiles it with `glslang` to SPIR-V and `spirv-cross` turns that into GLSL 330 for the Mac and GLSL ES 100 for the web, embedded in the renderer. You chose HLSL on 2026-12-29 for OpenGL, Vulkan and DirectX; only OpenGL is built. `glslang` has deprecated HLSL, so DXC or Slang replaces it later.
- **Why:** you chose this on 2026-12-29. Rejected: GLSL written by hand in C++ strings. This replaces the shader part of [decision 97](../game/rime-run.md#decision-raylib-does-whatever-it-can).
- **How:** `spirv-cross` does the second step; it is a new host tool and is not installed. Prove one shader on both targets first, because uniform and attribute names may change on the way.
- **Impact:** one new build tool. `glslang`'s HLSL input is deprecated, so DXC replaces it later with the sources unchanged.

## Decision: a game supplies its own look

- **What:** `Renderer::SetLook` takes a surface pixel shader, a background pixel shader and an array of constants. The sky, haze, water and glow of Rime Run are in `games/jetFighter/shaders/` and `view/look.cpp`; the renderer keeps plain vertex colour.
- **Why:** you chose this on 2026-12-29, after a review found one game's look in the engine. Rejected: an `Atmosphere` type in the interface; a material system, which nothing asks for yet.
- **How:** the engine owns the vertex stage and two constant blocks, `Draw` and `View`, plus `Screen` for the background; `source/shaders/common/` declares them for a game to include. The game's constants are the `Look` block. A shader that does not load is logged and the plain one stays.
- **Impact:** one look for each game at a time. Per-mesh materials are not built.

## Decision: a game supplies its own font

- **What:** `Renderer::SetFont` takes the bytes of one TrueType font, and all text is drawn with it. It returns false and keeps the current font when the bytes do not load.
- **Why:** you allowed this on 2026-12-30: the built-in pixel font looks poor in menus and the HUD. Rejected: a signed-distance-field atlas library, until text is seen to be soft; a font per call, which nothing asks for.
- **How:** the raylib adapter rasterises the font once at 96 pixels with mipmaps. A font is the game's own trusted asset: raylib's font reader does not check offsets, so never load one a player or a server supplies.
- **Impact:** one font for each game, ASCII only, and no way to measure text yet.
