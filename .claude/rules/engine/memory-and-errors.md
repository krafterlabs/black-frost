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

# Memory and Errors

> **Context**: Initialisation, copy and move, ownership, pointers and how failure is reported. Part of the [engine rules](engine.md).

**Governs:** all C++ in the engine and games; `shared_ptr` is allowed only in `editor/` and `tools/`.

## Where

| | Here, in the vault | In the engine repository |
|---|---|---|
| This rule | `rules/claude-rules/rules/memory-and-errors.md` | `.claude/rules/memory-and-errors.md` |
| Design behind it | [memory design](../../../docs/design/subsystems/memory-and-limits.md) | `docs/design/subsystems/memory-and-limits.md` |

## Initialise, copy, move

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

## Ownership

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

## Pointer validity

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

## Errors

| Situation | Must |
|---|---|
| our bug | `ENGINE_ASSERT` |
| must never continue | `ENGINE_VERIFY` |
| bad file, input or setting | return `Result` with file and line; never assert |
| a limit reached by a game or a file | the behaviour its class states |
| missing asset | log once and use a placeholder |

Never ignore a `Result`, and never turn an error into a default in silence. An error message says what failed, which file or id and what to do.
