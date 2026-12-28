---
title: "Decisions: what is chosen and what is open"
description: "Every costly choice with its state, the choices still open, and the default used until you decide."
updatedAt: 2026-12-29
---

# Decisions: what is chosen and what is open

> **Context**: Every costly choice with its state, the choices still open, and the default used until you decide. Up: [start here](start-here.md).

## The short answer

This page lists every costly decision. Its text is kept once, as a `## Decision:` section with What, Why, How and Impact, in the note that owns the subject. The table links to it.

| State | Means |
|---|---|
| Accepted | you chose it |
| Proposed | recommended, and waits for you |
| While away | taken for you; you can undo it |

1 to 35 were accepted on 2026-12-27; 11, 12 and 30 are superseded, and any other can be. 36 to 87 were recorded on 2026-12-28, and most are Proposed. 88 to 91 were chosen on 2026-12-29.

## Records

| ID | Decision | State | Recorded |
|---|---|---|---|
| 1 | [Three layers, one target per module](../architecture.md#decision-three-layers-one-target-per-module) | Accepted | 2026-12-27 |
| 2 | [The renderer receives a render frame](../architecture.md#decision-the-renderer-receives-a-render-frame) | Accepted | 2026-12-27 |
| 3 | [One GPU boundary, WebGPU behind it](../architecture.md#decision-one-gpu-boundary-with-webgpu-behind-it) | Accepted | 2026-12-27 |
| 4 | [Games are separate projects](../architecture.md#decision-games-are-separate-projects) | Accepted | 2026-12-27 |
| 5 | [Values first, one owner, handles](../architecture.md#decision-values-first-one-owner-handles-between-modules) | Accepted | 2026-12-27 |
| 6 | [CMake with a Python front script](build/build-and-ship.md#decision-cmake-with-a-python-front-script) | Accepted | 2026-12-27 |
| 7 | [Four platforms early, two later](build/build-and-ship.md#decision-four-platforms-early-two-later) | Accepted | 2026-12-27 |
| 8 | [Small 2.5D game first](start-here.md#decision-a-small-25d-game-first) | Superseded by 80 | 2026-12-27 |
| 9 | [C++20](research/stack.md#decision-c20-for-now) | Accepted | 2026-12-27 |
| 10 | [No exceptions, no RTTI](../coding-conventions.md#decision-no-exceptions-and-no-rtti) | Accepted | 2026-12-27 |
| 11 | [kebab-case files](../coding-conventions.md#decision-kebab-case-files) | Superseded by 30 | 2026-12-27 |
| 12 | [Dependency table as code](build/build-system.md#decision-the-dependency-table-is-code) | Superseded by 74 | 2026-12-27 |
| 13 | [Renderer knows data, not assets](modules/renderer.md#decision-the-renderer-knows-data-not-assets) | Accepted | 2026-12-27 |
| 14 | [Paths swap at run time, renderers at link time](modules/renderer.md#decision-paths-switch-at-run-time-renderers-at-link-time) | Accepted | 2026-12-27 |
| 15 | [Own component storage](modules/world.md#decision-our-own-small-component-storage) | Accepted | 2026-12-27 |
| 16 | [Saves hold chosen state, as JSON](modules/services.md#decision-saves-hold-chosen-state-as-json) | Accepted | 2026-12-27 |
| 17 | [Libraries chosen and rejected](research/stack.md#decision-libraries-chosen-and-rejected) | Accepted | 2026-12-27 |
| 18 | [Own pack container, standard codecs](modules/formats.md#decision-our-own-container-standard-codecs) | Accepted | 2026-12-27 |
| 19 | [No encryption or DRM](modules/formats.md#decision-no-encryption-or-drm) | Accepted | 2026-12-27 |
| 20 | [Gate on counts, watch times](build/performance.md#decision-gate-on-counts-watch-times) | Accepted | 2026-12-27 |
| 21 | [Logging through spdlog](modules/core.md#decision-logging-through-spdlog) | Accepted | 2026-12-28 |
| 22 | [Positions are a cell and an offset](build/performance.md#decision-positions-are-a-cell-and-an-offset) | Accepted | 2026-12-27 |
| 23 | [Rules before features](plan/build-plan.md#decision-rules-before-features) | Accepted | 2026-12-27 |
| 24 | [No shared ownership in the engine](modules/memory-and-limits.md#decision-no-shared-ownership-in-the-engine) | Accepted | 2026-12-27 |
| 25 | [Everything has a maximum](modules/memory-and-limits.md#decision-everything-has-a-maximum) | Superseded by 89 | 2026-12-27 |
| 26 | [One overlay, shared with the editor](modules/debug.md#decision-one-overlay-shared-with-the-editor) | Accepted | 2026-12-27 |
| 27 | [Editor runs the game in its process](modules/editor.md#decision-the-editor-runs-the-game-in-its-own-process) | Accepted | 2026-12-27 |
| 28 | [Play restores a snapshot](modules/editor.md#decision-play-restores-a-snapshot) | Accepted | 2026-12-27 |
| 29 | [PascalCase names, no prefixes](../coding-conventions.md#decision-pascalcase-names-no-prefixes) | Accepted | 2026-12-27 |
| 30 | [PascalCase C++ files and module folders](../coding-conventions.md#decision-pascalcase-c-files-and-module-folders) | Superseded by 73 and 33 | 2026-12-27 |
| 31 | [`.h` headers hold only the contract](../coding-conventions.md#decision-h-headers-that-hold-only-the-contract) | Accepted | 2026-12-27 |
| 32 | [The log is the one singleton](../coding-conventions.md#decision-the-log-is-the-one-singleton) | Accepted | 2026-12-27 |
| 33 | [camelCase folders](../coding-conventions.md#decision-camelcase-folders) | Accepted | 2026-12-27 |
| 34 | [One CMakeLists.txt, every target under cmake/](build/build-system.md#decision-one-cmakeliststxt-every-target-under-cmake) | Accepted | 2026-12-27 |
| 35 | [The engine is named Blackfrost](assets/brand.md#decision-the-engine-is-named-blackfrost) | Accepted | 2026-12-27 |
| 36 | [Commands and type descriptions sit below the editor](modules/editor.md#decision-commands-and-type-descriptions-sit-below-the-editor) | Proposed | 2026-12-28 |
| 37 | [Scenes are versioned JSON, shipped as data packs](modules/world.md#decision-scenes-are-versioned-json-shipped-as-data-packs) | Proposed | 2026-12-28 |
| 38 | [What the engine will not do](start-here.md#decision-what-the-engine-will-not-do) | Proposed | 2026-12-28 |
| 39 | [One set of units and axes](modules/core.md#decision-one-set-of-units-and-axes) | Proposed | 2026-12-28 |
| 40 | [Light is computed in linear space](modules/renderer.md#decision-light-is-computed-in-linear-space) | Proposed | 2026-12-28 |
| 41 | [Budgets are set before features](build/performance.md#decision-budgets-are-set-before-features) | Proposed | 2026-12-28 |
| 42 | [Every file and message is untrusted](build/safety-and-testing.md#decision-every-file-and-message-is-untrusted) | Proposed | 2026-12-28 |
| 43 | [Every stored format carries a version](modules/formats.md#decision-every-stored-format-carries-a-version) | Proposed | 2026-12-28 |
| 44 | [Saves and settings are separate, versioned files](modules/services.md#decision-saves-and-settings-are-versioned-files) | Proposed | 2026-12-28 |
| 45 | [Fixed time steps and one seeded generator](modules/app.md#decision-fixed-time-steps-and-one-seeded-generator) | Superseded by 88 for the time steps | 2026-12-28 |
| 46 | [Input is named actions, and the app has states](modules/app.md#decision-input-is-named-actions-and-the-app-has-states) | Proposed | 2026-12-28 |
| 47 | [Text is UTF-8 and looked up by key](modules/app.md#decision-text-is-utf-8-and-looked-up-by-key) | Proposed | 2026-12-28 |
| 48 | [Nothing leaves without consent](modules/core.md#decision-one-log-and-nothing-leaves-without-consent) | Proposed | 2026-12-28 |
| 49 | [Public headers live apart from sources](build/layout.md#decision-public-headers-live-apart-from-sources) | Proposed | 2026-12-28 |
| 50 | [Develop and release](build/build-system.md#decision-develop-and-release) | Accepted | 2026-12-28 |
| 51 | [Releases are numbered and kept](build/build-and-ship.md#decision-releases-are-numbered-and-kept) | Proposed | 2026-12-28 |
| 52 | [The script holds no build knowledge](build/build-system.md#decision-the-script-holds-no-build-knowledge) | Proposed | 2026-12-28 |
| 53 | [Prebuilt Dawn, source SDL3, installed shader tools](research/stack.md#decision-prebuilt-dawn-source-sdl3-installed-shader-tools) | Shader tools stand; rest superseded by 78 | 2026-12-28 |
| 54 | [Web memory is fixed per platform](build/performance.md#decision-web-memory-is-fixed-per-platform) | Proposed | 2026-12-28 |
| 55 | [Memory goes through named, counted resources](build/safety-and-testing.md#decision-counters-catch-leaks-sanitisers-confirm) | Proposed | 2026-12-28 |
| 56 | [GPU ids and a fixed, small surface](modules/gpu.md#decision-ids-and-a-fixed-small-surface) | Proposed | 2026-12-28 |
| 57 | [One platform class, SDL on both targets](modules/platform.md#decision-one-class-sdl-for-window-and-input-on-both-targets) | Proposed | 2026-12-28 |
| 58 | [A small subset of C++20](../coding-conventions.md#decision-a-small-subset-of-c20) | Proposed | 2026-12-28 |
| 59 | [Forward lighting for sprites](plan/goals-and-graphics.md#decision-forward-lighting-for-sprites) | Proposed | 2026-12-28 |
| 60 | [C++ everywhere, Emscripten for the web](research/stack.md#decision-c-everywhere-emscripten-for-the-web) | Proposed | 2026-12-28 |
| 61 | [Shaders are written in HLSL](research/stack.md#decision-shaders-are-written-in-hlsl) | Proposed | 2026-12-28 |
| 62 | [GLM is the one library in public headers](build/layout.md#decision-glm-is-the-one-library-in-public-headers) | Proposed | 2026-12-28 |
| 63 | [Clang on every platform](build/safety-and-testing.md#decision-clang-on-every-platform) | Proposed | 2026-12-28 |
| 64 | [The main thread owns the scene and the GPU](../architecture.md#decision-the-main-thread-owns-the-scene-and-the-gpu) | Proposed | 2026-12-28 |
| 65 | [Assets have stable ids and load in the background](modules/assets.md#decision-assets-have-stable-ids-and-load-in-the-background) | Proposed | 2026-12-28 |
| 66 | [glTF is the only 3D input, made in Blender](modules/assets.md#decision-gltf-is-the-only-3d-input-made-in-blender) | Accepted | 2026-12-28 |
| 67 | [Sprites blend premultiplied, in gamma space for now](modules/renderer.md#decision-sprites-blend-premultiplied-in-gamma-space-for-now) | Proposed | 2026-12-28 |
| 68 | [Components are registered by hand, as type-erased records](modules/world.md#decision-components-are-registered-by-hand-as-type-erased-records) | Proposed | 2026-12-28 |
| 69 | [Box2D for 2D physics](modules/world.md#decision-box2d-for-2d-physics) | Proposed | 2026-12-28 |
| 70 | [Luau for gameplay scripts, when scripts are needed](research/stack.md#decision-luau-for-gameplay-scripts-when-scripts-are-needed) | Accepted; building it is deferred | 2026-12-28 |
| 71 | [The editor is built with Dear ImGui](modules/editor.md#decision-the-editor-is-built-with-dear-imgui) | Accepted | 2026-12-28 |
| 72 | [Every game shows the Blackfrost splash](modules/app.md#decision-every-game-shows-the-blackfrost-splash) | Proposed; the headless exception too | 2026-12-28 |
| 73 | [camelCase C++ files](../coding-conventions.md#decision-camelcase-c-files) | Accepted | 2026-12-28 |
| 74 | [Module order replaces the dependency table](build/build-system.md#decision-the-module-order-replaces-the-dependency-table) | Accepted | 2026-12-28 |
| 75 | [The namespace is bfrost](../coding-conventions.md#decision-the-namespace-is-bfrost) | Accepted | 2026-12-28 |
| 76 | [Visual Studio layout](../coding-conventions.md#decision-visual-studio-layout) | Accepted | 2026-12-28 |
| 77 | [Engine settings in INI files](modules/core.md#decision-engine-settings-in-ini-files) | Accepted | 2026-12-28 |
| 78 | [Every third-party library is a submodule](research/stack.md#decision-every-third-party-library-is-a-submodule) | Accepted | 2026-12-28 |
| 79 | [Code in source/, in core, systems and application layers](build/layout.md#decision-code-in-source-three-layers) | Accepted | 2026-12-28 |
| 80 | [A jet fighter game first, with 3D meshes](start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes) | Accepted | 2026-12-28 |
| 81 | [The engine's calls into a game start with On](modules/app.md#decision-the-engines-calls-into-a-game-start-with-on) | Accepted | 2026-12-28 |
| 82 | [Iterations driven by the game's code](plan/build-plan.md#decision-iterations-driven-by-the-games-code) | Accepted | 2026-12-28 |
| 83 | [Build only what a feature uses](plan/build-plan.md#decision-build-only-what-a-feature-uses) | Accepted | 2026-12-28 |
| 84 | [SIMD in math through GLM](modules/core.md#decision-simd-in-math-through-glm) | Accepted | 2026-12-28 |
| 85 | [No check asks for a marker comment](build/safety-and-testing.md#decision-no-check-asks-for-a-marker-comment) | Accepted | 2026-12-28 |
| 86 | [Ship a game first, own the parts later](plan/build-plan.md#decision-ship-a-game-first-own-the-parts-later) | Accepted | 2026-12-28 |
| 87 | [raylib under platform for now](modules/app.md#decision-raylib-under-platform-for-now) | Accepted | 2026-12-28 |
| 88 | [One update each drawn frame](modules/app.md#decision-one-update-each-drawn-frame) | Accepted | 2026-12-29 |
| 89 | [No fixed limits; tunable values are settings](modules/memory-and-limits.md#decision-no-fixed-limits-tunable-values-are-settings) | Accepted | 2026-12-29 |
| 90 | [The top layer is `application`, with one header for all of it](build/layout.md#decision-the-top-layer-is-application-with-one-header-for-all-of-it) | Accepted | 2026-12-29 |
| 91 | [Diagrams of built code are generated](modules/app.md#decision-diagrams-of-built-code-are-generated) | Accepted | 2026-12-29 |

## Choices you still have to make

The design works with the default until you choose.

| Choice | Default until then | Needed by |
|---|---|---|
| The jet game's camera: side view or behind the jet | side view ([decision](start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes)) | step 4 of the [build plan](plan/build-plan.md) |
| Single player or multiplayer | single player | before `scene` |
| Analytics and crash reports | none sent | before the first public release |
| Languages the game ships in | English | before the first game UI |

Your weekly hours are also unknown, so no step has a date.

Also open, each without a default that blocks a step:

- Should game one defer the on-screen overlay, Basis texture compression and meshoptimizer until a measurement asks? A review advised it; the scope is unchanged until you decide.
- Does Dawn draw on an Android phone? Not tried.
- Which gaps under "Not designed" in the module notes must close before their step?

## Defaults for open technical choices

Every row is a **Default, not yet confirmed by the owner**; work proceeds on it. To confirm or change, edit the row and its linked note.

| Choice | Default | Why | How to change it |
|---|---|---|---|
| Art style | realistic materials (PBR) on 3D models for the jet game; painted or pixel sprites stay possible per texture | you asked for PBR and sun reflections | [the jet game](start-here.md#decision-a-jet-fighter-game-first-with-3d-meshes) |
| Lighting timing | one sun light and PBR in iteration 4; shadows and post effects after step 10 | the jet game needs light early, and step 10 brings phone measurements | [order of work](plan/build-plan.md#order-of-work-the-jet-game-first) |
| Weakest phone | the iPhone already measured | it is the only phone with numbers | name another phone and measure the budgets on it |
| Target tiers | Low for the weakest phone, Medium for a recent phone, High for desktop | one tier for each class of device | edit the [tier table](plan/goals-and-graphics.md#quality-tiers); `game.json` picks the starting tier |
| Performance targets | the proposed [goals](plan/goals-and-graphics.md#the-six-goals), [budgets](build/performance.md#budgets) and tier values | a check needs a number before anything is measured | change the number where it is stated, with the measurement that justifies it |
| Shader compiler | keep glslang 16.7.0 pinned, then naga; trial Slang at step 3, and DXC with Tint if Slang fails | it works today, and Slang writes WGSL and has macOS builds | swap the compiler inside `source/tools/shaderCompiler` |
| RmlUi WebGPU renderer | do not write it; game one draws its interface with sprites and text | game one needs few menus | reconsider past about five [menu screens](modules/app.md#game-ui) |
| Physics library | Box2D for game one; tile movement stays our own code; Jolt waits for 3D physics | game one needs only 2D physics, and Box2D is small | decide before step 8; the library stays private to `physics` |

None of these blocks steps 0 to 7. A choice is needed by: shader compiler, step 3; art style, step 4; game UI library, step 7; physics library, step 8; weakest phone, tiers and targets, step 10; lighting, after step 10. Windows and Linux wait for a machine or CI at step 11.

## Fixes not yet confirmed

Each settles a contradiction between notes and is **not yet confirmed by the owner**. One was confirmed on 2026-12-28 and has left the table: the engine stays on C++20 ([why, and what moving takes](research/stack.md#c20-here-c23-in-the-dotfiles-template)).

| Contradiction | Choice |
|---|---|
| `Engine` held `Platform` by value | `Engine` holds the `unique_ptr` that `Create` returns ([application](modules/app.md#engine-ownership)) |
| Six `platform` headers, one class | `platform.h`, `types.h` and `limits.h` ([platform](modules/platform.md#public-headers)) |
| Job dependencies with no signatures | no dependencies or barriers in `Scheduler` ([jobs](modules/core.md#ordering)) |
| Animation on fixed steps, run after `Update` | `bindings` advances clips in each fixed step, and `animation` never uses `scene` ([loop](modules/app.md#the-loop)) |
| A game could not register components | type-erased records in `reflect`, filled by `scene` ([world](modules/world.md#the-world)) |
| The splash used effects the renderer lacks | prepared images; no blur; the sweep is 12 frames ([splash](modules/app.md#how-it-is-drawn)) |
| Splash must always show, tests need to reach the game | skipped only when headless ([checks](modules/app.md#splash-state-and-checks)) |
| World units in metres, camera height in pixels | metres, with `PixelsPerMetre` default 100 ([renderer](modules/renderer.md#the-data-types)) |
| The Low tier had no tone map in one note and a 16-bit target with one in others | Low draws 8-bit colour with no tone map; Medium and High keep 16-bit and tone mapping. It changes how the weakest phone looks ([tiers](plan/goals-and-graphics.md#quality-tiers)) |
| `bindings` sample row without `animation` | the row lists `animation` ([layout](build/layout.md#who-may-depend-on-whom)) |

## Taken on your behalf, 2026-12-27

You asked for the open items to be completed, so these follow the recommendation. Change any of them before its step.

| Choice | Taken | Step |
|---|---|---|
| Web checks that need a graphics chip, window or storage | browser pages run by hand; Node runs only pure tests | 2 |
| Sprite colour in the minimal engine | textures are sampled without sRGB decoding and blended in gamma space, until the tone-map pass exists | 4 |
| Transparency | premultiplied alpha | 3 |
| Compressed textures | later, not in steps 4 and 5 | after 10 |

The four product choices in [open choices](#choices-you-still-have-to-make) keep their defaults: a sample game, single player, no analytics, English.

## What is not listed

The table holds every choice that is costly to reverse. These nine `## Decision:` sections have no number because they are cheap to change. Each is **Proposed**.

| Section | Why it has no number |
|---|---|
| [Patterns only where they earn their place](../architecture.md#decision-patterns-only-where-they-earn-their-place) | a review habit; no interface depends on it |
| [Depth follows change, not tidiness](build/layout.md#decision-depth-follows-change-not-tidiness) | folders can move; the CMake lists follow |
| [Fix the sanitiser build first](research/web-trial.md#decision-fix-the-sanitiser-build-first) | about the old trial only |
| [Warnings are errors only when the engine is built alone](build/build-system.md#decision-warnings-are-errors-only-when-the-engine-is-built-alone) | one CMake default |
| [Simple inside, strict at the edges](build/performance.md#decision-simple-inside-strict-at-the-edges) | a way of working; the boundaries have their own records |
| [Prove each check with a planted fault](build/safety-and-testing.md#decision-prove-each-check-with-a-planted-fault) | a way of testing; [23](plan/build-plan.md#decision-rules-before-features) records the order |
| [Numbers are always on](modules/core.md#decision-numbers-are-always-on) | one build switch |
| [Picture quality is bought inside the frame budget](plan/goals-and-graphics.md#decision-picture-quality-is-bought-inside-the-frame-budget) | a way of working; the budgets are in 41 |
| [The code is a local Git repository](build/build-and-ship.md#decision-the-code-is-a-local-git-repository) | adding a remote is easy |

Art style, lighting time, weakest phone, tiers, tiles and the game UI library also have no number. Each is a **Default, not yet confirmed by the owner** ([defaults](#defaults-for-open-technical-choices)).

## Changing a decision

Never rewrite an accepted decision. Instead:

1. Keep the old section.
2. Write the new one with a `Supersedes:` line under it.
3. Give it the next number here, and mark the old row "Superseded by" that number.
