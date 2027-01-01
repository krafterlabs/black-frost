---
title: "Rime Run: the first game"
description: "Our jet game: what it plays like, its controls, what the engine still needs, and the order to build it."
updatedAt: 2027-01-01
---

# Rime Run: the first game

> **Context**: What the first game is and the order to build it. Up: [start here](../start-here.md). Milestone 1, fly, is built, and so are the start screen, the gate run, the cockpit view, and the sortie. The ghost of your best gate run lasts only until the game closes.

A jet game in the browser and on the Mac: fly low, race through gates, fight off waves. It lives in `games/jetFighter/`. Rime Run is a working name; change it when you like.

The owner pointed to [Low Sun](https://github.com/Tanveer-rajpurohit/low-sun) as the kind of game to reach (2026-12-29). We build our own: its name, art, maps, sounds, lettering and code are not used. The repository has no licence.

## What you play

| Mode | Goal |
|---|---|
| Free flight | explore; find the landmarks on the map |
| Gate run | fly through gates against the clock; flying low fills boost; your best run returns as a ghost |
| Sortie | guns, lock-on missiles and flares against waves of enemy jets, the last with a stronger one |

The camera sits behind the jet, with a cockpit view as a second choice. Hitting land or water ends the run; restart is one key. Today a crash puts the jet back at its last safe point after 2 seconds.

The game opens on a start screen (after the splash in Release and Dist) with "Gate race" (the gate run), "Sortie", "Free flight" and "Controls", over a camera drifting down the valley. The gate run and the sortie begin with a 3-2-1-GO countdown. There is no "Quit": the engine gives a game no call to close itself, so close the window.

Built in the gate run: ten gates along the valley, passed only in order and from the front, a clock, a gate count, an orange ring with a pointer on the next gate and its direction and distance on screen, and a finish screen with the time and the best time of this session. A crash keeps the clock running. Not built: keeping the best time and its ghost after the game closes.

Built in the sortie: three waves of 2, 3 and 3 enemy jets, the last with a stronger one. Enemies turn onto you, fire guns and missiles, break away and come back. Guns aim themselves a little at a jet close to the nose; a missile needs a lock held for 1.2 seconds. The lock takes the jet nearest the nose, T moves it, and it breaks when the jet leaves the nose or land comes between. A flare draws every enemy missile away, and a barrel roll shakes off a near one. Land stops shots and missiles. Ammunition, missiles and flares refill with each wave, health does not. A crash costs about a third of the health. The result screen shows the score and the wave. Not built: keeping the best score.

## Controls

| Action | Keyboard and mouse | Built |
|---|---|---|
| Steer | mouse after a click, W A S D or arrows | yes |
| Boost, airbrake (tighter turn) | Shift, Space | yes |
| Throttle down, up | Z, X | yes |
| Barrel roll, loop, reversal (half loop and roll out) | V, G, B | yes |
| Next lock target | T | yes |
| Roll | Q, E | yes |
| Guns, missile, flares | left click or J, right click or K, F | yes |
| Cockpit view | C | yes |
| Pause, free the mouse | P or Esc | yes |
| Restart | R | yes |
| Choose on the start screen | W S or up and down, Enter or Space | yes |
| Back to the start screen | Enter or Space while paused or on the finish screen | yes |
| Mute | M | yes |

The land and water are shaded in the game's own `shaders/surface.hlsl`: rock grain, strata and a soft snow line on the terrain, foam at the shore, and waves that reflect the sky and clouds. The engine gives each triangle one flat normal, so a terrain vertex carries its smooth normal in its red and green, a vegetation patch value in its blue and `TERRAIN_MARK` in its alpha; the shader chooses the ground colour per pixel. Plants carry `FOLIAGE_MARK` and are lit softly. The terrain mesh has 16 m cells. It is cut into 400 m tiles (`view/landTiles`): only tiles in front of the camera are drawn, and tiles beyond 800 m use simple trees. The start view draws about 1.0 million triangles instead of 4.4 million, and the game takes about 630 MB of memory on Linux. The valley is a narrow gorge: a shelf with the river, a walking trail and bushes, then ragged walls with crags and ledges up to snow peaks. Waterfalls are ribbons laid on the drawn mesh and marked for the shader. Not measured on a Mac or in a browser.

## On screen

Built: speed and boost bottom left, height bottom right, run time top centre, a centre dot, a countdown, screen fades, a red flash on damage, pause, crash and result panels, and key help for the first seconds and while paused. In the gate run, the gate count and pips top right, the direction and distance of the next gate under the clock, and "GATE CLEARED". In the sortie, health and stores top left, wave and score top right, the direction of the nearest enemy, a pointer over each enemy, a diamond in the world that closes on a locked enemy, and short messages above the centre.

The text is [Rajdhani](https://fonts.google.com/specimen/Rajdhani) SemiBold, under the SIL Open Font License kept beside it in `assetsSrc/`. A game cannot measure text, so it is placed by hand and aligned left.

Also built: throttle and boost under the speed, the manoeuvre or airbrake by name, a box on the lock target with its range, an off-screen target arrow, "PULL UP" and "LOW HULL" warnings with their own tones, lock tones, and a loading screen with a progress bar while the land is built. Hits throw fire, smoke and debris, a downed jet falls burning, crashes splash or burst, the camera shakes, and a hurt jet trails smoke. Houses, landmarks and trees are solid. Throttle and speed cost and give: climbing slows the jet and diving speeds it up.

## Look and sound

Our own style: flat colours and hard-edged light under a low sun, haze with distance, with smoothed edges, a painted sky and rippled water that mirrors it. Maps, at first one, then three: an ice fjord at dawn, a dry canyon at noon, a forest coast at dusk. Land, water, sounds and music are made in code; enemy jets, missiles, trees and buildings are [models](models.md). A downloaded asset needs a licence that allows it, and your yes before the download.

## What the engine needs

| Need | Today | From |
|---|---|---|
| destroy and remove, ids that go stale, loops over any set of components | built | our `world` |
| meshes, a terrain mesh, water, sky, particles, text and lines on screen | meshes, sky, water, haze, text and rectangles; particles are the game's own small meshes; no lines | raylib behind `renderer` |
| mouse, more keys, Escape for the game | built | raylib behind `platform` |
| sound | engine, wind, music, weapons, warnings and menu sounds, all made in code; a master volume (`[audio] volume`, and the editor can change it) | raylib behind `audio` |
| pause, restart, menu | pause, restart and a keyboard start screen; no quit call, mouse position or text measuring | the game |
| hit tests and ground height | ground height and crash test in the game; no hit tests | the game first; the engine when a second game needs them |
| best time kept | settings files | `base` config |

### Engine gaps, with a design

Not built; the game does not work around them.

| Gap | Design |
|---|---|
| bloom and screen filters (vignette, damage tint, speed blur) | the renderer draws the world into a float texture, then runs a list of full-screen passes a game names in `GameShaders` (bright pass, blur down and up, combine, grade) |
| see-through and additive particles | a blend mode on `Shape` or a particle call that takes positions, sizes and colours in one draw |
| low-resolution picture | a render scale setting on the world texture above |
| one draw call per object (R-17) | instanced `DrawMesh` |
| volume and place of a one-shot sound | `Play(sound, volume, pan)` |
| remove a mesh, so a second map can load | `ModelLibrary::Remove` |
| save the best time and settings | a small key and value store on `GameContext` |
| screen size and text width for layout | `Hud::Width()` and `Hud::Measure(text, size)` |
| GPU frame time | a timer query shown in the editor's Statistics panel |

## Build order

Each milestone runs on the Mac before the next starts. The browser and phones are parked: the owner chose the desktop app first on 2026-12-29. The tasks are in the [task list](../../TODO.md).

| Milestone | You can |
|---|---|
| 1. Fly | fly over a valley with water, boost and brake, crash and restart, read speed and height |
| 2. Gate run | race the gates, fill boost low, beat your best time |
| 3. Sortie | shoot, lock, drop flares, clear the waves |
| 4. Look | see the low-sun style, trees, trails and explosions, three maps |
| 5. Finish | hear it, pause it, and the cockpit view |

## Decision: raylib does whatever it can

> The folder and the switch below are replaced by [decision 113](../build/layout.md#decision-code-over-a-library-lives-in-sourceadapters) and [116](../build/layout.md#decision-the-runtime-and-games-call-only-the-engine-and-cmake-chooses-the-adapter).

- **What:** drawing, models, input, sound and text come from raylib, behind our own module interfaces. Our own shader compiler, asset builder, `gpu` module and audio wait until we leave raylib.
- **Why:** you chose this on 2026-12-29, to get a game out. Rejected: building our own versions first.
- **How:** raylib stays inside `src/backend/raylib/`; game code never names it. The mesh and sky shaders are GLSL there, one body for both targets.
- **Impact:** the look is limited to what raylib draws on both targets, and leaving raylib later means new back ends, not a new game.

## Decision: the jet is our own `.obj` file, loaded by the engine

- **What:** `games/jetFighter/assetsSrc/jet.obj` and `jet.mtl` are a model we made ourselves. The build converts it into `assets.pack` ([decision 108](../modules/formats.md#decision-packed-assets-are-converted-compressed-and-scrambled)), and the game reads the mesh from the pack.
- **Why:** you chose this on 2026-12-29, to test with a detailed jet now and replace it later. Rejected: a downloaded model, for the doubt about its safety and licence; building the jet in C++, which mixes art into game code.
- **How:** `bfrostTool package` reads the file. Each material's diffuse colour becomes the vertex colour; textures are ignored. A mesh that does not load is logged and the jet is not drawn.
- **Impact:** replacing the jet means replacing two files. glTF through `assetBuilder` stays the designed route and is not built.

## Decision: models are Sculta scripts, converted to the `.obj` the engine reads

Supersedes: the jet is our own `.obj` file, loaded by the engine.

- **What:** every model is a script in `games/jetFighter/models/`. `export.py` builds the master `.glb` and writes `.obj` and `.mtl` into `assetsSrc/`; both are committed. The sizes, materials and limits are in [models](models.md).
- **Why:** you chose this on 2026-12-30, to have detailed models that need no rework when the engine draws more. Rejected: modelling in C++, which mixes art into game code, and reading `.glb` in the engine, which is an engine change.
- **How:** `export.py` runs Sculta through `npx`, pinned to 0.6.0, only when a model changes. The build needs neither.
- **Impact:** to change a model, change its script and export again; never edit an `.obj` by hand.

## Decision: models are Sculta scripts, converted to the `.glb` the asset tool cooks

Supersedes: models are Sculta scripts, converted to the `.obj` the engine reads.

- **What:** every model is a script in `games/jetFighter/models/`. `export.py` builds the master `.glb` in `models/glb/` and writes a smaller `.glb` for each model the game asks for into `assetsSrc/`: one static mesh with flat colours, without `gear_`, `cockpit_` and `bay_` parts, the jet's `move_` parts in files of their own. Both are committed.
- **Why:** the asset tool now reads `.glb`, the 3D input the design names, and one model is one file of about half the size. Rejected: keeping `.obj` with `.mtl`; packing the masters, which hold hidden parts, texture coordinates and moving parts the game does not draw.
- **How:** `export.py` runs Sculta through `npx`, pinned to 0.6.0, only when a model changes, then makes the asset files with the Python standard library. A tooling test checks that the committed files are what the masters convert to, and a game test that every model asked for by name has a file. The asset tool still cooks `.obj`.
- **Impact:** to change a model, change its script and export again; never edit a file in `assetsSrc/` by hand.

## The jet today

`bfrostTool package games/jetFighter` puts the jet into `assets.pack` and builds the Mac app ([game tooling](../modules/game-tooling.md)). The web game is not built.

## Screen layout

In flight: mission and wave top-left, heading strip top-centre, score or time top-right, speed and altitude scales beside a centre sight, radar bottom-left, weapons and hull bottom-right (sortie only), radio line bottom-centre. The start screen lists Gate race, Sortie, Free flight and Controls. Pause and results share one layout; a sortie result shows a rank from the hull left (S 90, A 70, B 40, else C, D on a loss). Lock brackets around a world target are not built (#98).
