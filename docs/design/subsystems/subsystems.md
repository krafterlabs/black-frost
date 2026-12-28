---
title: "Game UI and Other Subsystems"
description: "Parts no other note covers: what game one gets and what waits. Status of every topic: coverage."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Game UI and Other Subsystems

> **Context**: Parts no other note covers: what game one gets and what waits. Status of every topic: [coverage](../plan/coverage.md#engine-topics). Up: [Blackfrost](../overview.md).

## The short answer

Game one needs input, audio, camera, tiles, sprite animation, simple menus, text, saves and packaging; the rest is deferred with a trigger. Nothing is built. Input: [app](../lld/app.md#input); audio: [audio](../lld/audio.md#audio); settings: [services](../lld/services.md#settings); [limits](memory-and-limits.md#the-limits-table).

## Camera, tiles and sprite animation

| Part | Design | Where |
|---|---|---|
| Camera | orthographic, follow target with dead zone and bounds, screen shake as an offset | game component; `bindings` fills `View` |
| Screen size | fixed design height, width follows the aspect ratio; safe-area insets for phones | `app`, `renderer` |
| Tiles | Tiled JSON imported to chunks of 32 by 32; collision made from solid tiles. **Default, not yet confirmed by the owner**; LDtk is not imported | builder, `formats`, `bindings`, `physics`, step 8 |
| Sprite animation | a clip is frames, durations and loop mode; component holds clip and time; advanced on fixed steps | `systems/animation/`, step 8 |
| Tweens | not an engine part; a few functions in the game | |
| Particles | cosmetic sprites with a lifetime, on the CPU for 2D | `renderer` feature |
| Skeletal animation | deferred until a 3D or cut-out game; ozz-animation | |

## Sprites, draw order and pacing

| Topic | Design |
|---|---|
| Draw order | by `Layer`, then `Order` within it; a layer may sort by y for top-down depth; ties by entity id so frames repeat |
| Atlases | the builder packs a sprite sheet into one texture and a rectangle table, with 2 pixels of padding ([cooked formats](../lld/formats.md#cooked-formats)) |
| Pixel art | per-texture `filter: nearest` in its `.meta`; camera snaps to whole pixels at an integer scale |
| Frame pacing | vsync on; fixed 60 Hz steps with blending; on the web `requestAnimationFrame`; no own frame limiter |
| Timers | counted in fixed steps and kept in components, so they pause and save; no timer service |
| 2D character movement | kinematic: move on x, resolve against solid tiles, then y; in `physics` `world-2d/`, step 8 |
| Prefabs (entity templates) | deferred until one set of components is placed often enough that editing copies hurts; then a `prefab` file a scene refers to |

## Game states

Title, playing, pause and level change are game code (an `enum class` and a switch in `Game`; no engine state machine). A level change loads the next scene aside, shows the old one meanwhile and switches between frames; a per-level `AssetScope` releases old assets.

## Game UI

Game one: game code using `renderer` sprites and text, placed by anchors (corner or centre plus offset), rectangle buttons reading input, focus moved by gamepad or keys.

Deferred: `systems/ui/` with [RmlUi](https://github.com/mikke89/RmlUi), when a game has more than about five menu screens. It needs a WebGPU renderer we would write; we do not write it for game one. **Default, not yet confirmed by the owner.** See [defaults](../plan/coverage.md#defaults-for-open-technical-choices). Dear ImGui is never the player interface.

## Text and languages

Text is UTF-8 and [looked up by key](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-text-is-utf-8-and-looked-up-by-key): `strings/<language>.json` in the game, `strings/en.json` first. A missing key shows the key and logs once. The builder makes a font atlas from the characters the strings use. Step 5 draws left-to-right text only. Deferred: a second language (first release outside English), shaping for complex and right-to-left scripts (HarfBuzz, only with such a language), plural rules.

## Scripting

**Deferred.** Game logic is C++ until builds become the slow part of making a game. Then: Luau in `systems/script/`, compiled by the builder, bindings generated from the type registry, no file or network access, an instruction budget per step. Its exception setting must be tried on the web first ([stack](../research/stack.md#rules-for-adding-one)).

## Networking

**Stance: single player, no networking code.** Fixed steps, seeded random numbers, actions as input and state hashes are kept now, because adding them later is costly. A multiplayer game would start a `network` module with a server that decides; which model (lockstep or snapshots) is not chosen. A score table or purchase needs a server you control, outside the engine.

## Hot reload

| Kind | What reloads | Where |
|---|---|---|
| Textures, sounds, strings, scenes | changed source is rebuilt, the handle keeps its value | native development kinds, step 5 onward for textures |
| Shaders | rebuild the shader, rebuild pipelines, keep the old one if it fails | native development kinds |
| C++ game code | **not supported**; rebuild and restart, then reload the last scene | rejected: a reloadable library, which the web cannot do |
| Web | reload the page | |

## Asset import

The formats and pipeline are in [assets](../lld/formats.md). Rules for import: each source gets a `.meta` file with its id and settings on first build; importing never changes the source; an unsupported or oversized file fails the build with its name; the editor's import is the same builder run as a command.

## Packaging

The commands and output are in [build and ship](../build/build-and-ship.md) and [build system](../build/build-system.md#enginepy). Game one: a web zip and a Mac `.app`, unsigned. Both contain only listed files. Deferred: signing and notarising (first Mac release outside your machine), Windows and Linux (step 11), stores for phones.

## Crash reporting

| Platform | Game one |
|---|---|
| Desktop | signal handler writes the log ring and build id to a file; next start offers to show it |
| Web | `window.onerror` and abort show the ring on screen with a copy button |

Symbols are kept per release, so a report can be read. Nothing is sent. Deferred: uploading reports, which needs consent and a server (first public release).

## Window and lifecycle

Resize and pixel-ratio changes call `Renderer::Resize` between frames. Fullscreen is an action. Hidden stops simulation and audio and saves ([input and lifecycle](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-input-is-named-actions-and-the-app-has-states)). On phones the system may kill a hidden app, so the autosave happens on hide, not on quit.

## Deferred

| Topic | Start it when | Why not now |
|---|---|---|
| Path finding and game AI | a game has enemies that route around walls | a grid search in the game is enough |
| Cutscenes and dialogue | the game has a story to tell | data in the game first |
| Analytics, ads, purchases | a release must earn money | needs consent and store choices |
| Achievements and cloud saves | a store requires them | per-store code |
| Modding | players ask | a public surface you must then keep |
| Video playback | a game needs a film | large, browser can do it outside the engine |
| Haptics | first phone release | no phone build yet |
| Level streaming | a level exceeds the memory budget | one scene per level fits |

## Key takeaways

- Every deferred part has the event that starts it.
