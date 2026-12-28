---
description: Rules every Blackfrost engine or game task needs; always applied.
---

# Blackfrost Rules

> **Context**: What every task in the engine or a game needs. Topic rules load by file path.

Blackfrost is a C++20 game engine: web and macOS first, a small 2.5D game first. Most of the design is not built, so check that a file, type or command exists before you use it.

Types, functions and members are `PascalCase`; files, folders and locals `camelCase`; constants `UPPER_CASE`; headers `.h`, bodies `.cpp`; one `CMakeLists.txt` of ours, at the root; all other CMake is in `cmake/`.

## Folder layout

A folder exists when its first file arrives. The first game needs these.

```text
.
  CMakeLists.txt  CMakePresets.json     our only CMakeLists.txt
  .claude/                              rules
  cmake/                                every build file
  source/
    engine/
      core/         base math jobs reflect formats platform
      systems/      gpu renderer assets scene physics audio animation
      application/  itself a module; project bindings control services      (debug at step 7)
    editor/                             editor program
    runtime/                            game program
    tools/                              host programs
  tests/                                every test, one folder per module
  vendor/                           libraries as git submodules
  samples/minimal/                      smallest game, built as an outsider would
  docs/                                 design notes and decisions
  build/                                output, not in Git
```

## Always

1. You MUST work inside one module. A new module dependency is a `DEPENDS` entry in `cmake/engine.cmake` that [the layout](../../../docs/design/build/layout.md#who-may-depend-on-whom) allows, with a stated reason.
2. You MUST NOT use exceptions, RTTI or raw `new` and `delete`, or `shared_ptr` outside `source/editor/` and `source/tools/`.
3. You MUST initialise every variable where you declare it, and keep an id, not a pointer, past the current call.
4. You MUST NOT add fixed limits; make a tunable value a setting in `config/engine.ini`.
5. You MUST treat every file, message, save and network byte as untrusted.
6. You MUST NOT allocate, build a string or make a virtual call per object in a frame.
7. You MUST NOT write a secret, a player's data or a machine's paths into code, logs or packages.
8. You MUST be explicit: access specifiers, `explicit`, `override`, named lambda captures and CMake link scope.

## How you work

1. Ask before adding a library, macro, singleton or global, and give the reason. The one singleton and mutable global is the log, `Log::Instance()`.
2. Build in the order of the build plan (`docs/design/plan/build-plan.md`). Add only what its current step names.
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
make all
```

```bash
make memcheck
```

Always run `make check`. Name each check you could not run.

- `clang-format --dry-run --Werror` and `clang-tidy` are clean on every C++ file you changed.
- A change in behaviour has its test changed with it (TST-11).
- New public types are in the module's design note.
- No file or function passes the limits in [files and modules](files-and-modules.md).
