---
description: Engine rules that always apply.
---

# Blackfrost Rules for Claude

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

Rule files are in `.claude/rules/engine/`; each lists its folders in `paths`. Security is in `.claude/rules/security.md`.

| Rule file | Covers |
|---|---|
| `files-and-naming` | where files go, size limits, names |
| `cpp` | classes, functions, memory, errors, types, containers |
| `runtime` | logging, threading, performance |
| `testing` | what a change is tested with |
| `entities-and-formats` | components, systems, scenes, saves |
| `editor-and-debug` | overlay and editor |

Build in the order of the build plan (`docs/design/plan/build-plan.md`). Do not add a module or a feature that its current step does not name.

## Before you say it is done

- `python3 tools/engine.py check` and `python3 tools/engine.py test` pass, and the sanitiser run passes.
- New public types are in the module's `README.md`.
- No file or function passes the size limits in `files-and-naming`.
- A new design choice has a `## Decision:` section in the note that owns it.

`engine.py` is designed (`docs/design/build/build-system.md`) but not built. Until then, run the CMake and CTest presets and say which checks you could not run.

Where these rules and a design note disagree, stop and ask.
