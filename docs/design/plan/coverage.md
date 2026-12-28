---
title: "Coverage"
description: "Every topic an engine design must settle, where this one settles it, and the choices you still have to make."
updatedAt: 2026-12-27
tags: [type/research, topic/game-engine, topic/architecture]
status: active
---

# Coverage

> **Context**: Every topic an engine design must settle, where this one settles it, and the choices you still have to make. Up: [Blackfrost](../overview.md).

## The short answer

Every engine topic is designed or deferred with a reason; thin or missing project topics now have decisions. Some product choices are yours, and each open technical choice has an unconfirmed default.

**Covered**: already said. **Added**: was missing, now decided. **Filled**: was thin. Nothing is built.

Engineering detail was added later on the same day: see the [architecture review](../history/reviews.md#architecture-review). Interfaces, testing and performance checks, rows marked thin in the project table, now have [low-level designs](../architecture/layout.md).

## Project topics

| Topic | Before | Now | Where |
|---|---|---|---|
| Goals | covered | covered | [overview](../overview.md#goal), [targets](goals-and-graphics.md#the-six-goals) |
| Non-goals | missing | added | [non-goals](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-what-the-engine-will-not-do) |
| Constraints | thin | filled | [non-goals](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-what-the-engine-will-not-do) |
| Components and boundaries | covered | covered | [layers](../architecture/layout.md#who-may-depend-on-whom) |
| Data flow | covered | covered | [one frame](../architecture/hld.md#what-happens-in-one-frame), [paths](../architecture/hld.md#every-other-path) |
| Ownership | covered | covered | [ownership](../architecture/hld.md#who-owns-what) |
| Interfaces | thin | thin | [sketches](../lld/app.md#where-modules-meet), not compiled |
| Threading | covered | covered | [threading](../architecture/hld.md#threading) |
| Memory | thin | filled | [budgets](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-budgets-are-set-before-features) |
| Errors | covered | covered | [errors](../architecture/02-assets-and-content-tools.md#errors) |
| Performance budgets | missing | added | [budgets](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-budgets-are-set-before-features) |
| Security | thin | filled | [trust](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-every-file-and-message-is-untrusted) |
| Privacy | missing | added | [logs and privacy](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-one-log-and-nothing-leaves-without-consent) |
| Assets | covered | covered | [assets](../architecture/02-assets-and-content-tools.md#assets-and-content-tools) |
| Platforms | covered | covered | [four platforms](../build/build-and-ship.md#four-platforms-come-early) |
| Build | covered | covered | [build](../build/build-and-ship.md#the-engine-builds-with-cmake-behind-one-script) |
| Test | thin | thin | [testing](../build/build-and-ship.md#testing); no performance or device test |
| Release and rollback | thin | filled | [release](../build/build-and-ship.md#decision-releases-are-numbered-and-kept) |
| Versioning | thin | filled | [versions](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-every-stored-format-carries-a-version) |
| Observability | missing | added | [logs](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-one-log-and-nothing-leaves-without-consent) |
| Decisions | covered | covered | in the note that owns each subject |
| Risks | missing as a list | added | [risks](../architecture/hld.md#risks) |
| Open questions | thin | filled | [choices](#choices-you-still-have-to-make), [defaults](#defaults-for-open-technical-choices) |

## Engine topics

**Designed** means a note says how it works. **Deferred** means it has a trigger and a reason. Nothing is built.

| Topic | State | Where |
|---|---|---|
| Units, axes, cameras | designed | [units](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-one-set-of-units-and-axes), [camera](../subsystems/subsystems.md#camera-tiles-and-sprite-animation) |
| Colour space | designed | [colour](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-light-is-computed-in-linear-space) |
| Time step and randomness | designed | [time](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-fixed-time-steps-and-one-seeded-generator) |
| Variables, ownership, pointers | designed | [variables and memory](../subsystems/memory-and-limits.md) |
| Containers, sizes, limits | designed, numbers unmeasured | [limits](../subsystems/memory-and-limits.md#which-container) |
| Threads and jobs | designed | [jobs](../lld/jobs.md#running-jobs) |
| Entities and scenes | designed | [entities](../lld/scene.md), [scene files](../lld/scene.md#scene-files) |
| Rendering and effects | designed | [renderer](../lld/renderer.md) |
| Physics | designed; Box2D by default, not confirmed | [physics](../lld/physics.md#physics) |
| Input | designed; rebinding screen deferred | [input](../lld/app.md#input) |
| Audio | designed; positional sound deferred | [audio](../lld/audio.md#audio) |
| Sprite draw order, atlases, pixel art | designed | [sprites](../subsystems/subsystems.md#sprites-draw-order-and-pacing) |
| Frame pacing, timers, 2D movement | designed | [pacing](../subsystems/subsystems.md#sprites-draw-order-and-pacing) |
| Prefabs | deferred | [prefabs](../subsystems/subsystems.md#sprites-draw-order-and-pacing) |
| Tiles and sprite animation | designed; skeletons deferred | [tiles and animation](../subsystems/subsystems.md#camera-tiles-and-sprite-animation) |
| Game states and level change | designed | [game states](../subsystems/subsystems.md#game-states) |
| Game UI | simple form designed; UI library deferred | [game UI](../subsystems/subsystems.md#game-ui) |
| Text and languages | designed for English; other scripts deferred | [text](../subsystems/subsystems.md#text-and-languages) |
| Saves and settings | designed | [save files](../lld/formats.md#common-header), [settings](../lld/services.md#settings) |
| Assets and import | designed | [assets](../lld/formats.md), [import](../subsystems/subsystems.md#asset-import) |
| Hot reload | designed for data; C++ rejected | [hot reload](../subsystems/subsystems.md#hot-reload) |
| Scripting | deferred | [scripting](../subsystems/subsystems.md#scripting) |
| Networking | deferred; single player | [networking](../subsystems/subsystems.md#networking) |
| Debug overlay | designed | [debug layer](../lld/debug.md#turning-it-on) |
| Editor | designed, built later | [editor](../subsystems/editor-design.md) |
| Agents and remote control | designed, built later | [agents](../architecture/02-assets-and-content-tools.md#driving-it-with-agents) |
| Logging and profiling | designed | [diagnostics](../lld/debug.md) |
| Crash reporting | local only; upload deferred | [crashes](../subsystems/subsystems.md#crash-reporting) |
| Window and lifecycle | designed | [lifecycle](../subsystems/subsystems.md#window-and-lifecycle) |
| Accessibility | basics designed | [text](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-text-is-utf-8-and-looked-up-by-key) |
| Packaging and release | designed for web and Mac | [packaging](../subsystems/subsystems.md#packaging) |
| AI, cutscenes, ads, achievements, modding, video, haptics, streaming | deferred | [deferred list](../subsystems/subsystems.md#deferred) |

## Choices you still have to make

The design works with the default until you choose.

| Choice | Default until then | Needed by |
|---|---|---|
| What the small 2.5D game is | a sample: a sprite that moves and collides with tiles ([start here](../start-here.md#choices-with-a-default)) | step 8 of the [build plan](build-plan.md) |
| Single player or multiplayer | single player | before `scene` |
| Analytics and crash reports | none sent | before the first public release |
| Languages the game ships in | English | before the first game UI |

Your weekly hours are also unknown, so no step has a date.

## Defaults for open technical choices

Every row is a **Default, not yet confirmed by the owner**; work proceeds on it. To confirm or change, edit the row and its linked note.

| Choice | Default | Why | How to change it |
|---|---|---|---|
| Art style | painted 2D sprites, linear filtering and mipmaps; pixel art stays a per-texture option | it fits the quality goal and the [texture design](goals-and-graphics.md#textures) | set `filter: nearest` in each `.meta` and drop normal maps from the tiers |
| Lighting timing | after step 10; the first release may ship without it | the minimal engine has no lights, and step 10 brings phone measurements | move [Graphics A](goals-and-graphics.md#what-the-first-game-draws) earlier in the build plan |
| Weakest phone | the iPhone already measured | it is the only phone with numbers | name another phone and measure the budgets on it |
| Target tiers | Low for the weakest phone, Medium for a recent phone, High for desktop | one tier for each class of device | edit the [tier table](goals-and-graphics.md#quality-tiers); `game.json` picks the starting tier |
| Performance targets | the proposed [goals](goals-and-graphics.md#the-six-goals), [budgets](../build/performance.md#budgets) and tier values | a check needs a number before anything is measured | change the number where it is stated, with the measurement that justifies it |
| Shader compiler | keep glslang 16.7.0 pinned, then naga; trial Slang at step 3, and DXC with Tint if Slang fails | it works today, and Slang writes WGSL and has macOS builds | swap the compiler inside `tools/shaderCompiler` |
| RmlUi WebGPU renderer | do not write it; game one draws its interface with sprites and text | game one needs few menus | reconsider past about five [menu screens](../subsystems/subsystems.md#game-ui) |
| Physics library | Box2D for game one; tile movement stays our own code; Jolt waits for 3D physics | game one needs only 2D physics, and Box2D is small | decide before step 8; the library stays private to `physics` |

## Key takeaways

- Units, colour and versions are cheap to fix now and costly later.
- The game idea changes most later; the sample stands in, so nothing is blocked.
