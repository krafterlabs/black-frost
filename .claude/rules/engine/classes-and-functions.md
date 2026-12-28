---
description: Class layout and function signatures; use when writing or changing C++ types and functions.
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

> **Context**: The shape of a class and of a function signature. Part of the [engine rules](engine.md).

**Governs:** all C++ in the engine and games.

**Does not govern:** ownership and `Result` ([memory and errors](memory-and-errors.md)), header contents and size limits ([files and modules](files-and-modules.md)).

## Short answer

1. Public first, private last, data members at the very end.
2. Anything that can fail is a factory returning `Result`.
3. `enum class`, not a `bool` flag.
4. Composition before inheritance.
5. `const`, `explicit` and `[[nodiscard]]` wherever true.

## Rules

### CLS-01 · MUST order a class public, protected, private, with data members last

Inside `public`: types, constants, factories, constructors, destructor, copy and move, commands, queries.

**Why:** a reader finds what they may call without reading what they may not.

```cpp
class Mixer {                 // Good
public:
    void Update();
    [[nodiscard]] u32 VoiceCount() const;
private:
    void Drop();
    u32 Voices = 0;
};
```

**Checked by:** review. **Source:** [^1]

### CLS-02 · SHOULD use `struct` for plain data and `class` when there is an invariant

```cpp
struct Camera {   // Good: any value is legal
public:
    Vec2 Centre{};
    f32 Height = 7.2F;
};

class SlotMap;                                          // Good: must keep its free list right
```

**Why:** the keyword tells a reader whether they may write a member directly.

**Checked by:** review. **Source:** [^2]

### CLS-03 · MUST mark a single-argument constructor `explicit`

**Why:** an implicit conversion turns a count into an object with no sign in the code.

```cpp
Rng(u64 seed);            // Bad: Rng r = 5;
explicit Rng(u64 seed);   // Good
```

**Checked by:** review; a `clang-tidy` check once one is added. **Source:** [^3]

### CLS-04 · MUST create an object that can fail through a factory returning `Result`

**Why:** without exceptions a constructor cannot report failure, so the caller gets a half-built object.

```cpp
Device(const DeviceDesc& desc);   // Bad: needs IsValid()
[[nodiscard]] static Result<std::unique_ptr<Device>> Create(const DeviceDesc& desc);   // Good
```

A factory using `std::make_unique` cannot call a private constructor. Make it public and take a passkey:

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

**Checked by:** review. **Source:** [gpu design](../../../docs/design/lld/gpu.md#interface)

### CLS-05 · SHOULD declare none of the special functions, or all that state ownership

**Why:** declaring one silently changes what the compiler generates for the others.

```cpp
struct Sprite {   // Good: none
public:
    Rect Source;
};

class Group {                            // Good: states that it is not copyable
public:
    Group(const Group&) = delete;
    Group& operator=(const Group&) = delete;
};
```

**Checked by:** review. **Source:** [^4], [^5]

### CLS-06 · MUST define the destructor in the `.cpp` of a class holding `std::unique_ptr<Impl>`

**Why:** the header cannot destroy a type it has only declared.

```cpp
~Renderer() = default;   // Bad: in the .h
~Renderer();             // Good: = default in Renderer.cpp
```

**Checked by:** compiler. **Source:** [renderer design](../../../docs/design/lld/renderer.md#the-public-api)

### CLS-07 · MUST mark a query `const` and a result that must be used `[[nodiscard]]`

**Why:** a dropped return value or a mutating "query" compiles and misbehaves.

```cpp
u32 Size();                        // Bad
[[nodiscard]] u32 Size() const;    // Good
```

**Checked by:** compiler for `[[nodiscard]]` callers; review for the marking. **Source:** [^6]

### CLS-08 · SHOULD return a result, not fill an output parameter

An output parameter is for a caller's buffer.

```cpp
void Bounds(const Mesh& mesh, Aabb3& out);       // Bad
[[nodiscard]] Aabb3 Bounds(const Mesh& mesh);    // Good
usize CopyRing(std::span<char> out) const;       // Good: caller's buffer
```

**Why:** the reader sees what comes out without opening the body.

**Checked by:** review.

### CLS-09 · SHOULD NOT take a `bool` that changes what a function does

Use an `enum class`.

**Why:** `Load(path, true)` says nothing at the call.

```cpp
void Load(std::string_view path, bool isAsync);                       // Bad
enum class LoadMode : u8 { Blocking, Background };
[[nodiscard]] Result<void> Load(std::string_view path, LoadMode mode);   // Good
```

**Checked by:** review.

### CLS-10 · MUST inherit only to implement an interface

The interface needs a second implementation or a test double.

**Why:** a base class with state ties every child to its layout and order.

```cpp
class Door : public Entity, public Damageable {};   // Bad
struct Door {};
struct Health {   // Good: components
public:
    i32 Points = 3;
};
```

**Checked by:** review. **Source:** [scene design](../../../docs/design/lld/scene.md#why-not-a-class-tree), [^7]

Multiple inheritance of implementations is not allowed.

### CLS-11 · MUST mark an override `override`

**Why:** a changed base signature then fails to compile instead of adding a new function.

```cpp
void Update(LayerContext& context);            // Bad
void Update(LayerContext& context) override;   // Good
```

**Checked by:** review; a `clang-tidy` check once one is added. **Source:** [^8]

### CLS-12 · MUST NOT call a virtual function from a constructor or destructor

Call it after the factory has built the object.

**Why:** the derived part does not exist yet, so the base version runs.

```cpp
// Bad
Layer::Layer() {
    Update(context);
}
layer->Update(context);                // Good: after construction
```

**Checked by:** review. **Source:** [^9]

### CLS-13 · MUST declare members in the order they are built

**Why:** they are destroyed in reverse, so a member built from an earlier one must come after it.

```cpp
struct Bad {   // Gpu dies first
public:
    std::unique_ptr<Renderer> Draw;
    std::unique_ptr<gpu::Device> Gpu;
};

struct Good {
public:
    std::unique_ptr<gpu::Device> Gpu;
    std::unique_ptr<Renderer> Draw;
};
```

**Checked by:** `-Wall` for initialiser order; review. **Source:** [app design](../../../docs/design/lld/app.md#engine-ownership)

### CLS-14 · SHOULD return early instead of nesting

```cpp
// Bad
if (body) {
    if (body->IsAwake) {
        Step(*body);
    }
}

// Good
if (!body || !body->IsAwake) {
    return;
}
Step(*body);
```

**Why:** the normal path then reads straight down.

**Checked by:** review.

### CLS-15 · SHOULD comment only what the signature cannot say

The reason, the unit, the owner or the failure.

```cpp
u32 Count() const;                  // returns the count          Bad
void Remove(EntityId entity);       // moves the last item into the gap   Good
```

**Why:** a comment that repeats the code goes stale and misleads.

**Checked by:** review. **Source:** [^10]

### CLS-16 · MUST write `public:`, `protected:` or `private:` in every class and struct, and on every base

Leave nothing to the language default.

**Why:** the reader should not have to remember that `class` and `struct` default differently.

```cpp
struct Door : Openable {     // Bad: both defaults are silent
    bool IsOpen = false;
};

struct Door : public Openable {   // Good
public:
    bool IsOpen = false;
};
```

**Checked by:** review.

### CLS-17 · MUST name each lambda capture

Never `[=]` or `[&]`.

**Why:** a blanket capture hides what the lambda can change or outlive.

```cpp
// Bad
auto reset = [&] {
    total = 0;
};

// Good
auto reset = [&total] {
    total = 0;
};
```

**Checked by:** review.

### CLS-18 · MUST write one statement per line and brace every `if`, `for` and `while`

**Why:** a packed line hides a second action, and a missing brace lets a new line fall outside the branch.

```cpp
// Bad
if (!body) return;

// Good
if (!body) {
    return;
}
```

**Checked by:** review; `.clang-format` once it exists.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| CLS-03 | a value type that converts on purpose, as `Result(T)` | `// not explicit, on purpose: <why>` |

## Checklist

- [ ] Member order, `const`, `explicit`, `override` and `[[nodiscard]]` are right.
- [ ] No new base class without a second implementation or double.

```bash
python3 tools/engine.py check && python3 tools/engine.py test
```

Not built yet; until then use the presets that exist and say what you skipped.

## References

- [Memory and limits](../../../docs/design/subsystems/memory-and-limits.md)
- [core design](../../../docs/design/lld/core.md)
- Siblings: [memory and errors](memory-and-errors.md), [types and containers](types-and-containers.md)

## Footnotes

[^1]: [C++ Core Guidelines NL.16](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rl-order)
[^2]: [C++ Core Guidelines C.2](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-struct)
[^3]: [C++ Core Guidelines C.46](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-explicit)
[^4]: [C++ Core Guidelines C.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-zero)
[^5]: [C++ Core Guidelines C.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-five)
[^6]: [C++ Core Guidelines Con: constants and immutability](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rconst-immutable)
[^7]: [C++ Core Guidelines C.121](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rh-abstract)
[^8]: [C++ Core Guidelines C.128](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rh-override)
[^9]: [SEI CERT OOP50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/object-oriented-programming-oop/oop50-cpp)
[^10]: [C++ Core Guidelines NL.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rl-comments)
