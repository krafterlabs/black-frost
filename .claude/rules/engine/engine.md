---
description: Rules every Blackfrost engine or game task needs; always applied.
---

# Blackfrost Rules

> **Context**: What every task in the engine or a game needs. Topic rules load by file path.

Blackfrost is a C++20 game engine: web and macOS first, a small 2.5D game first. Most of the design is not built, so check that a file, type or command exists before you use it.

Types, functions, members and C++ and shader files are `PascalCase`; locals and folders `camelCase`; constants `UPPER_CASE`; headers `.h`, bodies `.cpp`; one `CMakeLists.txt`, at the root.

## Folder layout

A folder exists when its first file arrives. The first game needs these.

```text
.
  CMakeLists.txt  CMakePresets.json     the only CMakeLists.txt
  .claude/  .cursor/                    rules
  cmake/                                every target, flags and pins
  engine/
    foundation/   core math jobs reflect formats platform
    systems/      gpu renderer assets scene physics audio animation
    framework/    app project bindings control services      (debug at step 7)
  player/                               game program
  tools/                                engine.py and host programs
  tests/                                tests that cross modules
  samples/minimal/                      smallest game, built as an outsider would
  docs/                                 design notes and decisions
  build/                                output, not in Git
```

## Always

1. You MUST work inside one module. A new module dependency needs a row in `cmake/moduleRules.cmake` and a stated reason.
2. You MUST NOT use exceptions, RTTI or raw `new` and `delete`, or `shared_ptr` outside `editor/` and `tools/`.
3. You MUST initialise every variable where you declare it, and keep an id, not a pointer, past the current call.
4. You MUST give every collection a maximum and say what happens at it.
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
6. Record a new design choice as a `## Decision:` section in the note that owns it.

## Rule files

| Rule | Loads for |
|---|---|
| [files and modules](files-and-modules.md) | C++ and module READMEs |
| [naming](naming.md) | C++, Python, shaders, CMake |
| [classes and functions](classes-and-functions.md) | C++ |
| [memory and errors](memory-and-errors.md) | C++ |
| [types and containers](types-and-containers.md) | C++ |
| [logging](logging.md) | engine and game C++ |
| [threading](threading.md) | engine and game C++ |
| [performance](performance.md) | engine and game C++ |
| [testing](testing.md) | tests and engine or game changes |
| [security](security.md) | code that reads outside data |
| [entities and formats](entities-and-formats.md) | scene, formats, saves |
| [editor and debug](editor-and-debug.md) | overlay and editor |
| [CMake](cmake.md) | build files |
| [shaders](shaders.md) | HLSL |
| [rendering](rendering.md) | `gpu` and `renderer` |
| [Python](python.md) | tools |
| [documentation](../documentation.md) | design notes and READMEs |

## Before you say it is done

`engine.py` is designed (`docs/design/build/build-system.md`) but not built. Once it exists:

```bash
python3 tools/engine.py check
```

```bash
python3 tools/engine.py test
```

```bash
python3 tools/engine.py test --kind sanitize
```

Always run `python3 .github/scripts/check.py`. Until then, run the CMake and CTest presets that exist and name each check you could not run.

- New public types are in the module's `README.md`.
- No file or function passes the limits in [files and modules](files-and-modules.md).
