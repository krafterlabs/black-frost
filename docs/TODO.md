---
title: "Open work"
description: "Every piece of open work by priority, then feature, then task, with its state and what done means."
updatedAt: 2027-01-02
---

# Open work

Step 0 is done; step 1 pieces are built when a feature needs them.

Next: milestone 2, the gate run, continuing at RR-11 in [Rime Run](design/game/rime-run.md).

Waiting on the owner: the [Resume here](#resume-here) items, and the go-ahead and scope for the first of the [moves into the engine](design/build/engine-and-game.md#order-of-the-moves).

The editor can change the running game and saves what it made ([editor guide](editor-guide.md)). The game build system is built for Mac: `bfrostTool` tests and packages a game ([game tooling](design/modules/game-tooling.md), RV-31). Web games cannot be built or packaged yet. CI builds and tests `games/jetFighter` on Linux.

## Resume here

State on 2027-01-02, after PR 177.

1. **Scene files in YAML** (ED-12): save, Stop, undo and parenting are merged ([#165](https://github.com/krafterlabs/black-frost/pull/165), [#177](https://github.com/krafterlabs/black-frost/pull/177)). The file is still plain text.
2. **Stage 5** (ED-06: wireframe and grid, shortcuts, command search) is not started.
3. **Stage 6** (ED-07: recent projects, templates, folder picker) is not started.
4. Only you can do: OWN-27 (renderer), OWN-28 (licence), RV-15 ([#44](https://github.com/krafterlabs/black-frost/issues/44)) questions, the splash on a Mac ([#45](https://github.com/krafterlabs/black-frost/issues/45)) and the Mac hand test (HT-01).

## macOS 0.1.0 release

The order and phases are in [#198](https://github.com/krafterlabs/black-frost/issues/198); each issue says why, how and when it is done.

| Issue | What | Priority | State |
|---|---|---|---|
| [#184](https://github.com/krafterlabs/black-frost/issues/184) | Release versions, tags and notes for the engine | P0 | Open |
| [#185](https://github.com/krafterlabs/black-frost/issues/185) | Install the editor on a Mac as one app | P0 | Open |
| [#186](https://github.com/krafterlabs/black-frost/issues/186) | Decide on Apple signing and notarisation | P0 | Waiting on the owner |
| [#187](https://github.com/krafterlabs/black-frost/issues/187) | Put the editor's menus in the macOS menu bar | P1 | Open |
| [#188](https://github.com/krafterlabs/black-frost/issues/188) | Check the fixed start, Retina text and menus on a Mac | P1 | Open |
| [#189](https://github.com/krafterlabs/black-frost/issues/189) | A game entry point the editor can call | P1 | Open |
| [#190](https://github.com/krafterlabs/black-frost/issues/190) | One shared engine library for editor builds | P1 | Open |
| [#191](https://github.com/krafterlabs/black-frost/issues/191) | Open any project from one editor app | P1 | Open |
| [#192](https://github.com/krafterlabs/black-frost/issues/192) | Build and reload game code inside the editor | P1 | Open |
| [#193](https://github.com/krafterlabs/black-frost/issues/193) | Open the editor on a Mac runner and save screenshots | P1 | Open |
| [#194](https://github.com/krafterlabs/black-frost/issues/194) | Fix the multi-second stall when the land loads | P1 | Open |
| [#196](https://github.com/krafterlabs/black-frost/issues/196) | Shared macOS and Linux workflows in krafterlabs/.github | P1 | Open |
| [#197](https://github.com/krafterlabs/black-frost/issues/197) | Decide whether to keep Linux and web builds | P1 | Waiting on the owner |
| [#200](https://github.com/krafterlabs/black-frost/issues/200) | Opening a game builds three engine configurations and a package | P1 | Open |
| [#201](https://github.com/krafterlabs/black-frost/issues/201) | Run game tests in parallel and keep the test game's build | P1 | Open |
| [#202](https://github.com/krafterlabs/black-frost/issues/202) | Large scenes are refused on save past 256 KiB | P1 | Open |
| [#195](https://github.com/krafterlabs/black-frost/issues/195) | Save scenes as YAML | P2 | Open |
| [#203](https://github.com/krafterlabs/black-frost/issues/203) | Build detailed land only around the player | P2 | Open |
| [#204](https://github.com/krafterlabs/black-frost/issues/204) | Costs that grow with the number of entities | P2 | Open |
| [#199](https://github.com/krafterlabs/black-frost/issues/199) | Log packing through the engine log | P3 | Open |

## How to use this list

- Each open row says what, why, what is needed, its priority, state and your decision where one applies.
- Rows of steps 2 to 4 that design `gpu`, Dawn or SDL3 were overtaken by [decision 145](design/modules/own-renderer.md#decision-our-own-renderer-on-glfw-and-opengl). They stay until you close them.
- Take P0 before P1, P2 and P3. A priority is the label of the row's issue, or of the issue that tracks its step or the open choices; other rows have none yet.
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
| [P1](#p1) | 13 |
| [P2](#p2) | 80 |
| [P3](#p3) | 86 |
| [No priority yet](#no-priority-yet) | 77 |
| [Issues without a task row](#issues-open-on-github-without-a-task-row-of-their-own) | 13 |
| [Done](#done) | 78 |

## P0

### P0: Editor

The [editor guide](editor-guide.md) says what works today.

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|

### P0: Your decisions

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|

## P1

### P1: Splash

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-16 ([#45](https://github.com/krafterlabs/black-frost/issues/45)) | Splash: see it on Mac and web, show it with an empty game pack in a package, and fail packaging when it is missing | every game must show the engine's name | run a packaged game with an empty pack on a Mac and look | P1 | Needs you | a look at the splash on a Mac. Built: a Mac package without the splash marker is refused (`CheckProgramWithoutTheSplashIsRefused`). Left: see it on screen with an empty game pack; web waits for RV-31 T5 | it is seen on a Mac (web once T5 exists) and shows with an empty game pack |

### P1: Games call only what app lists

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-15 ([#44](https://github.com/krafterlabs/black-frost/issues/44)) | Games call only what [app](design/modules/app.md#decision-a-game-calls-only-the-engine-calls-listed-here) lists: models, sounds, land, camera, HUD (decision 117). Built: models by name, HUD, shaders. Left: sounds, land, camera, then drop `Renderer`, `Assets` and `Camera` and split the game by job | a game that reaches into the renderer ties itself to raylib | your sound files and a way to supply flame and trees, then the three calls and the split | P1 | Needs you | sound files, and how flame and trees are supplied | a game calls only what app lists, and `GameContext` has no `Renderer`, `Assets` or `Camera` |

### P1: Editor

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| ED-12 | Scene files in YAML | the owner prefers YAML for scenes | move `scenes/main.scene` to YAML with yaml-cpp | P1 | Needs you | whether C++ exceptions are allowed inside the yaml-cpp adapter | a saved scene is YAML and opens with the same entities |
| HT-01 ([#172](https://github.com/krafterlabs/black-frost/issues/172)) | Hand test on a Mac: editor, packaged game, splash, sound, cockpit view, each game mode | tests and Linux virtual displays cannot judge look, sound or feel | your Mac | P1 | Needs you | your Mac | you have tried each and new faults are rows here |

### P1: Engine features the game needs

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| GM-101 ([#101](https://github.com/krafterlabs/black-frost/issues/101)) | A Dist build still holds its shaders as readable text; function names are already stripped | shipped shaders should not be readable | your choice, then the packaging change and a check | P1 | Needs you | your choice, then the packaging change and a check | a Mac Dist package holds no readable shader source |
| GM-131 ([#131](https://github.com/krafterlabs/black-frost/issues/131)) | Skip meshes the camera cannot see | drawing unseen meshes costs frame time | mesh bounds and a view test | P1 | Open | none | a mesh behind the camera is not drawn |
| GM-89 ([#89](https://github.com/krafterlabs/black-frost/issues/89)) | A game saves and loads small data | scores and settings are lost on quit | a save call for games | P1 | Open | none | a best score survives a restart |

### P1: Build, checks and CI

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| R-20 ([#175](https://github.com/krafterlabs/black-frost/issues/175)) | The web `clang-tidy` pass of `make check` was reported failing (it analyses the files under `src/web/`) | `make check` cannot be green if the web lint fails | run it where Emscripten is installed and fix what it prints | P1 | Open: confirmed on 2027-01-02 in the dev image: builds and tests pass, then `clang-tidy` fails on Emscripten libc++ headers (first in `web/pacing.cpp`) | none | `make check` prints `static analysis, web: clean` |

### P1: Rime Run milestone 2: gate run

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-11 ([#60](https://github.com/krafterlabs/black-frost/issues/60)) | Best time kept, and flown again as a ghost (from [Rime Run](design/game/rime-run.md)) | a lost best time gives no reason to fly again | the save call (GM-89) | P1 | Blocked: a game has no call to keep data across restarts; the ghost lasts until the game closes | none | it survives a restart |

### P1: Rime Run milestone 4: look

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-18 ([#67](https://github.com/krafterlabs/black-frost/issues/67)) | Trees and landmarks (from [Rime Run](design/game/rime-run.md)) | the land needs things to steer by | measure frame rate on a Mac | P1 | Built: trees and landmarks, solid; frame rate not measured on a Mac | none | 60 frames a second on this Mac |

### P1: Your decisions

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| OWN-27 ([#174](https://github.com/krafterlabs/black-frost/issues/174)) | Choose the renderer for bloom and shadows: build them on raylib now, or after our own renderer ([#87](https://github.com/krafterlabs/black-frost/issues/87), [#92](https://github.com/krafterlabs/black-frost/issues/92), [#103](https://github.com/krafterlabs/black-frost/issues/103)) (from [own renderer](design/modules/own-renderer.md)) | bloom and shadows built twice is wasted work | your choice | P1 | Needs you | before bloom or shadows | the choice is a decision in the owning note |
| OWN-28 ([#173](https://github.com/krafterlabs/black-frost/issues/173)) | Choose the repository licence: it is public and has no licence file | a public repository without a licence grants no rights and invites doubt | your choice | P1 | Needs you | your choice | a `LICENSE` file, or a note that all rights are reserved |

## P2

### P2: Editor

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| ED-06 ([#170](https://github.com/krafterlabs/black-frost/issues/170)) | Editor stage 5: wireframe and grid, keyboard shortcuts, command search | these controls are dimmed or missing | build them | P2 | Open: not started | none | each works and is no longer dimmed |
| ED-07 ([#171](https://github.com/krafterlabs/black-frost/issues/171)) | Editor stage 6: Projects screen extras (recent projects, templates, folder picker) | only projects in `games/` can be opened | build them | P2 | Open: not started | none | each works from `./bfrost hub` |

### P2: Games and their tooling

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-31 ([#57](https://github.com/krafterlabs/black-frost/issues/57)) | Build and ship a game with the engine's own tool, `bfrostTool`, with no hand-written build file: tasks in [game tooling](design/modules/game-tooling.md#tasks) (decision 124) | a game should need no hand-written build file, and web play needs a package | task T5, web packaging | P2 | Open: T1 to T4 and T6 built for Mac; T5, web packaging, is excluded from the present editor work; CI runs the jet game's debug tests on Linux | none | T5 builds a folder that plays in a browser, and `make check` passes |

### P2: Own renderer

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| OGL-01 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Step 1: back-end switch, GLFW window, input, context, clear (from [own renderer](design/modules/own-renderer.md#steps)) | our own window is the base of our own renderer | the back-end switch and a GLFW window | P2 | Needs you | WebGL 2 as the web minimum, and OWN-27 | an empty window in the sky colour; its tests pass |
| OGL-07 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Step 2: `Device`, buffers, vertex array, shader (from [own renderer](design/modules/own-renderer.md#steps)) | all drawing goes through one small device | the `Device` interface and a fake for tests | P2 | Blocked: OGL-01 | none | one rectangle draws; fake device tests pass |
| OGL-02 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Step 3: textures, 2D batch, images, `DrawTriangles` (from [own renderer](design/modules/own-renderer.md#steps)) | the splash and editor draw in 2D | textures, a batch and `DrawTriangles` | P2 | Blocked: OGL-07 | none | the splash and debug window draw |
| OGL-03 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Fonts and text (from [own renderer](design/modules/own-renderer.md#steps)) | menus and HUD need text | a font atlas and text drawing | P2 | Blocked: OGL-02 | none | the menu and HUD draw |
| OGL-08 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Step 5: framebuffer for the editor's viewport (from [own renderer](design/modules/own-renderer.md#steps)) | the editor shows the game in a panel | an offscreen framebuffer | P2 | Blocked: OGL-03 | none | the viewport shows the game's flat drawing |
| OGL-04 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Step 6: meshes, boxes, camera, depth (from [own renderer](design/modules/own-renderer.md#steps)) | the game is 3D | meshes, camera and depth | P2 | Blocked: OGL-08 | none | the jet and land draw in plain colours |
| OGL-05 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Game shaders and background (from [own renderer](design/modules/own-renderer.md#steps)) | the game's look is its own shaders | shader loading and the background pass | P2 | Blocked: OGL-04 | none | the full look draws |
| OGL-06 ([#178](https://github.com/krafterlabs/black-frost/issues/178)) | Web and Retina parity, then make `openGl` the default (from [own renderer](design/modules/own-renderer.md#steps)) | raylib can only go when the new path matches it | compare both back ends on Mac and web | P2 | Blocked: OGL-05 | none | you play both back ends and say yes; raylib's window and renderer are deleted |

### P2: Rendering

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| R-17 ([#32](https://github.com/krafterlabs/black-frost/issues/32)) | One virtual draw call per object (`DrawBox`, `DrawMesh` from `Application::Frame`) breaks PERF-02 | a virtual call per object breaks the frame rule PERF-02 | one call that takes the whole list | P2 | Open: approved 2026-12-30, not built | approved 2026-12-30 | `Application::Frame` makes no virtual call per object |
| RV-08 ([#37](https://github.com/krafterlabs/black-frost/issues/37)) | Split `Renderer` (3D world, 2D text and boxes); make `Camera` and `Look` easy to understand (`Look` is a game's own shaders) | one class does 3D and 2D, which is two reasons to change | separate classes and clearer camera and shader types | P2 | Open: approved 2026-12-30; only the `Look` to `GameShaders` rename is built | approved 2026-12-30 | 3D drawing and 2D drawing are separate classes, and `make check` passes |

### P2: Engine features the game needs

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| GM-103 ([#103](https://github.com/krafterlabs/black-frost/issues/103)) | PBR materials, shadows and post-processing | the jet game should look far better | the renderer choice, then materials, shadows and bloom | P2 | Blocked: OWN-27 | none | a mesh with material textures is lit with shadows and bloom within the frame budget |
| GM-79 ([#79](https://github.com/krafterlabs/black-frost/issues/79)) | Frames may run uncapped on a hidden window | a hidden window may burn the processor | reproduce on a Mac, then cap or wait | P2 | Needs you | not verified | a hidden window does not run uncapped |
| GM-86 ([#86](https://github.com/krafterlabs/black-frost/issues/86)) | Textured models and materials; only a flat base colour is read today | flat colours lose detail | texture reading and drawing | P2 | Open | none | a textured model draws on a Mac |
| GM-87 ([#87](https://github.com/krafterlabs/black-frost/issues/87)) | 3D lighting and shadows in the engine | scenes look flat without shadows | the renderer choice, then lights and shadows | P2 | Blocked: OWN-27 | none | a sun casts shadows and frame time is measured |
| GM-90 ([#90](https://github.com/krafterlabs/black-frost/issues/90)) | Particle effects, simulation included | smoke and fire are hand-made meshes | a particle call | P2 | Open | none | the jet game shows a particle explosion |
| GM-91 ([#91](https://github.com/krafterlabs/black-frost/issues/91)) | Give games the mouse position | menus cannot be clicked | an input call | P2 | Open | none | a menu item is chosen by clicking |
| GM-92 ([#92](https://github.com/krafterlabs/black-frost/issues/92)) | Post-processing: bloom and full-screen grading | no glow or grading | full-screen passes | P2 | Blocked: OWN-27 | none | the jet game turns both on |
| GM-96 ([#96](https://github.com/krafterlabs/black-frost/issues/96)) | Let a game quit | the menu cannot close the game | a quit call | P2 | Open | none | a menu item closes the game |
| GM-97 ([#97](https://github.com/krafterlabs/black-frost/issues/97)) | Measure and align HUD text | games centre text by guessing | measure and align calls | P2 | Open | none | the menus are centred by the engine |
| GM-98 ([#98](https://github.com/krafterlabs/black-frost/issues/98)) | World position to screen position | markers cannot follow things on screen | a projection call | P2 | Open | none | the gate marker sits on the gate |
| GM-120 ([#120](https://github.com/krafterlabs/black-frost/issues/120)) | See-through and glowing mesh materials | canopies and lamps look dull | opacity and glow per material | P2 | Open | none | a canopy is clear and a lamp glows |
| GM-132 ([#132](https://github.com/krafterlabs/black-frost/issues/132)) | Swap far meshes for simpler ones | each game writes its own far-mesh switch | a shape with two meshes | P2 | Open | none | the game's own switching code is removed |
| GM-134 ([#134](https://github.com/krafterlabs/black-frost/issues/134)) | Draw many copies of a mesh in one call | copies are baked into one mesh | instanced drawing | P2 | Open | none | memory and frame time measured before and after |
| GM-136 ([#136](https://github.com/krafterlabs/black-frost/issues/136)) | Free meshes while the game runs | a second map cannot load | a remove call, then streaming | P2 | Open | none | only nearby tiles stay loaded, without stutter |

### P2: Audio

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-14 ([#43](https://github.com/krafterlabs/black-frost/issues/43)) | Proper audio settings, and no audio of our own where the library has it | volume is the only audio setting | your list of settings | P2 | Needs you | which settings | you name the settings, and each is a tested key in `engine.ini` |
| RV-10 ([#39](https://github.com/krafterlabs/black-frost/issues/39)) | Sound made from numbers (`Wave` in audio) or from files | two ways to make sound is one too many | your choice | P2 | Needs you | your choice | you choose, and the game's two sounds come from the chosen source only |

### P2: Engine code

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| R-10 ([#28](https://github.com/krafterlabs/black-frost/issues/28)) | Logging allocates memory, against the design; decide whether to keep spdlog | logging allocates, against the design | your choice to keep spdlog or not | P2 | Needs you | your choice to keep spdlog or not | you choose, and logging allocates nothing or the design says it may |
| RV-25 ([#54](https://github.com/krafterlabs/black-frost/issues/54)) | Add edge checks to tests, one module at a time: empty, limit, unknown id, broken input | edges are where faults hide | tests module by module | P2 | Open | none | each module's tests cover empty, limit, unknown id and broken input |

### P2: Build, checks and CI

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| R-15 ([#30](https://github.com/krafterlabs/black-frost/issues/30)) | Tool versions (Emscripten, `clang-format` and the Homebrew tools) are not pinned | different tool versions give different results | your LLVM version, then one stated pin | P2 | Needs you | which LLVM version (Linux uses 20, the Mac a newer one); the other tools are warned about, SPIRV-Cross cannot report its version | `clang-format` and `clang-tidy` have one stated version, and setup and check warn about another |

### P2: Documents

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-21 ([#50](https://github.com/krafterlabs/black-frost/issues/50)) | Check every doc page: frontmatter, date, what is built and what is not | stale docs mislead agents and people | read each page against the code at every milestone | P2 | Open | none | every doc page has front matter and a true date, and says what is not built |

### P2: Rime Run milestone 1: fly

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-08 ([#58](https://github.com/krafterlabs/black-frost/issues/58)) | Speed, boost and height on screen (from [Rime Run](design/game/rime-run.md)) | the player must read the flight state | look at it on a Mac and in a browser | P2 | Built; seen on Linux with a virtual display, not watched on Mac or in a browser | none | seen on Mac and in a browser |

### P2: Rime Run milestone 3: sortie

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-15 ([#64](https://github.com/krafterlabs/black-frost/issues/64)) | Health, ammunition, markers and messages on screen (from [Rime Run](design/game/rime-run.md)) | the sortie is unreadable without them | play it by hand | P2 | Built; seen in scripted play on Linux, not played by hand | none | seen in play |
| RR-16 ([#65](https://github.com/krafterlabs/black-frost/issues/65)) | Explosions and trails (from [Rime Run](design/game/rime-run.md)) | hits need to be seen | play it by hand | P2 | Built with the game's own particle meshes; seen on Linux with a virtual display; see-through particles need the engine ([#90](https://github.com/krafterlabs/black-frost/issues/90)) | none | seen in play |

### P2: Rime Run milestone 4: look

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-17 ([#66](https://github.com/krafterlabs/black-frost/issues/66)) | Low-sun colours, haze and a low-resolution picture (from [Rime Run](design/game/rime-run.md)) | it sets the game's mood | a render target (GM-92) for the low-resolution picture | P2 | Open: colour grade built in the game's shaders; the low-resolution picture needs a render target in the engine | none | you accept the screenshot |
| RR-19 ([#68](https://github.com/krafterlabs/black-frost/issues/68)) | Second and third map (from [Rime Run](design/game/rime-run.md)) | one map gets dull | a way to free meshes (GM-136) | P2 | Blocked: a game cannot remove meshes, so another map cannot load from the menu | none | each is picked from the menu |

### P2: Rime Run milestone 5: finish

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-20 ([#69](https://github.com/krafterlabs/black-frost/issues/69)) | `audio`: weapons and warnings, made in code (the engine and crash sounds are built) (from [Rime Run](design/game/rime-run.md)) | combat without sound is hard to read | listen on a Mac; web after RV-31 T5 | P2 | Built; not heard by ear; a web game cannot be built yet | none | heard on both targets after the first key press |
| RR-22 ([#71](https://github.com/krafterlabs/black-frost/issues/71)) | Cockpit view (from [Rime Run](design/game/rime-run.md)) | you asked for a cockpit view | play a run from it | P2 | Built; tests; not played through by hand | none | played through from the cockpit |

### P2: Your decisions

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| OWN-05 | Confirm or change the Proposed decisions, 36 to 72 (from [decisions](design/decisions.md)) | Proposed decisions may be undone later at a higher cost | your yes or no on each | P2 | Needs you | each before its step | no record there says Proposed |
| OWN-06 | Review the module notes, the plan, the build notes and the layout (from [start here](design/start-here.md)) | unreviewed design may be built wrong | your review | P2 | Needs you | each before its step | start here names no note that waits for review |
| OWN-07 | Confirm or change the ten contradiction fixes left (from [fixes](design/decisions.md#fixes-not-yet-confirmed)) | two notes disagreed and one side was picked for you | your yes or no on each | P2 | Needs you | steps 1 to 7; the Low tier colour, step 10 | the section is empty, and each choice is in its note |
| OWN-08 | Confirm the four choices taken on your behalf (from [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27)) | choices were made while you were away | your yes or no on each | P2 | Needs you | steps 2 to 5 | each row says confirmed or changed |
| OWN-09 | Review the `platform` interface and the Dawn, SDL3 and shader tool pins (from [platform](design/modules/platform.md#interface), [stack](design/research/stack.md#pinned-versions)) | the platform design and pins were never reviewed (the window part is replaced by decision 145) | your review, or close it as replaced | P2 | Needs you | step 2 | the "Not yet reviewed" notes are gone |
| OWN-10 | Review the `gpu` interface (from [gpu](design/modules/gpu.md#interface)) | the `gpu` design was never reviewed (replaced by decision 145) | your review, or close it as replaced | P2 | Needs you | step 3 | the "Not yet reviewed" note is gone |
| OWN-11 | Confirm the shader compiler plan: glslang pinned, Slang trial, DXC fallback (from [defaults](design/decisions.md#defaults-for-open-technical-choices)) | the shader tool plan affects every shader | your yes or no | P2 | Needs you | step 3 | the row says confirmed |
| OWN-12 | Choose the art style for the jet game: realistic (PBR) or painted (from [defaults](design/decisions.md#defaults-for-open-technical-choices)) | art made in the wrong style is thrown away | your choice | P2 | Needs you | iteration 3 | the row says confirmed |
| OWN-13 | Review the renderer data types and `PixelsPerMetre` = 100 (from [renderer types](design/modules/renderer.md#the-data-types)) | changing data types later touches every draw | your review | P2 | Needs you | step 4 | the "Not yet reviewed" note is gone |
| OWN-14 | Say whether game one drops the overlay, Basis textures and meshoptimizer until a measurement asks (from [decisions](design/decisions.md#choices-you-still-have-to-make), [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27)) | three features may be built before they are needed | your answer | P2 | Needs you | step 5 | the question is gone from open choices, and the build plan matches |
| OWN-15 | Choose single player or multiplayer (from [open choices](design/decisions.md#choices-you-still-have-to-make)) | multiplayer changes how the world is stored | your choice | P2 | Needs you | step 6 | the choice is in open choices; multiplayer would change `scene` |
| OWN-16 | Review the `World` interface (from [World](design/modules/world.md#the-world)) | `World` is already built and grows on this interface | your review | P2 | Needs you | step 6 | the "Not yet reviewed" note is gone |
| OWN-17 | Review `GameContext` (from [GameContext](design/modules/app.md#gamecontext)) | every game depends on `GameContext` | your review | P2 | Needs you | step 7 | the note says confirmed |
| OWN-18 | Choose the languages the game ships in (from [open choices](design/decisions.md#choices-you-still-have-to-make)) | text layout and fonts depend on it | your choice | P2 | Needs you | step 7 | the choice is in open choices |
| OWN-19 | Confirm game UI made of sprites and text, without RmlUi (from [defaults](design/decisions.md#defaults-for-open-technical-choices), [game UI](design/modules/app.md#game-ui)) | it decides whether a UI library is added | your yes or no | P2 | Needs you | step 7 | the row says confirmed |
| OWN-21 | Confirm Box2D (from [defaults](design/decisions.md#defaults-for-open-technical-choices)) | it decides a library | your yes or no | P2 | Needs you | step 8 | decision 69 says Accepted or is superseded |
| OWN-22 | Confirm Tiled as the only tile format (from [tiles](design/modules/world.md#camera-tiles-and-sprite-animation)) | it decides the map importer | your yes or no | P2 | Needs you | step 8 | the note says confirmed |
| OWN-23 | Name the weakest phone, and confirm the tiers, budgets and targets (from [defaults](design/decisions.md#defaults-for-open-technical-choices)) | budgets mean nothing without a device | the phone's name and your numbers | P2 | Needs you | step 10 | the four rows say confirmed or hold new numbers |
| OWN-24 | Confirm that shadows and post effects wait until after step 10 (from [defaults](design/decisions.md#defaults-for-open-technical-choices)) | it orders the graphics work | your yes or no | P2 | Needs you | after step 10 | the row says confirmed |
| OWN-25 | Choose what analytics and crash reports may be sent (from [open choices](design/decisions.md#choices-you-still-have-to-make)) | nothing may be sent without a choice | your choice | P2 | Needs you | before a public release | the choice is in open choices; nothing is sent until then |
| OWN-26 | Say how many hours a week you have (from [open choices](design/decisions.md#choices-you-still-have-to-make)) | the plan has no dates without it | your hours | P2 | Needs you | any time | the build plan has dates, or says it has none on purpose |

### P2: Step 6: entities and scenes

Tracked in [#9](https://github.com/krafterlabs/black-frost/issues/9).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S6-01 | Build `reflect`, and design its description macro (from [build plan](design/plan/build-plan.md#steps-2-to-11), [reflect](design/modules/core.md#not-designed-3)) | the editor and scene files need to list component fields | `reflect` and its macro | P2 | Open | none | a test lists the expected component names |
| S6-02 | Try how yyjson handles type errors, then pin it (from [library choices](design/research/stack.md#decision-libraries-chosen-and-rejected)) | scene files need a parser that fails safely | try it, then your yes to add it | P2 | Open | none | a wrong type returns an error on Mac and web |
| S6-03 | Design how a component name in a file reaches `Add<T>` (from [scene](design/modules/world.md#not-designed), [reflect](design/modules/core.md#not-designed-3)) | a file names components as text | a design without RTTI | P2 | Open | none | the scene note shows it, without RTTI |
| S6-04 | List the built-in components and their fields (from [scene](design/modules/world.md#not-designed)) | files and the editor need a fixed list | the table | P2 | Open | none | the table is in the scene note |
| S6-05 | Design the parent transform pass (from [scene](design/modules/world.md#not-designed)) | children must follow parents | the pass and `parent` on entities (ED-05) | P2 | Open | none | a child follows its parent in a test |
| S6-06 | Build `scene` and scene files (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | levels must be data, not code | the format choice (OWN-29) and the scene module | P2 | Open | none | save and load give the same bytes, and a version 0 file upgrades |

### P2: Step 10: package and measure

Tracked in [#13](https://github.com/krafterlabs/black-frost/issues/13).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S10-01 | Build a packaging step for web and Mac (from [build plan](design/plan/build-plan.md#steps-2-to-11), [packaging](design/build/build-and-ship.md#packaging)) | web players need a package | web packaging and size budgets | P2 | Open: Mac built (RV-31); web and size budgets not built | none | the web zip passes its budgets on the phone, and the Mac app passes size and allocation budgets |
| S10-02 | Refuse a package that lacks the splash marker or version stamp (from [splash](design/modules/app.md#it-cannot-be-removed), [version stamp](design/modules/app.md#version-stamp)) | a package without the marker or stamp is not ours | the web check | P2 | Open: done for Mac (RV-31): `tests/tooling/package/checkTest.cpp`; web not built | none | a package without either one fails |
| S10-03 | Scan packages for keys in file contents and for unlisted files (key and `.env` file names and home paths are checked for Mac) (from [data leaks](design/build/safety-and-testing.md#data-leaks)) | a key in a package cannot be recalled | scan file contents | P2 | Open | none | a planted one of each fails |
| S10-04 | Keep symbols, and write the licence list (from [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue)) | crash reports need symbols and licences need listing | store both at packaging | P2 | Open | none | both are stored with each package |
| S10-05 | Add app icons for each target (from [app icons](design/modules/app.md#app-icons)) | a game should be told apart by its icon | per-game icons; the Blackfrost icon is copied today | P2 | Open | none | a game without its own icon gets the Blackfrost one |
| S10-06 | Build a `bench` target with its scenes and baselines (from [regressions](design/build/performance.md#how-regressions-are-caught)) | speed regressions go unseen | the target and scenes | P2 | Open | none | a rise in counts fails |
| S10-07 | Measure run-to-run noise before trusting the 10% gate (from [regressions](design/build/performance.md#how-regressions-are-caught)) | a noisy gate fails good changes | measure the noise | P2 | Open | none | the gate is above the measured noise |
| S10-08 | Export a 120-frame trace (from [profiling](design/modules/core.md#profiling)) | slow frames need a timeline | the export | P2 | Open | none | it opens in Perfetto from Mac and web |
| S10-09 | Measure memory on the phone and correct the split (from [memory](design/build/performance.md#memory)) | the memory split is a guess | measure on the phone | P2 | Open | none | the table holds measured numbers |
| S10-10 | Play for 10 minutes on the phone, watching heat (from [regressions](design/build/performance.md#how-regressions-are-caught), [risks](architecture.md#risks)) | phones slow down when hot | a 10-minute run | P2 | Open | none | it stays at 60 frames a second, or the budget changes |
| S10-11 | Make a game template, and time a first game (from [goals](design/plan/goals-and-graphics.md#the-six-goals)) | a first game should be quick | time it; `bfrostTool new` exists | P2 | Open | none | an empty folder becomes a running sample in under 10 minutes |
| S10-12 | Load and unload a level 50 times (from [leaks](design/build/safety-and-testing.md#memory-leaks)) | leaks show over many loads | a loop test | P2 | Open | none | every counter equals its first value |
| S10-13 | Check the other proposed goals: 90% of memory named, a changed file running in 10 s (from [goals](design/plan/goals-and-graphics.md#the-six-goals)) | goals unmeasured are only wishes | measure each | P2 | Open | none | each is measured, and the target is kept or changed |

## P3

### P3: Engine features the game needs

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| GM-102 ([#102](https://github.com/krafterlabs/black-frost/issues/102)) | Debug overlay over the running game | frame rate was wanted while playing | your answer: close it, or an in-game overlay | P3 | Needs you | close it, or keep an in-game overlay | you choose |
| GM-80 ([#80](https://github.com/krafterlabs/black-frost/issues/80)) | Web: splash sound can play late and the wordmark can shimmer | the first screen looks broken on web | test after web packaging exists | P3 | Blocked: RV-31 | none | both are right in a browser |
| GM-88 ([#88](https://github.com/krafterlabs/black-frost/issues/88)) | Animated glTF models; `.glb` is cooked without animation | moving parts need animation | glTF animation loading | P3 | Open | none | an animated model plays |
| GM-93 ([#93](https://github.com/krafterlabs/black-frost/issues/93)) | Reflections on water | water only mirrors the sky | a reflection pass | P3 | Blocked: OWN-27 | none | land and jets reflect |
| GM-94 ([#94](https://github.com/krafterlabs/black-frost/issues/94)) | Clouds the jet can fly through | clouds are painted on the sky | volume drawing | P3 | Open | none | the jet flies through one |
| GM-133 ([#133](https://github.com/krafterlabs/black-frost/issues/133)) | No normals stored for flat-shaded meshes | normals cost graphics memory | compute them in the shader and measure | P3 | Open | none | pictures match and memory is written down |
| GM-135 ([#135](https://github.com/krafterlabs/black-frost/issues/135)) | Far trees as flat pictures | more trees cost too many triangles | textured models first, then billboards | P3 | Blocked: #86 | none | you accept the switch distance |
| GM-138 ([#138](https://github.com/krafterlabs/black-frost/issues/138)) | Fewer triangles in shrubs, birches and pines | plants are most of the triangles | new exports that you accept | P3 | Needs you | compare pictures | you accept and counts are measured |

### P3: Engine code

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-06 ([#35](https://github.com/krafterlabs/black-frost/issues/35)) | Classes instead of free functions (`Settings`, `Runtime`) | free functions were asked to be classes | turn `Settings` and `Runtime` into classes | P3 | Open: approved 2026-12-30, not built | approved 2026-12-30 | `Settings` and `Runtime` are classes, interfaces only where there are two implementations (ENG-02), and `make check` passes |
| RV-12 ([#41](https://github.com/krafterlabs/black-frost/issues/41)) | Decide whether the `Services` struct is needed | the struct may be needless | your decision | P3 | Needs you | your decision | you decide, and `Services` is kept with its reason or removed |
| RV-13 ([#42](https://github.com/krafterlabs/black-frost/issues/42)) | Rename "engine settings" to "settings" | "engine settings" and "settings" mean the same | rename files and names | P3 | Open | none | no file, name or doc says "engine settings" |
| RV-30 ([#56](https://github.com/krafterlabs/black-frost/issues/56)) | Format C++ compactly (decision 122) | the layout asked for is not applied | change `.clang-format` and reformat | P3 | Open: approved, not built | approved 2026-12-30 | all C++ is in decision 122's style, and `make check` passes |
| R-21 ([#179](https://github.com/krafterlabs/black-frost/issues/179)) | Two jet game timers count time in floats | float time drifts over a long game | count them in ticks, with a test | P3 | Open | none | both timers count in ticks and `make test` passes |

### P3: Build, checks and CI

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| R-06 ([#27](https://github.com/krafterlabs/black-frost/issues/27)) | The [workflow](../.github/workflows/checks.yml) builds and tests on Linux and Mac; Windows has no job | a Windows break is not seen by CI | a Windows job in the workflow | P3 | Open: Mac job added on 2027-01-02; no Windows job | none | the workflow has a Windows job that passes |
| R-04 ([#26](https://github.com/krafterlabs/black-frost/issues/26)) | Windows: `clang-cl` flags need fixing (`-Wall` means every warning); no MSVC settings yet | a Windows build would use the wrong warnings | a Windows machine or CI job | P3 | Blocked: needs a Windows machine or CI | none | a `clang-cl` build with MSVC settings passes, and a planted warning fails it |
| R-14 ([#29](https://github.com/krafterlabs/black-frost/issues/29)) | CMake files have no formatter | CMake layout drifts without a check | your yes for a formatter tool, then wire it into `make check` | P3 | Open | none | `make check` fails on an unformatted CMake file |
| RV-17 ([#46](https://github.com/krafterlabs/black-frost/issues/46)) | `tools/` as folders by job, classes where there is state, shell scripts in Python, and a table of folder and command in tooling | `tools/` is one flat folder with shell scripts left | move into folders and rewrite the scripts | P3 | Open | none | `tools/` is folders by job with no shell script, and tooling has the folder and command table |
| REP-01 ([#72](https://github.com/krafterlabs/black-frost/issues/72)) | Add a private Git remote, so that CI can run (from [build and ship](design/build/build-and-ship.md), [workflow](../.github/workflows/checks.yml)) | the repository is public although a private remote was asked for | you change the visibility, or say public is meant | P3 | Needs you | the remote exists and CI runs, but the repository is public | the repository is private |
| REP-02 ([#73](https://github.com/krafterlabs/black-frost/issues/73)) | Move this list to issues once the remote exists (from [doc rules](../.claude/rules/documentation.md)) | this page and the issues drift apart | an issue for each open row | P3 | Open: the rows of steps 2 to 11 share one issue for each step, and many rows have none | none | each open row has an issue, and this page links to them |
| REP-07 ([#74](https://github.com/krafterlabs/black-frost/issues/74)) | Pin glslang on this Mac (from [build and ship](design/build/build-and-ship.md)) | an unpinned glslang can change shader output | `brew pin glslang` on your Mac | P3 | Open | none | `brew list --pinned` prints it |

### P3: Step 2: platform and the web page

Tracked in [#5](https://github.com/krafterlabs/black-frost/issues/5).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S2-01 | Build `platform` with `sdl`, `web` and `headless` (from [build plan](design/plan/build-plan.md#steps-2-to-11), [platform tests](design/modules/platform.md#how-you-know-it-works)) | a game must run on another window back end and in tests | replaced in part by OGL-01; say close or keep | P3 | Open | replaced in part by OGL-01; say close or keep | a headless program runs 60 frames and exits, and `platform_window_test` opens on Mac and in a browser |
| S2-02 | Prove that SDL3 builds from source for the web (from [stack](design/research/stack.md#not-verified)) | the design's web window depended on SDL3 | replaced by decision 145; close if you agree | P3 | Open | replaced by decision 145; close if you agree | the window test runs in a browser with the pinned SDL3 |
| S2-03 | Serve web builds locally (from [build system](design/build/build-system.md), [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27)) | web builds must be served with isolation headers to be tried | a local server command | P3 | Open | none | the page opens with the two isolation headers |
| S2-04 | Test bad paths and interrupted writes (from [platform tests](design/modules/platform.md#how-you-know-it-works), [safe write](design/modules/services.md#safe-write)) | a bad path or a cut write can destroy a save | the tests, with GM-89's save call | P3 | Open | none | `../x` and `/x` fail, and a loadable save remains after each step |

### P3: Step 3: GPU and shaders

Tracked in [#6](https://github.com/krafterlabs/black-frost/issues/6).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S3-01 | Build the `formats` data views and `ImageData` (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | loaders and the renderer must share data types | the `formats` views | P3 | Open | none | `gpu` and `renderer` tests use them |
| S3-02 | Build `gpu` with `webgpu` and `null`, and settle its headers (from [build plan](design/plan/build-plan.md#steps-2-to-11), [gpu](design/modules/gpu.md#not-designed)) | the design's graphics boundary was `gpu` over WebGPU | replaced by decision 145; close if you agree | P3 | Open | replaced by decision 145; close if you agree | a cleared pixel reads back on Mac and web, and `null` records the same calls |
| S3-03 | Prove the Dawn pin on the Mac (from [stack](design/research/stack.md#not-verified)) | the design pinned Dawn | replaced by decision 145; close if you agree | P3 | Open | replaced by decision 145; close if you agree | the clear test builds and runs with `v20261105.214757` |
| S3-05 | Prove that the web port link option reaches the program (from [stack](design/research/stack.md#not-verified)) | the design used an Emscripten WebGPU port | replaced by decision 145; close if you agree | P3 | Open | replaced by decision 145; close if you agree | a web program links with no option of its own |
| S3-06 | Make `fetch` build the `emdawnwebgpu` port (from [game setup](design/build/build-and-ship.md#how-a-game-uses-the-engine)) | the design fetched that port for offline builds | replaced by decision 145; close if you agree | P3 | Open | replaced by decision 145; close if you agree | a web build works offline after `fetch` |
| S3-07 | Add the `host-tools` preset and the binding rule for HLSL `space` (glslang and SPIRV-Cross already compile the shaders) (from [conventions](coding-conventions.md#not-decided-yet), [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks)) | shader resource binding has no written rule | a `host-tools` preset and one rule | P3 | Open | none | the rule is in the conventions |
| S3-08 | Trial Slang, then DXC with Tint if it fails (from [defaults](design/decisions.md#defaults-for-open-technical-choices)) | Slang was to be tried as the shader compiler | a trial, if WebGPU returns | P3 | Open | none | the trial shader works on both targets, and the result is in decision 61 or a new one |
| S3-09 | Build a tiny project outside the repository (from [build plan](design/plan/build-plan.md#steps-2-to-11), [game setup](design/build/build-and-ship.md#how-a-game-uses-the-engine)) | proves a game can build outside this repository | mostly met by `bfrostTool new` and `package`; check on web and close | P3 | Open | none | it configures, builds and runs on both targets |

### P3: Step 4: meshes

Tracked in [#7](https://github.com/krafterlabs/black-frost/issues/7).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S4-01 | Agree the missing renderer types: `RenderFeature`, `Settings`, `PassList`, `PathContext`, `PathInput` (from [renderer](design/modules/renderer.md#not-designed)) | features need agreed signatures before code | agree them with you | P3 | Open | none | signatures are in the note, and you agreed them |
| S4-02 | Draw meshes with one sun light, targets and readback (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | lit meshes are the base of the jet's look | a sun light in the renderer (after OWN-27) | P3 | Open | none | a lit mesh passes the image check |
| S4-03 | Build the image tests (from [build plan](design/plan/build-plan.md#steps-2-to-11), [tests](design/build/safety-and-testing.md#tests)) | a picture change goes unseen without them | image tests for each back end | P3 | Open | none | a changed picture fails, within a stated tolerance per back end |
| S4-04 | Measure the cost of rebuilding `RenderFrame` (from [unknowns](design/research/research.md#still-unknown)) | the design rebuilds the frame each time | a measurement | P3 | Open | none | the time is in the note, against 0.8 ms |
| S4-05 | Build the `null` renderer and the contract tests (from [renderer](design/modules/renderer.md#not-designed), [tests](design/build/safety-and-testing.md#tests)) | tests need a renderer without a window | a `null` renderer and shared tests | P3 | Open | none | both renderers pass the same tests |

### P3: Step 5: assets and text

Tracked in [#8](https://github.com/krafterlabs/black-frost/issues/8).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S5-01 | Design `reflect`, `scene` and `assets` signatures together (from [build plan](design/plan/build-plan.md#steps-2-to-11), [reflect](design/modules/core.md#not-designed-3), [assets](design/modules/assets.md#not-designed), [scene](design/modules/world.md#not-designed)) | saving, assets and type descriptions depend on each other | agree three signatures together | P3 | Open | none | the three notes have signatures you agreed |
| S5-02 | Design the background file read, the background job queue and job cancelling (from [build plan](design/plan/build-plan.md#steps-2-to-11), [jobs](design/modules/core.md#not-designed-2)) | loading must not stop the frame | a job queue design | P3 | Open | none | signatures are in the jobs note |
| S5-03 | Decide which step adds real worker threads (from [jobs](design/modules/core.md#not-designed-2)) | threads added late invite data races | pick the step and add a canary | P3 | Open | none | the build plan names the step, with a data-race canary and a stress test; the build without threads keeps working |
| S5-04 | Build the pack reader and writer, and settle the manifest and reader signatures (from [build plan](design/plan/build-plan.md#steps-2-to-11), [formats](design/modules/formats.md#not-designed)) | packs need settled readers and error paths | the manifest and reader signatures; a simpler pack is built | P3 | Open | none | broken pack files return errors |
| S5-05 | Pin the libraries this step uses, with licences (from [library choices](design/research/stack.md#decision-libraries-chosen-and-rejected)) | each library needs a licence and a pin | pin and try each | P3 | Open | none | zstd, xxHash, Monocypher and stb are pinned in `vendor/`, each tried in a small program first |
| S5-06 | Design the inside of the asset builder, then build it for textures and fonts (from [build plan](design/plan/build-plan.md#steps-2-to-11), [module index](design/build/layout.md#every-module-and-how-far-its-design-is)) | assets are cooked in one place | design and build; `bfrostTool` cooks the pack today | P3 | Open | none | a changed source rebuilds only itself, and a bad one fails with its name |
| S5-07 | Settle atlas padding: 2 pixels, or 4 with edge extrusion (from [sprites](design/modules/renderer.md#sprites-and-draw-order), [textures](design/plan/goals-and-graphics.md#textures)) | wrong padding bleeds between sprites | one number | P3 | Open | none | both notes give one number, and a camera pan shows no bleeding |
| S5-08 | Build `assets`: handles, scopes, placeholders and budget (from [assets](design/modules/assets.md#not-designed)) | memory must come back when a level unloads | handles, scopes and a budget | P3 | Open | none | a load loop returns all counters to their start |
| S5-09 | Declare how `application` tells `assets` which compressed formats the device has (from [assets](design/modules/assets.md#not-designed)) | compressed textures need to know the device | one call | P3 | Open | none | the call is in both notes |
| S5-10 | Draw a line of text (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | step proof for fonts | raylib draws text today; close if that is enough | P3 | Open | none | it passes the image check |
| S5-11 | Feed random bytes to every parser (from [tests](design/build/safety-and-testing.md#tests)) | broken files must not crash a parser | a random-input test for each parser | P3 | Open | none | saved inputs run on every change; the nightly run needs Linux |
| S5-12 | Reload changed textures while running (from [hot reload](design/modules/assets.md#hot-reload)) | art changes should show without a restart | a reload path; the editor rescan is ED-05 | P3 | Open | none | an edited texture shows without a restart, and its handle is the same |

### P3: Step 7: a running game

Tracked in [#10](https://github.com/krafterlabs/black-frost/issues/10).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S7-01 | Agree the missing `application` types: `ProjectDesc`, `Clock`, `OverlayContext`, `Engine` start-up and `Run` (from [application](design/modules/app.md#not-designed)) | later modules build on these types | agree signatures | P3 | Open | none | signatures are in the note, and `Game` uses `f32` |
| S7-02 | Agree `FrameData`, the `Bindings` class and how components map to sprites (from [bindings](design/modules/app.md#not-designed-2)) | systems must be joined in one place | agree signatures | P3 | Open | none | signatures are in the note |
| S7-03 | Write the `game.json` schema, and say where `Engine` keeps the `Manifest` (from [project](design/modules/app.md#not-designed-1)) | a project needs a checked description | the schema; `game.json` is read by `bfrostTool` today | P3 | Open | none | the schema is in the project note; a bad file names its line |
| S7-04 | Agree the command types and whether other threads may post (from [control](design/modules/editor.md#not-designed)) | agents and the editor need one command shape | agree it; the editor's queue is `application::Commands` | P3 | Open | none | `CommandContext`, `CommandRegistry`, `Value` and `CommandQueue` have signatures |
| S7-05 | Build `application`, `bindings`, `project`, `control`, `bfrostRuntime` and `samples/minimal` (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | proves the engine from outside | `bindings`, `project`, `control` | P3 | Open | none | an outside project builds and runs on both targets |
| S7-09 | Build the reduced-motion splash and let a long load hold the logo (the splash is built, RV-03) (from [splash](design/modules/app.md#splash-screen-and-version-stamp)) | motion can cause discomfort | a still variant and a test | P3 | Open | none | a test sees the still logo with reduced motion on |
| S7-10 | Build the version stamp (from [version stamp](design/modules/app.md#version-stamp)) | a bug report needs the version | a test of the logged line (`run.cpp` logs it) | P3 | Open | none | a test reads the version from the first log line |
| S7-11 | Show the log after a crash (from [crashes](design/modules/core.md#crash-reporting)) | a crash should leave its last lines visible | show the log after a crash | P3 | Open | none | a planted crash shows the last lines on Mac and web |
| S7-12 | Handle a hidden page and a lost graphics device (from [app states](design/modules/app.md#decision-input-is-named-actions-and-the-app-has-states)) | a hidden page must not run on, and graphics can be lost | handle both | P3 | Open | none | hiding stops simulation and sound, returning adds no lost time, and a lost device reloads |

### P3: Rendering

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-09 ([#38](https://github.com/krafterlabs/black-frost/issues/38)) | Engine shaders: keep only used ones | unused shaders are dead code | see `mesh.hlsl` on screen | P3 | Open: not seen on screen; none unused: `mesh.hlsl` and its includes are used, `screen.hlsli` is what the game's sky reads; `mesh.hlsl` builds, the game's shaders are not built by `make check` | none | every engine shader is used, and `mesh.hlsl` has been seen on screen |
| RV-23 ([#52](https://github.com/krafterlabs/black-frost/issues/52)) | Name shaders for what they do and write the naming rule, checked by `tools/rules.py` | shader names should say what they do | the rule and its check | P3 | Open | none | `tools/rules.py` fails a wrongly named shader |
| RV-24 ([#53](https://github.com/krafterlabs/black-frost/issues/53)) | Build a game's vertex shader when it has one | a game cannot bring a vertex shader | the build step and a draw call | P3 | Open | none | a game with a vertex shader builds it and draws with it |

### P3: Step 8: play

Tracked in [#11](https://github.com/krafterlabs/black-frost/issues/11).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S8-01 | Build input actions and recording (from [build plan](design/plan/build-plan.md#steps-2-to-11), [input](design/modules/app.md#input)) | replays and rebinding need recorded actions | recording, and touch | P3 | Open | none | the sample is playable with keys, mouse and touch |
| S8-02 | Agree the `physics` interface and its components (from [physics](design/modules/world.md#not-designed-1)) | physics needs an agreed shape | signatures | P3 | Open | none | bodies, shapes, queries, events and debug drawing have signatures |
| S8-03 | Build 2D physics and tile movement (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | the first 2.5D game needs collisions | when a game needs it | P3 | Open | none | the sample sprite stops on a solid tile |
| S8-04 | Agree the `audio` interface, its thread model and what happens with no device (from [audio](design/modules/world.md#not-designed-3)) | threading and no-device behaviour were never written | the note; `audio` is built in part | P3 | Open | none | the note answers all three |
| S8-05 | Build `audio` (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | sound beyond today's calls | close if today's `audio` is enough | P3 | Open | none | the sample makes a sound after the first tap or key |
| S8-06 | Agree the clip format, its importer and who registers the component (from [animation](design/modules/world.md#not-designed-2)) | clips need a file and an owner | agree it | P3 | Open | none | the note answers all three |
| S8-07 | Build sprite animation (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | 2D characters must move | build it | P3 | Open | none | a clip shows the same frame at the same step |
| S8-08 | Design the tile map layout, then build the Tiled importer (from [build plan](design/plan/build-plan.md#steps-2-to-11), [formats](design/modules/formats.md#not-designed)) | maps come from a map editor | design and importer | P3 | Open | none | a map edit rebuilds only itself |
| S8-09 | Build the camera component (from [tiles](design/modules/world.md#camera-tiles-and-sprite-animation)) | a 2D camera follows with limits | build it; the jet game has its own | P3 | Open | none | it follows a target with a dead zone, bounds and shake |
| S8-10 | Prove replays by a whole-state hash (from [build plan](design/plan/build-plan.md#steps-2-to-11), [results differ](design/research/stack.md#results-differ-between-the-two-builds)) | replays prove both builds agree | a state hash | P3 | Open | none | the hash matches the committed value on Mac and web |

### P3: Step 9: saves and settings

Tracked in [#12](https://github.com/krafterlabs/black-frost/issues/12).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S9-01 | Agree the `SaveStore` signatures, slot choice and settings schema (from [services](design/modules/services.md#not-designed)) | saves need agreed calls | signatures | P3 | Open | none | all are in the note |
| S9-02 | Build saves and settings (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | progress must survive a restart | build it (with GM-89) | P3 | Open | none | a save survives a browser reload and a Mac restart |
| S9-03 | Ask browsers for persistent storage, and offer an export (from [web saves](design/modules/services.md#saving-on-the-web), [risks](architecture.md#risks)) | browsers may delete storage | ask for persistence and export | P3 | Open | none | both work in Safari and Chrome |
| S9-04 | Keep one real file per old version (from [upgrades](design/modules/services.md#upgrading)) | old saves must keep loading | one fixture per version | P3 | Open | none | `tests/compat` loads each one |
| S9-05 | Add text size, captions and remapping data to the settings (from [text](design/modules/app.md#decision-text-is-utf-8-and-looked-up-by-key)) | access settings need data | schema fields | P3 | Open | none | each is in the schema, and no signal uses colour alone |

### P3: Step 11: Windows and Linux

Tracked in [#14](https://github.com/krafterlabs/black-frost/issues/14).

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S11-01 | Get a Windows and a Linux machine, or CI for both (from [risks](architecture.md#risks), [platforms](design/build/build-and-ship.md#platforms)) | nothing can be proved on Windows without a machine | a machine or CI | P3 | Needs you | a machine or CI | each can run a build |
| S11-02 | Build with `clang-cl`, and write its warning spelling (from [conventions](coding-conventions.md#not-decided-yet), [platforms](design/build/build-and-ship.md#platforms)) | warnings differ under `clang-cl` | after S11-01 | P3 | Blocked by S11-01 | none | one compiler is named in every note, and a warning fails the build |
| S11-03 | Add platform files, Dawn archives and window surfaces (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | the engine must open a window there | after S11-01; Dawn part replaced by decision 145 | P3 | Blocked by S11-01 | none | the sample runs and draws on both |
| S11-04 | Link the right Dawn runtime for debug builds on Windows (from [unknowns](design/research/research.md#still-unknown)) | debug builds may fail to link | after S11-01; close if Dawn is dropped | P3 | Blocked by S11-01 | none | a clear-screen debug build links and runs |
| S11-05 | Add packager targets (from [build plan](design/plan/build-plan.md#steps-2-to-11)) | games must package there | after S11-01 | P3 | Blocked by S11-01 | none | steps 0 to 10 checks pass on both |

### P3: Deferred until something asks for it

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| S1-01 | Build `base` (from [step 1](design/plan/build-plan.md#step-1-base-math-jobs-and-checks)) | shared types for every module | `base` is built in part | P3 | Deferred | none | a feature needs it |
| S1-02 | Build `math`, and settle its header names and the `Contains` and `Overlaps` signatures (from [step 1](design/plan/build-plan.md#step-1-base-math-jobs-and-checks), [math](design/modules/core.md#not-designed-1)) | shared maths | `math` is built in part | P3 | Deferred | none | a feature needs it |
| S1-03 | Build `jobs`, inline only (from [step 1](design/plan/build-plan.md#step-1-base-math-jobs-and-checks), [jobs](design/modules/core.md#not-designed-2)) | work off the main thread later | a feature that needs it | P3 | Deferred | none | a feature needs it |
| S1-06 | Add log channels for the nine modules that have none (from [base](design/modules/core.md#not-designed)) | logs should name their module | a feature that needs it | P3 | Deferred | none | a feature needs it |
| S1-07 | Say which `base` types may be shared between threads (from [base](design/modules/core.md#not-designed)) | thread faults are hard to find | a feature that needs it | P3 | Deferred | none | a feature needs it |
| S1-08 | Test every limit (from [limits](design/modules/memory-and-limits.md#limits-and-containers)) | limits fail at the edge | a feature that needs it | P3 | Deferred | none | a feature needs it |

## No priority yet

### No priority yet: Editor

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| ED-08 | Code editor inside the editor | build errors open in your own editor today | nothing | none | Deferred: excluded from the present editor work | none | you ask for it |

### No priority yet: Engine code

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RV-33 | Rime Run: choose free, higher-detail models to replace the scripted ones; see the new jet's surfaces move on the Mac (from 2026-12-30, [models](design/game/models.md)) | the scripted models are low in detail | your pick of free models | none | Needs you | pick the models; the scripted Rafale is in the game, not yet seen on a Mac | the chosen models are in the game |
| RV-32 | Rime Run models: give houses and harbours collision, see them on the Mac, and check the triangle count there (about 2.7 million) (from 2026-12-30, [models](design/game/models.md)) | you should crash into what you see, at 60 frames | check on a Mac | none | Open: houses, harbours and trees are solid, tested on Linux only | none | the jet crashes into a house, and the game holds 60 FPS on the Mac |
| RV-26 | A second compiler, when you name one | a second compiler finds other faults | you name it | none | Deferred | none | the named compiler builds the engine and passes the tests |

### No priority yet: Left from the 2026-12-28 session

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| R-05 | Linux build: the dev container builds native; every check passed once in a container on 2026-12-30, the web analysis with a newer `clang-tidy` | Linux users need a proven build | run `make check` in full on Linux | none | Open: build, tests, install, a new game and the editor run on Linux (2027-01-01); `make check` in full not run | none | `make check` passes on Linux |
| R-09 | Build Dawn from source as a submodule, before the renderer step | the design wanted Dawn from source | replaced by decision 145; close if you agree | none | Deferred | replaced by decision 145; close if you agree | Dawn builds from its source in `vendor/` |
| R-11 | The packaged Mac app writes its log inside the app; move it to the user's folder before the app is signed | a signed app cannot write inside itself | move the log before signing | none | Deferred | none | the packaged app writes its log in the user's folder |
| R-12 | Shaders encode sRGB themselves; remove `ToSrgb` once there is an sRGB target or tone-map pass | shader sRGB code goes once a target does it | a tone-map pass | none | Deferred | none | `ToSrgb` is gone and the picture looks the same |

### No priority yet: Rime Run milestone 5: finish

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-23 | Touch controls (from [Rime Run](design/game/rime-run.md)) | phones have no mouse or keys | lift decision 119 first | none | Deferred: mouse and keyboard only ([decision 119](design/modules/app.md#decision-mouse-and-keyboard-only-for-now)) | decision 119: mouse and keyboard only | played on a phone |

### No priority yet: Rime Run gaps

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RR-25 | Flight with weight: diving gains speed, climbing and turns lose it, braking tightens the turn, bank steers (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | flight should feel heavy | make bank steer | none | Built: climb and dive change speed, airbrake tightens the turn, throttle; bank still does not steer | none | a test shows speed changing with climb and dive |
| RR-26 | Enemy roles: evade when shot at or locked, drop flares, boost (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | enemies are too easy to follow | evade, flares and boost | none | Open | none | a test shows an enemy evading a lock |
| RR-27 | Gun aim and lock take the enemy nearest the nose, with a control to switch target (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | guns pick the wrong jet | nearest to the nose for the gun too | none | Built for the lock and T; gun aim still takes the first jet close to the nose | none | a test with two enemies picks the nearer to the nose |
| RR-28 | Trees, landmarks, gates and enemy jets are solid (houses and harbours: RV-32) (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | flying through things looks broken | solid gates and enemy jets | none | Trees, landmarks, houses built and tested for the grid; gates and enemy jets are not solid | none | a test crashes the jet into each |
| RR-29 | Crash camera, camera shake, hit marker and damage direction (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | a crash or hit is hard to read | crash camera and markers | none | Open: camera shake built; crash camera, hit marker and damage direction are not | none | you accept it in play |
| RR-30 | Fixed simulation step, so phones and ghosts behave alike (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | frame rate changes the flight | a fixed step | none | Open | none | the same inputs at 30 and 60 frames a second give the same path |
| RR-31 | Settings (sensitivity, invert, quality), a first-flight tutorial and saved progress (best time: RR-11) (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | players differ, and progress is lost | settings and a tutorial | none | Open | none | they survive a restart |
| RR-32 | Sun shadows for land and jets (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | shadows give height | the renderer shadows | none | Blocked: OGL-05 | none | the jet casts a shadow on the land |
| RR-33 | Textured land and jets (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | surfaces look plain | your art choice | none | Needs you | realistic or flat-colour art | you accept the picture |
| RR-34 | Phone screens: any shape, pause in the background, lost graphics context (from [research](design/research/graphics-and-audio.md#rime-run-gaps)) | phones change shape and pause apps | after mobile targets | none | Deferred: LAT-33 | none | it survives switching apps on a phone |

### No priority yet: When we leave raylib

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| RL-02 | Shader compiler and our own shaders | raylib's shader path goes when we leave it | our compiler path | none | Deferred: we replace that part of raylib | none | our own code does this in place of raylib, and `make check` passes |
| RL-03 | Asset builder and cooked meshes, textures and fonts | raylib's loaders go when we leave it | our asset path | none | Deferred: we replace that part of raylib | none | our own code does this in place of raylib, and `make check` passes |
| RL-05 | Audio of our own | raylib's audio goes when we leave it | our audio | none | Deferred: we replace that part of raylib | none | our own code does this in place of raylib, and `make check` passes |

### No priority yet: Repository and documents

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| REP-08 | Add rule pointers for another editor, if one is used again (`.cursor/` was removed on 2026-12-28) (from [start here](design/start-here.md)) | another editor would not load the rules | only if one is used | none | Deferred | none | a rule loads for a matching file in that editor |

### No priority yet: After step 10: picture quality

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| GFX-01 | Design the lighting fields of `Sprite` and `Light` (from [lighting](design/plan/goals-and-graphics.md#2d-lighting)) | lit sprites need agreed fields | signatures | none | Open | none | signatures are in the renderer note |
| GFX-02 | Graphics A: linear target, tone map and lit sprites (from [graphics](design/plan/goals-and-graphics.md#what-the-first-game-draws)) | light and tone mapping set the look | build and measure | none | Open | none | the lit benchmark fits the GPU budget on the phone |
| GFX-03 | Check translucent art again after Graphics A (from [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27)) | blending changes in linear space | look again after GFX-02 | none | Blocked by GFX-02 | none | the art looks right in linear space, and decision 67 is superseded |
| GFX-04 | Graphics B: normal maps, bloom, particles and colour grade (from [graphics](design/plan/goals-and-graphics.md#what-the-first-game-draws)) | depth and glow | after GFX-02 | none | Blocked by GFX-02 | none | each tier passes the image check and budget |
| GFX-05 | Add compressed textures (from [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27), [textures](design/plan/goals-and-graphics.md#textures)) | textures take memory and download | one format path | none | Open | none | one file loads as BC, ETC2 or ASTC, and flat colour art still looks right |
| GFX-06 | Pick the quality tier from a measurement at start-up (from [tiers](design/plan/goals-and-graphics.md#quality-tiers)) | weak devices need a lower tier | a method or drop it | none | Open | none | the method is in the note, or the idea is dropped |
| GFX-07 | Check the Low tier, where lights clip at white (from [tiers](design/plan/goals-and-graphics.md#quality-tiers)) | lights clip at white | after GFX-02 | none | Blocked by GFX-02 | none | you accept the picture |
| GFX-08 | Build the `lit-sprites` benchmark, and measure GPU time per pass (from [measures](design/plan/goals-and-graphics.md#what-is-measured)) | the split of GPU time is a guess | after GFX-02 | none | Blocked by GFX-02 | none | measured numbers replace the proposed split |

### No priority yet: Before a public release

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| REL-01 | Check trademarks, domains and repository names (from [brand assets](design/assets/brand.md#decision-the-engine-is-named-blackfrost), [brand](../.claude/rules/brand.md)) | a name clash is costly after release | searches, written down | none | Open | none | the brand assets note says what was checked, and when |
| REL-02 | Convert the logo lettering in the SVG files to shapes (from [brand assets](design/assets/brand.md#decision-the-engine-is-named-blackfrost)) | lettering changes without the font | convert to shapes | none | Open | none | they look right on a machine without Archivo |
| REL-03 | Test the web build in a headless browser (from [testing](design/build/safety-and-testing.md#where-tests-run)) | threads behave differently in a browser | a headless test | none | Open | none | it runs before anything relies on threads |
| REL-04 | Play for 30 minutes on each device (from [tests](design/build/safety-and-testing.md#tests)) | leaks and heat show with time | a long run | none | Open | none | memory and heat stay level |
| REL-05 | Test ad scripts with the isolation headers, then choose a portal (from [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue), [ads](design/research/research.md#shipping-and-ads)) | portals need ads that work with our headers | a trial | none | Open | none | one portal is chosen, its terms read on its own page |
| REL-06 | Sign and notarise the Mac app (from [packaging](design/build/build-and-ship.md#packaging), [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue)) | an unsigned app warns the player | your Apple account | none | Needs you | it needs your Apple account | it opens on another Mac without a warning |
| REL-07 | Sign the pack manifest, or decide not to (from [protection](design/modules/formats.md#what-can-and-cannot-be-protected)) | a changed pack can be detected only if signed | your choice | none | Open | none | the note says which |
| REL-08 | Require the splash in the licence, if the source is shared (from [splash](design/modules/app.md#it-cannot-be-removed)) | the rule cannot bind others without it | your choice | none | Needs you | your choice | the licence says so, or the source stays private |

### No priority yet: Left from the 2026-12-29 review

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| LAT-36 | Parked, desktop first: touch controls, so the web build plays on a phone | the web build is unplayable on a phone | after decision 119 is lifted | none | Open | decision 119: mouse and keyboard only | the jet can be flown on an iPhone in Safari |
| LAT-37 | Cook assets into packs with a manifest ([formats](design/modules/formats.md#packing-and-delivery)) | packs need types as games grow | manifest and types | none | Open | none | a game with a texture and a sound loads them from a pack |
| LAT-38 | Table test for the key and button mapping in `platform` | a wrong key map is found only by hand | a table test | none | Open | none | a wrong mapping fails a test |

### No priority yet: Deferred until something asks for it

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| ED-12 | Editor, phases 1 to 6; the read-only panels of phase 1 are built; pause, step, undo, editing of name, transform, visibility and box tint, settings, build and projects screens are built (from [editor](design/modules/editor.md#build-order), [editor UI](design/modules/editor.md#built-in-dear-imgui)) | the editor is the way to build a game without code | the items named in State | none | Open: built: panels, pause, step, undo of edits, Scene view with its own camera and click select, move, rotate and scale gizmos with local axes and snap, settings, build and projects screens. Left: ED-04 to ED-07, camera frame, asset import | none | each phase works alone; try rounded tiles and the Mac title bar in a throwaway window first |
| LAT-35 Editor controls drawn dimmed: open and save scene, stop, Lit, wireframe, grid, camera icon and speed above the Game view, guide | Editor controls drawn dimmed: stop, save; `Name` kind icons and a parent tree (from [how it looks](design/modules/editor-look.md)) | dimmed controls promise what is not there | ED-04 and ED-06 | none | Open: closes with ED-04 and ED-06 | none | the control works and is no longer dimmed |
| LAT-02 | Camera events in the editor (from [editor camera](design/modules/editor.md#camera-and-camera-events)) | camera events are hard to follow | a game that needs them | none | Deferred: a game needs them | none | the panel lists the last events |
| LAT-03 | Remote control for agents, undo and the command schema (from [agents](design/modules/editor.md#agents-and-mcp), [control](design/modules/editor.md#not-designed)) | agents need a safe way to act | `control` and a server | none | Deferred: an agent or the editor needs them | none | every editor action can be scripted, and release holds none of it |
| LAT-04 | Luau scripts (from [scripting](design/research/stack.md#scripting), [unknowns](design/research/research.md#still-unknown)) | C++ builds slow game making | a web trial | none | Deferred: C++ builds slow game making | none | the `longjmp` build works on the web first |
| LAT-05 | RmlUi and its WebGPU renderer (from [game UI](design/modules/app.md#game-ui)) | many menus need layout | more than five screens | none | Deferred: a game has more than about five menu screens | none | one menu runs on both targets |
| LAT-06 | Rebinding screen (from [input](design/modules/app.md#input)) | players need their own keys | first release to players | none | Deferred: the first release to players | none | a player can change every action |
| LAT-07 | Text entry, clipboard and file dialogs (from [input](design/modules/app.md#input), [platform](design/modules/platform.md#not-designed)) | names need typing | a game that asks | none | Deferred: a game asks for a name, or the editor starts | none | an input method editor works on both targets |
| LAT-08 | Second language, plural rules and right-to-left text (from [text](design/modules/app.md#text-and-languages)) | other markets | a release outside English | none | Deferred: a release outside English | none | the language draws correctly |
| LAT-09 | Prefabs (from [sprites](design/modules/renderer.md#sprites-and-draw-order)) | copies drift | editing copies hurts | none | Deferred: editing copies of the same entity hurts | none | a scene can refer to a prefab file |
| LAT-10 | Binary scenes (from [growth](design/build/performance.md#growth-by-trigger)) | text scenes load slowly | a budget miss | none | Deferred: scene loading exceeds its budget | none | load time is back inside it |
| LAT-11 | World streaming and patching inside a pack (from [growth](design/build/performance.md#growth-by-trigger), [formats](design/modules/formats.md#not-designed), [assets](design/modules/assets.md#not-designed)) | large worlds exceed memory | a budget miss | none | Deferred: a level exceeds the memory budget | none | the level plays inside the budget |
| LAT-12 | Render graph or render thread (from [growth](design/build/performance.md#growth-by-trigger)) | passes may need reordering | a measured problem | none | Deferred: passes need reordering, or CPU time exceeds its budget | none | the measured problem is gone |
| LAT-13 | Installed SDK and binary plugins (from [growth](design/build/performance.md#growth-by-trigger)) | outsiders need a stable package | an outside user | none | Deferred: someone outside builds on the engine | none | a new decision supersedes 38 |
| LAT-14 | Code generation for `reflect`, and for shader bindings (from [growth](design/build/performance.md#growth-by-trigger), [shaders](design/research/stack.md#missing)) | hand copies cause faults | a real fault | none | Deferred: hand-written copies cause a real fault | none | the fault cannot happen again |
| LAT-15 | Compile cache or distributed build (from [growth](design/build/performance.md#growth-by-trigger)) | long builds slow work | a five-minute build | none | Deferred: a clean build passes five minutes | none | it is under five minutes |
| LAT-16 | SIMD maths (from [math](design/modules/core.md#not-designed-1)) | maths may cost time | a profile | none | Deferred: a profile asks for it | none | a plain version gives equal results |
| LAT-17 | Compute, mipmaps and timestamps in `gpu` (from [gpu](design/modules/gpu.md#not-designed)) | some drawing needs these calls | the first such path | none | Deferred: the first drawing path that needs one, or GPU times in the overlay | none | the call exists in `webgpu` and `null` |
| LAT-18 | 3D drawing, in six stages (from [3D order](design/plan/goals-and-graphics.md#what-comes-later-for-3d), [renderer](design/modules/renderer.md#not-designed)) | 3D beyond meshes | a game that needs it | none | Deferred: a game needs 3D | none | each stage passes its own image check |
| LAT-19 | Mesh vertex layout, and rebuilding generated meshes (from [formats](design/modules/formats.md#not-designed), [bindings](design/modules/app.md#not-designed-2)) | cooked meshes need one layout | the first design of it; meshes are cooked today | none | Deferred: the first mesh is cooked | none | both notes state it |
| LAT-20 | Blender export script and a glTF round trip (from [Blender](design/modules/assets.md#blender), [tools](design/modules/assets.md#lighter-tools)) | models come from Blender | the first need | none | Deferred: the first 3D model | none | `source/tools/export_gltf.py` exports without a window |
| LAT-21 | 3D physics with Jolt (from [physics](design/modules/world.md#not-designed-1)) | 3D collisions | 3D physics | none | Deferred: 3D physics arrives | none | its options are set as the note lists |
| LAT-22 | Skeletal animation (from [tiles](design/modules/world.md#camera-tiles-and-sprite-animation)) | characters that bend | a game that needs it | none | Deferred: a 3D or cut-out game | none | an ozz-animation clip plays |
| LAT-23 | Positional and adaptive sound (from [build plan](design/plan/build-plan.md#where-every-topic-is-settled)) | sound with distance | a game that needs it | none | Deferred: a game needs distance | none | the audio note designs it |
| LAT-24 | Multiplayer (from [networking](design/modules/app.md#networking)) | playing together | a multiplayer choice | none | Deferred: a multiplayer game is chosen | none | a decision picks the server model |
| LAT-25 | Path finding and game AI (from [deferred](design/plan/build-plan.md#deferred)) | enemies around walls | a game with walls | none | Deferred: enemies must route around walls | none | an enemy does |
| LAT-26 | Cutscenes and dialogue (from [deferred](design/plan/build-plan.md#deferred)) | story | a story | none | Deferred: the game has a story to tell | none | one plays from data |
| LAT-27 | Ads, purchases and analytics (from [deferred](design/plan/build-plan.md#deferred), [services](design/modules/services.md#not-designed)) | income | a release that must earn | none | Deferred: a release must earn money | none | nothing is sent without consent |
| LAT-28 | Crash report upload (from [crashes](design/modules/core.md#crash-reporting)) | unseen crashes | public release | none | Deferred: the first public release | none | a report arrives only after consent |
| LAT-29 | Achievements and cloud saves (from [deferred](design/plan/build-plan.md#deferred)) | stores ask for them | a store that does | none | Deferred: a store requires them | none | the store accepts the build |
| LAT-30 | Modding (from [deferred](design/plan/build-plan.md#deferred)) | players extend games | players ask | none | Deferred: players ask | none | the public surface is written down |
| LAT-31 | Video playback (from [deferred](design/plan/build-plan.md#deferred)) | films | a game with one | none | Deferred: a game needs a film | none | one plays on both targets |
| LAT-32 | Haptics (from [deferred](design/plan/build-plan.md#deferred)) | touch feedback | a phone release | none | Deferred: the first phone release | none | a phone build uses it |
| LAT-33 | Android and iOS (from [platforms](design/build/build-and-ship.md#platforms), [unknowns](design/research/research.md#still-unknown)) | phone apps | step 11 done | none | Deferred: step 11 is done | none | Dawn draws one triangle on an Android phone before the target is promised |
| LAT-34 | Consoles (from [unknowns](design/research/research.md#still-unknown)) | console players | a game that needs it | none | Deferred: a game needs one | none | the maker's agreement is signed |

## Issues open on GitHub without a task row of their own

Each is covered by the rows named. None is edited from here.

| ID | What | Why | Needed | Priority | State | Owner decision | Done when |
|---|---|---|---|---|---|---|---|
| [#2](https://github.com/krafterlabs/black-frost/issues/2) | Build the minimal engine (umbrella for the steps) | tracks steps 1 to 7 | those rows | P2 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#4](https://github.com/krafterlabs/black-frost/issues/4) | Step 1: core, math, jobs and checks | tracks S1 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#5](https://github.com/krafterlabs/black-frost/issues/5) | Step 2: platform layer | tracks S2 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#6](https://github.com/krafterlabs/black-frost/issues/6) | Step 3: GPU device with WebGPU and null back ends | tracks S3 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#7](https://github.com/krafterlabs/black-frost/issues/7) | Step 4: sprite renderer | tracks S4 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#8](https://github.com/krafterlabs/black-frost/issues/8) | Step 5: asset pipeline and text | tracks S5 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#9](https://github.com/krafterlabs/black-frost/issues/9) | Step 6: entities, reflection and scene files | tracks S6 rows | those rows | P2 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#10](https://github.com/krafterlabs/black-frost/issues/10) | Step 7: app loop, bindings, player and sample | tracks S7 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#11](https://github.com/krafterlabs/black-frost/issues/11) | Step 8: input, physics, audio, tiles and animation | tracks S8 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#12](https://github.com/krafterlabs/black-frost/issues/12) | Step 9: saves and settings | tracks S9 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#13](https://github.com/krafterlabs/black-frost/issues/13) | Step 10: packager, budgets, trace and icons | tracks S10 rows | those rows | P2 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#14](https://github.com/krafterlabs/black-frost/issues/14) | Step 11: Windows and Linux builds | tracks S11 rows | those rows | P3 | Open | close as replaced by the editor and own-renderer plan, or keep | the rows it tracks are done or dropped |
| [#15](https://github.com/krafterlabs/black-frost/issues/15) | Confirm the open design choices | tracks OWN rows | those rows | P2 | Open | answer the OWN rows | the rows it tracks are done or dropped |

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
| ED-04, ED-05 and OWN-29: save, open and Stop; undo of create and delete; parenting; content rescan; text keys | owner, 2027-01-02 | PR 165, PR 177 |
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
| R-13: flight can loop | 2026-12-28 session | `FlightLoopGoesOverTheTopAndLeavesTheSameHeading`: a scripted loop on G; free pitch is still limited |
