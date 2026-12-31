---
title: "Research: graphics, audio and libraries"
description: "What limits our graphics and audio, what other engines use, which free libraries fit, and what Rime Run is missing."
updatedAt: 2026-12-30
---

# Research: graphics, audio and libraries

> **Context**: Research for a high-fidelity, permissively licensed game on the web, then phones. Up: [start here](../start-here.md).

## The short answer

- Stay on raylib for now. Write shaders in HLSL only and replace raylib pieces inside its adapter where it pays.
- raylib can carry a polished, stylised-realistic look. It has no compute shaders on Mac or web and no iOS backend.
- For audio, the best fit is miniaudio, which raylib already uses inside.
- Use permissive libraries only: MIT, BSD, zlib, Apache 2.0 or public domain.
- Rime Run cannot yet be built for the web or Android, and its gameplay has gaps listed below.

Nothing on this page is a decision, and nothing it proposes is built. It comes from reading the code and from web research on 2026-12-30. No frame rate, download size or device behaviour was measured.

## What the owner asked for

| Topic | Wish |
|---|---|
| Rime Run | the flagship and the engine's stress test: high-fidelity graphics, top gameplay, improved release after release |
| Platforms | web first, then mobile (Android, later iOS); the Mac build exists |
| Cost | completely free, no royalties or revenue limits, usable in closed-source software |
| Effort | no from-scratch renderer now; small pieces over time |

## raylib today

The repository pins raylib 6.2.

| Area | Limit |
|---|---|
| Graphics API | OpenGL 3.3 on Mac, which Apple has deprecated; WebGL 1 in our web build |
| Android | raylib's build sets OpenGL ES 2.0; getting 3.0 is not checked |
| Compute | needs OpenGL 4.3, so none on Mac or web |
| Off-screen targets | no multisampling, so a bloom pass loses today's 4x smoothing |
| Culling and detail levels | none; our own code |
| Audio | volume, pitch and pan; its 3D engine and mixing groups are compiled out |
| iOS | no backend |

### What it can still give us

Every item is a proposal. Sizes are relative.

| Step | Work | Size |
|---|---|---|
| 1. Base | WebGL 2 and OpenGL ES 3.0, matching output from `cmake/shaders.cmake`, a repeatable fly-through with frame times | medium |
| 2. Speed | land in tiles, skip unseen ones, detail levels, instanced trees | medium |
| 3. Cheap looks | smooth normals and baked soft shading | small |
| 4. Light | sun shadows, one tone-map pass, bloom | medium |
| 5. Realism | textures, normal maps, materials, sky reflections, particles | large |

Replacing raylib's drawing piece by piece works while it stays on OpenGL. Moving to WebGPU swaps the window and renderer together.

On phone chips each extra pass costs memory traffic, so add one effect at a time and measure it ([Vulkan guide](https://docs.vulkan.org/guide/latest/tile_based_rendering_best_practices.html)).

## Other renderers

| Option | Licence | Note |
|---|---|---|
| [Filament](https://github.com/google/filament) | Apache 2.0 | ready materials, shadows and effects on Android, iOS and WebGL 2; its own material format; no window, input or audio |
| [bgfx](https://github.com/bkaradzic/bgfx) | BSD 2-clause | a low-level layer; lighting is ours |
| Our own `gpu` over WebGPU | ours | the [designed](../modules/gpu.md) route; most work; old phones and browsers are the risk |

The `gpu` note covers 2D only: it has no depth format and no compute. It needs revising before a 3D renderer is built on it.

For Filament, no web download size or low-end phone figures were found, and using it from our own C++ on the web is not confirmed.

## What other engines use

| Engine | Graphics | Borrowed libraries | Licence |
|---|---|---|---|
| Godot | its own; [OpenGL on the web](https://docs.godotengine.org/en/stable/tutorials/rendering/renderers.html), Vulkan, Metal or Direct3D 12 elsewhere | [SDL, Jolt, FreeType, HarfBuzz and more](https://github.com/godotengine/godot/blob/master/thirdparty/README.md) | MIT |
| Hazel, public version | its own, on Vulkan, Windows first | [GLFW, GLM, spdlog, Box2D, Dear ImGui](https://github.com/TheCherno/Hazel) | Apache 2.0; the advanced version is private |
| Open 3D Engine, successor of Lumberyard | its own, called Atom | PhysX; Wwise is optional | [Apache 2.0 or MIT](https://github.com/o3de/o3de) |
| Unreal Engine | its own | not checked | [royalties above a revenue threshold](https://www.unrealengine.com/eula/unrealengine), so it fails the free rule |

The lesson: engines write their own renderer and borrow almost everything else. A simpler OpenGL renderer for the web is normal.

## Audio

Recommendation: [miniaudio](https://github.com/mackron/miniaudio), public domain or MIT-0. Its [change list](https://raw.githubusercontent.com/mackron/miniaudio/master/CHANGES.md) tops at 0.11.26 (2026-10-31). It has 3D positioning, sound groups and streaming, with Android and web backends. No head-related (HRTF) filtering was found.

| Library | Licence | Why not first |
|---|---|---|
| SDL3_mixer | zlib | only worth it with SDL3 |
| SoLoud | zlib | reported without a release for years; not confirmed |
| OpenAL Soft | LGPL | conditions are awkward for phone packages |
| [Steam Audio](https://valvesoftware.github.io/steam-audio) | Apache 2.0 | adds HRTF; Android and web not checked |
| FMOD, Wwise | commercial, free under limits | not completely free; vendor terms not read |

Proposed order:

1. On raylib: let shots overlap with `LoadSoundAlias`, set volume and side by distance, use recorded sounds.
2. Later: use miniaudio directly in its own adapter and turn raylib's audio module off, so two copies do not clash.
3. Check in a browser that sound starts after the first tap.

## Licences

Only permissive licences: no fees, royalties or revenue limits, and every new library and asset checked before it is added. This is not legal advice.

| Library | Licence |
|---|---|
| raylib, SDL3 | zlib |
| miniaudio | public domain or MIT-0 |
| spdlog, doctest, Dear ImGui, Jolt, ENet | MIT |
| GLM | MIT or Happy Bunny |
| inih, PhysX | BSD 3-clause |
| Filament, Basis Universal | Apache 2.0 |
| HarfBuzz | Old MIT |
| FreeType | FreeType licence or GPLv2: take the FreeType licence |

- Ship every licence notice with the game.
- Do not link GPL code. Avoid LGPL.
- Assets: prefer CC0; CC BY needs credit; never non-commercial. Fonts under the SIL Open Font License are fine.

Libraries are free, stores are not. Apple's small business programme takes [15%](https://developer.apple.com/app-store/small-business-program/) up to 1 million US dollars a year. Developer account fees and Google's terms were not verified.

### Libraries to consider when a need arrives

Each needs the owner's approval first.

| Need | Candidate |
|---|---|
| physics and collision | Jolt |
| shaped text | FreeType, HarfBuzz |
| compressed textures | Basis Universal |
| multiplayer | ENet |

## Android

- Google says new games should [use Vulkan](https://developer.android.com/games/develop/vulkan/overview), and OpenGL ES is no longer actively developed. It still runs.
- New apps and updates must [target API level 36](https://support.google.com/googleplay/android-developer/answer/11926878) (from a search summary).
- Native code must [support 16 KB memory pages](https://developer.android.com/guide/practices/page-sizes).
- [Frame Pacing](https://developer.android.com/games/sdk/frame-pacing) steadies frames; [Oboe](https://developer.android.com/games/agdk/libraries-overview) gives low-delay audio.

## Rime Run gaps

Read from the code, not from play.

### Before anyone can play it on the targets

- No web build or package of the game, and nothing for Android.
- No touch or gamepad input ([decision 119](../modules/app.md#decision-mouse-and-keyboard-only-for-now)).
- Screen shapes, pausing in the background and a lost graphics context are not handled for phones.

### Gameplay

| Finding | Proposal |
|---|---|
| the missile warning can show at up to 900 m, but flares act only within 700 m | match the two |
| climbing costs no speed, braking does not tighten turns, roll only changes the look | let speed and bank matter |
| one enemy behaviour; enemies fly slower than the player's cruise and ignore being shot at | roles, evasion, boost |
| aim help and lock take the first enemy in the list | take the one nearest the nose, allow switching |
| trees, landmarks, gates and jets are not solid | simple collision shapes |
| the camera freezes during a crash; no shake, hit marker or damage direction | add feedback |
| the step follows the frame rate | fixed simulation step |
| no saves, settings, tutorial or progression; one map | add them in that order |

### Graphics

Land, trees and landmarks are one mesh, drawn whole every frame. There are no shadows, textures or particles. Jets and land carry one colour per corner.

The design asks for [flat colours and hard-edged light](../game/rime-run.md#look-and-sound), and the owner now asks for realism. The art style is still [open](../decisions.md#defaults-for-open-technical-choices).

## Order of work

1. Play the Mac build and record what feels wrong and today's frame times, from the [debug window](../modules/debug.md#decision-a-dear-imgui-debug-window-in-debug-and-release-builds); it does not measure GPU time.
2. Fix the flare range, the simulation step and saving; split the land.
3. Improve the picture on the desktop.
4. Build and publish for the web.
5. Deepen flying, combat and maps.
6. Build for Android, then iOS.
7. Add monetisation, privacy settings and store listings.

## Open choices

| Choice | Why it matters |
|---|---|
| realistic or flat-colour style | sets the art cost and the graphics steps |
| arcade flying with weight, or a simulator | sets the flight model |
| weakest phone to support | every performance target depends on it |
