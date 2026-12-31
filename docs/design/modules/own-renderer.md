---
title: "Own renderer: GLFW and OpenGL in place of raylib's window and drawing"
description: "What raylib does today, what replaces each part, the steps, the tests, the platform limits and what needs approval."
updatedAt: 2026-12-31
---

# Own renderer: GLFW and OpenGL in place of raylib's window and drawing

> **Context**: The plan for leaving raylib's window and renderer. **None of it is built.** Up: [start here](../start-here.md).

## The short answer

A new adapter, `source/adapters/openGl/`, defines `platform::Window` with GLFW and `renderer::Renderer` with OpenGL. The interfaces stay, so games and the engine do not change. CMake picks the back end. raylib stays the default until the new one draws Rime Run the same, and it keeps doing audio and file decoding after that.

## Decision: our own renderer on GLFW and OpenGL

Supersedes: [one GPU boundary with WebGPU behind it](../../architecture.md#decision-one-gpu-boundary-with-webgpu-behind-it) (3), [SDL for window and input](platform.md#decision-one-class-sdl-for-window-and-input-on-both-targets) (57), and, for the window and drawing, [raylib under platform](app.md#decision-raylib-under-platform-for-now) (87) and [raylib does whatever it can](../game/rime-run.md#decision-raylib-does-whatever-it-can) (97).

- **What:** we write the renderer ourselves in OpenGL, with GLFW for the window and input: a 4.1 core context on macOS, OpenGL ES 3.0 (WebGL 2) on the web. Engine code uses only what both have.
- **Why:** you chose this on 2026-12-31: it is time to build our own rendering engine. Rejected: staying on raylib; WebGPU first, which was designed and never built.
- **How:** one adapter for both libraries, because they share one context. `BFROST_BACKEND` is `raylib` (default) or `openGl` until parity. HLSL stays the shader source ([99](renderer.md#decision-hlsl-shaders-compiled-through-spir-v-at-build-time)).
- **Impact:** two back ends to keep while the steps run. macOS deprecated OpenGL, so a later Metal or WebGPU back end is likely; it would be another adapter behind the same interfaces.

## Who replaces what

| raylib does today | Replaced by | When |
|---|---|---|
| window, close, resize, Retina, vsync, frame cap, clock | GLFW; the frame cap is our own wait | step 1 |
| keys, mouse, wheel, cursor capture | GLFW callbacks; [button numbers](platform.md#decision-one-button-table-with-glfws-numbers) are already GLFW's | step 1 |
| rectangles, images, Dear ImGui triangles, pixel textures | our own 2D batch; Dear ImGui already draws through `Renderer`, so it needs no back end of its own | step 2 |
| fonts and text | raylib still rasterises the atlas; we lay out and draw | step 3 |
| image decoding | raylib, behind a new `assets` function, as `Inflate` is today | step 2 |
| meshes, boxes, camera, depth, MSAA | vertex arrays and buffers of our own | step 4 |
| loading game shaders, uniforms, background | `glCreateShader` and `glUniform4fv`; the HLSL build and the block names stay | step 5 |
| web canvas and build | Emscripten's built-in GLFW and WebGL 2; shaders built as GLSL ES 3.00 | steps 1 to 6 |
| audio, `Inflate` and `Deflate`, program folder, its log | stays raylib | not planned |

## How the adapter fits

- The engine already declares `Window::Create`, `Renderer::Create`, `Audio::Create` and `assets::Inflate`, and CMake chooses who defines them ([116](../build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter)). With `openGl`, the raylib adapter compiles only audio, inflate, decoding and the program folder.
- Image and font decoding become functions that `assets` declares and the raylib adapter defines, so `openGl` never includes raylib.
- The window swaps buffers at the start of `PumpEvents`, so the renderer never calls GLFW.
- Until raylib is gone, GLFW is the copy inside `vendor/raylib`, which raylib already builds on the Mac and Linux. Two copies would clash at link time.
- No OpenGL loader is needed: macOS and Emscripten declare the functions, and Linux's driver library exports them. Windows will need one.
- Inside the adapter: vertex data with a stated layout, a 2D batch that flushes only when the texture or clip changes, one white pixel for plain rectangles. An offscreen framebuffer comes with the editor's viewport, not before.

## Steps

Each step ends with `make check` passing on both back ends.

| Step | Builds | You see (Rime Run on `openGl`) | Tested by |
|---|---|---|---|
| 1 | the switch, window, input, clear | an empty window in the sky colour that resizes and closes | tap, mouse delta and capture logic; clear colour read back |
| 2 | 2D batch, images, `DrawTriangles` | the splash and the debug window | batch breaks and clipping; pixels read back |
| 3 | fonts and text | the menu and HUD | glyph placement; pixels read back |
| 4 | meshes, boxes, camera, depth | the jet and land in plain colours | matrices; near hides far |
| 5 | game shaders and background | the full look | a broken shader keeps the plain one |
| 6 | web, Retina, `Stats`, `Backend` | the same picture on Mac and web | you play both back ends side by side |

After step 6 and your yes: `openGl` becomes the default, and raylib's `window.cpp`, `renderer.cpp` and `geometry.cpp` are deleted (the geometry code moves to `openGl`).

## Testing without a screen

- Logic with no graphics calls (batching, layout, matrices, input state) is split from the calls and tested everywhere, CI included.
- Pixel tests open a hidden GLFW window, draw into a framebuffer and read it back. They run on a Mac with `make check`.
- CI's Linux machine has no display, so pixel tests are left out there until you approve a virtual display (Xvfb with Mesa). Leaving them out is printed, never silent.

## Platform limits

| Where | Limit |
|---|---|
| macOS | OpenGL stops at 4.1 and Apple deprecated it in 2018; it may be removed. No compute shaders, storage buffers, direct state access or debug callback |
| Web | WebGL 2 is OpenGL ES 3.0: no compute, geometry shaders, storage buffers or wireframe mode; the browser owns the loop and can drop the context. Phones without WebGL 2 are dropped, where raylib's build needs only WebGL 1 |
| Both | so no technique that needs compute; OpenGL errors are checked with `glGetError` in debug builds |

## Needs your approval

Nothing is added until you say yes.

| Ask | For | Needed by |
|---|---|---|
| WebGL 2 as the web minimum | OpenGL ES 3.0 shaders | step 1 |
| Xvfb and Mesa packages in CI | pixel tests in CI | optional |
| a built-in font (`ProggyClean.ttf`, already in `vendor/imgui`) | text when a game sets none; raylib has its own | step 3 |
| [GLFW](https://github.com/glfw/glfw) 3.4 submodule | our own copy, once raylib is removed | only to remove raylib |
| [stb](https://github.com/nothings/stb), [miniaudio](https://github.com/mackron/miniaudio), [miniz](https://github.com/richgel999/miniz) | decoding, audio, packs, once raylib is removed | only to remove raylib |

## Not designed

- Removing raylib completely, the editor's viewport, shadows, materials and a Metal or WebGPU back end.
