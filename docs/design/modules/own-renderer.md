---
title: "Own renderer: GLFW and OpenGL in place of raylib's window and drawing"
description: "What raylib does today, what replaces each part, the steps, the tests, the platform limits and what needs approval."
updatedAt: 2027-01-01
---

# Own renderer: GLFW and OpenGL in place of raylib's window and drawing

> **Context**: The plan for leaving raylib's window and renderer. **None of it is built.** You chose GLFW and OpenGL from end to end, with raylib kept for audio and decoding, on 2026-12-31. Up: [start here](../start-here.md).

## The short answer

GLFW opens the window and reads input, and OpenGL draws, from start to finish. Games keep calling `renderer::Renderer`. Behind it, drawing logic of our own in the engine talks to a small graphics device, and a new adapter, `source/adapters/openGl/`, defines that device and the window. raylib stays in the repository for audio, inflate and decoding. The new back end becomes the default once it draws Rime Run the same.

## Decision: our own renderer on GLFW and OpenGL

Supersedes: [one GPU boundary with WebGPU behind it](../../architecture.md#decision-one-gpu-boundary-with-webgpu-behind-it) (3), [SDL for window and input](platform.md#decision-one-class-sdl-for-window-and-input-on-both-targets) (57), and, for the window and drawing, [raylib under platform](app.md#decision-raylib-under-platform-for-now) (87) and [raylib does whatever it can](../game/rime-run.md#decision-raylib-does-whatever-it-can) (97).

- **What:** we write the renderer ourselves in OpenGL, with GLFW for the window and input: a 4.1 core context on macOS, OpenGL ES 3.0 (WebGL 2) on the web. Engine code uses only what both have.
- **Why:** you chose this on 2026-12-31: it is time to build our own rendering engine. Rejected: staying on raylib; WebGPU first, which was designed and never built.
- **How:** one adapter for both libraries, because they share one context. `BFROST_BACKEND` is `raylib` (default) or `openGl` until parity. HLSL stays the shader source ([99](renderer.md#decision-hlsl-shaders-compiled-through-spir-v-at-build-time)).
- **Impact:** two back ends to keep while the steps run. macOS deprecated OpenGL, so a later Metal or WebGPU back end is likely; it would be another adapter behind the same interfaces.

## Decision: drawing logic in the engine over a small graphics device

Refines the **How** of [our own renderer](#decision-our-own-renderer-on-glfw-and-opengl). **Taken for you, not confirmed.** Not built.

- **What:** `renderer` declares a `Device` that makes vertex and index buffers, vertex arrays, shaders, textures and framebuffers, and sets state, clears and draws. The batch, text layout, mesh list and camera are engine code over it. `source/adapters/openGl/` implements `Device` and `platform::Window`.
- **Why:** you asked on 2026-12-31 for OpenGL from end to end, built as a proper engine. The logic is then tested with a fake device on any machine, CI included, and a later back end writes only the device. Rejected: all drawing inside the adapter, which hides it from CI and repeats it for each back end; a command layer of global static calls, because only the log may be global.
- **How:** `renderer::CreateDeviceRenderer(std::unique_ptr<Device>)` gives the `Renderer`; the adapter's `Renderer::Create` calls it. Resources are owned by `std::unique_ptr` and named by id above the device.
- **Impact:** a few virtual calls for each batch or mesh group, never for each object. The designed `gpu` module is not built.

## Files

Everything below is **designed, not built**, except `renderer.h` and `platform/window.h`.

```text
source/engine/systems/renderer/
  include/renderer/
    renderer.h             built: what a game and the editor call; unchanged
    device/
      device.h             Device: state, viewport, clear, draw, and it makes the resources
      buffer.h             BufferLayout, VertexBuffer, IndexBuffer
      vertexArray.h        VertexArray
      shader.h             Shader, set from uniform blocks
      texture.h            TextureDesc, Texture
      framebuffer.h        FramebufferDesc, Framebuffer
  src/
    deviceRenderer.cpp     Renderer written over Device
    batch2d.cpp            rectangles, images and triangles; flushes on a new texture or clip
    textLayout.cpp         glyph places for one string
    meshStore.cpp          uploaded meshes by id
source/adapters/openGl/
  src/
    window.cpp             platform::Window with GLFW: create, resize, close, clock
    input.cpp              GLFW callbacks into our buttons, mouse and typed text
    context.cpp            make current, vsync, swap, log the OpenGL version
    device.cpp             renderer::Device
    buffer.cpp             vertex and index buffers
    vertexArray.cpp
    shader.cpp             compile, link, keep the old program on failure
    texture.cpp
    framebuffer.cpp
    renderer.cpp           Renderer::Create
    desktop/  web/         what differs by platform
tests/renderer/            batch, layout and renderer tests with fakeDevice.h
tests/openGl/              pixel tests with a hidden window
```

The context has one implementation, so it stays private to the adapter and has no public interface. Engine shaders stay in `source/shaders/`.

## Who replaces what

| raylib does today | Replaced by | When |
|---|---|---|
| window, close, resize, Retina, vsync, frame cap, clock | GLFW; the frame cap is our own wait | step 1 |
| keys, mouse, wheel, typed text, cursor capture | GLFW callbacks; [button numbers](platform.md#decision-one-button-table-with-glfws-numbers) are already GLFW's | step 1 |
| buffers, shaders, draw calls | our `Device` on OpenGL | step 2 |
| rectangles, images, Dear ImGui triangles, pixel textures | our own 2D batch; Dear ImGui already draws through `Renderer`, so it needs no back end of its own | step 3 |
| image decoding | raylib, behind a new `assets` function, as `Inflate` is today | step 3 |
| fonts and text | raylib still rasterises the atlas; we lay out and draw | step 4 |
| the picture the editor's viewport shows (`SetPicture`, `EndPicture`) | our framebuffer | step 5 |
| meshes, boxes, camera, depth, MSAA | vertex arrays and buffers of our own | step 6 |
| loading game shaders, uniforms, background | our `Shader`; the HLSL build and the block names stay | step 7 |
| web canvas and build | Emscripten's built-in GLFW and WebGL 2; shaders built as GLSL ES 3.00 | steps 1 to 8 |
| audio, `Inflate` and `Deflate`, program folder, its log | stays raylib | not planned |

## How the adapter fits

- The engine already declares `Window::Create`, `Renderer::Create`, `Audio::Create` and `assets::Inflate`, and CMake chooses who defines them ([116](../build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter)). With `openGl`, the raylib adapter compiles only audio, inflate, decoding and the program folder.
- Image and font decoding become functions that `assets` declares and the raylib adapter defines, so `openGl` never includes raylib.
- The window swaps buffers at the start of `PumpEvents`, so the renderer never calls GLFW.
- While raylib is linked, GLFW is the copy inside `vendor/raylib`, which raylib already builds on the Mac and Linux. Two copies would clash at link time.
- No OpenGL loader is needed: macOS and Emscripten declare the functions, and Linux's driver library exports them. Windows will need one.

## Steps

Each step ends with `make check` passing on both back ends.

| Step | Builds | You see (Rime Run on `openGl`) | Tested by |
|---|---|---|---|
| 1 | the switch, GLFW window, input, context, clear | an empty window in the sky colour that resizes and closes | tap, mouse delta and capture logic; clear colour read back |
| 2 | `Device`, buffers, vertex array, shader | one coloured rectangle | layout offsets and stride; a broken shader is refused; pixels read back |
| 3 | textures, 2D batch, images, `DrawTriangles` | the splash and the editor | batch breaks and clipping on the fake device; pixels read back |
| 4 | fonts and text | the menu and HUD | glyph placement; pixels read back |
| 5 | framebuffer | `make edit` shows the flat drawing inside the viewport | resize; pixels read back from the picture |
| 6 | meshes, boxes, camera, depth | the jet and land in plain colours | matrices; near hides far |
| 7 | game shaders and background | the full look | a broken shader keeps the plain one |
| 8 | web, Retina, `Stats`, `Backend` | the same picture on Mac and web | you play both back ends side by side |

After step 8 and your yes: `openGl` becomes the default, and raylib's `window.cpp`, `renderer.cpp` and `geometry.cpp` are deleted (the geometry code moves to the engine).

## Engine parts around the renderer

A full engine also needs these. None is part of the renderer steps, and each is **designed or only named, not built**.

| Part | Today | Note |
|---|---|---|
| events (resize, focus, close) | the window is polled | [app](app.md#not-built-yet) |
| layers | one `Game`, plus the editor hook | [the loop](app.md#the-loop) |
| entities and components | `world::World` with `Add`, `Find`, `Each`, `Name` | [scene](world.md#scene-entities-components-and-scene-files) |
| scene files and saving | not built | [scene files](world.md#scene-files) |
| project file, asset browser with import | `game.json` holds name and version; the browser only lists files | [project](app.md#project-reads-gamejson), [editor](editor.md) |
| picking and gizmos | built in the editor without the graphics card; picking on it would need a whole-number colour target, which 4.1 and WebGL 2 have | [editor](editor.md#build-order) |

## Testing without a screen

- Logic with no graphics calls (batching, layout, matrices, input state) is split from the calls and tested everywhere, CI included.
- Pixel tests open a hidden GLFW window, draw into a framebuffer and read it back. They run on a Mac with `make check`.
- CI's Linux machine has no display, so pixel tests are left out there until you approve a virtual display (Xvfb with Mesa). Leaving them out is printed, never silent.

## Platform limits

The minimum, **not confirmed**: macOS OpenGL 4.1 core, web WebGL 2.

| Where | Limit |
|---|---|
| macOS | OpenGL stops at 4.1 and Apple deprecated it in 2018; it may be removed |
| Web | WebGL 2 is OpenGL ES 3.0: no compute, geometry shaders or wireframe mode, and lines are one pixel wide; the browser owns the loop and can drop the context. Phones without WebGL 2 are dropped, where raylib's build needs only WebGL 1 |
| Both | 16 textures in one batch; OpenGL errors are checked with `glGetError` in debug builds |

A desktop-only engine on OpenGL 4.5 or newer would use the features below. 4.1 has none of them, so we do not.

| Not in 4.1 | Since | We do instead |
|---|---|---|
| direct state access (`glCreate*`, `glTextureSubImage2D`, `glBindTextureUnit`) | 4.5 | bind, then change |
| immutable texture storage (`glTexStorage2D`) | 4.2 | `glTexImage2D` |
| `binding =` on uniform blocks and samplers | 4.2 | set each binding after linking |
| loading SPIR-V shaders | 4.6 | turn SPIR-V into GLSL at build time, as today |
| clearing a texture directly (`glClearTexImage`) | 4.4 | `glClearBuffer*` on the framebuffer |
| debug message callback | 4.3 | `glGetError` |
| compute shaders and storage buffers | 4.3 | no technique that needs them |

## Needs your approval

Nothing is added until you say yes.

| Ask | For | Needed by |
|---|---|---|
| WebGL 2 as the web minimum, OpenGL 4.1 on macOS | OpenGL ES 3.0 shaders | step 1 |
| Xvfb and Mesa packages in CI | pixel tests in CI | optional |
| a built-in font (`ProggyClean.ttf`, already in `vendor/imgui`) | text when a game sets none; raylib has its own | step 3 |
| [GLFW](https://github.com/glfw/glfw) 3.4 submodule | our own copy, once raylib is removed | only to remove raylib |
| [stb](https://github.com/nothings/stb), [miniaudio](https://github.com/mackron/miniaudio), [miniz](https://github.com/richgel999/miniz) | decoding, audio, packs, once raylib is removed | only to remove raylib |

## Not designed

- Removing raylib completely, events, layers, shadows, materials and a Metal or WebGPU back end.
