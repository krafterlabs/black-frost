---
description: Number types, casts, struct layout, containers and limits; use when storing data or converting numbers.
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

> **Context**: Numbers, casts, struct layout, containers and their maximums. Part of the [engine rules](engine.md).

**Governs:** all C++ in the engine and games.

**Does not govern:** ownership ([memory and errors](memory-and-errors.md)), bytes from outside ([security](security.md)).

## Short answer

1. Fixed-width types for anything stored, sent or shared with the GPU.
2. Check the range before you narrow.
3. Every collection has a named maximum and a stated behaviour at it.
4. `std::vector` is the last choice.
5. No C casts.

## Numbers and bytes

| Use | Type |
|---|---|
| stored, sent or GPU | `u8` to `u64`, `i32`, `i64`, `f32` |
| index, id, flags | `u32` |
| arithmetic and differences | `i32`, `i64` |
| container and memory sizes | `usize` |
| game maths | `f32` |
| time | integer ticks |
| small local count | `int` |

### TYP-01 · MUST use a fixed-width type for anything stored, sent or shared with the GPU

**Why:** `long` differs on Windows, so a file written on one platform reads wrong on another.

```cpp
struct Section {   // Bad
public:
    long Offset = 0;
};

struct Section {   // Good
public:
    u32 Offset = 0;
};
```

**Checked by:** `static_assert` on size; review. **Source:** [formats design](../../../docs/design/lld/formats.md#cooked-formats)

### TYP-02 · SHOULD do arithmetic in signed types

**Why:** an unsigned difference below zero wraps to about four billion and passes a `>` check.

```cpp
const u32 left = capacity - used - need;                                  // Bad
const i64 left = i64{capacity} - i64{used} - i64{need};                   // Good
```

**Checked by:** `-Wsign-conversion` at mixed sites; review. **Source:** [^1], [^2]

### TYP-03 · MUST check the range before a narrowing cast

**Why:** `static_cast` cuts the value without a word, and a count of 65,537 becomes 1.

```cpp
const u16 count = static_cast<u16>(items.size());             // Bad
ENGINE_VERIFY(items.size() <= UINT16_MAX);
const u16 count = static_cast<u16>(items.size());             // Good
```

**Checked by:** `-Wconversion -Wsign-conversion` finds the silent ones. **Source:** [^3]

### TYP-04 · MUST NOT let a signed integer overflow

Widen first, or compare before you add.

**Why:** it is undefined behaviour; an optimised build may delete the check you wrote after it.

```cpp
const i32 area = width * height;                              // Bad
const i64 area = i64{width} * i64{height};                    // Good
```

**Checked by:** undefined-behaviour sanitiser. **Source:** [safety and testing](../../../docs/design/build/safety-and-testing.md#sanitisers)

### TYP-05 · MUST NOT compare floats for exact equality or count time in them

Use integer ticks for time and a tolerance for computed values.

**Why:** rounding drifts, and a long session misses the moment.

```cpp
if (elapsedSeconds == 1.0F) { Fire(); }      // Bad
if (elapsedSteps >= 60) { Fire(); }          // Good
```

**Checked by:** review; replay tests. **Source:** [architecture](../../../docs/design/architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-fixed-time-steps-and-one-seeded-generator)

### TYP-06 · MUST NOT use a C cast, or `reinterpret_cast` outside `formats` and `gpu`

Use `static_cast` or `std::bit_cast`.

**Why:** a C cast picks whichever conversion compiles, including a wrong one.

```cpp
u32 bits = *(u32*)&value;                        // Bad
const u32 bits = std::bit_cast<u32>(value);      // Good
```

**Checked by:** `-Wold-style-cast`; review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#never-use), [^4]

### TYP-07 · MUST pad a struct that is stored or shared with the GPU explicitly and assert its size

GPU structs are `alignas(16)` with no `vec3`. Never `#pragma pack`.

**Why:** the compiler and the shader place fields differently, and the draw reads garbage.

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

**Checked by:** `static_assert`; `-Wpadded` on `formats` and GPU struct files. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#layout-padding-and-alignment)

## Containers and limits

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

### TYP-08 · MUST give every collection a named maximum in the module's `Limits.h`

**Why:** a phone and a browser tab have fixed memory; unbounded growth fails far from its cause.

```cpp
std::vector<Body> Bodies;                               // Bad
std::pmr::vector<Body> Bodies{&Memory};   // limit: MAX_BODIES      Good
```

**Checked by:** `engine.py check` vector-member rule (not built); a test per constant. **Source:** [limits](../../../docs/design/subsystems/memory-and-limits.md#the-limits-table)

### TYP-09 · MUST do the stated thing when a collection is full

| Class | At the limit |
|---|---|
| content: a file asks too much | return `OutOfBudget` naming limit, value and file; change nothing |
| request: a game asks | return invalid id or `false`; log once a second; count `limit.hit` |
| cosmetic | drop and count |
| internal: only our bug | `ENGINE_VERIFY` |

**Why:** silent dropping loses game state, and growing past the limit fails later.

```cpp
(void)bodies.TryPush(body);                                  // Bad: lost in silence
if (!bodies.TryPush(body)) { metrics.Add(LimitHit, 1); return false; }   // Good
```

**Checked by:** fill, add one, expect the class's result. **Source:** [at a limit](../../../docs/design/subsystems/memory-and-limits.md#at-a-limit)

### TYP-10 · SHOULD take the first container in the table that fits

**Why:** each step down adds allocation or unstable addresses.

```cpp
std::vector<View> views;                  // Bad: at most 4
FixedVector<View, MAX_VIEWS> views;       // Good
```

**Checked by:** review. **Source:** [which container](../../../docs/design/subsystems/memory-and-limits.md#which-container)

### TYP-11 · MUST NOT use `std::list` or `std::deque` without a measurement beside it

**Why:** pointer chasing costs cache misses that a vector does not have.

```cpp
std::list<Event> Events;                                 // Bad
std::list<Event> Events;   // measured: <numbers>        Good only with real numbers
```

**Checked by:** `engine.py check` slow-containers rule (not built). **Source:** [check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1)

### TYP-12 · MUST keep a fixed container over 4 KB off the stack

**Why:** the web stack is 64 KB, and overflowing it crashes.

```cpp
std::array<Sprite, MAX_SPRITES> sprites{};                              // Bad: local
std::span<Sprite> sprites = frameArena.Array<Sprite>(count);            // Good
```

**Checked by:** `-Wframe-larger-than=16384` for the largest ones. **Source:** [limits](../../../docs/design/subsystems/memory-and-limits.md#which-container)

### TYP-13 · SHOULD pass `std::span` to read a sequence and `std::string_view` to read text

Never store either past its source.

```cpp
void Draw(const std::vector<Sprite>& sprites);    // Bad
void Draw(std::span<const Sprite> sprites);       // Good
```

**Why:** the caller may hold any contiguous container.

**Checked by:** review. **Source:** [^5]

### TYP-14 · SHOULD model a fixed set as `enum class` with a base type and a `switch` with no `default`

**Why:** a new value then warns at every switch that forgot it.

```cpp
switch (state) { case DeviceState::Ready: Run(); break; default: break; }   // Bad
```

```cpp
switch (state) {                              // Good
    case DeviceState::Requesting: break;
    case DeviceState::Ready: Run(); break;
    case DeviceState::Failed: Stop(); break;
    case DeviceState::Lost: Reload(); break;
}
```

**Checked by:** `-Wswitch`. **Source:** [^6]

### TYP-15 · MUST use the engine generator for randomness

**Why:** `std::rand` and the standard distributions differ between libraries, so a replay diverges.

```cpp
const int roll = std::rand() % 6;       // Bad
const u32 roll = random.Below(6);       // Good
```

**Checked by:** replay test; review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#never-use), [^7]

## Text, choices and banned tools

| Need | Use |
|---|---|
| owned text | `std::string`, with a maximum length if it came from a file |
| borrowed text | `std::string_view`, never stored past its source |
| a key known at build time | hashed `StringId` |
| maybe a value | `std::optional` |
| value or failure | `Result<T>` |
| one of several types | `std::variant`, not inheritance |
| an engine object | a typed id, never a stored pointer |

### TYP-16 · MUST NOT use iostream, `std::regex`, or `std::function` called per frame

Use `std::format_to_n`, a small parser, and a template parameter or function reference.

**Why:** they add code size and allocate where you cannot see it.

```cpp
void Each(std::function<void(Body&)> visit);            // Bad: may allocate
template <class Visit> void Each(Visit&& visit);        // Good
```

**Checked by:** review; `engine.py check` output rule for iostream (not built). **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#never-use)

### TYP-17 · SHOULD NOT use `std::unordered_map` in a hot loop

Use a sorted array or a `SlotMap`.

**Why:** each lookup chases a pointer and allocation is per node.

```cpp
std::unordered_map<u32, Body> bodies;    // Bad: walked every step
SlotMap<Body, BodyTag> bodies;           // Good
```

**Checked by:** review; benchmark. **Source:** [which container](../../../docs/design/subsystems/memory-and-limits.md#which-container)

### TYP-18 · MUST NOT add a macro outside the allowed set, or use `#ifdef` outside `platform`, `gpu` and `core/base`

Allowed: `ENGINE_ASSERT`, `ENGINE_VERIFY`, `ENGINE_LOG_*`, `ENGINE_PROFILE_SCOPE`, `ENGINE_TRY_ASSIGN`, `ENGINE_REFLECT`. Use `constexpr` values and `if constexpr` for switches.

**Why:** macros ignore scope and types, and code in a dead `#ifdef` stops compiling unnoticed.

```cpp
#define MAX_VIEWS 4                      // Bad
constexpr u32 MAX_VIEWS = 4;             // Good
```

**Checked by:** review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#macros)

### TYP-19 · SHOULD order struct members from largest to smallest

```cpp
struct Bad {   // 24 bytes
public:
    bool Live;
    u64 Key;
    bool Seen;
};

struct Good {   // 16 bytes
public:
    u64 Key;
    bool Live;
    bool Seen;
};
```

**Why:** less padding, so more items per cache line.

**Checked by:** review. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#layout-padding-and-alignment)

### TYP-20 · SHOULD write the type instead of `auto`

`auto` is fine when the type is on the same line, for an iterator, and for a lambda.

**Why:** the reader sees what a value is without opening another file.

```cpp
auto count = world.Count();    // Bad
u32 count = world.Count();     // Good
```

**Checked by:** review.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| TYP-08 | `tools/`, `editor/`: sizing at load and tracked resources not required; a parsed vector still needs a maximum | `// limit: NAME` |
| TYP-11 | a measured hot path | `// measured: <result>` |

## Checklist

- [ ] New collections name a limit and a test fills it.
- [ ] New stored or GPU structs assert size and offsets.

```bash
python3 tools/engine.py test --kind sanitize
```

Not built yet; say which checks you could not run.

## References

- [Memory and limits](../../../docs/design/subsystems/memory-and-limits.md)
- [C++ coding rules](../../../docs/design/rules/cpp-rules.md)
- Siblings: [memory and errors](memory-and-errors.md), [security](security.md), [shaders](shaders.md)

## Footnotes

[^1]: [C++ Core Guidelines ES.102](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-signed)
[^2]: [C++ Core Guidelines ES.100](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-mix)
[^3]: [C++ Core Guidelines ES.46](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-narrowing)
[^4]: [C++ Core Guidelines ES.48](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-casts)
[^5]: [C++ Core Guidelines F.24](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rf-range)
[^6]: [C++ Core Guidelines Enum.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#renum-class)
[^7]: [SEI CERT MSC50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/miscellaneous-msc/msc50-cpp)
