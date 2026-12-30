---
title: "Memory and limits: who owns what, and every maximum"
description: "Ownership, handles, containers, and what happens at each maximum."
updatedAt: 2026-12-30
---

# Memory and limits: who owns what, and every maximum

> **Context**: Ownership, handles, containers, and what happens at each maximum. Up: [start here](../start-here.md).

The rules are in [C++](../../../.claude/rules/bfrost/cpp.md#memory-and-errors); this note holds the reasons, the designs and every maximum. See also [who owns what](../../architecture.md#who-owns-what).

## The short answer

**Ownership.** Set every variable where you declare it. Then take the first of these that fits:

1. a plain value;
2. `std::unique_ptr`, for the four cases below;
3. a handle, for anything that is stored and can be destroyed.

`std::shared_ptr` and `std::weak_ptr` are banned in engine and game code.

**Limits.** Built code has no fixed maximum, and tunable values are settings in `config/engine.ini` ([decision 89](#decision-no-fixed-limits-tunable-values-are-settings)). The maximums in the rest of this page were designed before that and are not to be built. A count read from a file is still checked before memory is allocated for it.

## Initialisation

Every local is set where it is declared ([MEM-01](../../../.claude/rules/bfrost/cpp.md#initialise)) and every member has a default ([MEM-02](../../../.claude/rules/bfrost/cpp.md#initialise)). An aggregate uses `{}` or designated initialisers, never a positional list of more than three values, and an array gets `{}`. A constant is `constexpr` if known at compile time, else `const`. An object that can fail to build comes from a factory returning `Result`.

```cpp
struct SpriteDesc {
public:
    TextureId Texture{};
    i32 Layer = 0;
    f32 Alpha = 1.0F;
};
const SpriteDesc desc{.Texture = atlas, .Layer = 2};   // good: the rest keep their defaults
SpriteDesc bad; bad.Layer = 2;                         // bad: built in two steps
```

`-ftrivial-auto-var-init` (pattern or zero, [safety](../build/safety-and-testing.md#run-time)) covers stack variables only. A member of a heap object is not covered, so the default member initialiser is what protects it.

## Copy or move

| The type is | Copy | Move | Pass it as |
|---|---|---|---|
| Small plain data, up to 16 bytes: number, id, `Vec4`, `span`, `string_view` | free | same as copy | value |
| Larger plain data: `Transform`, a descriptor | allowed | same as copy | `const T&` to read |
| Owns memory: `std::vector`, `std::string` | only where you mean it, written out | when handing it over | `const T&` or `std::span` to read; value then `std::move` to keep |
| Owns a resource: GPU object, file, job group, `unique_ptr` holder | deleted; offer `Clone()` if needed | allowed | `T&` or `const T&`; value to hand over |
| Its address is held elsewhere: a system in `Engine`, a callback owner | deleted | deleted | reference only |

- A move constructor you write by hand is `noexcept`. With exceptions on, `std::vector` copies instead of moving a copyable type without it. With exceptions off, Apple's library moved anyway (tried); other libraries are not tried.
- After `std::move(x)`, only assign to `x` or let it die.
- Return locals by value. Never `return std::move(local);`.
- Range loops take anything larger than 16 bytes by reference, with the type written out: `const Sprite&`.

```cpp
class Material {
public:
    void SetName(std::string name) { Name = std::move(name); }   // keeps it: value, then move
    void Draw(const Transform& at) const;                          // reads it: const&
private:
    std::string Name;
};
```

## Who may own or borrow

| Form | Meaning | Allowed | Never | Lifetime owner |
|---|---|---|---|---|
| value `T` | I own it | the default for locals, members, returns | | the enclosing object or scope |
| `std::unique_ptr<T>` | I own it, on the heap | only when: the type is polymorphic; it hides an `Impl`; its address must not change; it is built later than its owner | to "avoid a copy"; as a parameter unless ownership moves | whoever holds it |
| `const T&`, `T&` parameter | borrowed for this call | any function | stored in a member, a lambda that escapes or a job | the caller |
| reference member | borrowed for my whole life | a dependency given to the constructor that is built before me and destroyed after me; the class is not assignable | anything that can be destroyed first | the object that built both, usually `application::Engine` |
| raw `T*` parameter or return | borrowed, may be null | `Find` results, optional arguments, C library calls inside their wrapper | owning; `delete`; kept after the next change to the source | the container or owner it came from |
| raw `T*` member | optional dependency | same rule as a reference member | a result of `Find` | as for a reference member |
| `std::shared_ptr`, `std::weak_ptr` | shared | `source/editor/` and `source/tools/` only, with `// shared: <why>` | `source/engine/`, `source/runtime/`, `samples/`, `games/`, a game | the last holder |
| handle or `Id<Tag>` | someone else owns it | stored references across modules | dereferenced without `Find` | the module that issued it |

`new` and `delete` appear only inside `base`'s `memory/` folders and tests. A C resource is wrapped at once:

```cpp
using Window = std::unique_ptr<SDL_Window, decltype([](SDL_Window* w) { SDL_DestroyWindow(w); })>;
```

## Handle or pointer

Use a handle when **any** of these is true:

1. The holder stores it beyond the current call or frame.
2. The target can be destroyed while the holder lives.
3. It crosses a module boundary as stored data.
4. A script, editor, agent or job result refers to it.

Otherwise pass a reference. A file or network message holds a `PersistentId` or `AssetId`, never a run-time handle. The one exception is [a command naming an entity spawned during play](editor.md#talking-to-the-engine), which is checked and never stored.

```cpp
struct Turret { EntityId Target{}; };              // good: checked at each use
void Aim(world::World& world, const Turret& t) {
    if (const Transform* at = world.Find<Transform>(t.Target)) { PointAt(*at); }
}
struct BadTurret { public: Transform* Target = nullptr; };  // bad: dies when storage moves
```

## Keeping pointers valid

| Pointer, reference or view from | Dies at |
|---|---|
| `std::vector` element | any growth, insert or erase |
| `FixedVector` element | erase or `Clear`; the storage itself never moves |
| `SlotMap::Find` | erase of that item; treat any insert or erase as the end |
| `Pool::Acquire` | `Release` of that slot |
| arena allocation | `Reset` |
| `span`, `string_view` | whatever ends its source |
| `unique_ptr` target | the owner's destruction; stable until then |

Rules:

- Never store any of these in a member, a queue or a job, except the last row under the reference-member rule.
- Find, use, drop. Call `Find` again after anything that can add or remove.
- A function that returns a reference or view into its object is marked `[[clang::lifetimebound]]`, so Clang warns when the object is a temporary.
- A callback registration returns a token; destroying the token unregisters.
- A job takes data whose owner waits for that job group in its destructor.

## Which container

The order to choose in is the [container table](../../../.claude/rules/bfrost/cpp.md#containers-and-limits) in the C++ rule. What each one promises:

| Container | Capacity fixed | Element address |
|---|---|---|
| `std::array<T, N>` | compile time | stable |
| `FixedVector<T, N>` | compile time | stable storage |
| arena `std::span<T>` | when allocated | until `Reset` |
| `Pool<T, N>` | compile time | stable until release |
| `RingBuffer<T, N>` | compile time | overwritten |
| `SlotMap<T, Tag>` | at construction | use the id |
| `std::pmr::vector<T>` | `reserve` at construction or load | moves on growth |

Lookup by key: a sorted vector for few or rarely changed items, `std::unordered_map` with `reserve` for many outside hot loops, `std::map` only when ordered inserts are frequent.

```cpp
FixedVector<View, MAX_VIEWS> views;                       // good: at most 4, no heap
std::span<Sprite> sprites = frameArena.Array<Sprite>(count);  // good: gone at frame end
std::vector<Sprite> everyFrame;                           // bad: allocates in a frame
```

## When std::vector is allowed

All four must be true:

1. The count is known only at run time, and rows 1 to 6 do not fit.
2. A named maximum exists, and the code checks it before growing.
3. It is sized at start-up or load, not inside a warm frame.
4. It uses the module's tracked resource, so its bytes are counted.

The declaration says which maximum:

```cpp
std::pmr::vector<Body> Bodies{&Memory};   // limit: MAX_BODIES
```

`source/tools/` and `source/editor/` are exempt from points 3 and 4. A vector parsed from a file still needs point 2.

## At a limit

What happens in each class is rule [TYP-09](../../../.claude/rules/bfrost/cpp.md#containers-and-limits). Never grow past a limit, and never drop content or game state in silence.

| Class | Example |
|---|---|
| **Content**: a file asks for too much | 70,000 entities in a scene |
| **Request**: a game asks at run time | creating one entity too many |
| **Cosmetic**: losing some is harmless | debug lines, particles |
| **Internal**: only our bug can overflow it, whatever the content | pass list, metric registration |

## The limits table

**Superseded by decision 89** and kept for its reasons. No code has these constants.

Constants live in `source/engine/<layer>/<module>/include/<module>/limits.h`, one header per module. A game may lower a value in `game.json`, never raise it past the constant. The overlay shows use against each one.

| Constant | Module | Value | Class |
|---|---|---|---|
| `MAX_ENTITIES` | `world` | 32,768 | content, request |
| `MAX_SPRITES` per frame | `renderer` | 32,768 | request |
| `MAX_VIEWS` per frame | `renderer` | 4 | request |
| `MAX_BUFFERS`, `MAX_GPU_TEXTURES`, `MAX_PIPELINES` | `gpu` | 4,096, 2,048, 256 | request |
| `MAX_RECORDED_CALLS` | `gpu`, `null` only | 65,536 | internal |
| `MAX_INPUT_EVENTS` per frame | `platform` | 256 | request: pointer moves are merged first |
| `MAX_COMPONENT_TYPES` | `world` | 64 | internal |
| `MAX_TEXTURES`, `MAX_MATERIALS`, `MAX_MESHES` | `renderer` | 1,024 each | content, request |
| `MAX_LIGHTS` | `renderer` | 256 | request |
| `MAX_TEXT_RUNS` | `renderer` | 2,048 | request |
| `MAX_DEBUG_LINES` | `renderer` | 16,384 | cosmetic |
| `MAX_PARTICLES` | `renderer` | 65,536 | cosmetic |
| `MAX_BODIES` | `physics` | 4,096 | content, request |
| `MAX_CONTACTS_PER_STEP` | `physics` | 8,192 | request: extra pairs are skipped in body-id order, so replays match |
| `MAX_VOICES` | `audio` | 32 | cosmetic; music is never dropped |
| `MAX_ACTIONS`, `MAX_BINDINGS_PER_ACTION` | `application` | 64, 4 | content |
| `MAX_QUEUED_COMMANDS` | `control` | 1,024 | request |
| `MAX_EVENTS` per queue per frame | `base` | 4,096 | request |
| `MAX_FIXED_STEPS_PER_FRAME` | `application` | 4 | time is dropped and counted |
| `MAX_DEFERRED_CHANGES` per step | `world` | 8,192 | request |
| `MAX_PASSES` per frame | `renderer` | 32 | internal |
| `MAX_OVERLAY_LISTS` per view | `renderer` | 64 | cosmetic |
| `MAX_OVERLAY_VERTICES` per frame | `renderer` | 262,144 | cosmetic |
| `MAX_MEMORY_RESOURCES` | `base` | 64 | internal |
| `MAX_UNDO_ENTRIES`, `MAX_UNDO_BYTES` | `control` | 256, 16 MB | oldest dropped |
| Metric history | `base` | 600 frames | oldest overwritten |
| `MAX_ASSETS` | `assets` | 16,384 | content |
| `MAX_METRICS`, `MAX_CONSOLE_VARIABLES` | `base` | 256, 256 | internal |
| Log ring | `base` | 4,096 lines of 256 bytes | oldest overwritten |
| Path length | `formats` | 256 bytes | content |
| Scene file | `formats` | 8 MB, nesting 32 | content |
| Save file | [save files](services.md#save-files) | that note | content |
| Recursion on file data | `reflect` | depth 32 | content |

The [20-bit id index](core.md#handles-and-memory) caps any `SlotMap` at 1,048,575.

## Memory places

| Place | Size on a phone | Holds | Full means |
|---|---|---|---|
| Stack | 64 KB web default; 16 KB per function | small locals | crash, so the compiler checks the function size |
| Frame arena | 4 MB | per-frame lists | internal |
| Scratch arena, per worker | 1 MB | one job's buffers | internal |
| Level arena | 16 MB | data freed with the level | content |
| Module resources | the [memory budget](../build/performance.md#memory) | long-lived data | stops, because exceptions are off; check before a big load |
| GPU | the same budget | textures, buffers | evict, then refuse the load |

Add a custom allocator only after a profile shows the need.

## How it is checked

| Rule | Caught by | State |
|---|---|---|
| Unset local | `-Wuninitialized`, the fill pattern in develop | compiler |
| Unset member | `clang-tidy` `cppcoreguidelines-pro-type-member-init` | installed, not wired in |
| Use after move | `clang-tidy` `bugprone-use-after-move` | installed, not wired in |
| `return std::move(local)` | `-Wpessimizing-move`, part of `-Wall` | compiler |
| Temporary bound through `lifetimebound` | `-Wdangling` | compiler |
| `new`, `delete`, `shared_ptr`, `weak_ptr` in a banned folder | a text rule in the check script | not built |
| Dangling pointer at run time | handle generation check | designed |
| Rest | review | by hand |

### Limits and containers

| Claim | Checked by | How |
|---|---|---|
| A fixed array fits its budget | compiler | `static_assert(sizeof(Sprite) * MAX_SPRITES <= SPRITE_BYTES);` |
| No large stack frame | compiler | `-Wframe-larger-than=16384` |
| No silent narrowing of a count | compiler | `-Wconversion -Wsign-conversion` |
| Every vector names its limit | review | a `vector<` member has a known maximum |
| Banned containers | review | `std::list` and `std::deque` need a measurement, or items that must not move |
| A limit behaves as its class says | unit test per constant | fill to the maximum, add one, expect the class's result |
| No allocation in a warm frame | test | a counting `operator new` in `base/src/memory/heapCounter.cpp`, built in debug and release; 0 after 120 frames |
| Nothing is kept | [load loop test](../build/safety-and-testing.md#memory-leaks) | counters return to the start |

The counting `operator new` sees C++ allocations only, not a library's `malloc`. None of these checks is built.

## Decision: no shared ownership in the engine

Supersedes: the "written reason" allowance for `shared_ptr` in the [coding conventions](../../coding-conventions.md#why-some-features-are-banned).

- **What:** `shared_ptr` and `weak_ptr` are allowed only in `source/editor/` and `source/tools/`.
- **Why:** a written reason cannot be checked, and a folder can. Handles already do what `weak_ptr` does. Rejected: keeping the comment rule everywhere.
- **How:** the check script will fail on either name in the banned folders.
- **Impact:** a library that demands `shared_ptr` needs a wrapper.

## Decision: no fixed limits, tunable values are settings

- **What:** collections grow as needed. No `limits.h`. A value someone may want to tune is a setting in `config/engine.ini`, with the old number as its default. Replaces "everything has a maximum".
- **Why:** you chose this on 2026-12-29: the maximums refused work and could only be changed by rebuilding. Rejected: keeping named maximums.
- **How:** `Config::ReadU32`, `ReadF32` and `ReadBool` read a setting and fall back with a warning. Two bounds stay because the libraries require them: the log file count is at most 200,000 (spdlog), and INI section and key names are at most 49 characters (inih).
- **Impact:** runaway growth fails only when memory runs out, mostly on a phone or in a browser. A count from an untrusted file must still be checked before allocating ([SEC-03](../../../.claude/rules/bfrost/security.md)).

## Decision: everything has a maximum

- **What:** named constants, a stated behaviour at each, a test for each.
- **Why:** a phone and a browser tab have fixed memory. Rejected: growing until the system refuses, which fails far from the cause.
- **How:** `limits.h` per module; `SlotMap` takes its capacity at construction and returns an invalid id when full.
- **Impact:** a game that needs more changes a constant and sees the memory cost.
