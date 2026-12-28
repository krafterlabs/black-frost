---
title: "Architecture: Decision: scenes are versioned JSON, shipped as data packs"
description: "Part 3 of 3 of the detail behind the high-level design."
updatedAt: 2026-12-27
tags: [type/research, topic/game-engine, topic/architecture]
status: active
part_of: ../architecture.md
---

# Architecture: Decision: scenes are versioned JSON, shipped as data packs

> **Context**: Part 3 of 3 of the detail behind the [high-level design](hld.md).

## Decision: scenes are versioned JSON, shipped as data packs

- **What:** JSON scenes with stable IDs; a release is a program, packs and a manifest.
- **Why:** readable by you and agents; content changes without a rebuild. Rejected: binary scenes first; everything in one `wasm` file.
- **How:** asset builder and packager share `foundation/formats`.
- **Impact:** slower loading than binary until you measure and convert.

## Decision: what the engine will not do

- **What:** no WebGL2 fallback, hardware ray tracing, consoles, binary plugins or installed SDK; game one has no multiplayer or modding.
- **Why:** one person with AI agents and only a Mac builds it. Rejected: a general engine, as no game would ship.
- **How:** add one only when a game needs it, with its own decision; libraries stay open source, web stays first.
- **Impact:** some players and platforms are left out.

## Decision: one set of units and axes

- **What:** metres, seconds, kilograms and radians. Right-handed, +Y up, and a camera looks along -Z. Depth runs from 0 to 1.
- **Why:** [glTF](https://github.com/KhronosGroup/glTF/blob/main/specification/2.0/Specification.adoc) is right-handed, +Y up, in metres and radians, so models need no conversion. Rejected: pixels as world units, because physics expects metres.
- **How:** `foundation/math` owns the projection helpers, as the trial's `perspectiveRH_ZO` does. A 2.5D game sets pixels per metre. Screen and UI coordinates start top left, in pixels.
- **Impact:** a glTF model's front faces +Z, so an importer or scene turns it when it must face away from the camera.

## Decision: light is computed in linear space

- **What:** shaders light in linear values into a 16-bit float target, converting to sRGB once at the end.
- **Why:** blending and lighting are wrong on sRGB values. Rejected: each shader converting itself.
- **How:** colour textures load as sRGB, data textures such as normals as linear; the tone-map pass converts, and 2D layers after it follow the same rule.
- **Impact:** every texture states its kind. The trial approximates the conversion with a power of 2.2.

## Decision: budgets are set before features

- **What:** 60 frames a second on the weakest supported phone, so 16.7 ms a frame. Proposed limits: 8 ms of main-thread work, 3 MB of engine download (Brotli), a 10 MB first package and 512 MB of memory on a phone.
- **Why:** a limit found after building forces rework. Rejected: optimising at the end.
- **How:** the frame overlay shows time against each limit, and the packager fails over the size limits. Measure on the phone before trusting the numbers.
- **Impact:** only the frame rate has been measured against a real device; the other four limits are proposals. **Default, not yet confirmed by the owner.** See [defaults](../plan/coverage.md#defaults-for-open-technical-choices).

## Decision: every file and message is untrusted

- **What:** check packs, scenes, saves, scripts, network messages and remote commands before use.
- **Why:** anyone can change a web game's files. Rejected: trusting files the engine wrote.
- **How:** loaders check sizes, versions and ranges and return a `Result`, never `assert`; scripts get no file or network access; fuzz each parser; no secret goes into a game, as players can read it.
- **Impact:** more checking code. The [remote server rules](02-assets-and-content-tools.md#driving-it-with-agents) stand.

## Decision: every stored format carries a version

- **What:** scenes, saves, settings, packs and manifests each hold their own whole-number version.
- **Why:** engine and old files change at different times. Rejected: one engine version for all.
- **How:** a loader reads its own version, upgrades older files a step at a time and refuses newer. The engine uses Git tags `major.minor.patch`; `game.json` pins one.
- **Impact:** each format change needs an upgrade step and an old-file test.

## Decision: saves and settings are versioned files

- **What:** a save is JSON with game state, seed and step number; settings are a separate file.
- **Why:** a new release must not lose progress. Rejected: a database; saving whole memory.
- **How:** write a new file, then rename over the old. On the web, ask for [persistent storage](https://developer.mozilla.org/en-US/docs/Web/API/Storage_API/Storage_quotas_and_eviction_criteria) and offer export. Settings override order: engine, `game.json`, player, command line.
- **Impact:** Safari can delete script-written data after seven days of use without a visit, so web saves are never guaranteed.

## Decision: fixed time steps and one seeded generator

- **What:** 60 simulation steps a second, counted as whole numbers, at most four a frame; one seeded random generator.
- **Why:** replays, tests and later multiplayer need identical results. Rejected: variable steps; standard library distributions, which may differ between compilers.
- **How:** generator state goes in the save; time beyond four steps is dropped, so the game slows rather than stalls.
- **Impact:** effects needing no replay may use their own generator.

## Decision: input is named actions, and the app has states

- **What:** games read actions such as `jump`, not keys; the app is running, hidden or lost.
- **Why:** keyboard, touch and gamepad must all work. Rejected: games reading SDL events.
- **How:** `game.json` maps actions to inputs; players may remap. Hidden stops simulation and audio, and returning clears the time debt. A lost graphics device saves and reloads. Sound starts after the first tap or key, as [browsers require](https://developer.mozilla.org/en-US/docs/Web/Media/Guides/Autoplay), on music, effects and interface buses with a mute.
- **Impact:** a title screen waits for one press.

## Decision: text is UTF-8 and looked up by key

- **What:** player-facing text lives in one table per language, never in code.
- **Why:** adding a language must not touch code. Rejected: text in scenes and scripts.
- **How:** fonts are assets. Access: remapping, text size setting, captions for spoken lines, colour never the only signal.
- **Impact:** right-to-left and complex scripts are not designed.

## Decision: one log, and nothing leaves without consent

- **What:** one log with level and module name, plus frame timers and counters; release builds send nothing by default.
- **Why:** failures need evidence, and players' data is not yours to take. Rejected: a built-in tracing service.
- **How:** the log keeps its last lines in memory for a crash report; the packager stores symbols. Sending reports or analytics is a `services` feature, off until you choose it and the player agrees.
- **Impact:** until then you learn of crashes only when told.

## Key takeaways

- Scene and renderer meet only in `bindings`; edits reach the scene only through commands, between frames.
