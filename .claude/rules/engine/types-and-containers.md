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

# Types and Containers

> **Context**: Which number, text and container type to use, and how each is bounded. Part of the [engine rules](engine.md).

**Governs:** all C++ in the engine and games; the vector rules are relaxed in `tools/` and `editor/`.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/types-and-containers.md` | `.claude/rules/types-and-containers.md` |
| Design behind it | [limits](../../../docs/design/subsystems/memory-and-limits.md#which-container) | `docs/design/subsystems/memory-and-limits.md` |

## Numbers

| Use | Type | Why |
|---|---|---|
| stored, sent or shared with the GPU | `u8` to `u64`, `i32`, `i64`, `f32` | same size everywhere |
| index, id, flags | `u32` | 4 billion is enough |
| arithmetic and differences | `i32`, `i64` | unsigned wraps below zero |
| container and memory sizes | `usize` | matches the library |
| game maths | `f32` | the GPU's type |
| time | integer ticks | floats drift |
| small local count | `int` | clear |

Never `long` (size differs on Windows) or `char` as a number. Narrow only with a checked cast; `-Wconversion` reports the rest.

## Containers

Use the first that fits. Never skip to `std::vector`.

| Order | When | Use |
|---|---|---|
| 1 | count fixed at compile time | `std::array<T, N>` |
| 2 | small maximum, owned in place | `FixedVector<T, N>` |
| 3 | rebuilt each frame or level | arena `std::span<T>` |
| 4 | acquired and returned one at a time | `Pool<T, N>` |
| 5 | only the newest N matter | `RingBuffer<T, N>` |
| 6 | others keep references to items | `SlotMap<T, Tag>` and `Id<Tag>` |
| 7 | none of the above | `std::pmr::vector<T>` with a module resource |

| Must | Never | Checked by |
|---|---|---|
| give every collection a named maximum in the module's `Limits.h` | grow without a bound | `engine.py check`, test |
| write `// limit: NAME` beside each `vector` member | a bare `std::vector` member | `engine.py check` |
| do the stated thing at a limit: error, invalid id, drop and count, or `ENGINE_VERIFY` | drop content in silence | unit test per constant |
| `reserve` at start-up or load | allocate in a warm frame | allocation test |
| pass `std::span` to only read a sequence | pass `const std::vector<T>&` | review |
| keep a fixed container over 4 KB off the stack | exceed a 16 KB stack frame | `-Wframe-larger-than` |
| write `// measured: <result>` beside `std::list` or `std::deque` | use them on a guess | `engine.py check` |

```cpp
std::vector<Body> Unbounded;                              // bad: no bound, not counted
std::pmr::vector<Body> Bodies{&Memory};   // limit: MAX_BODIES
```

## Text and choices

| Need | Must use |
|---|---|
| owned text | `std::string`, with a maximum length if it came from a file |
| borrowed text | `std::string_view`, never stored past its source |
| key known at build time | hashed `StringId` |
| one of a fixed set | `enum class` with a base type, `switch` with no `default` |
| maybe a value | `std::optional` |
| value or failure | `Result<T>` |
| one of several types | `std::variant`, not inheritance |
| reference to an engine object | a typed id, never a stored pointer |

`auto` only when the type is on the same line or is an iterator. Write out number types.
