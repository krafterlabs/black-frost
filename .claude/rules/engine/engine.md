---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
---

# Blackfrost Rules for Claude

> **Context**: The rules any agent follows when writing engine or game code. Up: [Blackfrost](../../../docs/design/overview.md).

These files are the rule kit for the engine repository. To switch them on there, copy `CLAUDE.md` to `.claude/CLAUDE.md`, `rules/` to `.claude/rules/` and the design notes to `docs/design/`. Cursor gets the [same rules](../../../docs/design/setup.md#create-the-engine-repository) from `rules/cursor-rules/`.

Blackfrost is your own C++20 game engine: web and macOS first, a small 2.5D game first. Its design is mostly not built, so check that a thing exists before you use it. Types, functions, members and C++ and shader files are `PascalCase`; locals and folders `camelCase`; constants `UPPER_CASE`; headers `.h`, bodies `.cpp`; one `CMakeLists.txt`, at the root.

## Always

1. **Must** work inside one module. A new dependency **must** have a row in `cmake/moduleRules.cmake` and a stated reason.
2. **Never** use exceptions, RTTI or raw `new` and `delete`. **Never** use `shared_ptr` or `weak_ptr` outside `editor/` and `tools/`.
3. **Must** set every variable where it is declared. **Never** keep a pointer into a container past the next change to it.
4. **Must** give every collection a maximum and say what happens at it.
5. **Must** order a class public first, private last, data members at the very end; the contract in `.h`, bodies in `.cpp`.
6. **Must** treat every file, message, save and network byte as untrusted.
7. **Never** allocate, build a string or make a virtual call per object in a frame.
8. **Never** write a secret, a player's data or your machine's paths into code, logs or packages.
9. **Never** add a library, macro, singleton or global without asking and giving the reason. The one singleton and mutable global is the log, `Log::Instance()`.
10. **Must** see a check you add fail once, and say what you did not test.

## Which rule file governs which folder

Rule files are in `.claude/rules/` (in the vault, `rules/claude-rules/rules/`). Each names its own folders.

| Folder | Rule files |
|---|---|
| any C++ in `engine/`, `editor/`, `player/`, `tools/`, `tests/`, `samples/` or a game's `src/` | `files-and-modules`, `naming`, `classes-and-functions`, `memory-and-errors`, `types-and-containers`, `logging`, `threading` |
| `engine/`, `player/`, `samples/`, a game and shaders | `performance` |
| `tests/`, any change in `engine/`, `samples/` or a game | `testing` |
| readers of outside data: `formats`, `reflect`, `platform`, `assets`, `scene`, `remote`, `services`, `project`, `control`, `tools/`, `player/` | `security` |
| `scene`, `reflect`, `formats`, `bindings`, `project`, `services`, a game's components and scenes | `entities-and-formats` |
| `engine/framework/debug/`, `editor/`, `player/src/` | `editor-and-debug` |

Build in the order of the build plan (`docs/design/plan/build-plan.md`). Do not add a module or a feature that its current step does not name.

## Before you say it is done

- `python3 tools/engine.py check` and `python3 tools/engine.py test` pass, and the sanitiser run passes.
- New public types are in the module's `README.md`.
- No file or function passes the size limits in `files-and-modules`.
- A new design choice has a `## Decision:` section in the note that owns it.

`engine.py` is designed (`docs/design/build/build-system.md`) but not built. Until then, run the CMake and CTest presets and say which checks you could not run.

Where these rules and a design note disagree, stop and ask.
