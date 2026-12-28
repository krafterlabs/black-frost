---
description: Ownership, lifetimes, Result and asserts; use for any C++ that allocates, keeps references or can fail.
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

> **Context**: How C++ here initialises, owns, borrows and reports failure. Part of the [engine rules](engine.md).

**Governs:** every `.h` and `.cpp` in `engine/`, `editor/`, `player/`, `tools/`, `tests/`, `samples/` and a game's `src/`.

**Does not govern:** container choice and maximums ([types and containers](types-and-containers.md)), locks and jobs ([threading](threading.md)), untrusted input and `reinterpret_cast` ([security](security.md)), class layout ([classes and functions](classes-and-functions.md)).

## Short answer

1. Set every variable and member where you declare it.
2. Keep an id, not a pointer, past the current call.
3. Hold by value. Never `new`, `delete` or `shared_ptr` in engine or game code.
4. Bad input returns a `Result`. Asserts are only for our own mistakes.
5. Never ignore a `Result`.

## Rules

### MEM-01 · MUST initialise every local on the line that declares it

**Why:** a path that skips the later assignment reads garbage, and the result differs between build kinds.

```cpp
// Bad
u32 count;
count = entities.Size();
const u32 count = entities.Size();    // Good
```

**Checked by:** `-Wuninitialized`; the debug fill pattern. **Source:** [memory design], [^1], [^12]

### MEM-02 · MUST give every member a default initialiser

References, and members every constructor sets from an argument, are the only ones without.

**Why:** the fill flag covers stack variables only, so a member of a heap object stays garbage until something writes it.

```cpp
struct Camera {   // Bad
public:
    Vec2 Centre;
    f32 Height;
};

struct Camera {   // Good
public:
    Vec2 Centre{};
    f32 Height = 7.2F;
};
```

**Checked by:** `cppcoreguidelines-pro-type-member-init` (installed, not wired in). **Source:** [memory design], [^1]

### MEM-03 · MUST NOT use a container pointer after the next insert or erase

**Why:** the item may have moved, so the pointer reads another entity's data or freed memory. It often works in a test and fails in a game.

```cpp
// Bad: Remove moves the last item into the gap
Transform* playerTransform = transforms.Find(player);
transforms.Remove(enemy);
playerTransform->Position = spawn;

// Good: change the store first, then find
transforms.Remove(enemy);
if (Transform* current = transforms.Find(player)) {
    current->Position = spawn;
}
```

**Checked by:** sanitiser run (catches freed memory, not a moved item); review. **Source:** [memory design], [^2], [^13]

### MEM-04 · MUST store an id, not a pointer, for anything kept past the current call

A file or network message holds a `PersistentId` or `AssetId`, never a run-time id.

**Why:** the target can be destroyed while the holder lives. A stale id is refused by `Find`; a stale pointer is not.

```cpp
struct Turret {   // Bad
public:
    Transform* Target = nullptr;
};

struct Turret {   // Good
public:
    EntityId Target{};
};

if (const Transform* targetTransform = world.Find<Transform>(turret.Target)) {
    PointAt(*targetTransform);
}
```

**Checked by:** review; the id generation check at run time. **Source:** [memory design], [^14]

### MEM-05 · MUST NOT give a job or stored callback a reference that can die before it runs

**Why:** the frame or scope ends first and the job writes into reused memory.

```cpp
auto work = [&chunks](u32 first, u32 last) {
    Build(chunks.subspan(first, last - first));
};

scheduler.ParallelFor(Pending, count, 4, work);   // Bad: a member group, locals captured, no wait

jobs::Group group;                                // Good: wait before the locals die
scheduler.ParallelFor(group, count, 4, work);
scheduler.Wait(group);
```

**Checked by:** thread and address sanitiser, once workers exist; review. **Source:** [jobs design], [memory design], [^15]

### MEM-06 · MUST mark a function that returns a reference or view into its object `[[clang::lifetimebound]]`

**Why:** without it, binding the result of a temporary compiles silently and dangles.

```cpp
std::string_view Name() const;                              // Bad
std::string_view Name() const [[clang::lifetimebound]];     // Good: Clang warns on a temporary
```

**Checked by:** `-Wdangling`. **Source:** [memory design], [^3]

### MEM-07 · MUST return a token from a callback registration that unregisters when destroyed

**Why:** a listener left behind calls into a destroyed object, and counters show it only as a leak.

```cpp
// Names are illustrative: no registration type is designed yet.
window.OnResize(callback, this);                       // Bad: nothing removes it
Subscription resized = window.OnResize(callback, this); // Good: a member; removes itself
```

**Checked by:** listener count in the load loop test (not built). **Source:** [safety and testing]

### MEM-08 · MUST NOT call `new`, `delete`, `malloc`, `calloc`, `realloc` or `free`

Use a value, a container, `std::make_unique`, an `Arena` or a `Pool`.

**Why:** a manual pair leaks on every early return, and bytes outside a named resource are not counted.

```cpp
Mixer* mixer = new Mixer();                    // Bad
Mixer mixer;                                   // Good: a value
```

**Checked by:** `engine.py check` allocation rule (not built). **Source:** [check rules], [^4], [^16]

### MEM-09 · MUST use `std::unique_ptr` only when a value cannot work

The four cases: the type is polymorphic, it hides an `Impl`, its address must not change, or it is built later than its owner. Never to avoid a copy.

**Why:** a heap object adds an allocation and a null state that every reader must handle.

```cpp
std::unique_ptr<Camera> ViewCamera;   // Bad: a plain struct
Camera ViewCamera;                    // Good
std::unique_ptr<Game> ActiveGame;     // Good: polymorphic
```

**Checked by:** review. **Source:** [memory design], [^5]

### MEM-10 · MUST NOT use `std::shared_ptr` or `std::weak_ptr` outside `editor/` and `tools/`

Own it in one place and hand out an `Id<Tag>`.

**Why:** nobody can say when the object dies, and a cycle never frees.

```cpp
std::shared_ptr<Texture> Atlas;   // Bad
TextureHandle Atlas{};            // Good: the renderer owns it
```

**Checked by:** `engine.py check` shared-ownership rule (not built). **Source:** [memory design]

### MEM-11 · MUST wrap a C resource in an owning type at the call that creates it

**Why:** the first early return between create and destroy leaks it.

```cpp
SDL_Window* window = SDL_CreateWindow(title, width, height, 0);   // Bad

using Window = std::unique_ptr<SDL_Window,
    decltype([](SDL_Window* held) {
        SDL_DestroyWindow(held);
    }) > ;
Window window{SDL_CreateWindow(title, width, height, 0)};         // Good
```

**Checked by:** `cppcoreguidelines-owning-memory`; review. **Source:** [memory design], [^6]

### MEM-12 · MUST delete copy on a type that owns a resource

Delete move too when something holds its address, such as a system in `Engine` or a callback owner.

**Why:** two copies release one GPU object or file twice.

```cpp
class Group {   // Bad: a copy waits for work it was never given
private:
    u32 Pending = 0;
};

class Group {                       // Good
public:
    Group() = default;
    Group(const Group&) = delete;
    Group& operator=(const Group&) = delete;
    Group(Group&&) = delete;
    Group& operator=(Group&&) = delete;
private:
    u32 Pending = 0;
};
```

**Checked by:** compiler, where a copy is attempted; review. **Source:** [memory design], [^7]

### MEM-13 · MUST mark a hand-written move constructor and assignment `noexcept`

**Why:** `std::vector` may copy instead of move without it. With exceptions off, only Apple's library was seen to move anyway.

```cpp
Mesh(Mesh&& other);            // Bad
Mesh(Mesh&& other) noexcept;   // Good
```

**Checked by:** `performance-noexcept-move-constructor`. **Source:** [memory design], [^8]

### MEM-14 · MUST NOT read an object after moving from it

**Why:** its value is unspecified, so code that works today can find it empty tomorrow.

```cpp
// Bad
SetName(std::move(name));
Announce(name);

// Good
Announce(name);
SetName(std::move(name));
```

**Checked by:** `bugprone-use-after-move` (installed, not wired in). **Source:** [memory design], [^9], [^17]

### MEM-15 · SHOULD pass by what the function does with the argument

| It | Takes |
|---|---|
| reads up to 16 bytes: number, id, `Vec4`, `span`, `string_view` | by value |
| reads something larger | `const T&` |
| keeps it | by value, then `std::move` |

**Why:** otherwise each call copies, and a kept value copies twice.

```cpp
// Bad: always copies
void SetName(const std::string& name) {
    Name = name;
}

// Good
void SetName(std::string name) {
    Name = std::move(name);
}
```

**Checked by:** `performance-*`; review. **Source:** [memory design], [^10]

### MEM-16 · MUST NOT write `return std::move(local);`

**Why:** it blocks the compiler from building the result in place.

```cpp
return std::move(mesh);   // Bad
return mesh;              // Good
```

**Checked by:** `-Wpessimizing-move`. **Source:** [memory design], [^11]

### MEM-17 · MUST return a `Result` for a bad file, message, input or setting

The error says what failed, which file or id, and what to do.

**Why:** an assert stops the player's game for a fault that is in the data, and is compiled out of shipping.

```cpp
ENGINE_ASSERT(header.Version == SCENE_VERSION);   // Bad
if (header.Version > SCENE_VERSION) {             // Good
    return Error{ErrorCode::Unsupported, std::format("{}: newer scene version; update the game", path)};
}
```

**Checked by:** broken-input and fuzz tests; review. **Source:** [architecture rules]

### MEM-18 · MUST choose `ENGINE_VERIFY` when continuing would corrupt state

`ENGINE_ASSERT` checks our own mistakes and is removed in profile and shipping. `ENGINE_VERIFY` stops the program in every kind.

**Why:** an assert that guards a write lets shipping carry on and damage a save.

```cpp
ENGINE_ASSERT(index < Slots.size());   // Bad: the write below runs unchecked in shipping
ENGINE_VERIFY(index < Slots.size());   // Good
Slots[index] = value;
```

**Checked by:** verify canary (not built); review. **Source:** [cpp rules], [core design]

### MEM-19 · MUST NOT put needed work inside `ENGINE_ASSERT`

**Why:** the macro is removed in profile and shipping. Whether its condition still runs is not designed, so assume it does not.

```cpp
ENGINE_ASSERT(queue.Push(event));                       // Bad
[[maybe_unused]] const bool isQueued = queue.Push(event);   // Good
ENGINE_ASSERT(isQueued);
```

**Checked by:** review. **Source:** [cpp rules]

### MEM-20 · MUST NOT discard a `Result`

Handle it or return it. Do not silence it with `(void)` or turn it into a default.

**Why:** a failed save or load then looks like success until the player loses data.

```cpp
(void)ApplySettings(text);                                          // Bad
if (auto applied = ApplySettings(text); !applied.IsOk()) {          // Good
    return applied.TakeFailure();
}
```

`ENGINE_TRY_ASSIGN(var, expr)` returns the error for you. It is two statements, so never make it the body of an unbraced `if`.

**Checked by:** `[[nodiscard]]` on `Result`, an error where warnings are errors. **Source:** [core design]

### MEM-21 · MUST NOT use `try`, `throw`, `catch` or a call that reports by throwing

**Why:** the build has `-fno-exceptions`, so the call ends the program instead of reporting.

```cpp
const T& value = std::get<T>(Stored);      // Bad
const T* value = std::get_if<T>(&Stored);  // Good: nullptr when it holds the error
```

**Checked by:** `-fno-exceptions` rejects the keywords, not the library calls; review. **Source:** [core design]

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| MEM-08 | `core`'s `memory/` folders and test folders | nothing: the path is the exception |
| MEM-08 | a method named like the call (`pool.free(`), `= delete`, `SDL_free` | nothing |
| MEM-10 | `editor/`, `tools/` | `// shared: <why>` |

No other rule has an exception. To break one, ask the owner and record a `## Decision:`.

## Checklist

- [ ] Every new member has an initialiser.
- [ ] No pointer, reference or view is stored past its source.
- [ ] Every new failure returns a `Result`, and a test feeds it the bad case.
- [ ] You said what you did not test.

`engine.py` is designed, not built:

```bash
python3 tools/engine.py check
```

```bash
python3 tools/engine.py test
```

```bash
python3 tools/engine.py test --kind sanitize
```

Until it exists, run the presets, once they exist, and say which checks you could not run:

```bash
cmake --preset engine-mac-development && cmake --build --preset engine-mac-development
```

```bash
ctest --preset engine-mac-development
```

## References

- [Memory and limits](../../../docs/design/subsystems/memory-and-limits.md)
- [core](../../../docs/design/lld/core.md), [jobs](../../../docs/design/lld/jobs.md)
- [Safety, testing and checks](../../../docs/design/build/safety-and-testing.md)
- [C++ coding rules](../../../docs/design/rules/cpp-rules.md)
- Siblings: [types and containers](types-and-containers.md), [threading](threading.md), [security](security.md), [classes and functions](classes-and-functions.md)

[memory design]: ../../../docs/design/subsystems/memory-and-limits.md
[core design]: ../../../docs/design/lld/core.md
[jobs design]: ../../../docs/design/lld/jobs.md
[safety and testing]: ../../../docs/design/build/safety-and-testing.md
[check rules]: ../../../docs/design/build/safety-and-testing.md#rules-from-step-1
[architecture rules]: ../../../docs/design/architecture/02-assets-and-content-tools.md#errors
[cpp rules]: ../../../docs/design/rules/cpp-rules.md#macros

## Footnotes

[^1]: [C++ Core Guidelines ES.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-always)
[^2]: [C++ Core Guidelines ES.65](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-deref)
[^3]: [Clang attribute reference: lifetimebound](https://clang.llvm.org/docs/AttributeReference.html#lifetimebound)
[^4]: [C++ Core Guidelines R.11](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rr-newdelete)
[^5]: [C++ Core Guidelines R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rr-owner)
[^6]: [C++ Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rr-raii)
[^7]: [C++ Core Guidelines C.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-five)
[^8]: [C++ Core Guidelines C.66](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-move-noexcept)
[^9]: [clang-tidy bugprone-use-after-move](https://clang.llvm.org/extra/clang-tidy/checks/bugprone/use-after-move.html)
[^10]: [C++ Core Guidelines F.16](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rf-in)
[^11]: [C++ Core Guidelines F.48](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rf-return-move-local)
[^12]: [SEI CERT EXP53-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp53-cpp)
[^13]: [SEI CERT CTR51-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/containers-ctr/ctr51-cpp)
[^14]: [SEI CERT EXP54-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp54-cpp)
[^15]: [SEI CERT EXP61-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp61-cpp)
[^16]: [SEI CERT MEM51-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/memory-management-mem/mem51-cpp)
[^17]: [SEI CERT EXP63-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp63-cpp)
