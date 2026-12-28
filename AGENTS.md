# Blackfrost

Guide for every agent and person. `CLAUDE.md` imports it. Build and run commands are in [README.md](README.md).

## Work

- Work on `master`. In this repository only, you may edit and commit there in the main checkout; no worktree is needed.
- Commit only when asked. `.md` files may be staged without asking; leave code unstaged for the owner to read.
- Add only what the current [build plan](docs/design/plan/build-plan.md) step names, or what the owner asks for.
- Ask before adding a library or downloading anything.
- Prefer an existing open-source tool to a script of our own.
- Where a rule and a design note disagree, ask.

## Where things go

| What | Where |
|---|---|
| engine code | `source/engine/<layer>/<module>/` |
| a new module | one line in `cmake/engine.cmake`; its files are found by themselves |
| compiler and platform flags | `cmake/settings.cmake`, `cmake/clang.cmake` |
| a test | `tests/<module>/<name>Test.cpp`, found by itself |
| engine settings | `config/engine.ini`; personal changes in `config/user.ini`, not in Git |
| a library | only as a shallow git submodule in `vendor/` at a release tag, added in `cmake/libraries.cmake` |

No CMake file sits in a code folder. `cmake/` and the root `CMakeLists.txt` hold them all.

## Code

- Log with `BFROST_LOG_*` from `base`; do not print from engine or game code.
- Test first: see the new test fail, then write the code. A change in behaviour changes its test in the same commit.
- Every test case is laid out as `// Arrange`, `// Act`, `// Assert` ([TST-03](.claude/rules/bfrost/testing.md)).
- No comments that restate the code; the three test marks are the exception. The short header on each CMake file is notes for people, not instructions to you; keep it true when you edit the file.

## Before you say it is done

- `make all` passes.
- `clang-format` and `clang-tidy` are clean on the C++ you changed.
- `make check` passes.
- Say what you did not run.

## Issues and pull requests

- File issues with [the task template](.github/ISSUE_TEMPLATE/task.md): What, Why, Impact, How.
- Pull requests are drafts until ready; checks run once one is marked ready.
- Never merge while a check is red. Never commit secrets.

## Rules

- Engine: [.claude/rules/bfrost/bfrost.md](.claude/rules/bfrost/bfrost.md)
- Organisation: the other files in [.claude/rules/](.claude/rules/)
- Brand: [.claude/rules/brand.md](.claude/rules/brand.md)
