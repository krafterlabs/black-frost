# Blackfrost

Guide for every agent and person. `CLAUDE.md` imports it, so edit this file only. Commands for people are also in [README.md](README.md).

## Work

- Never push to `master`. Work on a branch from `master`, named as [GIT-01](.claude/rules/git.md) says, in the main checkout, and open a pull request. Do not create worktrees. If an edit hook blocks the main checkout, ask the owner to run `git config agents.allowMainCheckout true`; never set it yourself.
- Commit only when asked. Stage only documentation (`.md`) and test (`tests/`) files; the owner stages the rest.
- Add only what the current [Rime Run](docs/design/game/rime-run.md) milestone needs, or what the owner asks for.
- Window, input and drawing move to our own GLFW and OpenGL back end ([own renderer](docs/design/modules/own-renderer.md)); until it matches, raylib stays the default. raylib stays for audio, inflate and decoding, behind our own interfaces. Only the editor uses Dear ImGui ([editor](docs/design/modules/editor.md#decision-the-editor-owns-dear-imgui)). Do not add a review step.
- Ask before adding a library or downloading anything.
- Prefer an existing open-source tool to a script of our own.
- Where a rule and a design note disagree, ask.
- Check that a file, type or command exists before you use it: much of the design is not built.

## Commands

| Command | Does |
|---|---|
| `make test` | what CI runs: compile and run the debug tests, the jet game's included |
| `make check` | everything: rules, tool tests, format, lint, Debug, Release, Dist and both web builds with tests |
| `make setup` (`FOR="build web check"`) | set up a clone and install what those jobs need |
| `make build` (`CONFIG=debug\|release\|dist`, `PLATFORM=web`) | build one configuration; release by default; runs no tests |
| `make run` (`GAME=<name or folder>`) | open the editor's Projects screen, or one game in the editor with `GAME=`; release build |
| `make run game` (`GAME=`, `CONFIG=debug\|release\|dist`) | open the game itself, release build by default |
| `build/sdk/bin/bfrostTool new <folder>` | make a new game project from `samples/newGame/` (after `./bfrost install`) |
| `./bfrost guide` | build the engineer's guide into `bin/guide/`; publish that folder to its page after docs change |
| `./bfrost hub` | the projects screen: new, open in the editor, move to the Trash |
| `make format`, `clean` | format C++, Python and shell, move outputs to the Trash |

The Makefile only calls `./bfrost`, which is only the command line. Setup, running, checking and cleaning are written in `tools/`, in Python ([tooling](docs/design/build/tooling.md)). The engine's CMake builds and tests the engine and the runtime, nothing else. A game is made, built, tested and packaged for Mac by `bfrostTool`, with its own CMake in `cmake/game/` ([game tooling](docs/design/modules/game-tooling.md)). `samples/minimal/` is not built.

The version is in the root `CMakeLists.txt` only. Change it with `./bfrost bump <major|minor|patch>`, which also updates `games/*/game.json` and `CHANGELOG.md`. A tag `v<version>` starts `.github/workflows/release.yml`, which runs `./bfrost archive` and `./bfrost smoke` and drafts a release ([decision 155](docs/design/build/build-and-ship.md#decision-one-version-in-cmakeliststxt-semantic-from-0x)).

Tests run only when asked for (`make test`, `make check`), by the Git hooks on commit and push, and in CI. Building and running never run them.

## Where things go

| What | Where |
|---|---|
| engine code | `source/engine/<layer>/<module>/`; layers `core`, `systems`, `application` |
| code that connects the engine to a library | `source/adapters/<library>/`; nothing outside it includes or names it, the engine declares what it defines |
| the program around a game | `source/runtime/` |
| the editor, the only code that includes Dear ImGui | `source/editor/` |
| the editor around a game | `source/editor/`; not in dist |
| a game | `games/<name>/` ([folders and assets](docs/design/build/layout.md#the-first-games-folders)); built by `bfrostTool`, not by the engine's build |
| the editor | `source/editor/`; not built into `dist` |
| `bfrostTool` | `source/tooling/`, built by `cmake/game/tool.cmake` |
| a minimal example | `samples/<name>/`; `samples/minimal/` is not built. `samples/newGame/` is what `bfrostTool new` copies, and `make test` builds it |
| the project `bfrostTool new` writes, its README and `AGENTS.md` included | `samples/newGame/`; `New game` in it becomes the game's name |
| a new module | one line in `cmake/engine.cmake` with its `DEPENDS`; its files are found by themselves |
| compiler and platform flags | `cmake/settings.cmake`, `cmake/compiler/clang.cmake` |
| a test | `tests/<module>/<name>Test.cpp`, found by itself; tooling tests in `tests/tooling/` |
| setup, build and check logic | `tools/`, one file for each job |
| engine settings | `config/engine.ini`; personal changes in `config/user.ini`, not in Git |
| editor settings | `config/editor.ini`; personal changes in `config/editorUser.ini`, not in Git; never in a game package |
| a library | only as a shallow git submodule in `vendor/` at a release tag, added in `cmake/libraries.cmake` |
| a design choice | a `## Decision:` section in the note that owns it, numbered in [decisions](docs/design/decisions.md) |
| how to install, make and fix a game | [docs/manual/](docs/manual/install.md), the editor in [docs/editor-guide.md](docs/editor-guide.md) |
| open work | [docs/TODO.md](docs/TODO.md) |

No CMake file sits in an engine code folder. `cmake/` and the root `CMakeLists.txt` hold them all.

## Code

- C++20. No exceptions, RTTI, raw `new` or `delete`; no `shared_ptr` in engine, runtime or games.
- `PascalCase` types, functions and members; `camelCase` files, folders and locals; `UPPER_CASE` constants.
- Write `public:` or `private:` in every class and struct; a class keeps its variables in a last `private:` section. Mark `explicit`, `override`, `const` and `[[clang::lifetimebound]]`. Never write `[[nodiscard]]`.
- A default id names nothing.
- Log with `BFROST_LOG_*` from `base`; do not print from engine or game code.
- Treat every file, message, save and network byte as untrusted.
- No allocation, string building or virtual call per object in a frame.
- No comments in any file that holds code or configuration. The exceptions are the short header on each CMake file, one line above each CMake function, the section comments in `.clang-format` and `.clang-tidy`, the group comments in `engine.h`, the comments in `config/engine.ini` and `config/editor.ini`; keep them true. Lines a tool reads stay: shebangs, `NOLINT`, `clang-format off`, and the version after a pinned action.

## Tests

- Test first: see the new test fail, then write the code. A change in behaviour changes its test in the same commit.
- A test added for code that already works is proved by breaking that code once and seeing it fail.
- Every test case is three blocks, arrange, act and assert, split by a blank line ([TST-03](.claude/rules/bfrost/testing.md)).
- Cover the edges: empty, limit, stale or unknown id, broken input.
- Platform code that needs a window, such as key mapping, has no test yet; say so when you change it.

## Before you say it is done

- `make check` passes.
- Docs changed with the behaviour, with `updatedAt` bumped.
- Say what you did not run.

The Git hooks in `.githooks/` run `./bfrost check --quick` on commit (on what is staged) and on push; enable them with `git config core.hooksPath .githooks`. CI runs `tools/rules.py`, the pull request format check and `./bfrost test`, on Linux and Mac. Never bypass or loosen a check. Silence a false finding only on its line, naming the check and the reason.

## Issues and pull requests

- File issues with [the task template](.github/ISSUE_TEMPLATE/task.md): What, Why, Impact, How.
- Pull requests are drafts until ready; checks run once one is marked ready.
- Never merge while a check is red. Never commit secrets.

## Rules

- Engine: [.claude/rules/bfrost/bfrost.md](.claude/rules/bfrost/bfrost.md)
- Organisation: the other files in [.claude/rules/](.claude/rules/)
- Brand: [.claude/rules/brand.md](.claude/rules/brand.md)
