---
date: 2026-12-27
tags: [type/reference, topic/game-engine, topic/architecture]
status: active
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# Classes and Functions

> **Context**: The order and shape of a class and a function. Part of the [engine rules](engine.md).

**Governs:** all C++ in the engine and games.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/classes-and-functions.md` | `.claude/rules/classes-and-functions.md` |
| Design behind it | [memory design](../../../docs/design/subsystems/memory-and-limits.md) | `docs/design/subsystems/memory-and-limits.md` |

## Must

| # | Rule | Checked by |
|---|---|---|
| 1 | Order a class: `public` (types, constants, factories, constructors, destructor, copy and move, commands, queries), then `protected` for interfaces only, then `private` with data members last | review |
| 2 | Use `struct` for plain data with no invariant, `class` when there is one | review |
| 3 | Make single-argument constructors `explicit`, except where a value converts on purpose, as in `Result` | `clang-tidy` |
| 4 | Make anything that can fail a factory returning `Result`; a constructor cannot fail | review |
| 5 | Declare none of the five special functions, or the set that states ownership | review |
| 6 | Declare the destructor in the header and define it in the source when the class holds `std::unique_ptr<Impl>` | compiler |
| 7 | Mark `const`, `constexpr` and `[[nodiscard]]` wherever true | review |
| 8 | Return results; use an output parameter only for a caller's buffer | review |

## Never

| # | Rule | Instead |
|---|---|---|
| 1 | A `bool` parameter that changes behaviour | `enum class` |
| 2 | Inheritance except to implement an interface that has a second implementation or a test double | composition |
| 3 | Deep nesting | return early |
| 4 | A comment that repeats the code | say why, and the units, ownership or failure the signature cannot |

```cpp
void Load(std::string_view path, bool isAsync);                             // bad: Load("a", true)
enum class LoadMode : u8 { Blocking, Background };
[[nodiscard]] Result<void> Load(std::string_view path, LoadMode mode);    // good
```

A factory that uses `std::make_unique` cannot call a private constructor. Make the constructor public and give it a passkey: a public nested `class Key` with a private `Key()` and `friend` the owner.
