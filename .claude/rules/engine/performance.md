---
description: Frame budgets and hot-code rules; use when writing per-frame code or optimising.
paths:
  - "engine/**/*.{h,cpp}"
  - "player/**/*.{h,cpp}"
  - "samples/**/*.{h,cpp}"
  - "src/**/*.{h,cpp}"
---

# Performance

> **Context**: Staying inside the budgets. Part of the [engine rules](engine.md).

**Governs:** C++ in `engine/`, `player/`, `samples/` and a game.

**Does not govern:** `tools/` and `editor/`; shaders ([shaders](shaders.md)); container choice ([types and containers](types-and-containers.md)).

## Short answer

1. No heap allocation in a warm frame.
2. No string building or virtual call per object.
3. Measure before and after.
4. Check the web build, not only the Mac.

## Budgets

| Main thread | ms | Other | Limit |
|---|---|---|---|
| input and commands | 0.2 | frame | 16.7 ms |
| fixed steps and physics | 2.5 | GPU | 12 ms |
| game update and animation | 1.5 | draw calls on a phone | 500 |
| building the render frame | 0.8 | heap allocations in a warm frame | 0 |
| culling and encoding | 2.5 | | |
| audio, assets, other | 0.5 | **main-thread total** | **8.0** |

All are proposals until measured on a phone. Source: [performance](../../../docs/design/build/performance.md#budgets).

## Rules

### PERF-01 · MUST NOT allocate from the heap in a warm frame

Use a `FixedVector`, the frame arena, or capacity reserved at load.

**Why:** allocation time varies, and a browser shows it as a stutter.

```cpp
std::vector<Sprite> visible;                                    // Bad: every frame
std::span<Sprite> visible = frameArena.Array<Sprite>(count);    // Good
```

**Checked by:** allocation test, 0 after 120 frames (not built). **Source:** [enforcement](../../../docs/design/subsystems/memory-and-limits.md#enforcement)

### PERF-02 · MUST NOT build a string or make a virtual call per object in a frame

**Why:** 20,000 sprites turn a few nanoseconds into a missed frame.

```cpp
// Bad
for (const Enemy& enemy : enemies) {
    names.push_back(std::format("{}", enemy.Id));
}
metrics.Add(EnemyCount, static_cast<u64>(enemies.size()));                     // Good
```

**Checked by:** review; benchmark. **Source:** [hot code](../../../docs/design/build/performance.md#rules-for-hot-code)

### PERF-03 · MUST quote a measurement before and after an optimisation

Keep the change only if the number moved.

**Why:** a guessed optimisation adds code and often nothing else.

**Checked by:** review. **Source:** [hot code](../../../docs/design/build/performance.md#rules-for-hot-code), [^1]

### PERF-04 · SHOULD keep data read together in one array and walk it in order

Move rarely read fields elsewhere.

**Why:** a cache miss costs more than the work.

```cpp
struct Body {   // Bad: the name rides along
public:
    Vec2 Position{};
    char Name[64]{};
};

// Good
std::span<Vec2> positions;
std::span<BodyName> names;
```

**Checked by:** benchmark. **Source:** [C++ rules](../../../docs/design/rules/cpp-rules.md#layout-padding-and-alignment)

### PERF-05 · SHOULD sort draw work by state, instance repeats and upload only what changed

**Why:** each state change and upload costs main-thread time.

```cpp
// Bad
for (const Sprite& sprite : sprites) {
    commands.SetPipeline(pipeline);
    commands.Draw(6, 1);
}

// Good
commands.SetPipeline(pipeline);
commands.Draw(6, static_cast<u32>(sprites.size()));
```

**Checked by:** draw-call gate: any rise over the baseline fails (not built). **Source:** [regressions](../../../docs/design/build/performance.md#how-regressions-are-caught)

### PERF-06 · SHOULD do work at build time

Cooked meshes, compressed textures, prebuilt trees.

**Why:** the player pays load time on every run; the builder pays once.

**Checked by:** review. **Source:** [formats](../../../docs/design/lld/formats.md#compression)

### PERF-07 · MUST NOT add SIMD before a profile, or without a plain version and an equality test

**Why:** the two drift, and replays differ between platforms.

```cpp
TEST_CASE("cull simd matches-plain") {
    CHECK(CullSimd(boxes) == CullPlain(boxes));
}
```

**Checked by:** the equality test. **Source:** [sameness](../../../docs/design/architecture/02-assets-and-content-tools.md#speed-sameness-and-lost-graphics)

### PERF-08 · MUST NOT add a cache without a rule for when it goes stale

**Why:** the screen shows old data and nothing fails.

```cpp
Mat4 Cached{};                          // Bad: who updates it?

// Good: rebuilt when the version moves
Mat4 Cached{};
u32 BuiltFromVersion = 0;
```

**Checked by:** review.

### PERF-09 · SHOULD add `ENGINE_PROFILE_SCOPE` to a step that can exceed 0.1 ms

```cpp
void World::UpdateTransforms() {
    ENGINE_PROFILE_SCOPE("scene.transforms");
}
```

**Why:** an unmeasured step hides in "other".

**Checked by:** review.

### PERF-10 · MUST commit a baseline change on its own, with the reason

**Why:** mixed into a feature, a slowdown is accepted by accident.

**Checked by:** review. **Source:** [regressions](../../../docs/design/build/performance.md#how-regressions-are-caught)

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| PERF-01 | loading and start-up | nothing: not a warm frame |
| PERF-02 | one virtual call per view, as `RenderPath` | nothing |

## Checklist

- [ ] No new allocation per frame.
- [ ] An optimisation states both numbers.

```bash
python3 tools/engine.py bench --scene sprites --frames 1000
```

Not built yet. Counts are compared on every change; times on one fixed machine.

## References

- [Performance and scaling](../../../docs/design/build/performance.md)
- Siblings: [types and containers](types-and-containers.md), [rendering](rendering.md), [logging](logging.md)

## Footnotes

[^1]: [C++ Core Guidelines Per.6](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rper-measure)
