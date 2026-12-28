---
description: C++ classes, functions, memory, errors, types and containers.
paths:
  - "engine/**/*.{h,cpp}"
  - "editor/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "tools/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# C++

## Classes and functions

**Governs:** all C++ in the engine and games.

Design: [memory design](../../../docs/design/subsystems/memory-and-limits.md).

### Must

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

### Never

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

## Memory and errors

**Governs:** all C++ in the engine and games; `shared_ptr` is allowed only in `editor/` and `tools/`.

Design: [memory design](../../../docs/design/subsystems/memory-and-limits.md).

### Initialise, copy, move

| Must | Never |
|---|---|
| set every variable on its declaring line; give members default member initialisers | declare then assign; add `Init()` or `Shutdown()` |
| pass small plain data (up to 16 bytes) by value, larger by `const T&` | copy a large value to read it |
| take by value and `std::move` when you keep it | `return std::move(local);` |
| delete copy on a type that owns a resource; delete copy and move when its address is held | rely on the default for either |
| mark a hand-written move constructor `noexcept` | use an object after moving from it |

```cpp
u32 count;  count = 0;   // bad
u32 total = 0;           // good
```

### Ownership

| Form | Use only when | Never |
|---|---|---|
| value | the default | |
| `std::unique_ptr<T>` | polymorphic, `Impl`, stable address, or built later | to avoid a copy |
| `const T&`, `T&` parameter | borrowing for one call | stored, or captured in a job or escaping lambda |
| reference or raw pointer member | a constructor-given dependency that outlives the object | a `Find` result or anything destroyed first |
| raw `T*` parameter or return | optional borrow | owning or `delete` |
| `std::shared_ptr`, `std::weak_ptr` | `editor/`, `tools/`, with `// shared: <why>` | `engine/`, `player/`, `samples/`, a game |
| `Id<Tag>`, handle | stored across a call or module, or the target can die first | used without `Find` |

`new`, `delete` and `malloc` appear only in `core`'s `memory/` folders and in tests. Wrap a C resource in an owning type at once. Declare members in build order.

### Pointer validity

| Must | Never |
|---|---|
| treat a container pointer as dead after any insert or erase | keep one across a frame, a job or a callback |
| call `Find` again after anything that can add or remove | cache a `Find` result in a member |
| mark `[[clang::lifetimebound]]` on a function returning a view of its object | return a view of a temporary |
| return a token from callback registration that unregisters itself | register without a way to remove |
| reset an arena only after every user is done | give arena data to a background job |

```cpp
Body* body = world.Find(id);
world.Create();
body->Velocity = {};   // bad: the body may have moved or gone
if (Body* current = world.Find(id)) { current->Velocity = {}; }   // good
```

### Errors

| Situation | Must |
|---|---|
| our bug | `ENGINE_ASSERT` |
| must never continue | `ENGINE_VERIFY` |
| bad file, input or setting | return `Result` with file and line; never assert |
| a limit reached by a game or a file | the behaviour its class states |
| missing asset | log once and use a placeholder |

Never ignore a `Result`, and never turn an error into a default in silence. An error message says what failed, which file or id and what to do.

## Types and containers

**Governs:** all C++ in the engine and games; the vector rules are relaxed in `tools/` and `editor/`.

Design: [limits](../../../docs/design/subsystems/memory-and-limits.md#which-container).

### Numbers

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

### Containers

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

### Text and choices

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
