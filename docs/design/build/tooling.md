---
title: "Tooling: what is built, how, and with which tools"
description: "What the repository builds, the path from make to CMake, what each tooling file does, every tool used and why, and what is not covered."
updatedAt: 2026-12-30
---

# Tooling: what is built, how, and with which tools

> **Context**: What the repository builds, how, and with which tools. CMake details are in [build system](build-system.md). Up: [start here](../start-here.md).

## The short answer

`make` calls `./bfrost`, which only reads the command line. The logic is in `tools/`. It runs CMake to compile and CTest to test. Tried on macOS only, for macOS and web builds. Games and samples are not part of this repository's build ([decision 110](build-system.md#decision-cmake-builds-the-engine-and-the-runtime-only)), and there is no `run` or `ship` command. `install` packages the engine and `bfrostTool`, which builds games: [game tooling](../modules/game-tooling.md).

## What is built

| Thing | From | Becomes | Declared in |
|---|---|---|---|
| engine modules `base`, `math`, `platform`, `renderer`, `scene`, `audio`, `assets`, `application` | `source/engine/<layer>/` | one static library each | `cmake/engine.cmake` |
| shaders | `source/shaders/*.hlsl` | GLSL inside C++ headers, compiled into the raylib adapter | `cmake/engine.cmake` |
| raylib adapter | `source/adapters/raylib/` | a static library, the only one that links raylib | `cmake/engine.cmake` |
| runtime | `source/runtime/` | a static library that reads settings and runs a game | `cmake/engine.cmake` |
| games and samples | `games/`, `samples/` | not built | none |
| tests, canaries, layer checks | `tests/<module>/`, `cmake/tests.cmake` | CTest tests; the layer checks run on native builds only | `cmake/tests.cmake` |
| version stamp | Git | `base/version.h` | `cmake/scripts/version.cmake` |

Test programs go to `bin/<Config>-<system>-<arch>/`, CMake's files to `bin-int/`, and the diagram work files to `build/diagrams/`.

## How a command runs

`make <target>` runs `./bfrost <command>`, which calls a module in `tools/`.

| Command | Steps |
|---|---|
| `setup` | fetch missing submodules; set `core.hooksPath` to `.githooks`; `brew install` the missing tools of the jobs; configure the debug builds of those jobs |
| `all` | `setup` for build, web and check; `format`; `check` |
| `build` | print the profile and platform; fetch missing submodules; `cmake --preset` (through `emcmake` for web); copy `compile_commands.json` to `bin-int/editor/<platform>/`; `cmake --build`, with a check that each public header compiles alone; `ctest --parallel 8`, log in `bin-int/<name>/test.log` |
| `check --quick` | `rules.py`; tooling tests; debug build and tests; diagrams; `lint.sh` |
| `check` | the quick check, then release and dist builds, web debug and dist builds, and `lint.sh web` |
| `format` | `format.sh` |
| `clean` | move `bin/`, `bin-int/` and `build/` to the Trash |

`check --quick` fails when a diagram was redrawn and not staged, except when the `CI` variable is set. `check` and `all` only redraw them.

A commit runs a format check of the staged C++ files and then `check --quick`. A push refuses `master` and runs `check`.

## The tooling files

| Path | Does |
|---|---|
| `Makefile` | one short line per command; calls `./bfrost` |
| `bfrost` | the command line: arguments and errors |
| `tools/project.py` | what gets built: configurations, platforms, output names, the tools of each job |
| `tools/shell.py` | runs other programs |
| `tools/machine.py` | setup and submodules |
| `tools/builder.py` | generate, build, clean |
| `tools/checker.py` | the order of `check` |
| `tools/rules.py` | repository rules: docs, links, rule IDs, secrets, submodules, code rules |
| `tools/diagrams.py` | diagrams of built code, from `clang-uml` through Graphviz |
| `tools/lint.sh` | format check, shell and workflow lint, `clang-tidy` |
| `tools/format.sh` | formats C++, Python and shell |
| `tests/tooling/` | tests of the Python tool |

| Path in `cmake/` | Does |
|---|---|
| `settings.cmake`, `clang.cmake` | C++ version, build kinds, flags, warnings |
| `libraries.cmake` | the libraries in `vendor/` |
| `modules.cmake`, `engine.cmake` | how a module is made; the list of modules |
| `shaders.cmake`, `embedShader.cmake` | HLSL to SPIR-V to GLSL to a header |
| `tests.cmake`, `expectCrash.cmake` | tests and their helpers |
| `version.cmake` | the version stamp |

## Tools

"Here" is what one Mac had on 2026-12-29, from each tool's `--version` and `brew list --versions`. Homebrew installs the newest version, so another machine may differ. "Job" is the `make setup FOR=` value that installs the tool; every setup also does `build`.

| Tool | Why | Job | Here |
|---|---|---|---|
| Xcode command line tools (Apple clang, `clang-format`, Git) | compiler, C++ layout, history | by hand | 21.0.0 |
| Homebrew | installs the rest | by hand | |
| Python | the tool and the checks; standard library only | by hand | 3.10.15; 3.9 or later |
| Make | short command names | command line tools | |
| CMake, CTest | compile, test | build | 4.5.2; 3.28 or later is required |
| Ninja | runs the compile | build | 1.13.2 |
| glslang | HLSL to SPIR-V, and validates it | build | 16.7.0 |
| SPIRV-Cross | SPIR-V to GLSL 330 (Mac) or GLSL ES 100 (web) | build | 1.4.370.0 |
| Emscripten | web builds | web | 7.0.5 |
| LLVM (`clang-tidy`) | static analysis | check | 23.1.8 |
| ShellCheck | lints hooks and scripts | check | 0.12.0 |
| shfmt | formats shell, 4 spaces | check | 3.15.0 |
| Black | formats Python, 120 columns | check | 24.10.0 |
| actionlint | lints the workflow | check | 1.7.12 |
| clang-uml, Graphviz | draw the diagrams; skipped with a message when missing | check | 0.7.0, 16.1.2 |
| `trash` | `clean` moves outputs instead of deleting | comes with macOS | |
| ccache | faster rebuilds; used when installed | not installed by setup | |
| GitHub Actions | the same checks on a server | [workflow](../../../.github/workflows/checks.yml) | never run: no remote |

| Library (submodule in `vendor/`) | Why | Version in its source |
|---|---|---|
| raylib | window, input and drawing ([decision 97](../game/rime-run.md#decision-raylib-does-whatever-it-can)) | 6.2 |
| GLM | vector and matrix types | 1.0.3 |
| spdlog | logging | 1.17.0 |
| inih | INI settings | 63 |
| doctest | C++ tests; not shipped | 2.5.3 |

## What is not covered

- Windows and Linux: never built.
- Building and packaging games is `bfrostTool`'s job, not this tool's ([game tooling](../modules/game-tooling.md)). Nothing runs a game.
- Cooking assets.
- CI: the workflow exists and has never run.
- Versions of the Homebrew tools are not pinned.
- CMake files have no formatter.
- Nothing runs a web build in a browser.
- Leak detection and fuzzing.

Open items are in [TODO](../../TODO.md).

## Git hooks

`make setup` turns on `.githooks/`. Before a commit they refuse unformatted staged C++, then run `./bfrost check --quick`: repository rules, tooling tests, debug build and tests, `bfrostTool` and its tests, diagrams and lint. Before a push they refuse a push to `master` and run `./bfrost check`.

## Decision: the tooling lives in tools/, split by job

Supersedes: [decision 104](build-system.md#decision-a-python-tool-for-everything-but-compiling-and-packaging), for where its logic lives. What the tool does, and CMake's part, stay.

- **What:** `bfrost` is only the command line. The logic is in `tools/`, one file for each job, and the check scripts moved there from `.github/scripts/`. Their tests are in `tests/tooling/`.
- **Why:** you asked on 2026-12-29 for a folder only for tooling, so that what is built and how is easy to read. Rejected: one large `bfrost` file, and scripts under `.github/`, which are run on your Mac and are not GitHub's.
- **How:** `project.py` holds what gets built; the other files read it.
- **Impact:** hooks, the workflow and docs name `tools/`. `black` and `shfmt` now format and check the Python and shell.

## Decision: make reaches every command

- **What:** `make all` sets up build, web and check, formats and runs every check; `build` takes `CONFIG=debug`, `release` or `dist` and says what it builds; there is no `generate`.
- **Why:** you asked on 2026-12-30 for one way in. Rejected: a separate `generate` step, which `setup` and every build already do.
- **How:** the Makefile calls `./bfrost`.
- **Impact:** editor files are written by `setup` and `build`.
