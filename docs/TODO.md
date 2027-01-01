---
title: "Open work"
description: "Every piece of open work by priority, then feature, then task, with its state and what done means."
updatedAt: 2027-01-01
---

# Open work

Step 0 is done; step 1 pieces are built when a feature needs them.

Next: milestone 2, the gate run, continuing at RR-11 in [Rime Run](design/game/rime-run.md).

Waiting on the owner: the [Resume here](#resume-here) items, and the go-ahead and scope for the first of the [moves into the engine](design/build/engine-and-game.md#order-of-the-moves).

The editor can change the running game, but saves nothing ([editor guide](editor-guide.md), ED-04). The game build system is built for Mac: `bfrostTool` tests and packages a game ([game tooling](design/modules/game-tooling.md), RV-31). Web games cannot be built or packaged yet. CI builds and tests `games/jetFighter` on Linux.

## Resume here

State on 2027-01-01, with `master` at PR 164.

1. **Editor stage 3** (ED-04: save, load, Stop) is on branch `claude/editor-3-179882893322532`, draft pull request [#165](https://github.com/krafterlabs/black-frost/pull/165). It waits for your choice of scene file format (OWN-29).
2. **Editor stage 4** (ED-05: undo create and delete, parenting, content rescan, text-editing keys) is partly built, stopped and not merged.
3. **Stage 5** (ED-06: wireframe and grid, shortcuts, command search) is not started.
4. **Stage 6** (ED-07: recent projects, templates, folder picker) is not started.
5. Only you can do: OWN-27 (renderer), OWN-28 (licence), OWN-29 (scene format), RV-15 ([#44](https://github.com/krafterlabs/black-frost/issues/44)) questions, the splash on a Mac ([#45](https://github.com/krafterlabs/black-frost/issues/45)) and the Mac hand test (HT-01).

## How to use this list

- Take P0 before P1 before P2. A priority is the label of the row's issue, or of the issue that tracks its step or the open choices; other rows have none yet.
- Within Rime Run, do the milestones in order; they replace IT2-01 to IT7-01. Iteration 1, the window with a box jet, is built; its two checks by eye (IT1-04, IT1-06) happen with milestone 1.
- The first task of each step from 2 on is to agree its module signatures with you.
- Only you can close an OWN row. Work goes on with the default until then.
- When an item is done, move its row to [Done](#done), keeping its ID in the text, with the evidence: a command and its result, or a file.
- Never reuse an ID. New work gets the next number for its prefix.
- This page is the record until its rows are issues (REP-02).

| State | Means |
|---|---|
| Open | nothing stops it except its turn |
| Needs you | waits for the owner's answer, account or machine |
| Blocked | waits for the item it names |
| Deferred | starts only when the event it names happens |

| Priority | Open rows |
|---|---|
| [P0](#p0) | 2 |
| [P1](#p1) | 112 |
| [P2](#p2) | 61 |
| [No priority yet](#no-priority-yet) | 83 |
| [Done](#done) | 77 |

## P0

### P0: Splash

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-16 ([#45](https://github.com/krafterlabs/black-frost/issues/45)) | Splash: see it on Mac and web, show it with an empty game pack in a package, and fail packaging when it is missing | 2026-12-30 review | Needs you: a look at the splash on a Mac. Built: a Mac package without the splash marker is refused (`CheckProgramWithoutTheSplashIsRefused`). Left: see it on screen with an empty game pack; web waits for RV-31 T5 | it is seen on a Mac (web once T5 exists) and shows with an empty game pack |

### P0: Games call only what app lists

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-15 ([#44](https://github.com/krafterlabs/black-frost/issues/44)) | Games call only what [app](design/modules/app.md#decision-a-game-calls-only-the-engine-calls-listed-here) lists: models, sounds, land, camera, HUD (decision 117). Built: models by name, HUD, shaders. Left: sounds, land, camera, then drop `Renderer`, `Assets` and `Camera` and split the game by job | 2026-12-30 review | Needs you: sound files, and how flame and trees are supplied | a game calls only what app lists, and `GameContext` has no `Renderer`, `Assets` or `Camera` |

## P1

### P1: Editor

The [editor guide](editor-guide.md) says what works today.

| ID | What | Why | Needed | State | Done when |
|---|---|---|---|---|---|
| ED-04 | Save and load a scene, and Stop | edits are lost when the editor closes, and Play cannot be undone | merge draft pull request [#165](https://github.com/krafterlabs/black-frost/pull/165) | Needs you: the scene file format. The design says JSON ([scene files](design/modules/world.md#scene-files)); the branch writes plain text | a saved scene opens with the same entities, and Stop restores the scene from before Play |
| ED-05 | Editor stage 4: undo create and delete, parenting, content rescan, text-editing keys | a deleted entity cannot be brought back, and new files do not show | finish the partly built stage | Open: partly built, not merged | each has an editor test and works in the guide |
| ED-06 | Editor stage 5: wireframe and grid, keyboard shortcuts, command search | these controls are dimmed or missing | build them | Open: not started | each works and is no longer dimmed |
| ED-07 | Editor stage 6: Projects screen extras (recent projects, templates, folder picker) | only projects in `games/` can be opened | build them | Open: not started | each works from `./bfrost hub` |
| ED-08 | Code editor inside the editor | build errors open in your own editor today | nothing | Deferred: excluded from the present editor work | you ask for it |
| HT-01 | Hand test on a Mac: editor, packaged game, splash, sound, cockpit view, each game mode | tests and Linux virtual displays cannot judge look, sound or feel | your Mac | Needs you | you have tried each and new faults are rows here |

### P1: Games and their tooling

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-31 ([#57](https://github.com/krafterlabs/black-frost/issues/57)) | Build and ship a game with the engine's own tool, `bfrostTool`, with no hand-written build file: tasks in [game tooling](design/modules/game-tooling.md#tasks) (decision 124) | 2026-12-30 review | Open: T1 to T4 and T6 built for Mac; T5, web packaging, is excluded from the present editor work; CI runs the jet game's debug tests on Linux | T5 builds a folder that plays in a browser, and `make check` passes |

### P1: Own renderer

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| OGL-01 | Step 1: back-end switch, GLFW window, input, context, clear | [own renderer](design/modules/own-renderer.md#steps) | Needs you: WebGL 2 as the web minimum, and OWN-27 | an empty window in the sky colour; its tests pass |
| OGL-07 | Step 2: `Device`, buffers, vertex array, shader | [own renderer](design/modules/own-renderer.md#steps) | Blocked: OGL-01 | one rectangle draws; fake device tests pass |
| OGL-02 | Step 3: textures, 2D batch, images, `DrawTriangles` | [own renderer](design/modules/own-renderer.md#steps) | Blocked: OGL-07 | the splash and debug window draw |
| OGL-03 | Fonts and text | [own renderer](design/modules/own-renderer.md#steps) | Blocked: OGL-02 | the menu and HUD draw |
| OGL-08 | Step 5: framebuffer for the editor's viewport | [own renderer](design/modules/own-renderer.md#steps) | Blocked: OGL-03 | the viewport shows the game's flat drawing |
| OGL-04 | Step 6: meshes, boxes, camera, depth | [own renderer](design/modules/own-renderer.md#steps) | Blocked: OGL-08 | the jet and land draw in plain colours |
| OGL-05 | Game shaders and background | [own renderer](design/modules/own-renderer.md#steps) | Blocked: OGL-04 | the full look draws |
| OGL-06 | Web and Retina parity, then make `openGl` the default | [own renderer](design/modules/own-renderer.md#steps) | Blocked: OGL-05 | you play both back ends and say yes; raylib's window and renderer are deleted |

### P1: Rendering

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| R-17 ([#32](https://github.com/krafterlabs/black-frost/issues/32)) | One virtual draw call per object (`DrawBox`, `DrawMesh` from `Application::Frame`) breaks PERF-02 | 2026-12-28 session | Open: approved 2026-12-30, not built | `Application::Frame` makes no virtual call per object |
| RV-08 ([#37](https://github.com/krafterlabs/black-frost/issues/37)) | Split `Renderer` (3D world, 2D text and boxes); make `Camera` and `Look` easy to understand (`Look` is a game's own shaders) | 2026-12-30 review | Open: approved 2026-12-30; only the `Look` to `GameShaders` rename is built | 3D drawing and 2D drawing are separate classes, and `make check` passes |

### P1: Engine features the game needs

| ID | What | Why | Needed | State | Done when |
|---|---|---|---|---|---|
| GM-101 ([#101](https://github.com/krafterlabs/black-frost/issues/101)) | A Dist build still holds its shaders as readable text; function names are already stripped | you ship Dist and want no source in it | a choice: scramble the text or change graphics back end | Needs you | a Mac Dist package holds no readable shader source |
| GM-102 ([#102](https://github.com/krafterlabs/black-frost/issues/102)) | Debug overlay over the running game | frame rate while playing | nothing: the figures are in the editor's Statistics panel (decision 151) | Needs you: close it, or keep an in-game overlay | you choose |
| GM-103 ([#103](https://github.com/krafterlabs/black-frost/issues/103)) | PBR materials, shadows and post-processing | a near AAA look for the jet game | OWN-27, then #86, #87, #92 | Blocked: OWN-27 | a mesh with material textures is lit with shadows and bloom within the frame budget |
| GM-131 ([#131](https://github.com/krafterlabs/black-frost/issues/131)) | Skip meshes the camera cannot see | frame time | mesh bounds in the renderer | Open | a mesh behind the camera is not drawn |
| GM-79 ([#79](https://github.com/krafterlabs/black-frost/issues/79)) | Frames may run uncapped on a hidden window | high CPU use | a Mac to check | Needs you: not verified | a hidden window does not run uncapped |

### P1: Audio

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-14 ([#43](https://github.com/krafterlabs/black-frost/issues/43)) | Proper audio settings, and no audio of our own where the library has it | 2026-12-30 review | Needs you: which settings | you name the settings, and each is a tested key in `engine.ini` |

### P1: Engine code

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| R-10 ([#28](https://github.com/krafterlabs/black-frost/issues/28)) | Logging allocates memory, against the design; decide whether to keep spdlog | 2026-12-28 session | Needs you | you choose, and logging allocates nothing or the design says it may |
| RV-06 ([#35](https://github.com/krafterlabs/black-frost/issues/35)) | Classes instead of free functions (`Settings`, `Runtime`) | 2026-12-30 review | Open: approved 2026-12-30, not built | `Settings` and `Runtime` are classes, interfaces only where there are two implementations (ENG-02), and `make check` passes |

### P1: Build, checks and CI

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| R-04 ([#26](https://github.com/krafterlabs/black-frost/issues/26)) | Windows: `clang-cl` flags need fixing (`-Wall` means every warning); no MSVC settings yet | 2026-12-28 session | Blocked: needs a Windows machine or CI | a `clang-cl` build with MSVC settings passes, and a planted warning fails it |
| R-06 ([#27](https://github.com/krafterlabs/black-frost/issues/27)) | The [workflow](../.github/workflows/checks.yml) has a Linux build job; Mac and Windows have no job | 2026-12-28 session | Open: CI builds and tests on Linux; the release workflow builds Mac and Linux archives but has not run; no Windows job | the workflow has Mac and Windows jobs, and both pass |
| R-20 | The web `clang-tidy` pass of `make check` was reported failing (it analyses the files under `src/web/`) | 2027-01-01 session | Open: not verified, as the machine used has no Emscripten | `make check` prints `static analysis, web: clean` |
| R-14 ([#29](https://github.com/krafterlabs/black-frost/issues/29)) | CMake files have no formatter | 2026-12-28 session | Open | `make check` fails on an unformatted CMake file |
| R-15 ([#30](https://github.com/krafterlabs/black-frost/issues/30)) | Tool versions (Emscripten, `clang-format` and the Homebrew tools) are not pinned | 2026-12-28 session | Needs you: which LLVM version (Linux uses 20, the Mac a newer one); the other tools are warned about, SPIRV-Cross cannot report its version | `clang-format` and `clang-tidy` have one stated version, and setup and check warn about another |
| RV-17 ([#46](https://github.com/krafterlabs/black-frost/issues/46)) | `tools/` as folders by job, classes where there is state, shell scripts in Python, and a table of folder and command in tooling | 2026-12-30 review | Open | `tools/` is folders by job with no shell script, and tooling has the folder and command table |
| REP-01 ([#72](https://github.com/krafterlabs/black-frost/issues/72)) | Add a private Git remote, so that CI can run | [build and ship](design/build/build-and-ship.md), [workflow](../.github/workflows/checks.yml) | Needs you: the remote exists and CI runs, but the repository is public | the repository is private |
| REP-02 ([#73](https://github.com/krafterlabs/black-frost/issues/73)) | Move this list to issues once the remote exists | [doc rules](../.claude/rules/documentation.md) | Open: the rows of steps 2 to 11 share one issue for each step, and many rows have none | each open row has an issue, and this page links to them |
| REP-07 ([#74](https://github.com/krafterlabs/black-frost/issues/74)) | Pin glslang on this Mac | [build and ship](design/build/build-and-ship.md) | Open | `brew list --pinned` prints it |

### P1: Documents

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-21 ([#50](https://github.com/krafterlabs/black-frost/issues/50)) | Check every doc page: frontmatter, date, what is built and what is not | 2026-12-30 review | Open | every doc page has front matter and a true date, and says what is not built |

### P1: Rime Run milestone 1: fly

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RR-08 ([#58](https://github.com/krafterlabs/black-frost/issues/58)) | Speed, boost and height on screen | [Rime Run](design/game/rime-run.md) | Built; seen on Linux with a virtual display, not watched on Mac or in a browser | seen on Mac and in a browser |

### P1: Rime Run milestone 2: gate run

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RR-11 ([#60](https://github.com/krafterlabs/black-frost/issues/60)) | Best time kept, and flown again as a ghost | [Rime Run](design/game/rime-run.md) | Blocked: a game has no call to keep data across restarts; the ghost lasts until the game closes | it survives a restart |

### P1: Rime Run milestone 3: sortie

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RR-15 ([#64](https://github.com/krafterlabs/black-frost/issues/64)) | Health, ammunition, markers and messages on screen | [Rime Run](design/game/rime-run.md) | Built; seen in scripted play on Linux, not played by hand | seen in play |
| RR-16 ([#65](https://github.com/krafterlabs/black-frost/issues/65)) | Explosions and trails | [Rime Run](design/game/rime-run.md) | Built with the game's own particle meshes; seen on Linux with a virtual display; see-through particles need the engine ([#90](https://github.com/krafterlabs/black-frost/issues/90)) | seen in play |

### P1: Rime Run milestone 4: look

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RR-17 ([#66](https://github.com/krafterlabs/black-frost/issues/66)) | Low-sun colours, haze and a low-resolution picture | [Rime Run](design/game/rime-run.md) | Open: colour grade built in the game's shaders; the low-resolution picture needs a render target in the engine | you accept the screenshot |
| RR-18 ([#67](https://github.com/krafterlabs/black-frost/issues/67)) | Trees and landmarks | [Rime Run](design/game/rime-run.md) | Built: trees and landmarks, solid; frame rate not measured on a Mac | 60 frames a second on this Mac |
| RR-19 ([#68](https://github.com/krafterlabs/black-frost/issues/68)) | Second and third map | [Rime Run](design/game/rime-run.md) | Blocked: a game cannot remove meshes, so another map cannot load from the menu | each is picked from the menu |

### P1: Rime Run milestone 5: finish

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RR-20 ([#69](https://github.com/krafterlabs/black-frost/issues/69)) | `audio`: weapons and warnings, made in code (the engine and crash sounds are built) | [Rime Run](design/game/rime-run.md) | Built; not heard by ear; a web game cannot be built yet | heard on both targets after the first key press |
| RR-22 ([#71](https://github.com/krafterlabs/black-frost/issues/71)) | Cockpit view | [Rime Run](design/game/rime-run.md) | Built; tests; not played through by hand | played through from the cockpit |

### P1: Your decisions

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| OWN-27 | Choose the renderer for bloom and shadows: build them on raylib now, or after our own renderer ([#87](https://github.com/krafterlabs/black-frost/issues/87), [#92](https://github.com/krafterlabs/black-frost/issues/92), [#103](https://github.com/krafterlabs/black-frost/issues/103)) | [own renderer](design/modules/own-renderer.md) | Needs you, before bloom or shadows | the choice is a decision in the owning note |
| OWN-28 | Choose the repository licence: it is public and has no licence file | repository | Needs you | a `LICENSE` file, or a note that all rights are reserved |
| OWN-29 | Choose the scene file format: JSON as designed, or the plain text already built (ED-04) | [scene files](design/modules/world.md#scene-files) | Needs you | the scene note says which |
| OWN-05 | Confirm or change the Proposed decisions, 36 to 72 | [decisions](design/decisions.md) | Needs you, each before its step | no record there says Proposed |
| OWN-06 | Review the module notes, the plan, the build notes and the layout | [start here](design/start-here.md) | Needs you, each before its step | start here names no note that waits for review |
| OWN-07 | Confirm or change the ten contradiction fixes left | [fixes](design/decisions.md#fixes-not-yet-confirmed) | Needs you, steps 1 to 7; the Low tier colour, step 10 | the section is empty, and each choice is in its note |
| OWN-08 | Confirm the four choices taken on your behalf | [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27) | Needs you, steps 2 to 5 | each row says confirmed or changed |
| OWN-09 | Review the `platform` interface and the Dawn, SDL3 and shader tool pins | [platform](design/modules/platform.md#interface), [stack](design/research/stack.md#pinned-versions) | Needs you, step 2 | the "Not yet reviewed" notes are gone |
| OWN-10 | Review the `gpu` interface | [gpu](design/modules/gpu.md#interface) | Needs you, step 3 | the "Not yet reviewed" note is gone |
| OWN-11 | Confirm the shader compiler plan: glslang pinned, Slang trial, DXC fallback | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, step 3 | the row says confirmed |
| OWN-12 | Choose the art style for the jet game: realistic (PBR) or painted | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, iteration 3 | the row says confirmed |
| OWN-13 | Review the renderer data types and `PixelsPerMetre` = 100 | [renderer types](design/modules/renderer.md#the-data-types) | Needs you, step 4 | the "Not yet reviewed" note is gone |
| OWN-14 | Say whether game one drops the overlay, Basis textures and meshoptimizer until a measurement asks | [decisions](design/decisions.md#choices-you-still-have-to-make), [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27) | Needs you, step 5 | the question is gone from open choices, and the build plan matches |
| OWN-15 | Choose single player or multiplayer | [open choices](design/decisions.md#choices-you-still-have-to-make) | Needs you, step 6 | the choice is in open choices; multiplayer would change `scene` |
| OWN-16 | Review the `World` interface | [World](design/modules/world.md#the-world) | Needs you, step 6 | the "Not yet reviewed" note is gone |
| OWN-17 | Review `GameContext` | [GameContext](design/modules/app.md#gamecontext) | Needs you, step 7 | the note says confirmed |
| OWN-18 | Choose the languages the game ships in | [open choices](design/decisions.md#choices-you-still-have-to-make) | Needs you, step 7 | the choice is in open choices |
| OWN-19 | Confirm game UI made of sprites and text, without RmlUi | [defaults](design/decisions.md#defaults-for-open-technical-choices), [game UI](design/modules/app.md#game-ui) | Needs you, step 7 | the row says confirmed |
| OWN-21 | Confirm Box2D | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, step 8 | decision 69 says Accepted or is superseded |
| OWN-22 | Confirm Tiled as the only tile format | [tiles](design/modules/world.md#camera-tiles-and-sprite-animation) | Needs you, step 8 | the note says confirmed |
| OWN-23 | Name the weakest phone, and confirm the tiers, budgets and targets | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, step 10 | the four rows say confirmed or hold new numbers |
| OWN-24 | Confirm that shadows and post effects wait until after step 10 | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, after step 10 | the row says confirmed |
| OWN-25 | Choose what analytics and crash reports may be sent | [open choices](design/decisions.md#choices-you-still-have-to-make) | Needs you, before a public release | the choice is in open choices; nothing is sent until then |
| OWN-26 | Say how many hours a week you have | [open choices](design/decisions.md#choices-you-still-have-to-make) | Needs you, any time | the build plan has dates, or says it has none on purpose |

### P1: Step 2: platform and the web page

Tracked in [#5](https://github.com/krafterlabs/black-frost/issues/5).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S2-01 | Build `platform` with `sdl`, `web` and `headless` | [build plan](design/plan/build-plan.md#steps-2-to-11), [platform tests](design/modules/platform.md#how-you-know-it-works) | Open | a headless program runs 60 frames and exits, and `platform_window_test` opens on Mac and in a browser |
| S2-02 | Prove that SDL3 builds from source for the web | [stack](design/research/stack.md#not-verified) | Open | the window test runs in a browser with the pinned SDL3 |
| S2-03 | Serve web builds locally | [build system](design/build/build-system.md), [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27) | Open | the page opens with the two isolation headers |
| S2-04 | Test bad paths and interrupted writes | [platform tests](design/modules/platform.md#how-you-know-it-works), [safe write](design/modules/services.md#safe-write) | Open | `../x` and `/x` fail, and a loadable save remains after each step |

### P1: Step 3: GPU and shaders

Tracked in [#6](https://github.com/krafterlabs/black-frost/issues/6).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S3-01 | Build the `formats` data views and `ImageData` | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | `gpu` and `renderer` tests use them |
| S3-02 | Build `gpu` with `webgpu` and `null`, and settle its headers | [build plan](design/plan/build-plan.md#steps-2-to-11), [gpu](design/modules/gpu.md#not-designed) | Open | a cleared pixel reads back on Mac and web, and `null` records the same calls |
| S3-03 | Prove the Dawn pin on the Mac | [stack](design/research/stack.md#not-verified) | Open | the clear test builds and runs with `v20261105.214757` |
| S3-05 | Prove that the web port link option reaches the program | [stack](design/research/stack.md#not-verified) | Open | a web program links with no option of its own |
| S3-06 | Make `fetch` build the `emdawnwebgpu` port | [game setup](design/build/build-and-ship.md#how-a-game-uses-the-engine) | Open | a web build works offline after `fetch` |
| S3-07 | Add the `host-tools` preset and the binding rule for HLSL `space` (glslang and SPIRV-Cross already compile the shaders) | [conventions](coding-conventions.md#not-decided-yet), [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | Open | the rule is in the conventions |
| S3-08 | Trial Slang, then DXC with Tint if it fails | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Open | the trial shader works on both targets, and the result is in decision 61 or a new one |
| S3-09 | Build a tiny project outside the repository | [build plan](design/plan/build-plan.md#steps-2-to-11), [game setup](design/build/build-and-ship.md#how-a-game-uses-the-engine) | Open | it configures, builds and runs on both targets |

### P1: Step 4: meshes

Tracked in [#7](https://github.com/krafterlabs/black-frost/issues/7).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S4-01 | Agree the missing renderer types: `RenderFeature`, `Settings`, `PassList`, `PathContext`, `PathInput` | [renderer](design/modules/renderer.md#not-designed) | Open | signatures are in the note, and you agreed them |
| S4-02 | Draw meshes with one sun light, targets and readback | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | a lit mesh passes the image check |
| S4-03 | Build the image tests | [build plan](design/plan/build-plan.md#steps-2-to-11), [tests](design/build/safety-and-testing.md#tests) | Open | a changed picture fails, within a stated tolerance per back end |
| S4-04 | Measure the cost of rebuilding `RenderFrame` | [unknowns](design/research/research.md#still-unknown) | Open | the time is in the note, against 0.8 ms |
| S4-05 | Build the `null` renderer and the contract tests | [renderer](design/modules/renderer.md#not-designed), [tests](design/build/safety-and-testing.md#tests) | Open | both renderers pass the same tests |

### P1: Step 5: assets and text

Tracked in [#8](https://github.com/krafterlabs/black-frost/issues/8).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S5-01 | Design `reflect`, `scene` and `assets` signatures together | [build plan](design/plan/build-plan.md#steps-2-to-11), [reflect](design/modules/core.md#not-designed-3), [assets](design/modules/assets.md#not-designed), [scene](design/modules/world.md#not-designed) | Open | the three notes have signatures you agreed |
| S5-02 | Design the background file read, the background job queue and job cancelling | [build plan](design/plan/build-plan.md#steps-2-to-11), [jobs](design/modules/core.md#not-designed-2) | Open | signatures are in the jobs note |
| S5-03 | Decide which step adds real worker threads | [jobs](design/modules/core.md#not-designed-2) | Open | the build plan names the step, with a data-race canary and a stress test; the build without threads keeps working |
| S5-04 | Build the pack reader and writer, and settle the manifest and reader signatures | [build plan](design/plan/build-plan.md#steps-2-to-11), [formats](design/modules/formats.md#not-designed) | Open | broken pack files return errors |
| S5-05 | Pin the libraries this step uses, with licences | [library choices](design/research/stack.md#decision-libraries-chosen-and-rejected) | Open | zstd, xxHash, Monocypher and stb are pinned in `vendor/`, each tried in a small program first |
| S5-06 | Design the inside of the asset builder, then build it for textures and fonts | [build plan](design/plan/build-plan.md#steps-2-to-11), [module index](design/build/layout.md#every-module-and-how-far-its-design-is) | Open | a changed source rebuilds only itself, and a bad one fails with its name |
| S5-07 | Settle atlas padding: 2 pixels, or 4 with edge extrusion | [sprites](design/modules/renderer.md#sprites-and-draw-order), [textures](design/plan/goals-and-graphics.md#textures) | Open | both notes give one number, and a camera pan shows no bleeding |
| S5-08 | Build `assets`: handles, scopes, placeholders and budget | [assets](design/modules/assets.md#not-designed) | Open | a load loop returns all counters to their start |
| S5-09 | Declare how `application` tells `assets` which compressed formats the device has | [assets](design/modules/assets.md#not-designed) | Open | the call is in both notes |
| S5-10 | Draw a line of text | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | it passes the image check |
| S5-11 | Feed random bytes to every parser | [tests](design/build/safety-and-testing.md#tests) | Open | saved inputs run on every change; the nightly run needs Linux |
| S5-12 | Reload changed textures while running | [hot reload](design/modules/assets.md#hot-reload) | Open | an edited texture shows without a restart, and its handle is the same |

### P1: Step 6: entities and scenes

Tracked in [#9](https://github.com/krafterlabs/black-frost/issues/9).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S6-01 | Build `reflect`, and design its description macro | [build plan](design/plan/build-plan.md#steps-2-to-11), [reflect](design/modules/core.md#not-designed-3) | Open | a test lists the expected component names |
| S6-02 | Try how yyjson handles type errors, then pin it | [library choices](design/research/stack.md#decision-libraries-chosen-and-rejected) | Open | a wrong type returns an error on Mac and web |
| S6-03 | Design how a component name in a file reaches `Add<T>` | [scene](design/modules/world.md#not-designed), [reflect](design/modules/core.md#not-designed-3) | Open | the scene note shows it, without RTTI |
| S6-04 | List the built-in components and their fields | [scene](design/modules/world.md#not-designed) | Open | the table is in the scene note |
| S6-05 | Design the parent transform pass | [scene](design/modules/world.md#not-designed) | Open | a child follows its parent in a test |
| S6-06 | Build `scene` and scene files | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | save and load give the same bytes, and a version 0 file upgrades |

### P1: Step 7: a running game

Tracked in [#10](https://github.com/krafterlabs/black-frost/issues/10).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S7-01 | Agree the missing `application` types: `ProjectDesc`, `Clock`, `OverlayContext`, `Engine` start-up and `Run` | [application](design/modules/app.md#not-designed) | Open | signatures are in the note, and `Game` uses `f32` |
| S7-02 | Agree `FrameData`, the `Bindings` class and how components map to sprites | [bindings](design/modules/app.md#not-designed-2) | Open | signatures are in the note |
| S7-03 | Write the `game.json` schema, and say where `Engine` keeps the `Manifest` | [project](design/modules/app.md#not-designed-1) | Open | the schema is in the project note; a bad file names its line |
| S7-04 | Agree the command types and whether other threads may post | [control](design/modules/editor.md#not-designed) | Open | `CommandContext`, `CommandRegistry`, `Value` and `CommandQueue` have signatures |
| S7-05 | Build `application`, `bindings`, `project`, `control`, `bfrostRuntime` and `samples/minimal` | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | an outside project builds and runs on both targets |
| S7-09 | Build the reduced-motion splash and let a long load hold the logo (the splash is built, RV-03) | [splash](design/modules/app.md#splash-screen-and-version-stamp) | Open | a test sees the still logo with reduced motion on |
| S7-10 | Build the version stamp | [version stamp](design/modules/app.md#version-stamp) | Open | a test reads the version from the first log line |
| S7-11 | Show the log after a crash | [crashes](design/modules/core.md#crash-reporting) | Open | a planted crash shows the last lines on Mac and web |
| S7-12 | Handle a hidden page and a lost graphics device | [app states](design/modules/app.md#decision-input-is-named-actions-and-the-app-has-states) | Open | hiding stops simulation and sound, returning adds no lost time, and a lost device reloads |

## P2

### P2: Rendering

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-09 ([#38](https://github.com/krafterlabs/black-frost/issues/38)) | Engine shaders: keep only used ones | 2026-12-30 review | Open: not seen on screen; none unused: `mesh.hlsl` and its includes are used, `screen.hlsli` is what the game's sky reads; `mesh.hlsl` builds, the game's shaders are not built by `make check` | every engine shader is used, and `mesh.hlsl` has been seen on screen |
| RV-23 ([#52](https://github.com/krafterlabs/black-frost/issues/52)) | Name shaders for what they do and write the naming rule, checked by `tools/rules.py` | 2026-12-30 review | Open | `tools/rules.py` fails a wrongly named shader |
| RV-24 ([#53](https://github.com/krafterlabs/black-frost/issues/53)) | Build a game's vertex shader when it has one | 2026-12-30 review | Open | a game with a vertex shader builds it and draws with it |

### P2: Engine features the game needs

| ID | What | Why | Needed | State | Done when |
|---|---|---|---|---|---|
| GM-80 ([#80](https://github.com/krafterlabs/black-frost/issues/80)) | Web: splash sound can play late and the wordmark can shimmer | looks broken | web packaging (RV-31 T5) | Blocked: RV-31 | both are right in a browser |
| GM-86 ([#86](https://github.com/krafterlabs/black-frost/issues/86)) | Textured models and materials; only a flat base colour is read today | detail is lost | design | Open | a textured model draws on a Mac |
| GM-87 ([#87](https://github.com/krafterlabs/black-frost/issues/87)) | 3D lighting and shadows in the engine | scenes look flat | OWN-27 | Blocked: OWN-27 | a sun casts shadows and frame time is measured |
| GM-88 ([#88](https://github.com/krafterlabs/black-frost/issues/88)) | Animated glTF models; `.glb` is cooked without animation | moving parts | design | Open | an animated model plays |
| GM-89 ([#89](https://github.com/krafterlabs/black-frost/issues/89)) | A game saves and loads small data | best times are lost on quit; blocks RR-11 | design a save call | Open | a best score survives a restart |
| GM-90 ([#90](https://github.com/krafterlabs/black-frost/issues/90)) | Particle effects, simulation included | explosions and smoke are game-made meshes | design | Open | the jet game shows a particle explosion |
| GM-91 ([#91](https://github.com/krafterlabs/black-frost/issues/91)) | Give games the mouse position | menus cannot be clicked | an input call | Open | a menu item is chosen by clicking |
| GM-92 ([#92](https://github.com/krafterlabs/black-frost/issues/92)) | Post-processing: bloom and full-screen grading | glow and grade | OWN-27 | Blocked: OWN-27 | the jet game turns both on |
| GM-93 ([#93](https://github.com/krafterlabs/black-frost/issues/93)) | Reflections on water | water only mirrors the sky | design, after OWN-27 | Blocked: OWN-27 | land and jets reflect |
| GM-94 ([#94](https://github.com/krafterlabs/black-frost/issues/94)) | Clouds the jet can fly through | clouds are painted on the sky | design | Open | the jet flies through one |
| GM-96 ([#96](https://github.com/krafterlabs/black-frost/issues/96)) | Let a game quit | no Quit item in the menu | a call in `application` | Open | a menu item closes the game |
| GM-97 ([#97](https://github.com/krafterlabs/black-frost/issues/97)) | Measure and align HUD text | menus are centred by hand | a `Hud` call | Open | the menus are centred by the engine |
| GM-98 ([#98](https://github.com/krafterlabs/black-frost/issues/98)) | World position to screen position | markers on gates and enemies | an engine call | Open | the gate marker sits on the gate |
| GM-120 ([#120](https://github.com/krafterlabs/black-frost/issues/120)) | See-through and glowing mesh materials | canopies hide the pilot, lamps are dull | opacity and glow per material | Open | a canopy is clear and a lamp glows |
| GM-132 ([#132](https://github.com/krafterlabs/black-frost/issues/132)) | Swap far meshes for simpler ones | triangles nobody sees | a far mesh and distance on a shape | Open | the game's own switching code is removed |
| GM-133 ([#133](https://github.com/krafterlabs/black-frost/issues/133)) | No normals stored for flat-shaded meshes | about 175 MB of graphics memory (estimate) | normal worked out in the shader | Open | pictures match and memory is written down |
| GM-134 ([#134](https://github.com/krafterlabs/black-frost/issues/134)) | Draw many copies of a mesh in one call | trees are copied into the land mesh | a placement buffer | Open | memory and frame time measured before and after |
| GM-135 ([#135](https://github.com/krafterlabs/black-frost/issues/135)) | Far trees as flat pictures | more trees | #86 first | Blocked: #86 | you accept the switch distance |
| GM-136 ([#136](https://github.com/krafterlabs/black-frost/issues/136)) | Free meshes while the game runs | larger maps; blocks RR-19 | a remove call, then loading by distance | Open | only nearby tiles stay loaded, without stutter |
| GM-138 ([#138](https://github.com/krafterlabs/black-frost/issues/138)) | Fewer triangles in shrubs, birches and pines | they are most of the 4.4 million triangles | new model exports | Needs you: compare pictures | you accept and counts are measured |

### P2: Audio

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-10 ([#39](https://github.com/krafterlabs/black-frost/issues/39)) | Sound made from numbers (`Wave` in audio) or from files | 2026-12-30 review | Needs you | you choose, and the game's two sounds come from the chosen source only |

### P2: Engine code

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-12 ([#41](https://github.com/krafterlabs/black-frost/issues/41)) | Decide whether the `Services` struct is needed | 2026-12-30 review | Needs you | you decide, and `Services` is kept with its reason or removed |
| RV-13 ([#42](https://github.com/krafterlabs/black-frost/issues/42)) | Rename "engine settings" to "settings" | 2026-12-30 review | Open | no file, name or doc says "engine settings" |
| RV-25 ([#54](https://github.com/krafterlabs/black-frost/issues/54)) | Add edge checks to tests, one module at a time: empty, limit, unknown id, broken input | 2026-12-30 review | Open | each module's tests cover empty, limit, unknown id and broken input |
| RV-30 ([#56](https://github.com/krafterlabs/black-frost/issues/56)) | Format C++ compactly (decision 122) | 2026-12-30 review | Open: approved, not built | all C++ is in decision 122's style, and `make check` passes |

### P2: Step 8: play

Tracked in [#11](https://github.com/krafterlabs/black-frost/issues/11).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S8-01 | Build input actions and recording | [build plan](design/plan/build-plan.md#steps-2-to-11), [input](design/modules/app.md#input) | Open | the sample is playable with keys, mouse and touch |
| S8-02 | Agree the `physics` interface and its components | [physics](design/modules/world.md#not-designed-1) | Open | bodies, shapes, queries, events and debug drawing have signatures |
| S8-03 | Build 2D physics and tile movement | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | the sample sprite stops on a solid tile |
| S8-04 | Agree the `audio` interface, its thread model and what happens with no device | [audio](design/modules/world.md#not-designed-3) | Open | the note answers all three |
| S8-05 | Build `audio` | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | the sample makes a sound after the first tap or key |
| S8-06 | Agree the clip format, its importer and who registers the component | [animation](design/modules/world.md#not-designed-2) | Open | the note answers all three |
| S8-07 | Build sprite animation | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | a clip shows the same frame at the same step |
| S8-08 | Design the tile map layout, then build the Tiled importer | [build plan](design/plan/build-plan.md#steps-2-to-11), [formats](design/modules/formats.md#not-designed) | Open | a map edit rebuilds only itself |
| S8-09 | Build the camera component | [tiles](design/modules/world.md#camera-tiles-and-sprite-animation) | Open | it follows a target with a dead zone, bounds and shake |
| S8-10 | Prove replays by a whole-state hash | [build plan](design/plan/build-plan.md#steps-2-to-11), [results differ](design/research/stack.md#results-differ-between-the-two-builds) | Open | the hash matches the committed value on Mac and web |

### P2: Step 9: saves and settings

Tracked in [#12](https://github.com/krafterlabs/black-frost/issues/12).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S9-01 | Agree the `SaveStore` signatures, slot choice and settings schema | [services](design/modules/services.md#not-designed) | Open | all are in the note |
| S9-02 | Build saves and settings | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | a save survives a browser reload and a Mac restart |
| S9-03 | Ask browsers for persistent storage, and offer an export | [web saves](design/modules/services.md#saving-on-the-web), [risks](architecture.md#risks) | Open | both work in Safari and Chrome |
| S9-04 | Keep one real file per old version | [upgrades](design/modules/services.md#upgrading) | Open | `tests/compat` loads each one |
| S9-05 | Add text size, captions and remapping data to the settings | [text](design/modules/app.md#decision-text-is-utf-8-and-looked-up-by-key) | Open | each is in the schema, and no signal uses colour alone |

### P2: Step 10: package and measure

Tracked in [#13](https://github.com/krafterlabs/black-frost/issues/13).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S10-01 | Build a packaging step for web and Mac | [build plan](design/plan/build-plan.md#steps-2-to-11), [packaging](design/build/build-and-ship.md#packaging) | Open: Mac built (RV-31); web and size budgets not built | the web zip passes its budgets on the phone, and the Mac app passes size and allocation budgets |
| S10-02 | Refuse a package that lacks the splash marker or version stamp | [splash](design/modules/app.md#it-cannot-be-removed), [version stamp](design/modules/app.md#version-stamp) | Open: done for Mac (RV-31): `tests/tooling/package/checkTest.cpp`; web not built | a package without either one fails |
| S10-03 | Scan packages for keys in file contents and for unlisted files (key and `.env` file names and home paths are checked for Mac) | [data leaks](design/build/safety-and-testing.md#data-leaks) | Open | a planted one of each fails |
| S10-04 | Keep symbols, and write the licence list | [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue) | Open | both are stored with each package |
| S10-05 | Add app icons for each target | [app icons](design/modules/app.md#app-icons) | Open | a game without its own icon gets the Blackfrost one |
| S10-06 | Build a `bench` target with its scenes and baselines | [regressions](design/build/performance.md#how-regressions-are-caught) | Open | a rise in counts fails |
| S10-07 | Measure run-to-run noise before trusting the 10% gate | [regressions](design/build/performance.md#how-regressions-are-caught) | Open | the gate is above the measured noise |
| S10-08 | Export a 120-frame trace | [profiling](design/modules/core.md#profiling) | Open | it opens in Perfetto from Mac and web |
| S10-09 | Measure memory on the phone and correct the split | [memory](design/build/performance.md#memory) | Open | the table holds measured numbers |
| S10-10 | Play for 10 minutes on the phone, watching heat | [regressions](design/build/performance.md#how-regressions-are-caught), [risks](architecture.md#risks) | Open | it stays at 60 frames a second, or the budget changes |
| S10-11 | Make a game template, and time a first game | [goals](design/plan/goals-and-graphics.md#the-six-goals) | Open | an empty folder becomes a running sample in under 10 minutes |
| S10-12 | Load and unload a level 50 times | [leaks](design/build/safety-and-testing.md#memory-leaks) | Open | every counter equals its first value |
| S10-13 | Check the other proposed goals: 90% of memory named, a changed file running in 10 s | [goals](design/plan/goals-and-graphics.md#the-six-goals) | Open | each is measured, and the target is kept or changed |

### P2: Step 11: Windows and Linux

Tracked in [#14](https://github.com/krafterlabs/black-frost/issues/14).

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| S11-01 | Get a Windows and a Linux machine, or CI for both | [risks](architecture.md#risks), [platforms](design/build/build-and-ship.md#platforms) | Needs you | each can run a build |
| S11-02 | Build with `clang-cl`, and write its warning spelling | [conventions](coding-conventions.md#not-decided-yet), [platforms](design/build/build-and-ship.md#platforms) | Blocked by S11-01 | one compiler is named in every note, and a warning fails the build |
| S11-03 | Add platform files, Dawn archives and window surfaces | [build plan](design/plan/build-plan.md#steps-2-to-11) | Blocked by S11-01 | the sample runs and draws on both |
| S11-04 | Link the right Dawn runtime for debug builds on Windows | [unknowns](design/research/research.md#still-unknown) | Blocked by S11-01 | a clear-screen debug build links and runs |
| S11-05 | Add packager targets | [build plan](design/plan/build-plan.md#steps-2-to-11) | Blocked by S11-01 | steps 0 to 10 checks pass on both |

## No priority yet

### No priority yet: Engine code

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RV-33 | Rime Run: choose free, higher-detail models to replace the scripted ones; see the new jet's surfaces move on the Mac | 2026-12-30, [models](design/game/models.md) | Needs you: pick the models; the scripted Rafale is in the game, not yet seen on a Mac | the chosen models are in the game |
| RV-32 | Rime Run models: give houses and harbours collision, see them on the Mac, and check the triangle count there (about 2.7 million) | 2026-12-30, [models](design/game/models.md) | Open: houses, harbours and trees are solid, tested on Linux only | the jet crashes into a house, and the game holds 60 FPS on the Mac |
| RV-26 | A second compiler, when you name one | 2026-12-30 review | Deferred | the named compiler builds the engine and passes the tests |

### No priority yet: Left from the 2026-12-28 session

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| R-05 | Linux build: the dev container builds native; every check passed once in a container on 2026-12-30, the web analysis with a newer `clang-tidy` | 2026-12-28 session | Open: build, tests, install, a new game and the editor run on Linux (2027-01-01); `make check` in full not run | `make check` passes on Linux |
| R-09 | Build Dawn from source as a submodule, before the renderer step | 2026-12-28 session | Deferred | Dawn builds from its source in `vendor/` |
| R-11 | The packaged Mac app writes its log inside the app; move it to the user's folder before the app is signed | 2026-12-28 session | Deferred | the packaged app writes its log in the user's folder |
| R-12 | Shaders encode sRGB themselves; remove `ToSrgb` once there is an sRGB target or tone-map pass | 2026-12-28 session | Deferred | `ToSrgb` is gone and the picture looks the same |
| R-13 | Flight cannot loop (pitch is limited); use a quaternion flight model when loops are wanted | 2026-12-28 session | Deferred | a test flies a full loop |

### No priority yet: Rime Run milestone 5: finish

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RR-23 | Touch controls | [Rime Run](design/game/rime-run.md) | Deferred: mouse and keyboard only ([decision 119](design/modules/app.md#decision-mouse-and-keyboard-only-for-now)) | played on a phone |

### No priority yet: Rime Run gaps

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RR-25 | Flight with weight: diving gains speed, climbing and turns lose it, braking tightens the turn, bank steers | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Built: climb and dive change speed, airbrake tightens the turn, throttle; bank still does not steer | a test shows speed changing with climb and dive |
| RR-26 | Enemy roles: evade when shot at or locked, drop flares, boost | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Open | a test shows an enemy evading a lock |
| RR-27 | Gun aim and lock take the enemy nearest the nose, with a control to switch target | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Built for the lock and T; gun aim still takes the first jet close to the nose | a test with two enemies picks the nearer to the nose |
| RR-28 | Trees, landmarks, gates and enemy jets are solid (houses and harbours: RV-32) | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Trees, landmarks, houses built and tested for the grid; gates and enemy jets are not solid | a test crashes the jet into each |
| RR-29 | Crash camera, camera shake, hit marker and damage direction | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Open: camera shake built; crash camera, hit marker and damage direction are not | you accept it in play |
| RR-30 | Fixed simulation step, so phones and ghosts behave alike | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Open | the same inputs at 30 and 60 frames a second give the same path |
| RR-31 | Settings (sensitivity, invert, quality), a first-flight tutorial and saved progress (best time: RR-11) | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Open | they survive a restart |
| RR-32 | Sun shadows for land and jets | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Blocked: OGL-05 | the jet casts a shadow on the land |
| RR-33 | Textured land and jets | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Needs you: realistic or flat-colour art | you accept the picture |
| RR-34 | Phone screens: any shape, pause in the background, lost graphics context | [research](design/research/graphics-and-audio.md#rime-run-gaps) | Deferred: LAT-33 | it survives switching apps on a phone |

### No priority yet: When we leave raylib

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| RL-02 | Shader compiler and our own shaders | was S3-07, S3-08 | Deferred: we replace that part of raylib | our own code does this in place of raylib, and `make check` passes |
| RL-03 | Asset builder and cooked meshes, textures and fonts | was S5-04, S5-06 | Deferred: we replace that part of raylib | our own code does this in place of raylib, and `make check` passes |
| RL-05 | Audio of our own | was S8-05 | Deferred: we replace that part of raylib | our own code does this in place of raylib, and `make check` passes |

### No priority yet: Repository and documents

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| REP-08 | Add rule pointers for another editor, if one is used again (`.cursor/` was removed on 2026-12-28) | [start here](design/start-here.md) | Deferred | a rule loads for a matching file in that editor |

### No priority yet: After step 10: picture quality

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| GFX-01 | Design the lighting fields of `Sprite` and `Light` | [lighting](design/plan/goals-and-graphics.md#2d-lighting) | Open | signatures are in the renderer note |
| GFX-02 | Graphics A: linear target, tone map and lit sprites | [graphics](design/plan/goals-and-graphics.md#what-the-first-game-draws) | Open | the lit benchmark fits the GPU budget on the phone |
| GFX-03 | Check translucent art again after Graphics A | [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27) | Blocked by GFX-02 | the art looks right in linear space, and decision 67 is superseded |
| GFX-04 | Graphics B: normal maps, bloom, particles and colour grade | [graphics](design/plan/goals-and-graphics.md#what-the-first-game-draws) | Blocked by GFX-02 | each tier passes the image check and budget |
| GFX-05 | Add compressed textures | [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27), [textures](design/plan/goals-and-graphics.md#textures) | Open | one file loads as BC, ETC2 or ASTC, and flat colour art still looks right |
| GFX-06 | Pick the quality tier from a measurement at start-up | [tiers](design/plan/goals-and-graphics.md#quality-tiers) | Open | the method is in the note, or the idea is dropped |
| GFX-07 | Check the Low tier, where lights clip at white | [tiers](design/plan/goals-and-graphics.md#quality-tiers) | Blocked by GFX-02 | you accept the picture |
| GFX-08 | Build the `lit-sprites` benchmark, and measure GPU time per pass | [measures](design/plan/goals-and-graphics.md#what-is-measured) | Blocked by GFX-02 | measured numbers replace the proposed split |

### No priority yet: Before a public release

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| REL-01 | Check trademarks, domains and repository names | [brand assets](design/assets/brand.md#decision-the-engine-is-named-blackfrost), [brand](../.claude/rules/brand.md) | Open | the brand assets note says what was checked, and when |
| REL-02 | Convert the logo lettering in the SVG files to shapes | [brand assets](design/assets/brand.md#decision-the-engine-is-named-blackfrost) | Open | they look right on a machine without Archivo |
| REL-03 | Test the web build in a headless browser | [testing](design/build/safety-and-testing.md#where-tests-run) | Open | it runs before anything relies on threads |
| REL-04 | Play for 30 minutes on each device | [tests](design/build/safety-and-testing.md#tests) | Open | memory and heat stay level |
| REL-05 | Test ad scripts with the isolation headers, then choose a portal | [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue), [ads](design/research/research.md#shipping-and-ads) | Open | one portal is chosen, its terms read on its own page |
| REL-06 | Sign and notarise the Mac app | [packaging](design/build/build-and-ship.md#packaging), [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue) | Needs you: it needs your Apple account | it opens on another Mac without a warning |
| REL-07 | Sign the pack manifest, or decide not to | [protection](design/modules/formats.md#what-can-and-cannot-be-protected) | Open | the note says which |
| REL-08 | Require the splash in the licence, if the source is shared | [splash](design/modules/app.md#it-cannot-be-removed) | Needs you | the licence says so, or the source stays private |

### No priority yet: Left from the 2026-12-29 review

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| - | Parked, desktop first: touch controls, so the web build plays on a phone | 2026-12-29 review | Open | the jet can be flown on an iPhone in Safari |
| - | Cook assets into packs with a manifest ([formats](design/modules/formats.md#packing-and-delivery)) | 2026-12-29 review | Open | a game with a texture and a sound loads them from a pack |
| - | Table test for the key and button mapping in `platform` | 2026-12-29 review | Open | a wrong mapping fails a test |

### No priority yet: Deferred until something asks for it

| ID | Task | From | State | Done when |
|---|---|---|---|---|
| Editor, phases 1 to 6 ([build order](design/modules/editor.md#build-order)) | Editor, phases 1 to 6; the read-only panels of phase 1 are built; pause, step, undo, editing of name, transform, visibility and box tint, settings, build and projects screens are built | [editor](design/modules/editor.md#build-order), [editor UI](design/modules/editor.md#built-in-dear-imgui) | Open: built: panels, pause, step, undo of edits, Scene view with its own camera and click select, move, rotate and scale gizmos with local axes and snap, settings, build and projects screens. Left: ED-04 to ED-07, camera frame, asset import | each phase works alone; try rounded tiles and the Mac title bar in a throwaway window first |
| LAT-35 Editor controls drawn dimmed: open and save scene, stop, Lit, wireframe, grid, camera icon and speed above the Game view, guide | Editor controls drawn dimmed: stop, save; `Name` kind icons and a parent tree | [how it looks](design/modules/editor-look.md) | Open: closes with ED-04 and ED-06 | the control works and is no longer dimmed |
| LAT-02 | Camera events in the editor | [editor camera](design/modules/editor.md#camera-and-camera-events) | Deferred: a game needs them | the panel lists the last events |
| LAT-03 | Remote control for agents, undo and the command schema | [agents](design/modules/editor.md#agents-and-mcp), [control](design/modules/editor.md#not-designed) | Deferred: an agent or the editor needs them | every editor action can be scripted, and release holds none of it |
| LAT-04 | Luau scripts | [scripting](design/research/stack.md#scripting), [unknowns](design/research/research.md#still-unknown) | Deferred: C++ builds slow game making | the `longjmp` build works on the web first |
| LAT-05 | RmlUi and its WebGPU renderer | [game UI](design/modules/app.md#game-ui) | Deferred: a game has more than about five menu screens | one menu runs on both targets |
| LAT-06 | Rebinding screen | [input](design/modules/app.md#input) | Deferred: the first release to players | a player can change every action |
| LAT-07 | Text entry, clipboard and file dialogs | [input](design/modules/app.md#input), [platform](design/modules/platform.md#not-designed) | Deferred: a game asks for a name, or the editor starts | an input method editor works on both targets |
| LAT-08 | Second language, plural rules and right-to-left text | [text](design/modules/app.md#text-and-languages) | Deferred: a release outside English | the language draws correctly |
| LAT-09 | Prefabs | [sprites](design/modules/renderer.md#sprites-and-draw-order) | Deferred: editing copies of the same entity hurts | a scene can refer to a prefab file |
| LAT-10 | Binary scenes | [growth](design/build/performance.md#growth-by-trigger) | Deferred: scene loading exceeds its budget | load time is back inside it |
| LAT-11 | World streaming and patching inside a pack | [growth](design/build/performance.md#growth-by-trigger), [formats](design/modules/formats.md#not-designed), [assets](design/modules/assets.md#not-designed) | Deferred: a level exceeds the memory budget | the level plays inside the budget |
| LAT-12 | Render graph or render thread | [growth](design/build/performance.md#growth-by-trigger) | Deferred: passes need reordering, or CPU time exceeds its budget | the measured problem is gone |
| LAT-13 | Installed SDK and binary plugins | [growth](design/build/performance.md#growth-by-trigger) | Deferred: someone outside builds on the engine | a new decision supersedes 38 |
| LAT-14 | Code generation for `reflect`, and for shader bindings | [growth](design/build/performance.md#growth-by-trigger), [shaders](design/research/stack.md#missing) | Deferred: hand-written copies cause a real fault | the fault cannot happen again |
| LAT-15 | Compile cache or distributed build | [growth](design/build/performance.md#growth-by-trigger) | Deferred: a clean build passes five minutes | it is under five minutes |
| LAT-16 | SIMD maths | [math](design/modules/core.md#not-designed-1) | Deferred: a profile asks for it | a plain version gives equal results |
| LAT-17 | Compute, mipmaps and timestamps in `gpu` | [gpu](design/modules/gpu.md#not-designed) | Deferred: the first drawing path that needs one, or GPU times in the overlay | the call exists in `webgpu` and `null` |
| LAT-18 | 3D drawing, in six stages | [3D order](design/plan/goals-and-graphics.md#what-comes-later-for-3d), [renderer](design/modules/renderer.md#not-designed) | Deferred: a game needs 3D | each stage passes its own image check |
| LAT-19 | Mesh vertex layout, and rebuilding generated meshes | [formats](design/modules/formats.md#not-designed), [bindings](design/modules/app.md#not-designed-2) | Deferred: the first mesh is cooked | both notes state it |
| LAT-20 | Blender export script and a glTF round trip | [Blender](design/modules/assets.md#blender), [tools](design/modules/assets.md#lighter-tools) | Deferred: the first 3D model | `source/tools/export_gltf.py` exports without a window |
| LAT-21 | 3D physics with Jolt | [physics](design/modules/world.md#not-designed-1) | Deferred: 3D physics arrives | its options are set as the note lists |
| LAT-22 | Skeletal animation | [tiles](design/modules/world.md#camera-tiles-and-sprite-animation) | Deferred: a 3D or cut-out game | an ozz-animation clip plays |
| LAT-23 | Positional and adaptive sound | [build plan](design/plan/build-plan.md#where-every-topic-is-settled) | Deferred: a game needs distance | the audio note designs it |
| LAT-24 | Multiplayer | [networking](design/modules/app.md#networking) | Deferred: a multiplayer game is chosen | a decision picks the server model |
| LAT-25 | Path finding and game AI | [deferred](design/plan/build-plan.md#deferred) | Deferred: enemies must route around walls | an enemy does |
| LAT-26 | Cutscenes and dialogue | [deferred](design/plan/build-plan.md#deferred) | Deferred: the game has a story to tell | one plays from data |
| LAT-27 | Ads, purchases and analytics | [deferred](design/plan/build-plan.md#deferred), [services](design/modules/services.md#not-designed) | Deferred: a release must earn money | nothing is sent without consent |
| LAT-28 | Crash report upload | [crashes](design/modules/core.md#crash-reporting) | Deferred: the first public release | a report arrives only after consent |
| LAT-29 | Achievements and cloud saves | [deferred](design/plan/build-plan.md#deferred) | Deferred: a store requires them | the store accepts the build |
| LAT-30 | Modding | [deferred](design/plan/build-plan.md#deferred) | Deferred: players ask | the public surface is written down |
| LAT-31 | Video playback | [deferred](design/plan/build-plan.md#deferred) | Deferred: a game needs a film | one plays on both targets |
| LAT-32 | Haptics | [deferred](design/plan/build-plan.md#deferred) | Deferred: the first phone release | a phone build uses it |
| LAT-33 | Android and iOS | [platforms](design/build/build-and-ship.md#platforms), [unknowns](design/research/research.md#still-unknown) | Deferred: step 11 is done | Dawn draws one triangle on an Android phone before the target is promised |
| LAT-34 | Consoles | [unknowns](design/research/research.md#still-unknown) | Deferred: a game needs one | the maker's agreement is signed |
| S1-01 | Build `base` | [step 1](design/plan/build-plan.md#step-1-base-math-jobs-and-checks) | Deferred | a feature needs it |
| S1-02 | Build `math`, and settle its header names and the `Contains` and `Overlaps` signatures | [step 1](design/plan/build-plan.md#step-1-base-math-jobs-and-checks), [math](design/modules/core.md#not-designed-1) | Deferred | a feature needs it |
| S1-03 | Build `jobs`, inline only | [step 1](design/plan/build-plan.md#step-1-base-math-jobs-and-checks), [jobs](design/modules/core.md#not-designed-2) | Deferred | a feature needs it |
| S1-06 | Add log channels for the nine modules that have none | [base](design/modules/core.md#not-designed) | Deferred | a feature needs it |
| S1-07 | Say which `base` types may be shared between threads | [base](design/modules/core.md#not-designed) | Deferred | a feature needs it |
| S1-08 | Test every limit | [limits](design/modules/memory-and-limits.md#limits-and-containers) | Deferred | a feature needs it |

## Done

| Work | From | Evidence |
|---|---|---|
| RR-09 ([#59](https://github.com/krafterlabs/black-frost/issues/59)): Gates, clock and gate count | [Rime Run](design/game/rime-run.md) | `RaceGateOutOfOrderDoesNotCount` in the game tests; hand play is HT-01 |
| RR-12 ([#61](https://github.com/krafterlabs/black-frost/issues/61)): Guns and hits | [Rime Run](design/game/rime-run.md) | `SortieGunHitsTheEnemyAhead`, `SortieGunMissesTheEnemyBehind`; hand play is HT-01 |
| RR-13 ([#62](https://github.com/krafterlabs/black-frost/issues/62)): Enemy jets and waves | [Rime Run](design/game/rime-run.md) | `SortieClearingAWaveStartsTheNext`; hand play is HT-01 |
| RR-14 ([#63](https://github.com/krafterlabs/black-frost/issues/63)): Lock-on missiles and flares | [Rime Run](design/game/rime-run.md) | `SortieFlareDrawsTheMissileAway`; hand play is HT-01 |
| RR-21 ([#70](https://github.com/krafterlabs/black-frost/issues/70)): Menu, pause and mute | [Rime Run](design/game/rime-run.md) | game tests `GameMenuMoveAndConfirmAreHeard`, `GameEnterOnNewGameStartsTheGateRun`; hand play is HT-01 |
| S7-06: The Dear ImGui layer an editor needs: typed text, a game view in a texture, a saved layout | [editor](design/modules/editor.md#the-editor) | built in `source/editor/` (PR 149, 153); `bfrost_editorWindow_test` |
| S7-07: Debug overlay over the game | [decision 151](design/modules/editor.md#decision-the-debug-window-moves-into-the-editor) | replaced: its figures are the editor's Statistics panel |
| S7-08: A release has no overlay | [decision 151](design/modules/editor.md#decision-the-debug-window-moves-into-the-editor) | replaced: the engine and runtime link no Dear ImGui, and the editor is not built in dist |
| [#130](https://github.com/krafterlabs/black-frost/issues/130): settings for anti-aliasing and Retina resolution | owner | `antiAliasing` and `highDpi` in `config/engine.ini` (PR 142) |
| [#81](https://github.com/krafterlabs/black-frost/issues/81): a very narrow window overlapped the HUD | codebase review | the window has a minimum of half its starting size (`SetWindowMinSize`); not watched on screen |
| ED-09: move gizmo | owner, 2027-01-01 | PR 162; `bfrost_editorScene_test` |
| ED-10: Scene view with the editor's own camera and click to select | owner, 2027-01-01 | PR 163 |
| ED-11: rotate and scale gizmos, local axes and snap | owner, 2027-01-01 | PR 164 |
| Diagrams drawn by a script that names no classes | 2026-12-29 review | decision 137 removed `diagrams.py` |
| RV-11 ([#40](https://github.com/krafterlabs/black-frost/issues/40)): `tools/` trimmed: `shell.py` and `format.sh` merged, `rules.py` shorter, `diagrams.py` replaced | 2026-12-30 review | [decision 137](design/modules/app.md#decision-diagrams-are-generated-by-one-python-script-and-checked-everywhere); the issue is still open |
| RV-36: one version (semantic, from 0.x), an installable engine archive with checksum and a release workflow | owner, 2027-01-01 | `test_release.py` passes; `./bfrost archive` and `./bfrost smoke` on Linux; the workflow and macOS not run |
| RV-35 ([#137](https://github.com/krafterlabs/black-frost/issues/137)): generated shaders are byte arrays, not one text longer than a compiler must accept | 2027-01-01 | a Linux package of Rime Run printed no `-Woverlength-strings` and drew its menu |
| RR-36: the jet, shots and missiles hit the ground that is drawn, not the noise it is sampled from | 2027-01-01 | `TheGroundThatStopsTheJetIsTheGroundThatIsDrawn` was off by 34.9 m before the fix; the game tests then passed on Linux |
| RR-35: a missile in flight no longer turns onto an enemy of the next wave | 2027-01-01 | `SortieAMissileInFlightDoesNotTurnOntoTheNextWave` failed before the fix; the game tests then passed on Linux |
| RV-34: one command, `bfrostTool new`, makes a complete game project, and the Projects screen runs it | owner, 2027-01-01 | `bfrost_createTest` passes; on Linux a new folder outside the repository was tested, packaged and run, and the screen made a project |
| RR-24: a flare draws away every enemy missile in flight, so the warning never asks for a flare that cannot work | [research](design/research/graphics-and-audio.md#rime-run-gaps) | `SortieFlareWorksAtTheFarthestEnemyLaunch` failed (health 70) before the fix; `./bfrost test` on Linux then passed, game tests included |
| ED-01: Dear ImGui's host, theme, panels and layout are in `source/editor/` | [decision 150](design/modules/editor.md#decision-the-editor-owns-dear-imgui) | `tools/rules.py` allows the include there only; `bfrost_editorWindow_test` passes |
| ED-03: the editor matches the approved design as far as it can without engine changes | [how it looks](design/modules/editor-look.md) | `bfrost_editorPanels_test` and `bfrost_editorWindow_test` pass |
| ED-02: the debug window is the editor's Statistics panel | [decision 151](design/modules/editor.md#decision-the-debug-window-moves-into-the-editor) | the engine and runtime link no Dear ImGui |
| S0-03, S0-04: `bfrost.py` (design notes rewritten to match, 2026-12-28) | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | dropped 2026-12-28 at your request: CMake presets, CTest and `emcmake` do the work; all kinds pass on Mac and web. A Python tool returned on 2026-12-29 ([decision 104](design/build/build-system.md#decision-a-python-tool-for-everything-but-compiling-and-packaging)) |
| S0-05: assert, bounds and address canaries | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | in `tests/base/`, run by `test` |
| S0-06: two layer fixtures | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | `bfrost_layer_upward` and `bfrost_layer_outOfOrder` pass |
| S0-07: release with warnings as errors | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | 2026-12-28: both release presets build, `BFROST_WERROR` on by default |
| S0-08: every check seen to fail once | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | 2026-12-28: three canaries, a layer message and an unused variable, planted then undone |
| Accept decisions 1 to 35 | [decisions](design/decisions.md) | the index lists their states |
| Record the other costly decisions | [decisions](design/decisions.md) | 36 to 72 exist; the nine left out are in [decisions](design/decisions.md#what-is-not-listed) |
| Write one design note per module | [base](design/modules/core.md#not-designed) | all 19 modules have one, now grouped by layer; their gaps are rows above |
| Lay out the empty folders | [layout](design/build/layout.md#top-level) | 18 of 19 modules have a folder; `debug` arrives at step 7 |
| Add the documentation checks | [rules.py](../tools/rules.py) | they run in `make check` and the pre-commit hook, and in CI |
| Remove files that are not needed | [start here](design/start-here.md#read-in-this-order) | 16 files are gone, committed on 2026-12-28 |
| OWN-01: sign off the coding conventions | [sign-off](coding-conventions.md#sign-off) | the owner confirmed it on 2026-12-28; the sign-off table is filled in |
| OWN-02: stay on C++20 | [stack](design/research/stack.md#c20-here-c23-in-the-dotfiles-template) | the owner confirmed it on 2026-12-28; [decision 9](design/research/stack.md#decision-c20-for-now) stands |
| OWN-03: borrow nothing from the dotfiles C++ template | [build and ship](design/build/build-and-ship.md#the-engine-repository) | the owner confirmed it on 2026-12-28; build and ship says so |
| OWN-04: 4 spaces, 120 columns | [conventions](coding-conventions.md#language) | the owner confirmed it on 2026-12-28; the conventions say so; the `.clang-format` file is S0-02 |
| REP-03: put the domain model and the diagrams in the architecture page | [architecture](architecture.md) | the page shows them for built code on 2026-12-29 |
| REP-04: make the folder paths in the design match this repository | [layout](design/build/layout.md#top-level) | one answer each on 2026-12-28; `gameEngine/` is no longer a planned path |
| REP-05 and REP-06: ADRs without reasons, and which copy wins | [decisions](design/decisions.md) | the ADR files are gone on 2026-12-28; each decision is kept once, in the note that owns it |
| Merge files that cover one subject | [start here](design/start-here.md) | 324 tracked files became 210 on 2026-12-28; `check.py` passes |
| S0-01: lift the ban on code files | [rules.py](../tools/rules.py) | you asked for code on 2026-12-28; a hello world (`samples/minimal`, ahead of step 0) builds and passes its test in the three Mac presets |
| S0-02: the number types have a doctest | [build plan](design/plan/build-plan.md) | `make check` passes, with `tests/base/typesTest.cpp` |
| S1-04: the code rules are in the checks | [build plan](design/plan/build-plan.md) | `make check` passes; each rule fails on its planted fault |
| S1-05: format and static analysis run in the check | [build plan](design/plan/build-plan.md) | `make check` prints `format: clean` and `static analysis: clean` |
| S1-09: `std::format` adds about 214 KB to the web download | [build plan](design/plan/build-plan.md) | [log](design/modules/core.md#decision-logging-through-spdlog) |
| S1-10: every public header compiles alone | [build plan](design/plan/build-plan.md) | a planted header without its include failed `make check` |
| R-01: Choose the engine name: Nilas, Verglas, Firn or Blackfrost, which is also a game title | 2026-12-28 session | Done: Blackfrost ([brand](../.claude/rules/brand.md#name)) |
| RV-01: One word for one thing (member named after its type), as a rule | 2026-12-30 review | Done: `CI=1 make check` passes |
| RV-02: Mouse and keyboard only: remove gamepad, dead zone, `AxisBinding`, `LoopDesc` | 2026-12-30 review | Done: `CI=1 make check` passes |
| RV-03: Splash every game shows, in the runtime | 2026-12-30 review | Done: `CI=1 make check` passes; one image since [PR 83](https://github.com/krafterlabs/black-frost/pull/83); not watched running |
| RV-04: All raylib code in `source/adapters/raylib/` | 2026-12-30 review | Done: `CI=1 make check` passes |
| RV-05: Simpler `config.cpp`: use `INIReader` from inih | 2026-12-30 review | Done: decision 118; `CI=1 make check` |
| RV-27: Review and commit the uncommitted work | 2026-12-30 review | Done: merged in [PR 24](https://github.com/krafterlabs/black-frost/pull/24) |
| RR-01: `scene`: destroy, remove, ids that go stale, loop over any set of components | [Rime Run](design/game/rime-run.md) | Done |
| RR-02: Escape and P reach the game (was IT1-07) | [Rime Run](design/game/rime-run.md) | Done |
| RR-03: Flight: pitch, yaw, roll, boost, brake, by mouse and keys | [Rime Run](design/game/rime-run.md) | Done |
| RR-04: Chase camera behind the jet | [Rime Run](design/game/rime-run.md) | Done |
| RR-05: Terrain from a seed, water and sky, drawn as meshes | [Rime Run](design/game/rime-run.md) | Done |
| RR-06: A jet mesh made in code | [Rime Run](design/game/rime-run.md) | Done |
| RR-07: Crash on land or water, restart on R | [Rime Run](design/game/rime-run.md) | Done |
| RR-10: Flying low fills boost | [Rime Run](design/game/rime-run.md) | Done |
| R-18: Log rotation survives a failed rename | 2026-12-28 session | Done: a test blocks the rename and logging goes on |
| R-19: Time counted in integers, not `f32` | 2026-12-28 session | Done: integer time in the jet game; a test steps to the respawn time |
| RV-07: Rename the `scene` module to `world` | 2026-12-30 review | Done: module, folders and docs renamed |
| RV-19: Follow the screen by default | 2026-12-30 review | Done: `vsync = true`, `fps = 0`; not watched on a screen |
| RV-29: `AssetPack::LoadFromFile` and `LoadFromMemory` | 2026-12-30 review | Done: renamed |
| RV-22: Shorten `README.md` to about one screen | 2026-12-30 review | Done: highlights first, detail moved to `docs/` |
| RV-18: Regroup `config/engine.ini`, each key with its range and default, checked by a test | 2026-12-30 review | Done: levels in `[logLevels]`; unknown `user.ini` keys are logged; `./bfrost test` |
| OWN-20: Choose the jet game's camera: behind the jet, with a cockpit view | [Rime Run](design/game/rime-run.md) | the owner chose on 2026-12-29; the note says which |
| R-16 ([#31](https://github.com/krafterlabs/black-frost/issues/31)): The pre-commit hook builds and tests what is staged | 2026-12-28 session | `tests/tooling/test_staged.py`; [Git hooks](design/build/tooling.md#git-hooks) |
| RV-20 ([#49](https://github.com/krafterlabs/black-frost/issues/49)): This page by priority, feature and task, each open row with a done-when check | 2026-12-30 review | this page |
| RL-01: Our own `gpu` module over WebGPU | was S3-02 to S3-06 | replaced 2026-12-31 by [decision 145](design/modules/own-renderer.md#decision-our-own-renderer-on-glfw-and-opengl) |
| RL-04: Text drawing of our own | was S5-10 | replaced 2026-12-31 by [decision 145](design/modules/own-renderer.md#decision-our-own-renderer-on-glfw-and-opengl) |
| RL-06: Window and input over SDL3 | was S2-01, S2-02 | replaced 2026-12-31 by [decision 145](design/modules/own-renderer.md#decision-our-own-renderer-on-glfw-and-opengl) |
