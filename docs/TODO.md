---
title: "Open work"
description: "Every piece of open work, where it comes from, its state and what done means, in build order."
updatedAt: 2026-12-29
---

# Open work

163 items are open: 89 ready in their turn, 25 need you, 9 are blocked and 40 are deferred. Step 0 is done; step 1 pieces are built when a feature needs them.

Next: iteration 2 of the [build plan](design/plan/build-plan.md#order-of-work-the-jet-game-first). Iteration 1 is built; the window on Mac and in a browser still needs your eyes (IT1-04).

## How to use this list

- Work from the [iterations](#iterations-the-order-of-work), top to bottom. The step sections hold the detail and are not an order.
- The first task of each step from 2 on is to agree its module signatures with you.
- When an item is done, move its row to [Done](#done), keeping its ID in the text, with the evidence: a command and its result, or a file.
- Never reuse an ID. New work gets the next number in its section.
- Until the repository has a remote, this page is the record. After that, issues are (REP-02).

| State | Means |
|---|---|
| Open | nothing stops it except its turn |
| Needs you | waits for the owner's answer, account or machine |
| Blocked | waits for the item it names |
| Deferred | starts only when the event it names happens |

| Section | Items |
|---|---|
| [Iterations](#iterations-the-order-of-work) | 24, pointing at the rows below |
| [Your decisions](#your-decisions) | 22 |
| [Repository and documents](#repository-and-documents) | 4 |
| [Step 2: platform and the web page](#step-2-platform-and-the-web-page) | 4 |
| [Step 3: GPU and shaders](#step-3-gpu-and-shaders) | 9 |
| [Step 4: meshes](#step-4-meshes) | 5 |
| [Step 5: assets and text](#step-5-assets-and-text) | 12 |
| [Step 6: entities and scenes](#step-6-entities-and-scenes) | 6 |
| [Step 7: a running game](#step-7-a-running-game) | 12 |
| [Step 8: play](#step-8-play) | 10 |
| [Step 9: saves and settings](#step-9-saves-and-settings) | 5 |
| [Step 10: package and measure](#step-10-package-and-measure) | 13 |
| [Step 11: Windows and Linux](#step-11-windows-and-linux) | 5 |
| [After step 10: picture quality](#after-step-10-picture-quality) | 8 |
| [Before a public release](#before-a-public-release) | 8 |
| [Deferred until something asks for it](#deferred-until-something-asks-for-it) | 40 |

## From the 2026-12-28 session

Open points from the last review, outside the counts above.

| ID | Item | State |
|---|---|---|
| R-01 | Choose the engine name: Nilas, Verglas, Firn or Blackfrost, which is also a game title | Needs you |
| R-04 | Windows: `clang-cl` flags need fixing (`-Wall` means every warning); no MSVC settings yet | Blocked: needs a Windows machine or CI |
| R-05 | Linux build never tried | Blocked: needs a machine or CI |
| R-06 | CI builds no code; needs a GitHub remote and a build job per platform | Needs you |
| R-07 | Web build never opened in a browser | Open |
| R-09 | Build Dawn from source as a submodule, before the renderer step | Deferred |
| R-10 | Logging allocates memory, against the design; decide whether to keep spdlog | Needs you |

## Iterations: the order of work

Do these from top to bottom; this is the priority. Each row points at the step rows below that hold the detail. The [build plan](design/plan/build-plan.md#order-of-work-the-jet-game-first) says what each iteration shows.

### Iteration 1: a window with a jet box

| ID | Work | Uses | State | Done when |
|---|---|---|---|---|
| IT1-01 | Agree the signatures the first game code calls | OWN-09, OWN-10 | Done 2026-12-28 | [agreed](design/modules/app.md#agreed-for-iteration-1) |
| IT1-02 | Add raylib 6.2 as a submodule | [raylib under platform](design/modules/app.md#decision-raylib-under-platform-for-now) | Done 2026-12-28 | Mac and web builds pass |
| IT1-03 | Create `samples/jetFighter`, a box jet you can steer | [layout](design/build/layout.md#the-first-games-folders) | Done 2026-12-28 | it builds on Mac and web |
| IT1-04 | `platform`: window, loop, input, box drawing | [the core today](design/modules/app.md#the-core-today) | Needs you | you saw it run on Mac and in a browser |
| IT1-05 | `application`: `Game` with `OnStart` and `OnUpdate`, and the frame loop (fixed steps removed 2026-12-29, decision 88) | step 7 | Done 2026-12-28 | the application and world tests pass |
| IT1-06 | The screen is cleared to the game's colour | [the core today](design/modules/app.md#the-core-today) | Needs you | you saw the colour |
| IT1-07 | Escape closes the window on desktop, so a game cannot bind it | [the core today](design/modules/app.md#the-core-today) | Open | a bound Escape reaches the game and the window stays open |

### Iteration 2: a shape you can steer

| ID | Work | Uses | State | Done when |
|---|---|---|---|---|
| IT2-01 | Choose side view or behind the jet | OWN-20 | Needs you | the decision says which |
| IT2-02 | Compile one shader for both targets | OWN-11, S3-07, S3-08 | Open | a triangle draws on Mac and web |
| IT2-03 | `scene`: create, add, find, loop and `DestroyLater` | S6-01, S6-06, OWN-16 | Open | tests cover each call, and a stale id finds nothing |
| IT2-04 | `renderer`: one mesh component and a camera | S4-01, S4-02, OWN-13 | Open | a shape passes the image check |
| IT2-05 | Input actions from `game.json` | S8-01 | Open | keys move the shape on both targets |

### Iteration 3: the jet model

| ID | Work | Uses | State | Done when |
|---|---|---|---|---|
| IT3-01 | Pick the jet model and record its licence | OWN-12 | Needs you | file, source and licence are written down |
| IT3-02 | Smallest `assetBuilder` path: glTF to a cooked mesh and texture | S5-04, S5-06 | Open | a changed model rebuilds only itself |
| IT3-03 | `assets`: load a mesh by name, with a placeholder | S5-08 | Open | the jet appears; a missing file shows the placeholder |

### Iteration 4: mountains under a sun

| ID | Work | Uses | State | Done when |
|---|---|---|---|---|
| IT4-01 | Read the web trial's terrain and drawing code and note what to reuse | web trial | Open | the note lists what is taken and what is not |
| IT4-02 | `procedural`: terrain from a seed | layout | Open | one seed gives the same mountains on both targets |
| IT4-03 | One sun light and PBR materials | After step 10: picture quality | Open | a lit image passes the image check |
| IT4-04 | Measure the frame time and web download size | [budgets](design/build/performance.md#budgets) | Open | both numbers are in the performance note |

### Iteration 5: hits, explosions and sound

| ID | Work | Uses | State | Done when |
|---|---|---|---|---|
| IT5-01 | Hit test between the jet, shots and terrain | OWN-21 | Needs you | a test shows a hit and a miss |
| IT5-02 | `OnDestroy` and `OnStop` | [decision](design/modules/app.md#decision-the-engines-calls-into-a-game-start-with-on) | Open | a destroyed jet is read in `OnDestroy`; `OnStop` runs once |
| IT5-03 | `audio`: play, stop and volume | S8-04, S8-05 | Open | a sound plays after the first key press, on both targets |

### Iteration 6: grass, foliage and sun reflections

| ID | Work | Uses | State | Done when |
|---|---|---|---|---|
| IT6-01 | Draw many plants in few draw calls | layout: `vegetation` | Open | frame time stays within the budget |
| IT6-02 | Sky light for reflections | After step 10: picture quality | Open | a shiny surface shows the sky, by image check |

### Iteration 7: a 3D test scene

| ID | Work | Uses | State | Done when |
|---|---|---|---|---|
| IT7-01 | A second scene in `samples/jetFighter` with a free camera | decision 80 | Open | it runs beside the 2.5D game on both targets |

## Your decisions

Only you can close these. Work goes on with the default until then. They are in the order they are needed.

| ID | Work | From | State | Done when |
|---|---|---|---|---|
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
| OWN-17 | Review `GameContext`, and confirm that headless runs skip the splash | [GameContext](design/modules/app.md#gamecontext), [splash](design/modules/app.md#splash-screen-and-version-stamp) | Needs you, step 7 | both notes say confirmed |
| OWN-18 | Choose the languages the game ships in | [open choices](design/decisions.md#choices-you-still-have-to-make) | Needs you, step 7 | the choice is in open choices |
| OWN-19 | Confirm game UI made of sprites and text, without RmlUi | [defaults](design/decisions.md#defaults-for-open-technical-choices), [game UI](design/modules/app.md#game-ui) | Needs you, step 7 | the row says confirmed |
| OWN-20 | Choose the jet game's camera: side view or behind the jet | [first game](design/start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes) | Needs you, step 4 | the decision says which |
| OWN-21 | Confirm Box2D | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, step 8 | decision 69 says Accepted or is superseded |
| OWN-22 | Confirm Tiled as the only tile format | [tiles](design/modules/world.md#camera-tiles-and-sprite-animation) | Needs you, step 8 | the note says confirmed |
| OWN-23 | Name the weakest phone, and confirm the tiers, budgets and targets | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, step 10 | the four rows say confirmed or hold new numbers |
| OWN-24 | Confirm that shadows and post effects wait until after step 10 | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Needs you, after step 10 | the row says confirmed |
| OWN-25 | Choose what analytics and crash reports may be sent | [open choices](design/decisions.md#choices-you-still-have-to-make) | Needs you, before a public release | the choice is in open choices; nothing is sent until then |
| OWN-26 | Say how many hours a week you have | [open choices](design/decisions.md#choices-you-still-have-to-make) | Needs you, any time | the build plan has dates, or says it has none on purpose |

## Repository and documents

Work on this repository itself. None of it blocks step 0.

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| REP-01 | Add a private Git remote, so that CI can run | [build and ship](design/build/build-and-ship.md), [workflow](../.github/workflows/checks.yml) | Needs you | the `checks` workflow is green on a pull request |
| REP-02 | Move this list to issues once the remote exists | [doc rules](../.claude/rules/documentation.md) | Blocked by REP-01 | each open row has an issue, and this page links to them |
| REP-07 | Pin glslang on this Mac | [build and ship](design/build/build-and-ship.md) | Open | `brew list --pinned` prints it |
| REP-08 | Add rule pointers for another editor, if one is used again (`.cursor/` was removed on 2026-12-28) | [start here](design/start-here.md) | Deferred | a rule loads for a matching file in that editor |

## Step 2: platform and the web page

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S2-01 | Build `platform` with `sdl`, `web` and `headless` | [build plan](design/plan/build-plan.md#steps-2-to-11), [platform tests](design/modules/platform.md#how-you-know-it-works) | Open | a headless program runs 60 frames and exits, and `platform_window_test` opens on Mac and in a browser |
| S2-02 | Prove that SDL3 builds from source for the web | [stack](design/research/stack.md#not-verified) | Open | the window test runs in a browser with the pinned SDL3 |
| S2-03 | Serve web builds locally | [build system](design/build/build-system.md), [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27) | Open | the page opens with the two isolation headers |
| S2-04 | Test bad paths and interrupted writes | [platform tests](design/modules/platform.md#how-you-know-it-works), [safe write](design/modules/services.md#safe-write) | Open | `../x` and `/x` fail, and a loadable save remains after each step |

## Step 3: GPU and shaders

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S3-01 | Build the `formats` data views and `ImageData` | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | `gpu` and `renderer` tests use them |
| S3-02 | Build `gpu` with `webgpu` and `null`, and settle its headers | [build plan](design/plan/build-plan.md#steps-2-to-11), [gpu](design/modules/gpu.md#not-designed) | Open | a cleared pixel reads back on Mac and web, and `null` records the same calls |
| S3-03 | Prove the Dawn pin on the Mac | [stack](design/research/stack.md#not-verified) | Open | the clear test builds and runs with `v20261105.214757` |
| S3-04 | Prove sanitised code linked to the Release Dawn | [stack](design/research/stack.md#pinned-versions) | Open | the sanitize preset runs the clear test |
| S3-05 | Prove that the web port link option reaches the program | [stack](design/research/stack.md#not-verified) | Open | a web program links with no option of its own |
| S3-06 | Make `fetch` build the `emdawnwebgpu` port | [game setup](design/build/build-and-ship.md#how-a-game-uses-the-engine) | Open | a web build works offline after `fetch` |
| S3-07 | Add the shader tools, the `host-tools` preset and the binding rule for HLSL `space` | [conventions](coding-conventions.md#not-decided-yet), [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | Open | one shader compiles in the build, and the rule is in the conventions |
| S3-08 | Trial Slang, then DXC with Tint if it fails | [defaults](design/decisions.md#defaults-for-open-technical-choices) | Open | the trial shader works on both targets, and the result is in decision 61 or a new one |
| S3-09 | Build a tiny project outside the repository | [build plan](design/plan/build-plan.md#steps-2-to-11), [game setup](design/build/build-and-ship.md#how-a-game-uses-the-engine) | Open | it configures, builds and runs on both targets |

## Step 4: meshes

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S4-01 | Agree the missing renderer types: `RenderFeature`, `Settings`, `PassList`, `PathContext`, `PathInput` | [renderer](design/modules/renderer.md#not-designed) | Open | signatures are in the note, and you agreed them |
| S4-02 | Draw meshes with one sun light, targets and readback | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | a lit mesh passes the image check |
| S4-03 | Build the image tests | [build plan](design/plan/build-plan.md#steps-2-to-11), [tests](design/build/safety-and-testing.md#tests) | Open | a changed picture fails, within a stated tolerance per back end |
| S4-04 | Measure the cost of rebuilding `RenderFrame` | [unknowns](design/research/research.md#still-unknown) | Open | the time is in the note, against 0.8 ms |
| S4-05 | Build the `null` renderer and the contract tests | [renderer](design/modules/renderer.md#not-designed), [tests](design/build/safety-and-testing.md#tests) | Open | both renderers pass the same tests |

## Step 5: assets and text

The first three rows come before the rest.

| ID | Work | From | State | Done when |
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

## Step 6: entities and scenes

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S6-01 | Build `reflect`, and design its description macro | [build plan](design/plan/build-plan.md#steps-2-to-11), [reflect](design/modules/core.md#not-designed-3) | Open | a test lists the expected component names |
| S6-02 | Try how yyjson handles type errors, then pin it | [library choices](design/research/stack.md#decision-libraries-chosen-and-rejected) | Open | a wrong type returns an error on Mac and web |
| S6-03 | Design how a component name in a file reaches `Add<T>` | [scene](design/modules/world.md#not-designed), [reflect](design/modules/core.md#not-designed-3) | Open | the scene note shows it, without RTTI |
| S6-04 | List the built-in components and their fields | [scene](design/modules/world.md#not-designed) | Open | the table is in the scene note |
| S6-05 | Design the parent transform pass | [scene](design/modules/world.md#not-designed) | Open | a child follows its parent in a test |
| S6-06 | Build `scene` and scene files | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | save and load give the same bytes, and a version 0 file upgrades |

## Step 7: a running game

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S7-01 | Agree the missing `application` types: `ProjectDesc`, `Clock`, `OverlayContext`, `Engine` start-up and `Run` | [application](design/modules/app.md#not-designed) | Open | signatures are in the note, and `Game` uses `f32` |
| S7-02 | Agree `FrameData`, the `Bindings` class and how components map to sprites | [bindings](design/modules/app.md#not-designed-2) | Open | signatures are in the note |
| S7-03 | Write the `game.json` schema, and say where `Engine` keeps the `Manifest` | [project](design/modules/app.md#not-designed-1) | Open | the schema is in the project note; a bad file names its line |
| S7-04 | Agree the command types and whether other threads may post | [control](design/modules/editor.md#not-designed) | Open | `CommandContext`, `CommandRegistry`, `Value` and `CommandQueue` have signatures |
| S7-05 | Build `application`, `bindings`, `project`, `control`, `bfrostRuntime` and `samples/minimal` | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | an outside project builds and runs on both targets |
| S7-06 | Pin a Dear ImGui docking release, and design `PanelList` and `ImGuiHost` | [debug](design/modules/debug.md#not-designed) | Open | the pin and signatures are in the note |
| S7-07 | Build the debug overlay | [build plan](design/plan/build-plan.md#steps-2-to-11), [overlay cost](design/modules/debug.md#cost) | Open | the panels work, and time, memory and download cost are measured |
| S7-08 | Prove that release has no overlay, with the two extra check rules | [release proof](design/modules/debug.md#proof-that-release-cannot-enable-it), [check rules](design/build/safety-and-testing.md#rules-added-at-step-7) | Open | the scan finds it in development and not in release builds |
| S7-09 | Build the splash, with the reduced-motion form | [splash](design/modules/app.md#splash-screen-and-version-stamp) | Open | a test sees it end before the first game update |
| S7-10 | Build the version stamp | [version stamp](design/modules/app.md#version-stamp) | Open | a test reads the version from the first log line |
| S7-11 | Show the log after a crash | [crashes](design/modules/core.md#crash-reporting) | Open | a planted crash shows the last lines on Mac and web |
| S7-12 | Handle a hidden page and a lost graphics device | [app states](design/modules/app.md#decision-input-is-named-actions-and-the-app-has-states) | Open | hiding stops simulation and sound, returning adds no lost time, and a lost device reloads |

## Step 8: play

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S8-01 | Build input actions, gamepads, touch and recording | [build plan](design/plan/build-plan.md#steps-2-to-11), [input](design/modules/app.md#input) | Open | the sample is playable with keys, touch and a gamepad |
| S8-02 | Agree the `physics` interface and its components | [physics](design/modules/world.md#not-designed-1) | Open | bodies, shapes, queries, events and debug drawing have signatures |
| S8-03 | Build 2D physics and tile movement | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | the sample sprite stops on a solid tile |
| S8-04 | Agree the `audio` interface, its thread model and what happens with no device | [audio](design/modules/world.md#not-designed-3) | Open | the note answers all three |
| S8-05 | Build `audio` | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | the sample makes a sound after the first tap or key |
| S8-06 | Agree the clip format, its importer and who registers the component | [animation](design/modules/world.md#not-designed-2) | Open | the note answers all three |
| S8-07 | Build sprite animation | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | a clip shows the same frame at the same step |
| S8-08 | Design the tile map layout, then build the Tiled importer | [build plan](design/plan/build-plan.md#steps-2-to-11), [formats](design/modules/formats.md#not-designed) | Open | a map edit rebuilds only itself |
| S8-09 | Build the camera component | [tiles](design/modules/world.md#camera-tiles-and-sprite-animation) | Open | it follows a target with a dead zone, bounds and shake |
| S8-10 | Prove replays by a whole-state hash | [build plan](design/plan/build-plan.md#steps-2-to-11), [results differ](design/research/stack.md#results-differ-between-the-two-builds) | Open | the hash matches the committed value on Mac and web |

## Step 9: saves and settings

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S9-01 | Agree the `SaveStore` signatures, slot choice and settings schema | [services](design/modules/services.md#not-designed) | Open | all are in the note |
| S9-02 | Build saves and settings | [build plan](design/plan/build-plan.md#steps-2-to-11) | Open | a save survives a browser reload and a Mac restart |
| S9-03 | Ask browsers for persistent storage, and offer an export | [web saves](design/modules/services.md#saving-on-the-web), [risks](architecture.md#risks) | Open | both work in Safari and Chrome |
| S9-04 | Keep one real file per old version | [upgrades](design/modules/services.md#upgrading) | Open | `tests/compat` loads each one |
| S9-05 | Add text size, captions and remapping data to the settings | [text](design/modules/app.md#decision-text-is-utf-8-and-looked-up-by-key) | Open | each is in the schema, and no signal uses colour alone |

## Step 10: package and measure

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S10-01 | Build a packaging step for web and Mac | [build plan](design/plan/build-plan.md#steps-2-to-11), [packaging](design/build/build-and-ship.md#packaging) | Open | the web zip passes its budgets on the phone, and the Mac app passes size and allocation budgets |
| S10-02 | Refuse a package that lacks the splash marker or version stamp | [splash](design/modules/app.md#it-cannot-be-removed), [version stamp](design/modules/app.md#version-stamp) | Open | a package without either one fails |
| S10-03 | Scan packages for keys, home paths and unlisted files | [data leaks](design/build/safety-and-testing.md#data-leaks) | Open | a planted one of each fails |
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

## Step 11: Windows and Linux

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| S11-01 | Get a Windows and a Linux machine, or CI for both | [risks](architecture.md#risks), [platforms](design/build/build-and-ship.md#platforms) | Needs you | each can run a build |
| S11-02 | Build with `clang-cl`, and write its warning spelling | [conventions](coding-conventions.md#not-decided-yet), [platforms](design/build/build-and-ship.md#platforms) | Blocked by S11-01 | one compiler is named in every note, and a warning fails the build |
| S11-03 | Add platform files, Dawn archives and window surfaces | [build plan](design/plan/build-plan.md#steps-2-to-11) | Blocked by S11-01 | the sample runs and draws on both |
| S11-04 | Link the right Dawn runtime for debug builds on Windows | [unknowns](design/research/research.md#still-unknown) | Blocked by S11-01 | a clear-screen debug build links and runs |
| S11-05 | Add packager targets | [build plan](design/plan/build-plan.md#steps-2-to-11) | Blocked by S11-01 | steps 0 to 10 checks pass on both |

## After step 10: picture quality

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| GFX-01 | Design the lighting fields of `Sprite` and `Light` | [lighting](design/plan/goals-and-graphics.md#2d-lighting) | Open | signatures are in the renderer note |
| GFX-02 | Graphics A: linear target, tone map and lit sprites | [graphics](design/plan/goals-and-graphics.md#what-the-first-game-draws) | Open | the lit benchmark fits the GPU budget on the phone |
| GFX-03 | Check translucent art again after Graphics A | [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27) | Blocked by GFX-02 | the art looks right in linear space, and decision 67 is superseded |
| GFX-04 | Graphics B: normal maps, bloom, particles and colour grade | [graphics](design/plan/goals-and-graphics.md#what-the-first-game-draws) | Blocked by GFX-02 | each tier passes the image check and budget |
| GFX-05 | Add compressed textures | [on your behalf](design/decisions.md#taken-on-your-behalf-2026-12-27), [textures](design/plan/goals-and-graphics.md#textures) | Open | one file loads as BC, ETC2 or ASTC, and flat colour art still looks right |
| GFX-06 | Pick the quality tier from a measurement at start-up | [tiers](design/plan/goals-and-graphics.md#quality-tiers) | Open | the method is in the note, or the idea is dropped |
| GFX-07 | Check the Low tier, where lights clip at white | [tiers](design/plan/goals-and-graphics.md#quality-tiers) | Blocked by GFX-02 | you accept the picture |
| GFX-08 | Build the `lit-sprites` benchmark, and measure GPU time per pass | [measures](design/plan/goals-and-graphics.md#what-is-measured) | Blocked by GFX-02 | measured numbers replace the proposed split |

## Before a public release

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| REL-01 | Check trademarks, domains and repository names | [brand assets](design/assets/brand.md#decision-the-engine-is-named-blackfrost), [brand](../.claude/rules/brand.md) | Open | the brand assets note says what was checked, and when |
| REL-02 | Convert the logo lettering in the SVG files to shapes | [brand assets](design/assets/brand.md#decision-the-engine-is-named-blackfrost) | Open | they look right on a machine without Archivo |
| REL-03 | Test the web build in a headless browser | [testing](design/build/safety-and-testing.md#where-tests-run) | Open | it runs before anything relies on threads |
| REL-04 | Play for 30 minutes on each device | [tests](design/build/safety-and-testing.md#tests) | Open | memory and heat stay level |
| REL-05 | Test ad scripts with the isolation headers, then choose a portal | [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue), [ads](design/research/research.md#shipping-and-ads) | Open | one portal is chosen, its terms read on its own page |
| REL-06 | Sign and notarise the Mac app | [packaging](design/build/build-and-ship.md#packaging), [shipping](design/build/build-and-ship.md#builds-shipping-and-revenue) | Needs you: it needs your Apple account | it opens on another Mac without a warning |
| REL-07 | Sign the pack manifest, or decide not to | [protection](design/modules/formats.md#what-can-and-cannot-be-protected) | Open | the note says which |
| REL-08 | Require the splash in the licence, if the source is shared | [splash](design/modules/app.md#it-cannot-be-removed) | Needs you | the licence says so, or the source stays private |

## Deferred until something asks for it

Do not start these early. The state names the event that starts each one.

| ID | Work | From | State | Done when |
|---|---|---|---|---|
| LAT-01 | Editor, phases 1 to 6 | [editor](design/modules/editor.md#build-order), [editor UI](design/modules/editor.md#built-in-dear-imgui) | Deferred: placing content by text slows you | each phase works alone; try rounded tiles and the Mac title bar in a throwaway window first |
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
| S0-03, S0-04: `bfrost.py` (design notes rewritten to match, 2026-12-28) | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | dropped 2026-12-28 at your request: CMake presets, CTest and `emcmake` do the work; all kinds pass on Mac and web |
| S0-05: assert, bounds and address canaries | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | in `tests/base/`, run by `test` |
| S0-06: two layer fixtures | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | `bfrost_layer_upward` and `bfrost_layer_outOfOrder` pass |
| S0-07: release with warnings as errors | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | 2026-12-28: both release presets build, `BFROST_WERROR` on by default |
| S0-08: every check seen to fail once | [step 0](design/plan/build-plan.md#step-0-skeleton-and-checks) | 2026-12-28: three canaries, a layer message and an unused variable, planted then undone |
| Accept decisions 1 to 35 | [decisions](design/decisions.md) | the index lists their states |
| Record the other costly decisions | [decisions](design/decisions.md) | 36 to 72 exist; the nine left out are in [decisions](design/decisions.md#what-is-not-listed) |
| Write one design note per module | [base](design/modules/core.md#not-designed) | all 19 modules have one, now grouped by layer; their gaps are rows above |
| Lay out the empty folders | [layout](design/build/layout.md#top-level) | 18 of 19 modules have a folder; `debug` arrives at step 7 |
| Add the documentation checks | [check.py](../.github/scripts/check.py) | they run by hand, and have not run in CI |
| Remove files that are not needed | [start here](design/start-here.md#read-in-this-order) | 16 files are gone, committed on 2026-12-28 |
| OWN-01: sign off the coding conventions | [sign-off](coding-conventions.md#sign-off) | the owner confirmed it on 2026-12-28; the sign-off table is filled in |
| OWN-02: stay on C++20 | [stack](design/research/stack.md#c20-here-c23-in-the-dotfiles-template) | the owner confirmed it on 2026-12-28; [decision 9](design/research/stack.md#decision-c20-for-now) stands |
| OWN-03: borrow nothing from the dotfiles C++ template | [build and ship](design/build/build-and-ship.md#the-c-template-builds-today) | the owner confirmed it on 2026-12-28; build and ship says so |
| OWN-04: 4 spaces, 120 columns | [conventions](coding-conventions.md#language) | the owner confirmed it on 2026-12-28; the conventions say so; the `.clang-format` file is S0-02 |
| REP-03: put the domain model and the diagrams in the architecture page | [architecture](architecture.md) | the page shows them for built code on 2026-12-29 |
| REP-04: make the folder paths in the design match this repository | [layout](design/build/layout.md#top-level) | one answer each on 2026-12-28; `gameEngine/` is no longer a planned path |
| REP-05 and REP-06: ADRs without reasons, and which copy wins | [decisions](design/decisions.md) | the ADR files are gone on 2026-12-28; each decision is kept once, in the note that owns it |
| Merge files that cover one subject | [start here](design/start-here.md) | 324 tracked files became 210 on 2026-12-28; `check.py` passes |
| S0-01: lift the ban on code files | [check.py](../.github/scripts/check.py) | you asked for code on 2026-12-28; a hello world (`samples/minimal`, ahead of step 0) builds and passes its test in the three Mac presets |
| S0-02: the number types have a doctest | [build plan](design/plan/build-plan.md) | `make all` passes, with `tests/base/typesTest.cpp` |
| S1-04: the code rules are in the checks | [build plan](design/plan/build-plan.md) | `make check` passes; each rule fails on its planted fault |
| S1-05: format and static analysis run in the check | [build plan](design/plan/build-plan.md) | `make check` prints `format: clean` and `static analysis: clean` |
| S1-09: `std::format` adds about 214 KB to the web download | [build plan](design/plan/build-plan.md) | [log](design/modules/core.md#decision-logging-through-spdlog) |
| S1-10: every public header compiles alone | [build plan](design/plan/build-plan.md) | a planted header without its include failed `make dev` |
