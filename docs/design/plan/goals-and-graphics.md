---
title: "Goals and graphics: how quality is measured"
description: "The six goals with their targets, and how the first game gets its picture: textures, lighting, anti-aliasing, effects and quality tiers."
updatedAt: 2027-01-01
---

# Goals and graphics: how quality is measured

> **Context**: The six goals with their targets, and how the first game gets its picture: textures, lighting, anti-aliasing, effects and quality tiers. Up: [start here](../start-here.md).

## The short answer

The [first game](../start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes) draws lit 3D meshes, then sprites, at 60 frames a second, with three quality tiers for weak, middle and strong devices. Meshes, a sky and a game's own shaders are built; the quality tiers and physically based lighting are not. **Proposed** marks a target or choice that no other note states and that you have not accepted.

Proposed targets and tier values are the working default. **Default, not yet confirmed by the owner** ([defaults](../decisions.md#defaults-for-open-technical-choices)). A measured number replaces a proposed one. A tier changes settings only, so a game never needs different code for it.

## The six goals

A **stated** target is in the linked note; its number is still a proposal until measured on a phone.

| Goal | Target | State | Checked by |
|---|---|---|---|
| Performance | 60 frames a second on the weakest supported phone for 10 minutes; main thread 8 ms, GPU 12 ms | stated, [performance](../build/performance.md#budgets) | device run before a release |
| Graphics quality | every feature of the High tier at 1080 lines or more on desktop at 60 frames a second; no atlas bleeding or shimmer in a scripted camera pan | proposed | image tests and a benchmark scene |
| Optimisation | counts and sizes never rise over the baseline; median and 95th percentile times stay within 10% | stated, [regressions](../build/performance.md#how-regressions-are-caught) | a `bench` target |
| Memory profiles | 512 MB on a phone, split by part; 0 heap allocations in a warm frame; 50 level loads end at the first load's counters | stated, [memory](../build/performance.md#memory), [leaks](../build/safety-and-testing.md#memory-leaks) | tracked resources and the load loop test |
| Memory attribution | at least 90% of heap bytes in use belong to a named resource | proposed | memory panel against the process total |
| Debuggability | overlay in every non-release build within 1.0 ms and 2 MB; a 120-frame trace on every platform; a recorded replay gives the same state hash | stated, [debug layer](../modules/debug.md#cost), [diagnostics](../modules/core.md#profiling), [build plan](build-plan.md#steps-2-to-11) | step checks |
| Ease of building games | on a set-up Mac, a new game from a template to a running sample on Mac and web in under 10 minutes, with no engine file edited | proposed | do it from an empty folder before a release |
| Ease of building games | a one-file change is running again in under 10 s; a clean build under 5 minutes | first proposed; second stated, [scaling](../build/performance.md#growth-by-trigger) | timed on your Mac |

The download limits also belong to optimisation: 3 MB of code, a 10 MB first package and 8 s to the first screen on 20 Mbit/s ([budgets](../build/performance.md#budgets)).

The trial's web build took 6 s after a one-file change ([build times](../research/web-trial.md#measured-build-times-m1-pro)). The engine is larger, so 10 s is a guess.

## What the first game draws

Game one draws 3D meshes from build plan step 4; the diagram below predates that and shows the sprite order. It also uses the raster path with the `sprite` and `text` features ([every module](../build/layout.md#every-module-and-how-far-its-design-is)). Lighting, particles and post effects are further [features](../build/layout.md#systems), so each can be switched off or deleted alone. The order in a frame follows [the drawing design](../modules/renderer.md#how-drawing-stays-apart-from-the-scene):

The jet game needs one sun light and PBR materials, which arrive in [iteration 4](build-plan.md#order-of-work-the-jet-game-first). Sprites, textures and text arrive with step 5. **Proposed:** shadows and post effects follow step 10, when a phone can measure them.

| Step | Adds | Accepted when |
|---|---|---|
| Build plan 4 and 5 | sprites, atlases, text ([compressed textures come later](../decisions.md#taken-on-your-behalf-2026-12-27)) | the checks in the [build plan](build-plan.md#steps-2-to-11) |
| Graphics A, proposed | linear 16-bit float target, tone map, lit sprites with point lights | image check; lit benchmark inside the GPU budget on the phone |
| Graphics B, proposed | normal maps, bloom, particles, colour grade | the same, per tier |

## Textures

| Topic | Choice | Source |
|---|---|---|
| Format | KTX2 with Basis Universal, transcoded to BC, ETC2 or ASTC on the device | [assets](../modules/formats.md#cooked-formats) |
| Colour space | colour textures sRGB, normal maps and masks linear | [linear light](../modules/renderer.md#decision-light-is-computed-in-linear-space) |
| Mipmaps | built by the asset builder for every sprite that can be drawn smaller; none for pixel art | proposed |
| Atlas padding | 2 pixels today; **proposed** 4 pixels and edge extrusion for sheets with mipmaps, or lower mips bleed | [sprites](../modules/renderer.md#sprites-and-draw-order) |
| Sheet size | 2048 by 2048 at most | proposed |
| Alpha | premultiplied at build time, so edges have no dark fringe | [chosen](../decisions.md#taken-on-your-behalf-2026-12-27) |
| Pixel art | `filter: nearest`, whole-pixel camera, integer scale | [sprites](../modules/renderer.md#sprites-and-draw-order) |

**Estimate:** at 1 byte a texel plus a third for mipmaps, one 2048 sheet takes about 5.6 MB. The 160 MB [texture budget](../build/performance.md#memory) then holds about 28 sheets, or 14 pairs of colour and normal map, before render targets. Compression can spoil flat colour art, so the `.meta` file may ask for uncompressed, at four times the memory.

## 2D lighting

- One ambient colour, plus point and spot lights from `RenderFrame::Lights`.
- Light each sprite in its own fragment shader (forward lighting). No separate light buffer and no deferred pass.
- A normal map is optional per sprite; without one the sprite faces the camera.
- Cull lights to the view. Past the tier's count, keep the strongest at the screen and count the rest.
- A glow is an emissive mask that feeds bloom.
- Shadows are blob sprites under characters. Shadows cast from tile edges wait until a game needs them.

Light counts per tier are below; the engine maximum is `MAX_LIGHTS`, 256 ([limits](../modules/memory-and-limits.md#the-limits-table)). The `Sprite` and `Light` fields are not designed yet.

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
| Tone map | once, at the end of the world pass; a curve that leaves colours below white almost unchanged, so art keeps its look | Medium and High, when lighting is on; Low has [no tone map](#quality-tiers) |
| Bloom | the trial's down and up chain of small targets | Medium and High |
| Particles | cosmetic sprites simulated on the CPU ([camera and sprites](../modules/world.md#camera-tiles-and-sprite-animation)) | all, count differs |
| Colour grade, vignette, fade | one full-screen pass with tone map | Medium and High; fade on all |
| Screen shake, parallax | camera offset and layers, game code | all |
| Depth of field, motion blur, screen space reflections | not planned for game one | none |

The 2D layers and UI are drawn after tone mapping, so menus and text keep their exact colours.

## Quality tiers

Every costly feature has [low, medium, high and off](../research/web-trial.md#what-it-draws). A tier is a named set of those settings, changed at any frame without a rebuild. **All values below are proposed.** **Default, not yet confirmed by the owner.**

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

The game starts at the tier in `game.json`, and the player's choice is saved in [settings](../modules/services.md#settings). Picking a tier from a measurement at start-up is not designed. UI and text are always native, and pixel art never scales dynamically.

**Not yet confirmed by the owner:** Low uses 8-bit colour with no tone map ([why it is open](../decisions.md#fixes-not-yet-confirmed)). Its lights add up in 8 bits and clip at white, so bright areas lose detail. Check that the art still looks right there.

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
| 1 | meshes from glTF, depth, cameras, frustum culling | [assets and tools](../modules/assets.md#making-assets) |
| 2 | PBR materials with textures, one sun, one shadow map | built in the trial without textures |
| 3 | image lighting, shadow cascades, levels of detail, instancing | not built |
| 4 | many lights by screen tiles or clusters, ambient occlusion | not designed |
| 5 | skeletal animation with ozz-animation | [deferred](../modules/world.md#camera-tiles-and-sprite-animation) |
| 6 | ray and path trace paths | [renderer](../modules/renderer.md#switching-at-run-time); compute shaders only, no ray hardware in browsers |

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
