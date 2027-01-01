---
title: "What belongs in the engine, and what in a game"
description: "The line between Blackfrost and a game, where today's code falls, and the order of the moves."
updatedAt: 2027-01-01
---

# What belongs in the engine, and what in a game

**The engine holds how. A game holds what and when, its content and its numbers.** Confirmed by the owner on 2026-12-31.

This extends [decision 117](../modules/app.md#decision-a-game-calls-only-the-engine-calls-listed-here), which already lists the calls a game makes; this note says why, and places the rest.

The engine loads, draws, skips unseen things, plays sounds, moves a camera and writes the log. A game says which model, which sound, where a tree stands, how fast the jet turns and what counts as winning.

## Three questions

Ask them in order. The first "yes" decides.

| # | Question | It goes in |
|---|---|---|
| 1 | Would a different kind of game need the same code unchanged? | the engine |
| 2 | Is it a rule, a number, a story, a picture or a sound of this game? | the game |
| 3 | Would only games of one kind need it? | the game today; a genre layer when a second game of that kind needs it |

## Decision: the engine holds how, a game holds what and when

Accepted.

- **What:** the engine stays free of any genre. It offers ways of doing things; a game chooses what happens and supplies the content and the numbers. There is no genre layer yet. When a second game needs the same genre code, it becomes modules that use only the engine's public headers. The engine does not aim to suit every game.
- **Why:** the owner wants a game to hold only logic and gameplay, and wants to add genre flavours later as needed. Rejected: a general engine, because no game would ship; and a flight or racing layer now, because one game cannot show which parts are shared.
- **How:** new work is placed with the three questions above. General mechanisms move first. The camera and the land move only as the calls of decision 117, and each is tried on a second small user, such as a sample, before it is called general. Code moves one piece at a time, each with its tests.
- **Impact:** games get smaller. A genre layer can live in another repository and need not be open. Each move changes public headers.

## Where today's code falls

| Capability | Today | Belongs in | Why |
|---|---|---|---|
| Log, settings, maths, window, input, loop, entities, renderer, audio device, asset packs, frame figures | engine | engine | every game needs them |
| Cutting the land into tiles, hiding unseen tiles, far detail | game (`view/landTiles`, in [pull request 127](https://github.com/krafterlabs/black-frost/pull/127)) | engine | the idea is general; this code carries the game's sizes and assumes flat ground, so it is rewritten, not moved |
| Loading a model, stamping copies into one mesh | game (`view/kit`) | engine | mesh handling |
| Simple shapes, and whether trees and flame become model files | game (`view/shapes`) | open in decision 117 | not decided |
| Building ground, water and scattered things | game (`view/models`, `view/scenery`, `view/plants`) | engine builds (`Land`, decision 117); game gives heights, colours and places | placement is design, meshing is not |
| Following and cockpit camera | game (`view/chaseCamera`) | engine moves (`CameraRig`, decision 117); game gives the numbers | games follow things |
| Mute, named sounds | game (`view/speaker`); volume and loop are already in the engine | engine (`SoundPlayer`, decision 117) | sound playback |
| Making samples from numbers | game (`view/sounds`, `view/noise`) | stays until sound files replace it; decision 117 proposes that, not yet approved | content |
| Which sound plays | game | game | content |
| Trails and short-lived effects | game (`view/vapourTrail`, `view/combatView`) | engine emits; game gives the look | every action game needs them |
| Text shadow, fades, frames on screen | game | engine | drawing helpers |
| Screen layout: instruments, menus, results | game | game | it is this game's face |
| Shaders, sky, haze, key bindings | game | game | decision 117 |
| Control surfaces on the jet | game (`view/surfaces`) | game; turning a part on a hinge may move later | only the jet uses it |
| Terrain height and ground collision | game (`flight/terrain`, `flight/flight`) | game | only some games have ground |
| Flight handling | game (`flight/flight`) | game, later a vehicle layer | the tuning is the game |
| Weapons, enemies, waves | game (`combat/`) | game, later a shooter layer | rules |
| Gates, lap time, ghost | game (`race/`) | game, later a racing layer | rules |
| Keeping the best time and ghost after closing | not built | engine saves; game says what | every game saves |
| Seeded random numbers | not built | engine | [planned](../modules/app.md#decision-one-update-each-drawn-frame) |
| Material marks hidden in vertex colours | game shaders | engine materials ([issue 86](https://github.com/krafterlabs/black-frost/issues/86)) | a workaround for a missing engine feature |

No jet code was found in `source/` or `cmake/`; only two checking tools in `tools/` name the game. The limits that fit the first game, such as the far view distance and one surface shader for each game, become settings or materials as a second use appears.

## Performance work

| Work | Side | Game's part | Issue |
|---|---|---|---|
| Faster mesh building | engine | none | [129](https://github.com/krafterlabs/black-frost/issues/129) |
| Anti-aliasing and Retina settings | engine | built: `[window] antiAliasing` and `highDpi` | [130](https://github.com/krafterlabs/black-frost/issues/130) |
| Skip unseen meshes | engine | none | [131](https://github.com/krafterlabs/black-frost/issues/131) |
| Far detail | engine switches | gives the models and distances | [132](https://github.com/krafterlabs/black-frost/issues/132) |
| Instancing | engine | places the copies, with per-copy settings | [134](https://github.com/krafterlabs/black-frost/issues/134) |
| Flat tree pictures | engine draws | picks which models | [135](https://github.com/krafterlabs/black-frost/issues/135) |
| Load and free while running | engine | says what must stay | [136](https://github.com/krafterlabs/black-frost/issues/136) |
| Lighter trees | game | all of it | [138](https://github.com/krafterlabs/black-frost/issues/138) |

## Order of the moves

Each step is a separate change and needs the owner's go-ahead, because it changes the engine.

| Order | Step | Removes from the game |
|---|---|---|
| 1 | Faster mesh building, graphics settings (129, 130) | nothing |
| 2 | Skip unseen meshes (131), then instancing (134) and far detail (132) | the view test in `view/landTiles`, most of the stamping |
| 3 | Sound player: named sounds and mute | `view/speaker` |
| 4 | Ground, water and scatter building (`Land`) | meshing in `view/models`, `view/scenery`, `view/plants` |
| 5 | Following camera (`CameraRig`), which needs the ground of step 4 | the movement in `view/chaseCamera` |
| 6 | Materials (86) | the colour marks |
| 7 | Load and free while running (136) | nothing; allows larger maps |

## What each kind of game would add

Judgement, not researched in depth. None of it is planned.

| Kind | Needs more than the core |
|---|---|
| Open world | loading by area, memory budgets, far detail, saved world state, precise large coordinates |
| First-person shooter | very low input delay, fast ray tests, a weapon view; for many players, prediction |
| Fast racing or flying | steady high-rate vehicle physics, no passing through walls, loading ahead along the route |

## Not decided

- **Licence.** The repository is public and has no licence file, so others may read it but not reuse it. An open engine needs one.
- **The scope, still a proposal.** Tune the engine first for single-player 3D games with outdoor worlds, mouse and keyboard, on the Mac and the web; the other kinds and platforms in the [goal](../start-here.md#goal) stay later. Older notes say [2.5D play first](../start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes); the game being built is fully 3D.
- **One game cannot test question 1.** Whether something is general stays a guess until a second user tries it.

## Sources

The layering follows a common shape: core, engine systems, gameplay foundations, then game-specific code, and the book below calls the line between engine and game blurry. **None of these sources was opened, because the network refused them; they were found by search, so treat them as leads, not proof.** The table and the three questions are this project's own judgement.

| Idea | Source |
|---|---|
| Layers, and engines leaning towards a genre | Jason Gregory, *Game Engine Architecture*, chapter 1 |
| Keep mechanism apart from policy | Eric Raymond, [The Art of Unix Programming](https://www.catb.org/~esr/writings/taoup/html/), chapter 1 |
| Share code after a second real use | Casey Muratori, [Semantic Compression](https://caseymuratori.com/blog_0015) |
| Culling and level of detail | Akenine-Möller and others, *Real-Time Rendering*, fourth edition |
