---
description: Classes, functions, ownership, errors, number types, casts, containers and limits; use for any C++.
paths:
  - "source/engine/**/*.{h,cpp}"
  - "source/adapters/**/*.{h,cpp}"
  - "source/editor/**/*.{h,cpp}"
  - "source/runtime/**/*.{h,cpp}"
  - "source/tooling/**/*.{h,cpp}"
  - "tests/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "games/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# C++

How C++ here is shaped, owns memory, reports failure and stores data. Part of the [engine rules](bfrost.md).

**Does not govern:** header contents and size limits ([files and modules](files-and-modules.md)), names ([naming](naming.md)), jobs and locks ([runtime](runtime.md)), bytes from outside ([security](security.md)).

Design: [Memory and limits](../../../docs/design/modules/memory-and-limits.md), [base](../../../docs/design/modules/core.md#base-types-errors-ids-memory-and-diagnostics), [coding conventions](../../../docs/coding-conventions.md).

## Classes and functions

- **CLS-01 · MUST** order a class public, protected, private, with data members last. Inside `public`: types, constants, factories, constructors, destructor, copy and move, commands, queries. A reader finds what they may call without reading what they may not.

  ```cpp
  class Mixer {                 // Good
  public:
      void Update();
      u32 VoiceCount() const;
  private:
      void Drop();
      u32 Voices = 0;
  };
  ```

- **CLS-02 · SHOULD** use `struct` for plain data and `class` when there is an invariant. The keyword tells a reader whether they may write a member directly.
- **CLS-03 · MUST** mark a single-argument constructor `explicit`. An implicit conversion turns a count into an object with no sign in the code. *Check: `google-explicit-constructor`.*
- **CLS-04 · MUST** create an object that can fail through a factory returning `Result`. Without exceptions a constructor cannot report failure, so the caller gets a half-built object. A factory using `std::make_unique` cannot call a private constructor. Make it public and take a passkey:

  ```cpp
  Device(const DeviceDesc& desc);   // Bad: needs IsValid()
  static Result<std::unique_ptr<Device>> Create(const DeviceDesc& desc);   // Good
  ```

  ```cpp
  class Device {
  public:
      class Key {
      private:
          friend class Device;
          Key() = default;
      };
      explicit Device(Key);   // public for make_unique, unusable outside
  };
  ```

- **CLS-05 · SHOULD** declare none of the special functions, or all that state ownership. Declaring one silently changes what the compiler generates for the others.
- **CLS-06 · MUST** define the destructor in the `.cpp` of a class holding `std::unique_ptr<Impl>`. The header cannot destroy a type it has only declared. *Check: compiler.*

  ```cpp
  ~Renderer() = default;   // Bad: in the .h
  ~Renderer();             // Good: = default in renderer.cpp
  ```

- **CLS-07 · MUST** mark a query `const`. A "query" that mutates then fails to compile. Do not write `[[nodiscard]]`; the owner removed it on 2026-12-29.
- **CLS-08 · SHOULD** return a result, not fill an output parameter. An output parameter is for a caller's buffer. The reader sees what comes out without opening the body.
- **CLS-09 · SHOULD NOT** take a `bool` that changes what a function does. Use an `enum class`. `Load(path, true)` says nothing at the call.
- **CLS-10 · MUST** inherit only to implement an interface. The interface needs a second implementation or a test double. A base class with state ties every child to its layout and order. Multiple inheritance of implementations is not allowed.
- **CLS-11 · MUST** mark an override `override`. A changed base signature then fails to compile instead of adding a new function. *Check: `modernize-use-override`.*
- **CLS-12 · MUST NOT** call a virtual function from a constructor or destructor. Call it after the factory has built the object. The derived part does not exist yet, so the base version runs.
- **CLS-13 · MUST** declare members in the order they are built. They are destroyed in reverse, so a member built from an earlier one must come after it. *Check: `-Wall` for initialiser order; review.*
- **CLS-14 · SHOULD** return early instead of nesting. The normal path then reads straight down.
- **CLS-15 · MUST** say what a signature cannot with a name or a type, not a comment (ENG-05).
- **CLS-16 · MUST** write `public:`, `protected:` or `private:` in every class and struct, and on every base. Leave nothing to the language default. The reader should not have to remember that `class` and `struct` default differently.
- **CLS-17 · MUST** name the captures of a lambda that is stored or given to a job, so what it can outlive is visible. A lambda used on the spot may capture `[&]`.
- **CLS-18 · MUST** write one statement per line and brace every `if`, `for` and `while`. A packed line hides a second action, and a missing brace lets a new line fall outside the branch. *Check: `.clang-format`, `readability-braces-around-statements`.*
- **CLS-20 · MUST** leave one empty line after a closing brace when more code follows. A block and the next step then read apart. Not before another closing brace or `else`. *Check: `tools/rules.py`.*

  ```cpp
  if (!window) {
      return 1;
  }

  application->Run();
  ```

- **CLS-19 · MUST** keep the variables of a `class` private, in their own `private:` section at the very end: public functions, then `private:` functions, then `private:` again for variables only. A `struct` of plain data has public fields and no private part. The reader finds the state in one place. *Check: `misc-non-private-member-variables-in-classes`; the separate section by review.*

## Memory and errors

### Initialise

- **MEM-01 · MUST** initialise every local on the line that declares it. A later assignment can be skipped, leaving garbage.
- **MEM-02 · MUST** give every member a default initialiser, unless it is a reference or every constructor sets it from an argument. The debug fill covers only the stack. `f32 Height = 7.2F;`

### Borrow

- **MEM-03 · MUST NOT** use a container pointer after the next insert or erase. The item may have moved.

  ```cpp
  Transform* current = transforms.Find(player);
  transforms.Remove(enemy);              // current now may point at another entity
  current = transforms.Find(player);     // find again before use
  ```

- **MEM-04 · MUST** keep an id, not a pointer, past the current call; files and messages hold `PersistentId` or `AssetId`, never a run-time id. `Find` refuses a stale id. `EntityId Target{};`
- **MEM-05 · MUST NOT** give a job or stored callback a reference that can die before it runs.

  ```cpp
  jobs::JobGroup group;                  // not a member group that outlives these locals
  scheduler.ParallelFor(group, count, 4, work);
  scheduler.Wait(group);                 // wait before the captured locals die
  ```

- **MEM-06 · MUST** mark a function returning a reference or view into its object `[[clang::lifetimebound]]`, so a use on a temporary warns.
- **MEM-07 · MUST** return a token from a callback registration that unregisters when destroyed, and keep it as a member.

### Own

- **MEM-08 · MUST NOT** call `new`, `delete`, `malloc`, `calloc`, `realloc` or `free`. Use a value, a container, `std::make_unique`, an `Arena` or a `Pool`, so bytes are counted and early returns do not leak.
- **MEM-09 · MUST** use `std::unique_ptr` only when a value cannot work: polymorphic type, `Impl`, fixed address, or built later than its owner. Never to avoid a copy.
- **MEM-10 · MUST NOT** use `std::shared_ptr` or `std::weak_ptr` outside `source/editor/` and `source/tooling/`. Own in one place and hand out an `Id<Tag>`.
- **MEM-11 · MUST** wrap a C resource in an owning type at the call that creates it.

  ```cpp
  using Window = std::unique_ptr<GLFWwindow,
      decltype([](GLFWwindow* held) { glfwDestroyWindow(held); })>;
  Window window{glfwCreateWindow(width, height, title, nullptr, nullptr)};
  ```

### Copy and move

- **MEM-12 · MUST** delete copy on a type that owns a resource, and move too when something holds its address. Two copies release it twice.
- **MEM-13 · MUST** mark a hand-written move constructor and assignment `noexcept`, or `std::vector` may copy instead.
- **MEM-14 · MUST NOT** read an object after moving from it. Its value is unspecified.
- **MEM-15 · SHOULD** take by value up to 16 bytes (numbers, ids, `Vec4`, `span`, `string_view`); larger and only read, by `const T&`; kept, by value and then `std::move`.
- **MEM-16 · MUST NOT** write `return std::move(local);`. It blocks building the result in place.

### Fail

- **MEM-17 · MUST** return a `Result` for a bad file, message, input or setting. The error says what failed, which file or id, and what to do. Bad data is not our bug.

  ```cpp
  if (header.Version > SCENE_VERSION) {
      return Error{ErrorCode::Unsupported, std::format("{}: newer scene version; update the game", path)};
  }
  ```

- **MEM-18 · MUST** use `BFROST_VERIFY` when continuing would corrupt state; it stops in every build kind. `BFROST_ASSERT` is removed in `dist` builds.
- **MEM-19 · MUST NOT** put needed work inside `BFROST_ASSERT`; assume it does not run in `dist` builds.

  ```cpp
  [[maybe_unused]] const bool isQueued = queue.Push(event);
  BFROST_ASSERT(isQueued);
  ```

- **MEM-20 · MUST** handle or return every `Result`. Never call a function that can fail and ignore its answer, hide it with `(void)`, or swap the error for a default value. A failed save then looks like it worked.

  ```cpp
  SaveGame(world);                                              // Bad: nobody sees the failure
  if (auto saved = SaveGame(world); !saved.IsOk()) {            // Good
      return saved.TakeFailure();
  }
  ```

  `BFROST_TRY_ASSIGN` (designed, not built) does this return for you. It expands to two statements, so always put braces around an `if` that holds it.

- **MEM-21 · MUST NOT** use `try`, `throw`, `catch` or a call that reports by throwing; with `-fno-exceptions` it ends the program. Use `std::get_if`, not `std::get`.

## Types and containers

### Numbers and bytes

Ask what the value means, then take the first row that fits.

| The value is | Type | Signed? |
|---|---|---|
| yes or no | `bool` | |
| one of a fixed set | `enum class` with a base type | |
| raw memory or file bytes | `std::byte` | |
| text | `std::string_view` to read, `std::string` to keep; `char` only for text | |
| an id or handle | `Id<Tag>` or the named id type | unsigned inside |
| a bit mask | `u8` to `u64` | unsigned: shifts are well defined |
| a size or count of things in memory | `usize` | unsigned, as the containers are |
| an index into a fixed-width table | `u32` | unsigned |
| a difference, offset, direction, or anything that can go below zero | `i32`, or `i64` if it can pass 2 billion | signed |
| game maths: position, speed, angle | `f32` | |
| time | integer ticks | |
| stored, sent or shared with the GPU | fixed width only: `u8` to `u64`, `i32`, `i64`, `f32` | as above |
| a small local counter | `int` | signed |

- **TYP-21 · MUST** choose signed or unsigned by what the value can do, not by habit. If any step of the maths can go below zero, convert to signed before that step. Unsigned is for bits, sizes, ids and stored fields.

  ```cpp
  const usize behind = current - previous;                                   // Bad: wraps if current is smaller
  const i64 behind = static_cast<i64>(current) - static_cast<i64>(previous); // Good
  ```

- **TYP-22 · SHOULD** use the narrowest type only in stored or GPU data and large arrays. In ordinary locals and parameters use `i32`, `u32` or `usize`: `u8` and `u16` arithmetic turns into `int` and needs a cast back.

- **TYP-01 · MUST** use a fixed-width type for anything stored, sent or shared with the GPU. `long` differs on Windows, so a file written on one platform reads wrong on another. *Check: `static_assert` on size; review.*
- **TYP-03 · MUST** check the range before a narrowing cast. `static_cast` cuts the value without a word, and a count of 65,537 becomes 1. *Check: `-Wconversion -Wsign-conversion` finds the silent ones.*
- **TYP-04 · MUST NOT** let a signed integer overflow. Widen first, or compare before you add. It is undefined behaviour; an optimised build may delete the check you wrote after it. *Check: review.*
- **TYP-05 · MUST NOT** compare floats for exact equality or count time in them. Use integer ticks for time and a tolerance for computed values. Rounding drifts, and a long session misses the moment. *Check: review; replay tests.*
- **TYP-06 · MUST NOT** use a C cast, or `reinterpret_cast` outside `formats` and `gpu`. Use `static_cast` or `std::bit_cast`. A C cast picks whichever conversion compiles, including a wrong one. *Check: `-Wold-style-cast`; review.*

  ```cpp
  u32 bits = *(u32*)&value;                        // Bad
  const u32 bits = std::bit_cast<u32>(value);      // Good
  ```

- **TYP-07 · MUST** pad a struct that is stored or shared with the GPU explicitly and assert its size. GPU structs are `alignas(16)` with no `vec3`. Never `#pragma pack`. The compiler and the shader place fields differently, and the draw reads garbage. *Check: `static_assert`; `-Wpadded` on `formats` and GPU struct files (not set).*

  ```cpp
  struct Light {   // Bad
  public:
      Vec3 Position;
      f32 Range;
      Vec3 Colour;
  };

  struct alignas(16) Light {                                 // Good
  public:
      std::array<f32, 4> PositionRange{};
      std::array<f32, 4> Colour{};
  };
  static_assert(sizeof(Light) == 32);
  ```

### Containers and limits

Use the first that fits.

| Order | When | Use |
|---|---|---|
| 1 | count fixed at compile time | `std::array<T, N>` |
| 2 | small maximum, owned in place | `FixedVector<T, N>` |
| 3 | rebuilt each frame or level | arena `std::span<T>` |
| 4 | acquired and returned singly | `Pool<T, N>` |
| 5 | only the newest N | `RingBuffer<T, N>` |
| 6 | others hold references | `SlotMap<T, Tag>` and `Id<Tag>` |
| 7 | none of the above | `std::pmr::vector<T>` with a module resource |

- **TYP-23 · MUST** read an INI file through `Config`, which uses inih's `INIReader` ([decision 118](../../../docs/design/modules/core.md#decision-settings-are-read-with-inihs-inireader)). Do not parse values again. One reader means one behaviour for a bad value. *Check: review.*
- **TYP-08 · MUST NOT** put a fixed maximum on a collection or a message; a value worth tuning is a setting in `config/engine.ini`. The owner chose this ([decision 89](../../../docs/design/modules/memory-and-limits.md#decision-no-fixed-limits-tunable-values-are-settings)). A count from an untrusted file is still checked ([security](security.md)). *Check: review (no automated check yet).*
- **TYP-09 · MUST** do the stated thing when a fixed-size container, chosen for speed, is full. Silent dropping loses game state. *Check: fill, add one, expect the class's result.*

  | Class | At the limit |
  |---|---|
  | content: a file asks too much | return `OutOfBudget` naming limit, value and file; change nothing |
  | request: a game asks | return invalid id or `false`; log once a second; count `limit.hit` |
  | cosmetic | drop and count |
  | internal: only our bug | `BFROST_VERIFY` |

- **TYP-10 · SHOULD** take the first container in the table that fits. Each step down adds allocation or unstable addresses.
- **TYP-11 · MUST NOT** use `std::list` or `std::deque` without a measurement beside it. Pointer chasing costs cache misses that a vector does not have. *Check: review (no automated check yet).*
- **TYP-12 · MUST** keep a fixed container over 4 KB off the stack. The web stack is 64 KB, and overflowing it crashes. *Check: `-Wframe-larger-than=16384` for the largest ones.*
- **TYP-13 · SHOULD** pass `std::span` to read a sequence and `std::string_view` to read text. Never store either past its source. The caller may hold any contiguous container.
- **TYP-14 · SHOULD** model a fixed set as `enum class` with a base type and a `switch` with no `default`. A new value then warns at every switch that forgot it. *Check: `-Wswitch`.*

  ```cpp
  // Bad
  switch (state) {
  case DeviceState::Ready:
      Run();
      break;
  default:
      break;
  }
  ```

  ```cpp
  // Good
  switch (state) {
  case DeviceState::Requesting:
      break;
  case DeviceState::Ready:
      Run();
      break;
  case DeviceState::Failed:
      Stop();
      break;
  case DeviceState::Lost:
      Reload();
      break;
  }
  ```

- **TYP-15 · MUST** use the engine generator (not built) for randomness. `std::rand` and the standard distributions differ between libraries, so a replay diverges. *Check: replay test; review.*

### Text, choices and banned tools

| Need | Use |
|---|---|
| owned text | `std::string`, with a maximum length if it came from a file |
| borrowed text | `std::string_view`, never stored past its source |
| a key known at build time | hashed `StringId` |
| maybe a value | `std::optional` |
| value or failure | `Result<T>` |
| one of several types | `std::variant`, not inheritance |
| an engine object | a typed id, never a stored pointer |

- **TYP-16 · MUST NOT** use iostream, `std::regex`, or `std::function` called per frame. Use `std::format_to_n`, a small parser, and a template parameter or function reference. They add code size and allocate where you cannot see it. *Check: review (no automated check yet).*
- **TYP-17 · SHOULD NOT** use `std::unordered_map` in a hot loop. Use a sorted array or a `SlotMap`. Each lookup chases a pointer and allocation is per node. *Check: review; benchmark.*
- **TYP-18 · MUST NOT** add a macro outside the allowed set, or use `#ifdef` outside `platform`, `gpu` and `base`. Allowed: `BFROST_ASSERT`, `BFROST_VERIFY`, `BFROST_LOG_*`, `BFROST_PROFILE_SCOPE`, `BFROST_TRY_ASSIGN`, `BFROST_REFLECT`. Use `constexpr` values and `if constexpr` for switches. Macros ignore scope and types, and code in a dead `#ifdef` stops compiling unnoticed.
- **TYP-19 · SHOULD** order struct members from largest to smallest. Less padding, so more items per cache line.
- **TYP-20 · SHOULD** write the type instead of `auto`. `auto` is fine when the type is on the same line, for an iterator, and for a lambda. The reader sees what a value is without opening another file.

## Exceptions

| Rule | Who or where | The code must carry |
|---|---|---|
| CLS-03 | a value type that converts on purpose, as `Result(T)` | nothing |
| MEM-08 | `base`'s `memory/` folders, test folders, a method named like the call, `= delete`, `SDL_free` | nothing |
| MEM-10 | `source/editor/`, `source/tooling/` | nothing |
| TYP-11 | a measured hot path | nothing |
| TYP-11 | a store whose items must not move while it grows | nothing |

Any other exception: ask the owner and record a `## Decision:`.

## Checked by

The memory rules. A tool: MEM-01, 08, 10, 13, 14, 16; MEM-21 (keywords only); MEM-02, 03 and 05 in part; MEM-06 only warns where the mark is already there. Planned, not built: MEM-07 and the MEM-18 canary. MEM-11, 12 and 15 in part. The rest: review.
