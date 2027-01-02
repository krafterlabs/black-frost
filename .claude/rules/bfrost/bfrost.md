---
description: Rules every Blackfrost engine or game task needs; always applied.
---

# Blackfrost Rules

> **Context**: What every task in the engine or a game needs. Topic rules load by file path.

Blackfrost is a C++20 game engine: macOS first (the browser and phones are parked), a 3D jet fighter game first. Most of the design is not built, so check that a file, type or command exists before you use it.

## Folder layout

A folder exists when its first file arrives. The tree is in [the layout](../../../docs/design/build/layout.md); where things go, in [AGENTS.md](../../../AGENTS.md#where-things-go).

## Always

1. You MUST work inside one module. A new module dependency is a `DEPENDS` entry in `cmake/engine.cmake` that [the layout](../../../docs/design/build/layout.md#who-may-depend-on-whom) allows, with a stated reason.
2. You MUST NOT use exceptions, RTTI or raw `new` and `delete`, or `shared_ptr` outside `source/editor/` and `source/tooling/`.
3. You MUST initialise every variable where you declare it, and keep an id, not a pointer, past the current call.
4. You MUST NOT add fixed limits; make a tunable value a setting in `config/engine.ini`.
5. You MUST treat every file, message, save and network byte as untrusted.
6. You MUST NOT allocate, build a string or make a virtual call per object in a frame.
7. You MUST NOT write a secret, a player's data or a machine's paths into code, logs or packages.
8. You MUST take input from the mouse and keyboard only ([decision 119](../../../docs/design/modules/app.md#decision-mouse-and-keyboard-only-for-now)).

## How you work

1. Ask before adding a library, macro, singleton or global, and give the reason. The one singleton and mutable global is the log, `Log::Instance()`.
2. Build in the order of the [Rime Run milestones](../../../docs/design/game/rime-run.md#build-order). Add only what the current milestone needs, or what the owner asks for.
3. When a rule and a design note disagree, or two notes disagree, stop and ask.
4. See a check you add fail once before you trust it.
5. Say which commands you ran, what they printed, and what you did not test.
6. Record a new design choice as a `## Decision:` section in the note that owns it, and number it if it is costly to reverse (DOC-04).

## Rule files

| Rule | Loads for |
|---|---|
| [files and modules](files-and-modules.md) | C++ and module folders |
| [naming](naming.md) | C++, Python, shaders, CMake |
| [C++](cpp.md) | C++ |
| [runtime](runtime.md): budgets, threads, logging | engine and game C++ |
| [testing](testing.md) | tests and engine or game changes |
| [security](security.md) | code that reads outside data |
| [entities and formats](entities-and-formats.md) | scene, formats, saves |
| [editor and debug](editor-and-debug.md) | overlay and editor |
| [CMake](cmake.md) | build files |
| [rendering](rendering.md) | `gpu`, `renderer` and HLSL |
| [Python](python.md) | tools |
| [documentation](../documentation.md) | every task: design notes and the README |

## Before you say it is done

```bash
make check
```

It runs every check. Name each check you could not run.

- `clang-format --dry-run --Werror` and `clang-tidy` are clean on every C++ file you changed.
- A change in behaviour has its test changed with it (TST-11).
- New public types are in the module's design note.
- No file or function passes the limits in [files and modules](files-and-modules.md).
