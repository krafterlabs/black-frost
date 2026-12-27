---
date: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# C++ Coding Rules

> **Context**: How C++ is written in the engine: files, classes, names, what is banned, macros, types and memory layout. Up: [Blackfrost](../overview.md).

Supersedes: [Naming and files](../architecture/02-assets-and-content-tools.md#naming-and-files)

## The short answer

C++20, no exceptions, no run-time type information (RTTI), no raw `new`, public members first. Agents follow [engine rules for Claude](../../../.claude/rules/engine/engine.md); this note keeps what that kit does not: macros, struct layout, reasons.

| Topic | Rules |
|---|---|
| Header and source split, size limits | [files and modules](../../../.claude/rules/engine/files-and-modules.md) |
| Names | [naming](../../../.claude/rules/engine/naming.md) |
| Class order, functions | [classes and functions](../../../.claude/rules/engine/classes-and-functions.md) |
| Primitive types, array or vector | [types and containers](../../../.claude/rules/engine/types-and-containers.md) |
| Ownership, errors | [memory and errors](../../../.claude/rules/engine/memory-and-errors.md), [variables and memory](../subsystems/memory-and-limits.md) |
| Containers and maximums | [limits](../subsystems/memory-and-limits.md#which-container) |
| Overlay and editor | [editor and debug](../../../.claude/rules/engine/editor-and-debug.md) |

## Never use

| Never | Why | Instead |
|---|---|---|
| `new`, `delete`, `malloc` outside allocators | leaks and double frees | containers, `make_unique`, arenas |
| exceptions, RTTI, `dynamic_cast` | size, hidden paths, library mismatch | `Result`, a type id |
| `std::shared_ptr`, `std::weak_ptr` outside `editor` and `tools` | unclear lifetime ([decision](../subsystems/memory-and-limits.md#decision-no-shared-ownership-in-the-engine)) | one owner and handles |
| C casts; `reinterpret_cast` outside `formats` and `gpu` | silent type errors | `static_cast`, `std::bit_cast` |
| `std::iostream`, `std::regex` | large and slow on the web | the log, a small parser |
| `std::function` in per-frame code | may allocate | a template or `function_ref` |
| `std::thread`, `std::async`, `detach` | unbounded threads; web has a fixed pool | `jobs` |
| `volatile` for threads | it does not synchronise | `std::atomic`, mutex |
| `std::rand`, standard distributions | results differ between libraries | the engine generator |
| mutable globals and static initialisers that register, except [the log](#decision-the-log-is-the-one-singleton) | hidden order | pass references, register by call |
| C arrays, `strcpy` family | no bounds | `std::array`, `string_view` |
| `std::unordered_map` in hot loops | pointer chasing, order differs | sorted vector or dense array |
| multiple inheritance of implementations | fragile layout | composition |

## Macros

A macro is allowed only when a function cannot do the job: it needs the call site or must vanish.

| Allowed | Job |
|---|---|
| `ENGINE_ASSERT(cond, ...)` | our own mistake; removed in profile and shipping |
| `ENGINE_VERIFY(cond, ...)` | must hold in every kind; stops the program |
| `ENGINE_LOG_TRACE` to `ENGINE_LOG_ERROR` | records file and line; trace and debug vanish in shipping |
| `ENGINE_PROFILE_SCOPE(name)` | timed scope; vanishes in shipping |
| `ENGINE_TRY_ASSIGN(var, expr)` | returns the error from the calling function |
| `ENGINE_REFLECT(Type, fields...)` | describes a type beside it |

Banned: constants, values or short functions as macros; macros that open a namespace or class; hidden `return` or `break` other than `ENGINE_TRY_ASSIGN`; and `#ifdef` outside `platform`, `gpu` and `core/base`. Compiler platform macros are read only in `platform` ([files and modules](../../../.claude/rules/engine/files-and-modules.md#inside-a-module)).

Feature switches are compile-time constants, so both branches are always checked by the compiler:

```cpp
inline constexpr bool IS_PROFILING = ENGINE_PROFILING != 0;

if constexpr (IS_PROFILING) {
    overlay.Draw(metrics);
}
```

## Layout, padding and alignment

The compiler adds padding so members sit on their natural boundary. Order members from largest to smallest.

```cpp
struct Wasteful { char Flag; double Time; int Count; };  // 24 bytes on 64-bit
struct Tight    { double Time; int Count; char Flag; };  // 16 bytes
```

| Kind of struct | Rule |
|---|---|
| Shared with the GPU | `alignas(16)`, no `vec3`, explicit padding, asserted size |
| In a file | fixed-width fields, explicit padding set to zero, offsets not pointers, asserted size |
| Hot arrays | split rarely used fields into a second array |
| Written by different threads | separate cache lines: 128 bytes on Apple silicon, 64 elsewhere |
| Everything else | order by size and stop |

```cpp
struct alignas(16) ViewUniforms {
    std::array<f32, 16> ViewProjection{};
    std::array<f32, 4> CameraPosition{};
    std::array<f32, 2> Viewport{};
    u32 Frame = 0;
    u32 Pad0 = 0;
};
static_assert(sizeof(ViewUniforms) == 96);
static_assert(offsetof(ViewUniforms, Viewport) == 80);
```

A `vec3` is the usual GPU trap: shader languages align it to 16 bytes and C++ does not. Never use `#pragma pack`: unaligned reads are slow or fail on the web. `-Wpadded` is on for `formats` and GPU struct files only, because elsewhere it is noise.

## Decision: a small subset of C++20

- **What:** the rules above.
- **Why:** agents write more code than you can read, so fewer ways to write it matters. Rejected: the whole language with review as the only guard.
- **How:** compiler flags, `clang-format`, `clang-tidy` and [checks](../build/safety-and-testing.md); a rule with no tool is reviewed.
- **Impact:** some libraries need a wrapper to fit.

## Decision: no exceptions and no RTTI

- **What:** compile with `-fno-exceptions -fno-rtti`.
- **Why:** smaller web builds and visible failure paths. Rejected: exceptions, which cost size on the web and must match in every library.
- **How:** `Result` everywhere; a library that throws is built apart and caught at its wrapper. Jolt's RTTI option must match.
- **Impact:** a library that reports errors only by throwing is a poor choice.

## Decision: kebab-case files

- **What:** C++, shader and folder names use `kebab-case`.
- **Why:** it is your rule for new files, and C++ does not require another form. Rejected: `snake_case` from the earlier design.
- **How:** `tools/checks` rejects other names; CMake's own file names stay.
- **Impact:** the trial's files are renamed when they move.
- **Since:** superseded by [PascalCase C++ files](#decision-pascalcase-c-files-and-module-folders) and [camelCase folders](#decision-camelcase-folders). Do not follow it.

## Decision: PascalCase names, no prefixes

- **What:** types, concepts, enum values, template parameters, functions and all class and struct members are `PascalCase`; locals and parameters `camelCase`; constants `UPPER_CASE`; macros `ENGINE_` upper case. No `m_`, `s_` or `k` prefix and no trailing underscore. Booleans are questions. The [naming rule](../../../.claude/rules/engine/naming.md) has the forms.
- **Why:** you chose it on 2026-12-27, for readable code. Rejected: `camelCase` functions with `m_`, `s_` and `k` prefixes.
- **How:** `readability-identifier-naming` in `.clang-tidy`, once the build runs it; until then, review.
- **Impact:** a member cannot share its name with a type or method it sits beside, so some take a longer name: `ViewCamera`, `DenseValues`.

## Decision: PascalCase C++ files and module folders

Supersedes: [kebab-case files](#decision-kebab-case-files)

- **What:** `.cpp`, `.h` and `.hlsl` files are `PascalCase`, named after their main type. `main.cpp` and tool-required names stay. Python stays `snake_case`.
- **Why:** you chose it on 2026-12-27, to avoid `kebab-case` in C++ and game engines. Shaders follow because they sit beside the C++. Rejected: `kebab-case`.
- **How:** the `names` [check rule](../build/safety-and-testing.md#rules-from-step-1).
- **Impact:** file names carry capitals, and a wrong case builds on macOS but fails on a case-sensitive disk.
- **Since:** the folder part is [superseded](#decision-camelcase-folders); the file part stands.

## Decision: camelCase folders

Supersedes: the folder part of [PascalCase C++ files and module folders](#decision-pascalcase-c-files-and-module-folders).

- **What:** every folder in the engine and game repositories starts lower case, with `camelCase` for more than one word, and so do `.cmake` file names. Include paths follow. Python stays `snake_case`; tool-required names stay.
- **Why:** you chose it on 2026-12-27. Rejected: `PascalCase` module folders, and `kebab-case` for folders.
- **How:** the `names` [check rule](../build/safety-and-testing.md#rules-from-step-1).
- **Impact:** a folder and the type named after it differ in case: `renderer/` holds `Renderer.h`.

## Decision: `.h` headers that hold only the contract

- **What:** headers are `.h`. A header holds declarations, types and constants; bodies are in `.cpp`, except templates and functions that must be `constexpr`.
- **Why:** you chose it on 2026-12-27: you include the `.h` to read the contract, never the implementation. Rejected: `.hpp`, and one-line accessors in headers.
- **How:** [files and modules](../../../.claude/rules/engine/files-and-modules.md#must), reviewed.
- **Impact:** `math` is no longer header-only unless all of it is `constexpr` or templates; a tool that reads `.h` as C must be told it is C++. Without link-time optimisation a small accessor costs a call. The [code snapshot](../history/web-trial.md#code-snapshot) keeps `.hpp`.

## Decision: the log is the one singleton

- **What:** `Log::Instance()` is the only singleton and the only mutable global.
- **Why:** you chose it on 2026-12-27; a log must work before anything is built and from any module. Rejected: passing a log to every constructor, and singletons for the renderer or assets, which tests cannot replace.
- **How:** [logging](../../../.claude/rules/engine/logging.md#the-log-is-a-singleton).
- **Impact:** it is the named exception to "no mutable globals". Its state is shared by every test case in a program, so tests reset it, and two cases that check the log cannot run in parallel in one program.

## Rule sources

Which published rules these were adapted from and what changed. Part of the [engine rules](../../../.claude/rules/engine/engine.md).

Read on 2026-12-27 from the default branch of each repository.

| Source | Licence | Used for |
|---|---|---|
| [affaan-m/ECC, rules/cpp](https://github.com/affaan-m/ECC/tree/main/rules/cpp) | MIT | file split by topic, `paths` headers, RAII, rule of zero, sanitisers |
| [awesome-cursorrules, cpp.mdc](https://github.com/PatrickJS/awesome-cursorrules/blob/main/rules/cpp.mdc) | CC0-1.0 | naming by meaning, early return, arrange-act-assert, composition |
| [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) | own licence, personal or internal use | the ideas behind ownership and types; no text copied |

### What was changed

| Their rule | Here | Why |
|---|---|---|
| Use exceptions | `Result`, exceptions off | web size and visible failure |
| `.at()` for safe access | library hardening plus checks | `.at()` reports by throwing |
| `std::thread` and locks | the job system | the web has a fixed thread pool |
| `snake_case` files | `PascalCase` C++ files | your choice, 2026-12-27 |
| GoogleTest | doctest | faster to compile |
| Use `shared_ptr` when shared | needs a written reason | hidden lifetimes |
| `clang-tidy --checks='*'` | a short chosen list | a noisy list gets ignored |
| Functions under 20 instructions | 40 lines aimed, 80 at most | matches the existing limits test |
| Doxygen on every public method | say what the signature cannot | restated names add noise |

The notices for the MIT source are in its repository; the files here are rewritten, not copied.

## The Cursor copy of the rules

The `.mdc` files are the Cursor form of the [engine rules for Claude](../../../.claude/rules/engine/engine.md).

Copy the `.mdc` files to `.cursor/rules/` in the engine repository. They were generated from the Claude rule files on 2026-12-27. Each body matches its Claude file, apart from the Context line and link depth. Change the Claude file first, then copy the same change.

`engine-core.mdc` always applies. The others apply by file pattern. They have not been tried in Cursor.

## Key takeaways

- A function, unless only a macro can do it; assert the size of every struct that leaves the CPU.
