---
title: "Goals and Graphics Quality: design"
description: "How the six goals of the engine are measured, and how the first 2.5D game gets its picture quality: textures, 2D lighting, anti-aliasing, effects and quality tiers."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/performance]
status: active
---

# Goals and Graphics Quality: design

> **Context**: How the six goals of the engine are measured, and how the first 2.5D game gets its picture quality: textures, 2D lighting, anti-aliasing, effects and quality tiers. Up: [Blackfrost](../overview.md).

## The short answer

Game one draws lit sprites on the raster path in one frame budget with three quality tiers. **Proposed** marks a target or choice no other note states and you have not accepted. Nothing is built.

Proposed targets and tier values are the working default. **Default, not yet confirmed by the owner** ([defaults](coverage.md#defaults-for-open-technical-choices)).

## The six goals

A **stated** target is in the linked note; its number is still a proposal until measured on a phone.

| Goal | Target | State | Checked by |
|---|---|---|---|
| Performance | 60 frames a second on the weakest supported phone for 10 minutes; main thread 8 ms, GPU 12 ms | stated, [performance](../build/performance.md#budgets) | device run before a release |
| Graphics quality | every feature of the High tier at 1080 lines or more on desktop at 60 frames a second; no atlas bleeding or shimmer in a scripted camera pan | proposed | image tests and a benchmark scene |
| Optimisation | counts and sizes never rise over the baseline; median and 95th percentile times stay within 10% | stated, [regressions](../build/performance.md#how-regressions-are-caught) | `engine.py bench` |
| Memory profiles | 512 MB on a phone, split by part; 0 heap allocations in a warm frame; 50 level loads end at the first load's counters | stated, [memory](../build/performance.md#memory), [leaks](../build/safety-and-testing.md#memory-leaks) | tracked resources and the load loop test |
| Memory attribution | at least 90% of heap bytes in use belong to a named resource | proposed | memory panel against the process total |
| Debuggability | overlay in every non-shipping build within 1.0 ms and 2 MB; a 120-frame trace on every platform; a recorded replay gives the same state hash | stated, [debug layer](../lld/debug.md#cost), [diagnostics](../lld/core.md#profiling), [build plan](build-plan.md#steps-2-to-11) | step checks |
| Ease of building games | on a set-up Mac, `engine.py new` to a running sample on Mac and web in under 10 minutes, with no engine file edited | proposed | do it from an empty folder before a release |
| Ease of building games | a one-file change is running again in under 10 s; a clean build under 5 minutes | first proposed; second stated, [scaling](../build/performance.md#growth-by-trigger) | timed on your Mac |

The download limits also belong to optimisation: 3 MB of code, a 10 MB first package and 8 s to the first screen on 20 Mbit/s ([budgets](../build/performance.md#budgets)).

The trial's web build took 6 s after a one-file change ([build times](../build/build-and-ship.md#measured-build-times-m1-pro)). The engine is larger, so 10 s is a guess.

## What the first game draws

Game one uses the raster path with the `sprite` and `text` features ([what exists first](../architecture/layout.md#what-exists-first)). Lighting, particles and post effects are further [features](../architecture/layout.md#systems), so each can be switched off or deleted alone. The order in a frame follows [the drawing design](../architecture/01-today-the-trial-is-not-this.md#how-drawing-stays-apart-from-the-scene):

![What the first game draws](../../diagrams/first-game-draw-order.svg)

Edit: [`first-game-draw-order.drawio`](../../diagrams/first-game-draw-order.drawio)

The [build plan](build-plan.md#in-and-out) leaves lights out of the minimal engine. Sprites, textures and text arrive at steps 4 and 5. **Proposed:** lighting and effects follow step 10, when a phone can measure them.

| Step | Adds | Accepted when |
|---|---|---|
| Build plan 4 and 5 | sprites, atlases, text ([compressed textures come later](../decisions.md#taken-on-your-behalf-2026-12-27)) | the checks in the [build plan](build-plan.md#steps-2-to-11) |
| Graphics A, proposed | linear 16-bit float target, tone map, lit sprites with point lights | image check; lit benchmark inside the GPU budget on the phone |
| Graphics B, proposed | normal maps, bloom, particles, colour grade | the same, per tier |

## Textures

| Topic | Choice | Source |
|---|---|---|
| Format | KTX2 with Basis Universal, transcoded to BC, ETC2 or ASTC on the device | [assets](../lld/formats.md#cooked-formats) |
| Colour space | colour textures sRGB, normal maps and masks linear | [linear light](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-light-is-computed-in-linear-space) |
| Mipmaps | built by the asset builder for every sprite that can be drawn smaller; none for pixel art | proposed |
| Atlas padding | 2 pixels today; **proposed** 4 pixels and edge extrusion for sheets with mipmaps, or lower mips bleed | [sprites](../subsystems/subsystems.md#sprites-draw-order-and-pacing) |
| Sheet size | 2048 by 2048 at most | proposed |
| Alpha | premultiplied at build time, so edges have no dark fringe | [chosen](../decisions.md#taken-on-your-behalf-2026-12-27) |
| Pixel art | `filter: nearest`, whole-pixel camera, integer scale | [sprites](../subsystems/subsystems.md#sprites-draw-order-and-pacing) |

**Estimate:** at 1 byte a texel plus a third for mipmaps, one 2048 sheet takes about 5.6 MB. The 160 MB [texture budget](../build/performance.md#memory) then holds about 28 sheets, or 14 pairs of colour and normal map, before render targets. Compression can spoil flat colour art, so the `.meta` file may ask for uncompressed, at four times the memory.

## 2D lighting

- One ambient colour, plus point and spot lights from `RenderFrame::Lights`.
- Light each sprite in its own fragment shader (forward lighting). No separate light buffer and no deferred pass.
- A normal map is optional per sprite; without one the sprite faces the camera.
- Cull lights to the view. Past the tier's count, keep the strongest at the screen and count the rest.
- A glow is an emissive mask that feeds bloom.
- Shadows are blob sprites under characters. Shadows cast from tile edges wait until a game needs them.

Light counts per tier are below; the engine maximum is `MAX_LIGHTS`, 256 ([limits](../subsystems/memory-and-limits.md#the-limits-table)). The `Sprite` and `Light` fields are not designed yet.

## Anti-aliasing

Multisampling (MSAA) smooths the edges of triangles, not edges drawn inside a texture. A sprite's edge is inside its texture, so filtering does the work.

| Content | Method |
|---|---|
| Sprites | premultiplied alpha, linear filtering, mipmaps |
| Pixel art | none; integer scale |
| Text | distance-field font, one screen pixel of smoothing |
| Meshes in a 2.5D scene | 4x MSAA on the High tier only |

The trial draws with 4x MSAA. Temporal anti-aliasing is not planned: it blurs sprites and needs motion vectors.

## Effects

| Effect | How | Tier |
|---|---|---|
| Tone map | once, at the end of the world pass; a curve that leaves colours below white almost unchanged, so art keeps its look | all, when lighting is on |
| Bloom | the trial's down and up chain of small targets | Medium and High |
| Particles | cosmetic sprites simulated on the CPU ([subsystems](../subsystems/subsystems.md#camera-tiles-and-sprite-animation)) | all, count differs |
| Colour grade, vignette, fade | one full-screen pass with tone map | Medium and High; fade on all |
| Screen shake, parallax | camera offset and layers, game code | all |
| Depth of field, motion blur, screen space reflections | not planned for game one | none |

The 2D layers and UI are drawn after tone mapping, so menus and text keep their exact colours.

## Quality tiers

Every costly feature has [low, medium, high and off](../architecture/02-assets-and-content-tools.md#visual-features). A tier is a named set of those settings, changed at any frame without a rebuild. **All values below are proposed.** **Default, not yet confirmed by the owner.**

| Setting | Low | Medium | High |
|---|---|---|---|
| Meant for | weakest phone | recent phone | desktop |
| World resolution | dynamic, down to half | dynamic, down to three quarters | native |
| Visible lights | 8 | 32 | 64 |
| Normal maps | off | on | on |
| Bloom levels | off | 3 | 5 |
| Live particles | 2,000 | 8,000 | 32,000 |
| MSAA for meshes | off | off | 4x |
| World target | 8-bit sRGB, no tone map | 16-bit float | 16-bit float |

The game starts at the tier in `game.json`, and the player's choice is saved in [settings](../lld/services.md#settings). Picking a tier from a measurement at start-up is not designed. UI and text are always native, and pixel art never scales dynamically.

On Low the lights add up in 8 bits and clip at white. Check that the art still looks right there.

**Estimate:** at 780 by 1350, the size the trial drew on the iPhone, one 16-bit float target is about 8.4 MB, and 4x MSAA makes it about 34 MB before depth. That is why MSAA stays off on a phone.

## What is measured

| Measure | From | Compared with |
|---|---|---|
| GPU time per pass | `renderer::Stats::Passes`, where the device has timestamps; Xcode capture otherwise | the split below |
| CPU time to build and encode | profile scopes | 0.8 and 2.5 ms ([budgets](../build/performance.md#budgets)) |
| Draw calls, visible sprites, lights culled | metrics | 500 draws on a phone; tier counts |
| Texture and buffer bytes | `renderer::Stats` | [memory budget](../build/performance.md#memory) |
| Picture | image tests, one set per tier and back end | tolerance, [tests](../build/safety-and-testing.md#tests) |
| Overdraw and fill | a proposed `lit-sprites` benchmark scene: 20,000 sprites and the tier's lights | baseline of this machine |
| Heat | 10 minute run on the phone | no frame rate drop |

**Proposed split of the 12 ms GPU budget,** to be replaced by measurement:

| Pass | ms |
|---|---|
| World sprites with lighting | 6.0 |
| Particles | 1.0 |
| Bloom and tone map | 2.5 |
| 2D layers, text and UI | 1.0 |
| Spare | 1.5 |
| **Total** | **12.0** |

Browsers round GPU timestamps, so measure short passes natively.

## What comes later for 3D

In this order, each when a game needs it. None of it is in the minimal engine.

| Order | Adds | Note |
|---|---|---|
| 1 | meshes from glTF, depth, cameras, frustum culling | [assets and tools](../architecture/02-assets-and-content-tools.md#assets-and-content-tools) |
| 2 | PBR materials with textures, one sun, one shadow map | built in the trial without textures |
| 3 | image lighting, shadow cascades, levels of detail, instancing | not built |
| 4 | many lights by screen tiles or clusters, ambient occlusion | not designed |
| 5 | skeletal animation with ozz-animation | [deferred](../subsystems/subsystems.md#camera-tiles-and-sprite-animation) |
| 6 | ray and path trace paths | [renderer](../lld/renderer.md#switching-at-run-time); compute shaders only, no ray hardware in browsers |

## Decision: picture quality is bought inside the frame budget

- **What:** every graphics feature has a tier setting and a measured cost before it is on by default.
- **Why:** higher quality and 60 frames a second on a phone pull against each other. Rejected: one setting for all devices, and adding effects first and optimising later.
- **How:** image test, benchmark and phone run per tier.
- **Impact:** each feature takes longer to add. **Proposed.**

## Decision: forward lighting for sprites

- **What:** sprites are lit where they are drawn.
- **Why:** it fits transparent sprites and one target. Rejected: a deferred 2D light pass, which needs extra targets on a phone and handles transparency badly; and baked light only, which cannot move.
- **How:** a light list per view in a buffer the fragment shader reads.
- **Impact:** cost grows with lit pixels times lights, so tiers cap the count. **Proposed.**

## Open questions

Each has a working answer. **Default, not yet confirmed by the owner.** Reasons and how to change them are in [defaults](coverage.md#defaults-for-open-technical-choices).

| Question | Default |
|---|---|
| Is game one pixel art or painted art? | painted, with pixel art as a per-texture option |
| Lighting before the first release, or after it? | after step 10; the release need not wait |
| Which phone is the weakest you support? | the iPhone already measured |
| Are the proposed targets and tier values the ones you want? | yes, until a measurement replaces one |

## Key takeaways

- A measured number replaces a proposed one; tiers change settings, not code paths a game must know.
