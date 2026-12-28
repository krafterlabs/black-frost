---
title: "Memory and Limits"
description: "Variables and memory (initialise, copy, move, own, point), containers and limits, and what happens at each maximum."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Memory and Limits

> **Context**: Variables and memory (initialise, copy, move, own, point), containers and limits, and what happens at each maximum. Up: [Blackfrost](../overview.md). See also [who owns what](../architecture/hld.md#who-owns-what) and [memory budgets](../build/performance.md#memory).

## The short answer

Set every variable where declared. Value by default; `std::unique_ptr` for the four cases below; `std::shared_ptr` and `std::weak_ptr` banned in engine and game code. Name anything stored and destroyable by handle, not pointer.

Every collection has a named maximum with a stated, tested behaviour at it; use the first container below that fits (`std::vector` last). Numbers are proposals until measured.

## Initialisation

| Thing | Must | Never |
|---|---|---|
| Local | initialise on the declaring line | declare now, assign later; use a lambda or a function |
| Member | give a default member initialiser, except references and members every constructor sets from an argument | rely on a later `Init()` call |
| Aggregate | `{}` or designated initialisers | positional lists of more than three values |
| Array | `std::array<T, N> a{};` | leave elements unset before a read |
| Constant | `constexpr` if known at compile time, else `const` | `#define` |
| Object that can fail to build | factory returning `Result` | a half-built object with `IsValid()` |

```cpp
struct SpriteDesc {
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
- Range loops use `const auto&` or `auto&` for anything larger than 16 bytes.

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
| reference member | borrowed for my whole life | a dependency given to the constructor that is built before me and destroyed after me; the class is not assignable | anything that can be destroyed first | the object that built both, usually `app::Engine` |
| raw `T*` parameter or return | borrowed, may be null | `Find` results, optional arguments, C library calls inside their wrapper | owning; `delete`; kept after the next change to the source | the container or owner it came from |
| raw `T*` member | optional dependency | same rule as a reference member | a result of `Find` | as for a reference member |
| `std::shared_ptr`, `std::weak_ptr` | shared | `editor/` and `tools/` only, with `// shared: <why>` | `engine/`, `player/`, `samples/`, a game | the last holder |
| handle or `Id<Tag>` | someone else owns it | stored references across modules | dereferenced without `Find` | the module that issued it |

`new` and `delete` appear only inside `core`'s `memory/` folders and tests. A C resource is wrapped at once:

```cpp
using Window = std::unique_ptr<SDL_Window, decltype([](SDL_Window* w) { SDL_DestroyWindow(w); })>;
```

## Handle or pointer

Use a handle when **any** of these is true:

1. The holder stores it beyond the current call or frame.
2. The target can be destroyed while the holder lives.
3. It crosses a module boundary as stored data.
4. A script, editor, agent or job result refers to it.

Otherwise pass a reference. A file or network message holds a `PersistentId` or `AssetId`, never a run-time handle. The one exception is [a command naming an entity spawned during play](editor-design.md#talking-to-the-engine), which is checked and never stored.

```cpp
struct Turret { EntityId Target{}; };              // good: checked at each use
void Aim(scene::World& world, const Turret& t) {
    if (const Transform* at = world.Find<Transform>(t.Target)) { PointAt(*at); }
}
struct BadTurret { Transform* Target = nullptr; };  // bad: dies when storage moves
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

## How it is checked

| Rule | Caught by | State |
|---|---|---|
| Unset local | `-Wuninitialized`, the fill pattern in debug | compiler |
| Unset member | `clang-tidy` `cppcoreguidelines-pro-type-member-init` | installed, not wired in |
| Use after move | `clang-tidy` `bugprone-use-after-move` | installed, not wired in |
| `return std::move(local)` | `-Wpessimizing-move`, part of `-Wall` | compiler |
| Temporary bound through `lifetimebound` | `-Wdangling` | compiler |
| `new`, `delete`, `shared_ptr`, `weak_ptr` in a banned folder | `engine.py check`, a text rule | not built |
| Dangling pointer at run time | AddressSanitizer, handle generation check | designed |
| Rest | review | by hand |

## Decision: no shared ownership in the engine

Supersedes: the "written reason" allowance for `shared_ptr` in the [C++ rules](../rules/cpp-rules.md#never-use).

- **What:** `shared_ptr` and `weak_ptr` are allowed only in `editor/` and `tools/`.
- **Why:** a written reason cannot be checked, and a folder can. Handles already do what `weak_ptr` does. Rejected: keeping the comment rule everywhere.
- **How:** `engine.py check` fails on either name in the banned folders.
- **Impact:** a library that demands `shared_ptr` needs a wrapper.

## Which container

| Ask in this order | Use | Capacity fixed | Element address |
|---|---|---|---|
| 1. Count fixed at compile time? | `std::array<T, N>` | compile time | stable |
| 2. Small maximum, lives inside its owner? | `FixedVector<T, N>` | compile time | stable storage |
| 3. Built and thrown away each frame or level? | arena `std::span<T>` | when allocated | until `Reset` |
| 4. Acquired and returned one at a time? | `Pool<T, N>` | compile time | stable until release |
| 5. Keep only the newest N? | `RingBuffer<T, N>` | compile time | overwritten |
| 6. Others hold references to items? | `SlotMap<T, Tag>` | at construction | use the id |
| 7. None of the above | `std::pmr::vector<T>` | `reserve` at construction or load | moves on growth |
| Just looking, for one call | `std::span<const T>` | not an owner | |

- Keep `std::array`, `FixedVector` and `RingBuffer` over 4 KB out of the stack: the web stack is 64 KB by default.
- Lookup by key: a sorted vector for few or rarely changed items, `std::unordered_map` with `reserve` for many, `std::map` only when ordered inserts are frequent.
- Never `std::list` or `std::deque` without a measurement written beside it.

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

`tools/` and `editor/` are exempt from points 3 and 4. A vector parsed from a file still needs point 2.

## At a limit

| Class | Example | What happens |
|---|---|---|
| **Content**: a file asks for too much | 70,000 entities in a scene | the load returns `OutOfBudget` naming the limit, the value and the file; nothing changes |
| **Request**: a game asks at run time | creating one entity too many | returns an invalid id or `false`; logs once a second; adds to the metric `limit.hit` |
| **Cosmetic**: losing some is harmless | debug lines, particles | extra items are dropped and counted |
| **Internal**: only our bug can overflow it, whatever the content | pass list, metric registration | `ENGINE_VERIFY` stops the program |

Never grow past a limit, and never drop content or game state in silence.

## The limits table

Constants live in `engine/<layer>/<module>/include/engine/<module>/Limits.h`, one header per module. A game may lower a value in `game.json`, never raise it past the constant. The overlay shows use against each one.

| Constant | Module | Value | Class |
|---|---|---|---|
| `MAX_ENTITIES` | `scene` | 32,768 | content, request |
| `MAX_SPRITES` per frame | `renderer` | 32,768 | request |
| `MAX_VIEWS` per frame | `renderer` | 4 | request |
| `MAX_BUFFERS`, `MAX_GPU_TEXTURES`, `MAX_PIPELINES` | `gpu` | 4,096, 2,048, 256 | request |
| `MAX_RECORDED_CALLS` | `gpu`, `null` only | 65,536 | internal |
| `MAX_INPUT_EVENTS` per frame | `platform` | 256 | request: pointer moves are merged first |
| `MAX_COMPONENT_TYPES` | `scene` | 64 | internal |
| `MAX_TEXTURES`, `MAX_MATERIALS`, `MAX_MESHES` | `renderer` | 1,024 each | content, request |
| `MAX_LIGHTS` | `renderer` | 256 | request |
| `MAX_TEXT_RUNS` | `renderer` | 2,048 | request |
| `MAX_DEBUG_LINES` | `renderer` | 16,384 | cosmetic |
| `MAX_PARTICLES` | `renderer` | 65,536 | cosmetic |
| `MAX_BODIES` | `physics` | 4,096 | content, request |
| `MAX_CONTACTS_PER_STEP` | `physics` | 8,192 | request: extra pairs are skipped in body-id order, so replays match |
| `MAX_VOICES` | `audio` | 32 | cosmetic; music is never dropped |
| `MAX_ACTIONS`, `MAX_BINDINGS_PER_ACTION` | `app` | 64, 4 | content |
| `MAX_QUEUED_COMMANDS` | `control` | 1,024 | request |
| `MAX_EVENTS` per queue per frame | `core` | 4,096 | request |
| `MAX_FIXED_STEPS_PER_FRAME` | `app` | 4 | time is dropped and counted |
| `MAX_DEFERRED_CHANGES` per step | `scene` | 8,192 | request |
| `MAX_PASSES` per frame | `renderer` | 32 | internal |
| `MAX_OVERLAY_LISTS` per view | `renderer` | 64 | cosmetic |
| `MAX_OVERLAY_VERTICES` per frame | `renderer` | 262,144 | cosmetic |
| `MAX_MEMORY_RESOURCES` | `core` | 64 | internal |
| `MAX_UNDO_ENTRIES`, `MAX_UNDO_BYTES` | `control` | 256, 16 MB | oldest dropped |
| Metric history | `core` | 600 frames | oldest overwritten |
| `MAX_ASSETS` | `assets` | 16,384 | content |
| `MAX_METRICS`, `MAX_CONSOLE_VARIABLES` | `core` | 256, 256 | internal |
| Log ring | `core` | 4,096 lines of 256 bytes | oldest overwritten |
| Path length | `formats` | 256 bytes | content |
| Scene file | `formats` | 8 MB, nesting 32 | content |
| Save file | [save files](../lld/services.md#save-files) | that note | content |
| Recursion on file data | `reflect` | depth 32 | content |

The [20-bit id index](../lld/core.md#handles-and-memory) caps any `SlotMap` at 1,048,575.

## Memory places

| Place | Size on a phone | Holds | Full means |
|---|---|---|---|
| Stack | 64 KB web default; 16 KB per function | small locals | crash, so the compiler checks the function size |
| Frame arena | 4 MB | per-frame lists | internal |
| Scratch arena, per worker | 1 MB | one job's buffers | internal |
| Level arena | 16 MB | data freed with the level | content |
| Module resources | the [memory budget](../build/performance.md#memory) | long-lived data | stops, because exceptions are off; check before a big load |
| GPU | the same budget | textures, buffers | evict, then refuse the load |

## Enforcement

| Claim | Checked by | How |
|---|---|---|
| A fixed array fits its budget | compiler | `static_assert(sizeof(Sprite) * MAX_SPRITES <= SPRITE_BYTES);` |
| No large stack frame | compiler | `-Wframe-larger-than=16384` |
| No silent narrowing of a count | compiler | `-Wconversion -Wsign-conversion` |
| Every vector names its limit | `engine.py check` | a `vector<` member without `// limit:` fails |
| Banned containers | `engine.py check` | `std::list`, `std::deque` without `// measured:` |
| A limit behaves as its class says | unit test per constant | fill to the maximum, add one, expect the class's result |
| No allocation in a warm frame | test | a counting `operator new` in `core/src/memory/HeapCounter.cpp`, built in profiling kinds; 0 after 120 frames |
| Nothing is kept | [load loop test](../build/safety-and-testing.md#memory-leaks) | counters return to the start |

The counting `operator new` sees C++ allocations only, not a library's `malloc`. None of these checks is built.

## Decision: everything has a maximum

- **What:** named constants, a stated behaviour at each, a test for each.
- **Why:** a phone and a browser tab have fixed memory. Rejected: growing until the system refuses, which fails far from the cause.
- **How:** `Limits.h` per module; `SlotMap` takes its capacity at construction and returns an invalid id when full.
- **Impact:** a game that needs more changes a constant and sees the memory cost.

## Key takeaways

- Value, then `unique_ptr`, then handle; never shared in the engine.
- A limit without a test is a comment; refuse loudly, drop only cosmetics.
