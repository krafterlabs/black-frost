---
title: "Tooling: what is built, how, and with which tools"
description: "What the repository builds, the path from make to CMake, what each tooling file does, every tool used and why, and what is not covered."
updatedAt: 2027-01-02
---

# Tooling: what is built, how, and with which tools

> **Context**: What the repository builds, how, and with which tools. CMake details are in [build system](build-system.md). Up: [start here](../start-here.md).

## The short answer

`make` calls `./bfrost`, which only reads the command line. The logic is in `tools/`. It runs CMake to compile and CTest to test. Builds are made on a Mac; the native build, tests and editor also work on Linux (tried on 2027-01-01), as do the web builds and tests, whose lint still fails there. Games and samples are not part of this repository's build ([decision 110](build-system.md#decision-cmake-builds-the-engine-and-the-runtime-only)), and there is no `ship` command. `install` packages the engine and `bfrostTool`, which builds games: [game tooling](../modules/game-tooling.md). `make run GAME=jetFighter` does the steps to play a game: `install`, `bfrostTool package`, then start it.

## What is built

| Thing | From | Becomes | Declared in |
|---|---|---|---|
| engine modules `base`, `math`, `platform`, `renderer`, `world`, `audio`, `assets`, `application` | `source/engine/<layer>/` | one library each: shared in `debug` and `release`, static in `dist` and on the web ([decision](#decision-debug-and-release-build-the-engine-as-shared-libraries)) | `cmake/engine.cmake` |
| shaders | `source/shaders/*.hlsl` | GLSL inside C++ headers, compiled into the raylib adapter | `cmake/engine.cmake` |
| raylib adapter | `source/adapters/raylib/` | a library like the modules, the only one that links raylib | `cmake/engine.cmake` |
| runtime | `source/runtime/` | a library like the modules that reads settings and runs a game | `cmake/engine.cmake` |
| editor and Projects screen | `source/editor/` | `bfrost_editor` and `bfrostHub`, not in `dist` | `cmake/engine.cmake` |
| `bfrostTool` | `source/tooling/` | the program that makes and packages games | `tools/runner.py` builds it |
| games and samples | `games/`, `samples/` | not built | none |
| tests, canaries, layer checks | `tests/<module>/`, `cmake/tests.cmake` | CTest tests; the layer checks run on native builds only | `cmake/tests.cmake` |
| version stamp | Git | `base/version.h` | `cmake/scripts/version.cmake` |

Test programs go to `bin/<Config>-<system>-<arch>/`, and CMake's files to `bin-int/`.

## How a command runs

`make <target>` runs `./bfrost <command>`, which calls a module in `tools/`. `make run` is `edit`, and `make run game` is `run`.

| Command | Steps |
|---|---|
| `setup` | fetch missing submodules; set `core.hooksPath` to `.githooks`; `brew install` the missing tools of the jobs; warn about [versions](#tools) that differ; configure the debug builds of those jobs |
| `build` | print the profile and platform; fetch missing submodules; `cmake --preset` (through `emcmake` for web); copy `compile_commands.json` to `bin-int/editor/<platform>/`; `cmake --build`, with a check that each public header compiles alone; release by default; no tests |
| `test` | tooling tests; debug build and tests; `bfrostTool` and its tests; the jet game's tests, on a copy in `bin-int/tooling/`: what CI runs |
| `check --quick` | version warnings; `rules.py`; `test`; `lint.sh` |
| `check --staged` | copy what is staged to `build/staged/`, then `check --quick` there |
| `check` | the quick check, then release and dist builds, web debug and dist builds, and `lint.sh web` |
| `format` | `lint.sh format` |
| `edit` | package the game, build its release kind, open `<name>Editor` in a copy of the app; takes a game's name or folder |
| `run` | package the game and open it, release by default; `--config dist` opens the packaged app |
| `archive [--tag vX.Y.Z]` | install, stage the engine archive, strip, check, pack with a SHA-256 in `build/archive/` |
| `smoke <archive>` | install it in a clean folder; make, test, package and build the editor for a new game |
| `bump <part>` | raise the version, the games' `engine` and `CHANGELOG.md` |
| `clean` | move `bin/`, `bin-int/` and `build/` to the Trash |

`rules.py` fails when the [generated architecture pages](../../architecture/how-it-connects.md#how-these-pages-stay-current) are stale. `check --staged` redraws them and stops the commit until they are staged.

A commit runs a format check of the staged C++ files and then `check --staged`. A push refuses `master` and runs `check --quick`.

## The tooling files

| Path | Does |
|---|---|
| `Makefile` | one short line per command; calls `./bfrost` |
| `bfrost` | the command line: arguments and errors |
| `tools/project.py` | what gets built: configurations, platforms, output names, the tools of each job and their versions; runs other programs |
| `tools/machine.py` | setup, submodules and version warnings |
| `tools/builder.py` | generate, build, clean |
| `tools/checker.py` | the order of `check`, and the staged copy |
| `tools/rules.py` | repository rules: docs, links, rule IDs, secrets, submodules, code rules |
| `tools/architecture.py`, `tools/drawing.py` | the class list and diagrams of built code, and the staleness check |
| `tools/lint.sh` | format check, shell and workflow lint, `clang-tidy`; `lint.sh format` formats C++, Python and shell |
| `tools/runner.py` | `run`: installs the engine, packages a game and opens it |
| `tools/editor.py` | `edit` and `hub`: builds a game's editor and the Projects screen |
| `tools/release.py` | the version, release archives and their smoke test |
| `tools/install.sh`, `tools/install.txt` | shipped in a release archive to install it |
| `tools/guide.py` | `guide`: builds the engineer's guide |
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

"Here" is what one Mac had on 2026-12-29, from each tool's `--version` and `brew list --versions`. Homebrew installs the newest version, so another machine may differ: `VERSIONS` in `tools/project.py` states the expected versions, and `setup` and `check` warn when a tool differs. LLVM (`clang-format`, `clang-tidy`) and SPIRV-Cross have no stated version. "Job" is the `make setup FOR=` value that installs the tool; every setup also does `build`.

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
| `trash` | `clean` moves outputs instead of deleting | comes with macOS | |
| ccache | faster rebuilds: reuses objects already compiled, in CI too | build | |
| GitHub Actions | the repository rules and `./bfrost test` on Ubuntu | [workflow](../../../.github/workflows/checks.yml) | runs on GitHub |

| Library (submodule in `vendor/`) | Why | Version in its source |
|---|---|---|
| raylib | window, input and drawing ([decision 97](../game/rime-run.md#decision-raylib-does-whatever-it-can)) | 6.2 |
| GLM | vector and matrix types | 1.0.3 |
| spdlog | logging | 1.17.0 |
| inih | INI settings | 63 |
| doctest | C++ tests; not shipped | 2.5.3 |
| Dear ImGui (docking) | the editor's panels; never in a game package | 1.93.1 |
| ImGuizmo | the editor's move, rotate and scale handles | 1.10 |

## What is not covered

- Windows: never built. Linux: not a supported platform; `setup` installs no tools there, and `package` makes no zip.
- Building and packaging games is `bfrostTool`'s job, not this tool's ([game tooling](../modules/game-tooling.md)). Nothing runs a game.
- Cooking assets.
- CI runs only the debug tests, on Linux and Mac.
- Tool versions are warned about, not enforced; LLVM is Clang 20 on Linux and newer on the Mac, and SPIRV-Cross cannot report its version.
- CMake files have no formatter.
- Nothing runs a web build in a browser.
- Leak detection and fuzzing.

Open items are in [TODO](../../TODO.md).

## Your settings and logs

To change a setting in [engine.ini](../../../config/engine.ini) for yourself, put it in `config/user.ini`, which Git ignores:

```ini
[logLevels]
game = trace
```

A debug build shows `trace` and up, release and dist show `info` and up; errors and critical messages always show. A packaged game reads the `config/` inside its app. The log path is relative to the folder the program runs in, and a web build logs to the browser console. Test output is in `bin-int/<Config>-<system>-<arch>/test.log`.

## Troubleshooting

See [troubleshooting](../../manual/troubleshooting.md).

## Git hooks

`make setup` turns on `.githooks/`. Before a commit they refuse unformatted staged C++, then run `./bfrost check --staged`, which builds and tests what is staged, not the working tree: it keeps a copy, with its own build cache, in `build/staged/` (the first run builds everything). That is the quick check: repository rules, tooling tests, debug build and tests, `bfrostTool` and its tests, the jet game's tests and lint. Before a push they refuse a push to `master` and run the same quick check. The full check, `make check`, is run by hand on a Mac.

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

## Decision: the dev container reads, formats and builds native only

- **What:** `.devcontainer/` is an Ubuntu image with Clang 20 (`clang-format`, `clang-tidy`, `clangd`), CMake, Ninja, Black, `shfmt`, `shellcheck`, `actionlint`, ccache, the GitHub CLI and Claude Code. It runs as `vscode` with no privilege escalation, keeps the compiler cache in a volume, and in a codespace on `master` creates a `chore/codespace-<name>` branch. The base image and the features are pinned by digest; `tools/rules.py` refuses a workflow action, image or feature named by tag.
- **Why:** you asked on 2026-12-30 for a review machine where C++ and Python read and format well and a build works, at low cost. Rejected: the web toolchain (Emscripten), which adds size and build time; CI builds the web.
- **How:** `updateContentCommand` runs `./bfrost setup --for build`, then `make build` works. No prebuild.
- **Impact:** the web build and `make check` do not run there. Tried on 2026-12-30 in a local amd64 container: setup, build, tests, `clangd` and a cached rebuild. Not tried: a real codespace, the dev container features and arm64.

## Decision: the macOS job runs only when more than documentation changed

- **What:** the build job waits for the repository checks and is skipped when only `.md` files changed. Superseded pull request runs are cancelled.
- **Why:** you asked on 2026-12-30 for cheaper GitHub Actions, and macOS minutes are the costly ones in a private repository. Rejected: `paths-ignore` on the whole workflow, which would also skip the repository rules that read the documentation; caching tools, which adds storage.
- **How:** the repository job compares with the base commit and passes `code` to the build job. A base it cannot read counts as changed.
- **Impact:** a documentation change is checked by `tools/rules.py` only. No artifact or cache is stored.

## Decision: make run opens the editor, release is the default, and only tests run tests

- **What:** `make run` opens the editor and `make run game` the game. `build`, `run` and `edit` default to release and run no tests. Tests run from `test`, `check`, the Git hooks and CI. The `all`, `install` and `edit` make targets are gone.
- **Why:** you asked for this on 2027-01-02. Rejected: keeping tests in every build, which slows each run.
- **How:** `make` picks `edit` or `run`; `bfrostTool build` compiles a game without testing it.
- **Impact:** a broken test shows at commit, push or CI, not while running. `./bfrost all` and `./bfrost install` still exist.

## Decision: CI only compiles and runs the debug tests, on Linux

Supersedes: [decision 131](#decision-the-macos-job-runs-only-when-more-than-documentation-changed).

- **What:** the build job runs on `ubuntu-24.04` with Clang 20 and runs `./bfrost test`: the tooling tests, the debug build and tests, `bfrostTool` and the jet game's tests. It is skipped when only `.md` files changed. The pre-push hook runs `check --quick`.
- **Why:** you asked on 2026-12-30 for the cheapest check that the code compiles and its tests pass, since nothing is shipped. Rejected: the full check on macOS; the web compiler in CI or the dev container; a compiler cache, which adds storage.
- **How:** the job installs only Clang, CMake, Ninja, the shader tools and the X11 and OpenGL headers; `setup --for build` fetches the libraries.
- **Impact:** Mac, web, release and dist builds are no longer checked automatically, and CI runs no static analysis, format or script lint and draws no diagrams (changed by [137](../modules/app.md#decision-diagrams-are-generated-by-one-python-script-and-checked-everywhere): `rules.py` now checks them). `make check` on a Mac covers them, when someone runs it. So CI no longer builds the web, which [decision 130](#decision-the-dev-container-reads-formats-and-builds-native-only) assumed.

## Decision: CI also compiles and runs the debug tests on a Mac

Adds to [decision 134](#decision-ci-only-compiles-and-runs-the-debug-tests-on-linux).

- **What:** a second job, `Build and tests on Mac`, runs `./bfrost test` on `macos-15`. It is skipped when the Linux job is.
- **Why:** on 2027-01-02 two editor tests failed on your Mac after passing on Linux, and you asked for better testing. Rejected: testing by hand on the Mac only, which found it after the merge.
- **How:** `setup --for build` installs what the runner lacks, as the release workflow already does.
- **Impact:** a pull request that changes code waits for both jobs. Standard runners cost nothing on a public repository. Web, release and dist builds are still not checked automatically.

## Decision: the build job runs only when something it reads changed

Supersedes: [decision 134](#decision-ci-only-compiles-and-runs-the-debug-tests-on-linux), for when the job is skipped.

- **What:** the build job is skipped when every changed file is a `.md` file, is under `docs/` or `.claude/`, or is `.gitattributes` or `.gitignore`. What the job runs is unchanged.
- **Why:** you asked on 2026-12-31 not to build when no code changed; a two-line `.gitattributes` change ran a full build. Rejected: a list of code folders, where a new folder would be skipped unnoticed.
- **How:** the repository job's `git diff` leaves those paths out.
- **Impact:** such a change is checked by `tools/rules.py` only, which already reads the documentation and diagrams.

## Decision: debug and release build the engine as shared libraries

- **What:** in `debug` and `release` on a native platform, every engine module, the raylib adapter, the runtime and the editor is a shared library. `dist`, which games ship as, and the web builds stay static.
- **Why:** the standalone editor loads a game as a library, and the two must share one log and one world. You asked to start this step on 2027-01-02. Rejected: one combined library, which would need a second list of the engine's sources beside the modules; static libraries linked into both, which gives the editor and the game their own copies of the log.
- **How:** `BFROST_LIBRARY_TYPE` in `cmake/settings.cmake` chooses the kind. Linux links with `--no-undefined`, so a missing link fails there as it does on a Mac. The installed programs find the libraries by a path beside themselves. A module that needs the adapter's code links it.
- **Impact:** an editor or `debug` or `release` game no longer runs when moved away from the engine's libraries. On Linux a clean debug build of the engine took 80 s against 85 s, and a rebuild after one editor file 5 s against 4 s, without a compile cache. The build on a Mac is not measured.
