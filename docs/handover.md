---
title: "Handover: brief for the orchestrator taking over Blackfrost"
description: "What the engine is, why it is built this way, how the owner works, what is done, what is open and how to run the next agents."
updatedAt: 2026-12-30
---

# Handover: brief for the orchestrator taking over Blackfrost

> **Context**: You are the orchestrating AI that continues this project. Read this page first, then the files it names. Up: [start here](design/start-here.md).

## 0. Your prompt

You are the **orchestrator** of Blackfrost, a private C++20 game engine. You plan, brief other agents, check their work and talk to the owner. You write code yourself only for very small jobs.

Start like this:

1. Read this page to the end, then [AGENTS.md](../AGENTS.md), the files in [.claude/rules/](../.claude/rules/bfrost/bfrost.md), [decisions](design/decisions.md) and [TODO](TODO.md).
2. Run `git status`. The tree holds a very large set of **uncommitted, unreviewed** work. Treat it as the current product. Do not reset, stash, checkout or clean it.
3. Run `CI=1 make check` once to learn the real state before you change anything.
4. Tell the owner in a few lines what you found, and ask **one** question: what to do next (recommendation in [section 12](#12-what-to-do-next)).

Where this page and the code disagree, the code is the truth; say so and fix the page.

## 1. Hard rules (never break these)

These come from the owner's global and project instructions.

| Rule | Detail |
|---|---|
| Never commit unless asked | The owner reviews file by file. "Until all the files are reviewed, I won't allow it." |
| Staging | You may stage only documentation (`.md`) and test (`tests/`) files; the owner stages the rest. Some non-doc files are already staged from earlier work: do not assume the index is yours |
| Branch | Work on `master` in the main checkout. **No worktrees** in this repository. There is no remote |
| Deleting | Never `rm -rf` or any recursive force delete. Move things to the Trash (`trash <path>`) or remove single named files |
| Secrets | Never read, print, copy or commit passwords, tokens, keys or `.env` values. 1Password is the only secret store; SSH keys stay in its agent |
| Telemetry | Keep telemetry, analytics and crash reporting off |
| Downloads and libraries | Ask before adding a library or downloading anything |
| Git | No force push. Never merge a pull request unless asked. Use `gh` for GitHub |
| Hooks and permissions | If something is blocked, do not work around it; tell the owner |
| Checks | Never bypass or loosen a check (`--no-verify`, disabling a lint) |
| Rule files | Change them only for a decision the owner made, and say so |

## 2. The owner: how to work with them

- **Short and visual.** "I don't read this hell of shit. Just give me the graph." Answer first, then a table or a small diagram. Plain words, one term explained when new.
- **One question at a time**, with your recommendation.
- **They dictate by voice.** Words arrive wrong: "RelayAttach" or "レイリュー" means raylib, "Lumberjack" means Lumberyard, "D3D" may be "3D". Say how you read an unclear word instead of guessing silently.
- **Delegate.** "Do not build everything by yourself. First rule." At most **two** subagents at a time.
- **Every decision** gets a `## Decision:` section (ADR), a number in [decisions](design/decisions.md), a Claude rule where one applies, and updated docs. They noticed when this was skipped.
- **One word for one thing** across the whole codebase. This is a hard rule (NAM-16).
- **Nothing that is not needed.** Remove speculative features.
- **Any broken rule blocks a merge.**
- **Be honest about verification.** Say what was built, what was run, what was not seen on screen.
- They want to **understand** the design. Explain with reasons, and admit when something was wrong.
- They compare with real engines: Hazel first, then Unreal, Unity, Godot, Open 3D Engine (O3DE, the successor of Lumberyard), Flax. Read the documentation instead of relying on memory.
- They push back on design smells quickly ("Why does the engine draw a splash?"). Check the boundary before building.

## 3. What the product is

- **Engine:** Blackfrost. C++20, no exceptions, no RTTI, no raw `new` or `delete`, no `shared_ptr` in engine, runtime or games. macOS and web first. Desktop (Mac) is the focus; web packaging and iOS are parked.
- **First game:** Rime Run, a low-flying jet game in `games/jetFighter/` ([brief](design/game/rime-run.md)). It exists to test the engine. Built: flight, chase camera, terrain, water, sky, crash and restart, boost by flying low, HUD, made-up sounds. Not built: gates, combat, menus.
- **Backend:** raylib 6.2 does window, drawing, sound, compression, behind our own interfaces.
- **Libraries:** git submodules in `vendor/` at release tags: raylib, spdlog, inih, glm, doctest.
- **Tools needed on the Mac:** Apple clang, CMake, Ninja, `glslang`, `spirv-cross`, Homebrew LLVM (`clang-tidy`), `shellcheck`, `shfmt`, `actionlint`, `black`, Emscripten and Node for web checks.

## 4. Architecture

### Layers and programs

| Part | Where | Holds | May use |
|---|---|---|---|
| core | `source/engine/core/` | `base` (types, log, config, assert), `math`, `platform` (window, input, main loop) | core |
| systems | `source/engine/systems/` | `renderer`, `scene` (the world of entities), `audio`, `assets` | core, systems |
| application | `source/engine/application/` | `Game`, `GameContext`, the frame loop, input actions, `Hud`, `ModelLibrary`, `engine.h` | all below |
| adapter | `source/adapters/raylib/` | the only code that includes raylib | implements engine headers |
| runtime | `source/runtime/` | `runtime::Run`: reads settings, creates the engine objects, adds the splash, runs | engine only |
| tooling | `source/tooling/` | `bfrostTool`: compile, test, cook, stage, check, package a game | the installed engine |
| game | `games/<name>/` | rules, input, its HUD text, shaders, assets, tests | the engine's public headers only |

Each module keeps public headers in `include/<module>/` and everything else, private headers included, in `src/`. The test for a header: does code outside this folder need it?

`cmake/engine.cmake` lists the modules and every dependency between them in one place; `cmake/modules.cmake` refuses an upward or undeclared dependency.

### Who creates what

The engine declares `platform::Window::Create`, `renderer::Renderer::Create`, `audio::Audio::Create`, `assets::Inflate` and `assets::Deflate`; the raylib adapter defines them and CMake links it. So the runtime and games never include raylib or an adapter header. The owner explicitly chose to keep the adapter hidden.

### Start-up and one frame

1. `games/jetFighter/src/mainModule.cpp` calls `bfrost::runtime::Run("Rime Run", CreateJetFighter())`.
2. `source/runtime/src/run.cpp` reads `config/engine.ini` then `config/user.ini`, opens the window, builds the `Services` (window, renderer, audio, asset pack `assets.pack`).
3. In `release` and `dist` the runtime wraps the game in a `Splash` (a `Game` that draws 5 seconds of animation, then forwards every call). `debug` skips it.
4. `application::Application::Run` owns the loop: poll input, `OnUpdate(context, seconds)` once per drawn frame (longest step `time.maxFrameSeconds`), draw the world, `OnDrawOverlay`, `OnDrawHud`.

The loop stays in the engine; the runtime is **thin** (owner: "Yes, keep thin").

### The game's view of the engine

`application/game.h`: `Game` has `Shaders`, `OnStart`, `OnUpdate`, `OnDrawOverlay`, `OnDrawHud`. `GameContext` has `World`, `Input`, `Renderer`, `Audio`, `Assets`, `Camera`, `Models`. Decision 117 says the game should in the end call only models, sounds, land, camera and HUD calls, and `Renderer`, `Assets` and `Camera` leave the context. That is **half built** (see section 9).

## 5. Building and testing the engine

`make` calls `./bfrost`, which only parses commands; the logic is Python in `tools/`.

| Command | Does |
|---|---|
| `make all` | set up, format, run every check |
| `make check` | rules, tool tests, format, lint, Debug, Release, Dist, both web builds, all tests |
| `make build CONFIG=debug` | one configuration (`release`, `dist`, `PLATFORM=web`) |
| `make install` | write the engine package and `bfrostTool` to `build/sdk/` |
| `make format`, `make clean` | format; move outputs to the Trash |

Run the full gate as CI does:

```bash
CI=1 make check
```

Build kinds: `debug`; `release` (optimised, asserts and trace logs kept); `dist` (optimised, both removed, what players get).

## 6. Building a game: `bfrostTool`

```bash
make install
```

```bash
build/sdk/bin/bfrostTool test games/jetFighter
```

```bash
build/sdk/bin/bfrostTool package games/jetFighter
```

```bash
open games/jetFighter/dist/RimeRun.app
```

A game folder holds `game.json` (`name`, `engine`), `src/` with `mainModule.cpp`, and optionally `assetsSrc/`, `shaders/`, `config/`, `tests/`. It has **no build file**.

| Step | What happens |
|---|---|
| install | the engine's CMake writes headers, libraries, shader tools and CMake package files to `build/sdk/` (`cmake/install.cmake`) |
| configure, compile | the one generic `cmake/game/CMakeLists.txt` finds that package and builds the game into the game's `build/` |
| cook | `assetsSrc/` becomes `assets.pack` (`.obj` and `.mtl` colours become `.mesh`) |
| stage, check | only listed files; refuses keys, `.env*`, `user.ini`, links, home-folder paths, missing licence or version stamp, a program without the splash marker |
| package | `dist/<Name>.app` and a zip; unsigned |

Full design: [game tooling](design/modules/game-tooling.md). Not built: web (T5), an editor Ship button (T6), a CI job for the test game, signing, a per-game icon, game vertex shaders.

### How we got here (do not reopen without the owner)

1. The owner removed games from the engine's CMake (decision 110): games here are only for testing.
2. They asked for an engine-owned build tool, as Unity and Unreal have (124).
3. They said "No CMake at all" (126), after being told Unreal and Unity use their own tools.
4. After O3DE and Godot were compared they reversed it: CMake is fine if **hidden, generic and never tied to the core engine** (127).
5. They then asked for game-build CMake **completely isolated** from the engine's (129): `cmake/game/`, rule CMK-22, checked by `tools/rules.py`.

## 7. Decisions

Full text of each is in the note that owns it; [decisions](design/decisions.md) links all 129. Never rewrite an accepted decision: add a new one that replaces it.

### The newest, 2026-12-30 (read these)

| No. | Decision | Why | Rule | State |
|---|---|---|---|---|
| 110 | CMake builds the engine and runtime only | a game is not part of the engine | | built |
| 111 | Braces on their own line | owner's choice | | built |
| 112 | Keep only what current work uses | too much was speculative | | built |
| 113 | Code over a library lives in `source/adapters/` | raylib was spread over four modules; "backend" would clash with a future server, "drivers" confused | FIL-16 | built |
| 114 | Private headers stay in `src/` beside their `.cpp` | only shared contracts are public | FIL-02 | built |
| 115 | Splash is added by the runtime, `release` and `dist` | the engine must not draw a splash | BRD-03, FIL-17 | built, not watched |
| 116 | Runtime and games call only the engine; CMake picks the adapter | swapping raylib touches one folder | FIL-16 | built |
| 117 | A game calls only the engine calls listed in app | a game holds rules and input, not mesh or camera maths | FIL-18 | **partly built** |
| 118 | Settings are read with inih's `INIReader` | less code of our own; a bad value now falls back **silently** | TYP-23 | built |
| 119 | Mouse and keyboard only | nothing needs a gamepad | bfrost.md | built |
| 120 | One word for one thing | three names meant one renderer | NAM-16 | built |
| 121 | `make` reaches every command | one entry point | PY-02 | built |
| 122 | Format like Hazel | owner likes its spacing | | **not built** |
| 123 | `LoadFromFile` and `LoadFromMemory` | `Load` and `Read` were not intuitive | | **not built** |
| 124 | A game is a separate project the engine's tool builds | as other engines | | built for Mac |
| 125 | `config/engine.ini` may hold comments | people edit it by hand | ENG-05 | built |
| 126 | No CMake for games | | | replaced by 127 |
| 127 | Hidden generic CMake against the installed engine | no CMake of our own to write; engine stays untied | | built |
| 128 | `bfrostTool` is its own build against the installed engine | the engine's build must not name the tool | | built |
| 129 | Game build has its own CMake | keeps engine CMake clean | CMK-22 | built |

### Earlier ones that shape the code

| Theme | Choices |
|---|---|
| Language | C++20, no exceptions or RTTI (10), no `shared_ptr` in engine (24), no `[[nodiscard]]`, access always written (93), no comments in code (ENG-05) |
| Names | `PascalCase` types and functions, `camelCase` files and locals (29, 33, 73), namespace `bfrost` (75), engine calls into a game start with `On` (81) |
| Libraries | raylib does whatever it can, behind our interfaces (97); every library a submodule (78); CMake never downloads (92, 104) |
| Loop and limits | one update per drawn frame (88); no fixed limits, tunable values are settings (89) |
| Data | own small component storage (15), a default id names nothing (94), adding during a loop is allowed (100), packs are converted, compressed, scrambled, not encrypted (108) |
| Process | tooling in Python in `tools/` (104, 106); Debug, Release, Dist as Hazel (103); checks in Git hooks (95); no review step |

Decisions 36 to 87 are mostly **Proposed**, not agreed. Do not present them as settled.

## 8. Code standards you must brief every agent with

- Test first: see the new test fail. Arrange, act, assert, split by blank lines. Cover empty, limit, unknown id, broken input. A test for existing code is proved by breaking the code once.
- No comments in code or configuration, except CMake file headers and one line per CMake function, `.clang-format` and `.clang-tidy` section comments, `engine.h` group comments, and `config/engine.ini`.
- No allocation, string building or virtual call per object in a frame.
- Treat every file, message, save and network byte as untrusted.
- Log with `BFROST_LOG_*`; never print.
- `public:` or `private:` in every class; variables in a last `private:` section.
- New module: one line in `cmake/engine.cmake` with its `DEPENDS`. No CMake file sits in an engine code folder.
- Docs change with behaviour, `updatedAt` bumped, unbuilt things say "designed" or "not built".

## 9. State of the work on 2026-12-30

### Repository

- Two commits: `db5606a initial`, `c17bd0b changes`. **Everything since is uncommitted**, roughly 230 changed paths, part staged, part not, about 20 untracked (all of `source/tooling/` and `cmake/game/` among them).
- `git config core.hooksPath` is `.githooks`; `agents.allowMainCheckout` is `true`, set by the owner.
- `.githooks/pre-commit` checks formatting of staged C++ and then runs `./bfrost check --quick` on the working tree.

### Last verification

- `CI=1 make check` passed after `bfrostTool` was built: 317 files pass the rules, engine tests Debug 23/23, Release 23/23, Dist 22/22, web Debug 21/21, web Dist 20/20, tool tests 4/4, format, scripts and static analysis clean.
- Only documentation and rule text changed afterwards; `tools/rules.py` passed.
- `bfrostTool test` and `package` ran; `RimeRun.app` stayed running for 6 seconds with no warnings.

### Never verified

- Nobody has watched the packaged app: picture, sound, input, splash.
- Nothing was run in a browser after the recent changes.
- The app was not opened by double click in Finder.
- Windows and Linux were never built.

### Done this session

One-word renames; gamepad removed; splash moved to the runtime; raylib moved to `source/adapters/`; engine `Create` calls; models by name; HUD widgets; `Look` renamed to `GameShaders`; `INIReader` for settings; `make install`; `bfrostTool` for Mac; `tools/packer.py` replaced by the C++ cooker; docs deduplicated; two old plan files moved to the Trash.

## 10. Open work

[TODO](TODO.md) is the record. The rows that matter now:

| ID | Work | State |
|---|---|---|
| RV-27 | Owner reviews and commits | **the most important**; everything piles on it |
| RV-31 | Web package (T5), editor button (T6), CI job | open |
| RV-15 | Sounds, land and camera behind engine calls; then drop `Renderer`, `Assets`, `Camera` from `GameContext` | needs owner: sound files; are flame and trees model files or simple shapes; what does `place` return |
| RV-06 | Classes (`Settings`, a runtime start-up class); interfaces only with two implementations or a test double | approved, not built |
| RV-07 | Rename module `scene` to `world` | approved, not built |
| RV-08, R-17 | Split `Renderer` (3D and 2D); draw the world with one call, not one virtual call per object | approved, not built |
| RV-11 | Trim `tools/` (merge `shell.py`, `format.sh`; shrink `rules.py`, `diagrams.py`) | approved, partly done |
| RV-29 | `LoadFromFile`, `LoadFromMemory` | approved, not built |
| RV-30 | Hazel formatting: braces stay, no indent change, blank lines inside namespaces, short functions in a class on one line, no `// namespace` closers | approved, **do last**: it touches every file |
| RV-16 | See the splash on Mac and web | open |
| RR-09 onward | Gates, ghost, guns, enemies, missiles, menus | their "Blocked: game build system" state is stale for Mac |

### Waiting for the owner's answer

1. **HUD:** the engine's `Hud` has `Text`, `Rect`, `Bar` and nine screen anchors. The owner found it game-specific. Recommendation given: remove `Bar` (only the jet's boost uses it), rename `Hud` to `Canvas`. Not answered. The splash does not draw with these tools; the jet game is the only user.
2. RV-10 (sounds from numbers or files), RV-12 (is `Services` needed), RV-14 (which audio settings).

## 11. Traps, known wrong spots and past mistakes

### Stale or conflicting text to fix

- [Layout](design/build/layout.md) still says there is only one `CMakeLists.txt`, and its tree of what exists omits `source/tooling/`, `cmake/game/` and `cmake/install.cmake`.
- [Game tooling](design/modules/game-tooling.md): the first decision's impact says the engine's CMake builds the tool (128 replaced that), and decision 129's impact says CMK-01 does not allow the game build file (CMK-22 and CMK-01 now do).
- [cmake rules](../.claude/rules/bfrost/cmake.md): the exception table row for CMK-01 about `games/*/` root files is from before `bfrostTool`.
- The Rime Run rows in [TODO](TODO.md) still say the game build system is parked.
- `config/engine.ini` sets every log channel to `trace`, which the owner changed by hand; it overrides the build's default. Do not revert it.

### Mistakes made, so you do not repeat them

| Mistake | Lesson |
|---|---|
| Put the splash inside the engine | ask "is this the engine's job?" before adding to it |
| Let the runtime call raylib | runtime and games call only the engine |
| Said Hazel had no runtime; its docs show `Hazel-Runtime` | read the documentation, state what is unconfirmed |
| Took decisions without ADR, rule and docs | do all three in the same change |
| A subagent reported `make check` passing; it failed on Python formatting | **run the check yourself** |
| Gave a temporary CMake file outside the repo as "how to build the game" | the tool is the way now |

## 12. What to do next

Recommended order:

1. Help the owner **review and commit** what exists, in small groups (rename, gamepad, adapters, splash, tooling, docs). Without this every later diff gets harder.
2. Have the owner **watch the app** and fix what they see.
3. Answer the HUD question, then RV-07, RV-29 and RV-08 with R-17.
4. RV-15 once the sound and land questions are answered.
5. Rime Run gates (RR-09), now that a game can be built.
6. Web packaging (T5) when the owner unparks web.
7. RV-30 formatting last.

## 13. How to orchestrate here

- One writer per set of files. A second agent may read: audits, research, review.
- At most two subagents at once. Wait for their reports; do not read their transcripts.
- A brief must hold: the owner's words quoted, scope and out of scope, files to read, the rules of section 1 and 8, what "done" means, and the report format (table of done, not done, verified how).
- A subagent cannot grant permission and may rightly refuse to edit rule files on a relayed message; do that edit yourself when the owner's decision is clear.
- Verify every report: `git status`, `git diff`, `CI=1 make check`, and run the thing.
- Then report to the owner in a few lines and a table, and ask one question.

## 14. Reading map

| For | Read |
|---|---|
| all rules | [AGENTS.md](../AGENTS.md), [bfrost rules](../.claude/rules/bfrost/bfrost.md), [engineering](../.claude/rules/engineering.md), [git](../.claude/rules/git.md), [documentation](../.claude/rules/documentation.md) |
| the design | [start here](design/start-here.md), [architecture](architecture.md), [layout](design/build/layout.md) |
| the loop, game API, splash | [app](design/modules/app.md) |
| building | [build system](design/build/build-system.md), [tooling](design/build/tooling.md), [game tooling](design/modules/game-tooling.md) |
| the game | [Rime Run](design/game/rime-run.md) |
| style | [coding conventions](coding-conventions.md), `.clang-format`, `.clang-tidy` |
