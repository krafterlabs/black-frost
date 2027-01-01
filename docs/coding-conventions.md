---
title: "Coding conventions: how code is written, and why"
description: "One page a developer signs off, the reasons behind the C++ rules, and the source of each rule."
updatedAt: 2027-01-01
---

# Coding conventions: how code is written, and why

> **Context**: One page a developer signs off, the reasons behind the C++ rules, and the source of each rule. Up: [start here](design/start-here.md).

One page to read and sign off, then the reasons and sources behind the rules. The rules themselves are in [engine rules](../.claude/rules/bfrost/bfrost.md), and they win where a page differs.

## Language

C++20 with Clang. No exceptions, no RTTI. CMake 3.28. HLSL shaders. Python 3 for tools.

Format: as Visual Studio writes it. 4 spaces, 120 columns, opening braces on their own line, namespace contents indented.

## Names

`PascalCase` for types, functions and members; `camelCase` for files, folders and locals; `UPPER_CASE` for constants; no `m_`, `s_` or `k`. Every form is in [naming](../.claude/rules/bfrost/naming.md).

How code is shaped, made explicit and laid out in folders is in [C++](../.claude/rules/bfrost/cpp.md#classes-and-functions) and [files and modules](../.claude/rules/bfrost/files-and-modules.md); branches and commits in [Git](../.claude/rules/git.md).

## Not decided yet

| Question | Proposed default |
|---|---|
| How HLSL `space` maps to a WebGPU bind group | open only if WebGPU returns: [decision 145](design/modules/own-renderer.md#decision-our-own-renderer-on-glfw-and-opengl) uses OpenGL |
| Spelling of warnings for `clang-cl` on Windows | settle when a Windows machine exists |

A large C++ engine written in another common style would differ from ours in these ways. Ours stay unless you say otherwise.

| Choice | Ours (kept) | The other style |
|---|---|---|
| member names | `Position` | a prefix such as `m_Position` or `s_Instance` |
| file names | `vertexArray.cpp` | `VertexArray.cpp`, with the library's name first for back-end files |
| ownership | `std::unique_ptr` and ids | short aliases for `unique_ptr` and `shared_ptr`, shared freely |
| reaching systems | passed in, only the log is global | a global application object and static renderer calls |
| indenting | 4 spaces | tabs |

## Sign-off

| Developer | Date | Verdict |
|---|---|---|
| Harshit Bargujar | 2026-12-28 | signed off |

## Why some features are banned

The bans are [MEM-08, MEM-10, MEM-21](../.claude/rules/bfrost/cpp.md#memory-and-errors), [TYP-06, TYP-16 and TYP-17](../.claude/rules/bfrost/cpp.md#types-and-containers), and [CLS-10](../.claude/rules/bfrost/cpp.md#classes-and-functions). The reasons not written there:

- Exceptions and RTTI, with `dynamic_cast`, add size, hide paths and must match in every library. Use `Result` or a type id.
- C arrays and the `strcpy` family have no bounds. Use `std::array` and `std::string_view`.
- Mutable globals, and static initialisers that register things, hide the order of start-up. Pass references and register by call. The log is the one exception.
- Several base classes that each hold an implementation give a fragile layout. Use composition.

## Macros

Which macros may exist, and why compile-time constants replace `#ifdef`, is rule [TYP-18](../.claude/rules/bfrost/cpp.md#types-and-containers).

## Layout, padding and alignment

The compiler adds padding so members sit on their natural boundary. Order members from largest to smallest.

```cpp
struct Wasteful { public: char Flag; double Time; int Count; };  // 24 bytes on 64-bit
struct Tight    { public: double Time; int Count; char Flag; };  // 16 bytes
```

| Kind of struct | Rule |
|---|---|
| Shared with the GPU | `alignas(16)`, no `vec3`, explicit padding, asserted size |
| In a file | fixed-width fields, explicit padding set to zero, offsets not pointers, asserted size |
| Hot arrays | split rarely used fields into a second array |
| Written by different threads | separate cache lines: 128 bytes on Apple silicon, 64 elsewhere |
| Everything else | order by size and stop |

```cpp
struct alignas(16) ViewUniforms {
    std::array<f32, 16> ViewProjection{};
    std::array<f32, 4> CameraPosition{};
    std::array<f32, 2> Viewport{};
    u32 Frame = 0;
    u32 Pad0 = 0;
};
static_assert(sizeof(ViewUniforms) == 96);
static_assert(offsetof(ViewUniforms, Viewport) == 80);
```

A `vec3` is the usual GPU trap: shader languages align it to 16 bytes and C++ does not. Never use `#pragma pack`: unaligned reads are slow or fail on the web. `-Wpadded` is on for `formats` and GPU struct files only, because elsewhere it is noise.

## Published rules these were adapted from

What changed is below. Part of the [engine rules](../.claude/rules/bfrost/bfrost.md).

Read on 2026-12-27 from the default branch of each repository.

| Source | Licence | Used for |
|---|---|---|
| [affaan-m/ECC, rules/cpp](https://github.com/affaan-m/ECC/tree/main/rules/cpp) | MIT | file split by topic, `paths` headers, RAII, rule of zero, sanitisers |
| [awesome-cursorrules, cpp.mdc](https://github.com/PatrickJS/awesome-cursorrules/blob/main/rules/cpp.mdc) | CC0-1.0 | naming by meaning, early return, arrange-act-assert, composition |
| [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) | own licence, personal or internal use | the ideas behind ownership and types; no text copied |

### What was changed

| Their rule | Here | Why |
|---|---|---|
| Use exceptions | `Result`, exceptions off | web size and visible failure |
| `.at()` for safe access | library hardening plus checks | `.at()` reports by throwing |
| `std::thread` and locks | the job system | the web has a fixed thread pool |
| `snake_case` files | `camelCase` C++ files | your choice, 2026-12-28 |
| GoogleTest | doctest | faster to compile |
| Use `shared_ptr` when shared | banned outside `source/editor` and `source/tools` | hidden lifetimes |
| `clang-tidy --checks='*'` | a short chosen list | a noisy list gets ignored |
| Functions under 20 instructions | 40 lines aimed, 80 at most | matches the existing limits test |
| Doxygen on every public method | say what the signature cannot | restated names add noise |

The notices for the MIT source are in its repository; the files here are rewritten, not copied.

## Sources behind each rule

### CLS: classes and functions

- CLS-01: [C++ Core Guidelines NL.16](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rl-order)
- CLS-02: [C++ Core Guidelines C.2](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-struct)
- CLS-03: [C++ Core Guidelines C.46](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-explicit)
- CLS-04: [gpu design](design/modules/gpu.md#interface)
- CLS-05: [C++ Core Guidelines C.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-zero), [C++ Core Guidelines C.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-five)
- CLS-06: [renderer design](design/modules/renderer.md#the-public-api)
- CLS-07: [C++ Core Guidelines Con: constants and immutability](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rconst-immutable)
- CLS-10: [scene design](design/modules/world.md#why-not-a-class-tree), [C++ Core Guidelines C.121](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rh-abstract)
- CLS-11: [C++ Core Guidelines C.128](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rh-override)
- CLS-12: [SEI CERT OOP50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/object-oriented-programming-oop/oop50-cpp)
- CLS-13: [app design](design/modules/app.md#engine-ownership)
- CLS-15: [C++ Core Guidelines NL.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rl-comments)

### CMK: cmake

- CMK-01: [decision](design/build/build-system.md#decision-one-cmakeliststxt-every-target-under-cmake)
- CMK-02: [CMake files](design/build/build-system.md#cmake-files)
- CMK-03: [CMake `file(GLOB)` note](https://cmake.org/cmake/help/latest/command/file.html#glob)
- CMK-04: [CMake build system](https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html)
- CMK-05: [CMake files](design/build/build-system.md#cmake-files), [CMake build system](https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html)
- CMK-06: [decision](design/build/build-system.md#decision-the-module-order-replaces-the-dependency-table)
- CMK-07: [how to add things](design/build/build-and-ship.md#how-to-add-things)
- CMK-08: [CMake files](design/build/build-system.md#cmake-files)
- CMK-09: [CMake files](design/build/build-system.md#cmake-files)
- CMK-10: [CMake files](design/build/build-system.md#cmake-files)
- CMK-11: [build kinds](design/build/build-system.md#build-kinds)
- CMK-12: [CMake files](design/build/build-system.md#cmake-files)
- CMK-13: [CMake files](design/build/build-system.md#cmake-files), [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html)
- CMK-14: [presets](design/build/build-system.md#presets), [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html)
- CMK-15: [stack](design/build/build-system.md#libraries), [CMake using dependencies](https://cmake.org/cmake/help/latest/guide/using-dependencies/index.html)
- CMK-16: [CMake files](design/build/build-system.md#cmake-files)
- CMK-17: [using the engine](design/build/build-and-ship.md#how-a-game-uses-the-engine)

### DBG: editor and debug

- DBG-01: [application](design/modules/app.md#the-loop)
- DBG-02: [editor](design/modules/editor.md#talking-to-the-engine)
- DBG-03: [build kinds](design/modules/debug.md#build-kinds)
- DBG-04: [proof](design/modules/debug.md#proof-that-release-cannot-enable-it)
- DBG-05: [turning it on](design/modules/debug.md#build-kinds)
- DBG-06: [talking to the engine](design/modules/editor.md#talking-to-the-engine)
- DBG-07: [undo](design/modules/editor.md#undo-and-redo)
- DBG-08: [check rules](design/build/safety-and-testing.md#rules-added-at-step-7)
- DBG-09: [game UI](design/modules/app.md#game-ui)
- DBG-10: [making it ours](design/modules/editor.md#making-it-ours)

### ENT: entities and formats

- ENT-01: [scene](design/modules/world.md#rules)
- ENT-02: [scene](design/modules/world.md#rules)
- ENT-03: [scene](design/modules/world.md#rules)
- ENT-04: [handles](design/modules/memory-and-limits.md#handle-or-pointer)
- ENT-05: [scene](design/modules/world.md#the-world)
- ENT-06: [common header](design/modules/formats.md#common-header)
- ENT-07: [upgrading](design/modules/services.md#upgrading)
- ENT-09: [scene files](design/modules/world.md#scene-files)
- ENT-10: [common header](design/modules/formats.md#common-header)
- ENT-11: [scene files](design/modules/world.md#scene-files)
- ENT-12: [safe write](design/modules/services.md#safe-write)
- ENT-13: [assets](design/modules/assets.md#assets-at-run-time)
- ENT-14: [leaks](design/build/safety-and-testing.md#memory-leaks)

### FIL: files and modules

- FIL-12: [check rules](design/build/safety-and-testing.md#rules-from-step-1)
- FIL-01: [layout](design/build/layout.md)
- FIL-02: [layout](design/build/layout.md#every-module-has-one-shape)
- FIL-03: [C++ rules](#decision-h-headers-that-hold-only-the-contract)
- FIL-04: [build system](design/build/build-system.md#how-you-know-a-build-is-right)
- FIL-06: [layout](design/build/layout.md#every-module-has-one-shape)
- FIL-07: [check rules](design/build/safety-and-testing.md#rules-from-step-1), [C++ Core Guidelines SF.6](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rs-using)
- FIL-08: [check rules](design/build/safety-and-testing.md#rules-from-step-1)
- FIL-09: [layout](design/build/layout.md#decision-depth-follows-change-not-tidiness)
- FIL-10: [layout](design/build/layout.md#every-module-has-one-shape)
- FIL-11: [architecture](architecture.md#decision-games-are-separate-projects)
- FIL-13, FIL-14: [platform folders](design/modules/platform.md#adapters-and-platform-folders); no outside source; the owner added it on 2026-12-28

### LOG: logging

- LOG-01: [base](design/modules/core.md#logging)
- LOG-03: [base](design/modules/core.md#logging)
- LOG-05: [data leaks](design/build/safety-and-testing.md#data-leaks)
- LOG-06: [base](design/modules/core.md#logging)
- LOG-07: [metrics](design/modules/core.md#metrics)
- LOG-08: [profiling](design/modules/core.md#profiling)
- LOG-09: [C++ rules](#decision-the-log-is-the-one-singleton)

### MEM: memory and errors

- MEM-01: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines ES.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-always), [SEI CERT EXP53-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp53-cpp)
- MEM-02: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines ES.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-always)
- MEM-03: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines ES.65](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-deref), [SEI CERT CTR51-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/containers-ctr/ctr51-cpp)
- MEM-04: [memory design](design/modules/memory-and-limits.md), [SEI CERT EXP54-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp54-cpp)
- MEM-05: [jobs design](design/modules/core.md#jobs-work-on-other-threads-or-inline), [memory design](design/modules/memory-and-limits.md), [SEI CERT EXP61-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp61-cpp)
- MEM-06: [memory design](design/modules/memory-and-limits.md), [Clang attribute reference: lifetimebound](https://clang.llvm.org/docs/AttributeReference.html#lifetimebound)
- MEM-07: [safety and testing](design/build/safety-and-testing.md)
- MEM-08: [check rules](design/build/safety-and-testing.md#rules-from-step-1), [C++ Core Guidelines R.11](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rr-newdelete), [SEI CERT MEM51-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/memory-management-mem/mem51-cpp)
- MEM-09: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines R.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rr-owner)
- MEM-10: [memory design](design/modules/memory-and-limits.md)
- MEM-11: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines R.1](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rr-raii)
- MEM-12: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines C.21](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-five)
- MEM-13: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines C.66](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rc-move-noexcept)
- MEM-14: [memory design](design/modules/memory-and-limits.md), [clang-tidy bugprone-use-after-move](https://clang.llvm.org/extra/clang-tidy/checks/bugprone/use-after-move.html), [SEI CERT EXP63-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp63-cpp)
- MEM-15: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines F.16](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rf-in)
- MEM-16: [memory design](design/modules/memory-and-limits.md), [C++ Core Guidelines F.48](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rf-return-move-local)
- MEM-17: [architecture](architecture.md#errors)
- MEM-18: [cpp rules](#macros), [base design](design/modules/core.md#base-types-errors-ids-memory-and-diagnostics)
- MEM-19: [cpp rules](#macros)
- MEM-20: [base design](design/modules/core.md#base-types-errors-ids-memory-and-diagnostics)
- MEM-21: [base design](design/modules/core.md#base-types-errors-ids-memory-and-diagnostics)

### NAM: naming

- NAM-01: [C++ rules](#decision-pascalcase-c-files-and-module-folders)
- NAM-02: [C++ rules](#decision-camelcase-folders)
- NAM-03: [C++ rules](#decision-pascalcase-names-no-prefixes)
- NAM-04: [C++ rules](#decision-pascalcase-names-no-prefixes)
- NAM-05: [C++ rules](#decision-pascalcase-names-no-prefixes)
- NAM-06: [coding conventions](coding-conventions.md)
- NAM-07: [C++ rules](#macros), [C++ Core Guidelines: source files and macros, NL](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
- NAM-08: [build system](design/build/build-system.md#cmake-files)
- NAM-12: [architecture](architecture.md#main-classes)
- NAM-14: [C++ Core Guidelines SF.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rs-namespace)
- NAM-15: [C++ Core Guidelines SF.22](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rs-unnamed2)

### PERF: performance

- PERF-01: [enforcement](design/modules/memory-and-limits.md#limits-and-containers)
- PERF-02: [hot code](design/build/performance.md#rules-for-hot-code)
- PERF-03: [hot code](design/build/performance.md#rules-for-hot-code), [C++ Core Guidelines Per.6](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rper-measure)
- PERF-04: [C++ rules](#layout-padding-and-alignment)
- PERF-05: [regressions](design/build/performance.md#how-regressions-are-caught)
- PERF-06: [formats](design/modules/formats.md#compression)
- PERF-07: [sameness](architecture.md#speed-sameness-and-lost-graphics)
- PERF-10: [regressions](design/build/performance.md#how-regressions-are-caught)

### PY: python

- PY-01 [checks](../tools/rules.py)
- PY-03 [checks](../tools/rules.py)
- PY-07: [untrusted](design/build/safety-and-testing.md#decision-every-file-and-message-is-untrusted)
- PY-09: [what is read](design/build/safety-and-testing.md#what-is-read)

### RND: rendering

- RND-01: [decision](architecture.md#decision-one-gpu-boundary-with-webgpu-behind-it)
- RND-02: [decision](design/modules/renderer.md#decision-the-renderer-knows-data-not-assets)
- RND-03: [asynchronous creation](design/modules/gpu.md#asynchronous-creation)
- RND-04: [gpu](design/modules/gpu.md#asynchronous-creation)
- RND-05: [limits](design/modules/gpu.md#module-contract)
- RND-06: [leaks](design/build/safety-and-testing.md#memory-leaks)
- RND-07: [renderer](design/modules/renderer.md#the-public-api)
- RND-08: [switching](design/modules/renderer.md#switching-at-run-time)
- RND-09: [renderer folders](design/build/layout.md#systems)
- RND-10: [decision](design/modules/renderer.md#decision-light-is-computed-in-linear-space)
- RND-11: [null back end](design/modules/gpu.md#the-null-backend)

### SEC: security

- SEC-01: [run time](design/build/safety-and-testing.md#run-time)
- SEC-02: [formats](design/modules/formats.md#pack-file), [SEI CERT CTR50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/containers-ctr/ctr50-cpp)
- SEC-03: [at a limit](design/modules/memory-and-limits.md#at-a-limit)
- SEC-04: [reflect](design/modules/core.md#reflect-type-descriptions-and-serialisers)
- SEC-05: [platform](design/modules/platform.md#rules-and-limits)
- SEC-06: [architecture](design/build/safety-and-testing.md#decision-every-file-and-message-is-untrusted), [SEI CERT EXP54-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp54-cpp)
- SEC-07: [formats](design/modules/formats.md#cooked-formats), [C++ Core Guidelines ES.48](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-casts)
- SEC-08: [SEI CERT STR50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/characters-and-strings-str/str50-cpp)
- SEC-09: [data leaks](design/build/safety-and-testing.md#data-leaks), [SEI CERT DCL55-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/declarations-and-initialization-dcl/dcl55-cpp)
- SEC-10: [check rules](design/build/safety-and-testing.md#rules-from-step-1)
- SEC-11: [protection](design/modules/formats.md#what-can-and-cannot-be-protected)
- SEC-12: [one log](design/modules/core.md#decision-one-log-and-nothing-leaves-without-consent)
- SEC-13: [agents](design/modules/editor.md#agents-and-mcp)
- SEC-14: [scripting](design/research/stack.md#scripting)

### SHD: shaders

- SHD-01: [how to add things](design/build/build-and-ship.md#how-to-add-things)
- SHD-02: [layout](design/build/layout.md#systems)
- SHD-03: [decision](design/modules/renderer.md#decision-light-is-computed-in-linear-space)
- SHD-04: [gpu](design/modules/gpu.md#interface)
- SHD-05: [C++ rules](#layout-padding-and-alignment)
- SHD-06: [drawing](design/modules/renderer.md#how-drawing-stays-apart-from-the-scene)
- SHD-07: [hot reload](design/modules/assets.md#hot-reload)
- SHD-08: [tracer limits](design/modules/renderer.md#ray-tracer-and-path-tracer)

### TST: testing

- TST-01: [safety and testing](design/build/safety-and-testing.md#tests)
- TST-04: [safety and testing](design/build/safety-and-testing.md#tests)
- TST-05: [limits](design/modules/memory-and-limits.md#limits-and-containers)
- TST-06: [tests](design/build/safety-and-testing.md#tests)
- TST-07: [decision](design/build/safety-and-testing.md#decision-prove-each-check-with-a-planted-fault)
- TST-09: [base](design/modules/core.md#public-surface-and-acceptance)

### THR: threading

- THR-01: [architecture](architecture.md#threading)
- THR-02: [jobs](design/modules/core.md#jobs-work-on-other-threads-or-inline)
- THR-03: [jobs](design/modules/core.md#jobs-work-on-other-threads-or-inline)
- THR-04: [jobs](design/modules/core.md#running-jobs)
- THR-05: [jobs](design/modules/core.md#jobs-work-on-other-threads-or-inline)
- THR-06: [C++ Core Guidelines CP.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rconc-data)
- THR-07: [safety](design/build/safety-and-testing.md#compile-time), [C++ Core Guidelines CP.20](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rconc-raii)
- THR-08: [SEI CERT CON53-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/concurrency-con/con53-cpp)
- THR-09: [C++ rules](#why-some-features-are-banned)
- THR-11: [build and ship](design/build/safety-and-testing.md#where-tests-run)

### TYP: types and containers

- TYP-01: [formats design](design/modules/formats.md#cooked-formats)
- TYP-03: [C++ Core Guidelines ES.46](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-narrowing)
- TYP-04: [safety and testing](design/build/safety-and-testing.md#sanitisers)
- TYP-05: [architecture](design/modules/app.md#decision-fixed-time-steps-and-one-seeded-generator)
- TYP-06: [C++ rules](#why-some-features-are-banned), [C++ Core Guidelines ES.48](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-casts)
- TYP-07: [C++ rules](#layout-padding-and-alignment)
- TYP-08: [limits](design/modules/memory-and-limits.md#the-limits-table)
- TYP-09: [at a limit](design/modules/memory-and-limits.md#at-a-limit)
- TYP-10: [which container](design/modules/memory-and-limits.md#which-container)
- TYP-11: [check rules](design/build/safety-and-testing.md#rules-from-step-1)
- TYP-12: [limits](design/modules/memory-and-limits.md#which-container)
- TYP-13: [C++ Core Guidelines F.24](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#rf-range)
- TYP-14: [C++ Core Guidelines Enum.3](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#renum-class)
- TYP-15: [C++ rules](#why-some-features-are-banned), [SEI CERT MSC50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/miscellaneous-msc/msc50-cpp)
- TYP-16: [C++ rules](#why-some-features-are-banned)
- TYP-17: [which container](design/modules/memory-and-limits.md#which-container)
- TYP-18: [C++ rules](#macros)
- TYP-19: [C++ rules](#layout-padding-and-alignment)
- TYP-21: [C++ Core Guidelines ES.102](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-signed), [C++ Core Guidelines ES.100](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-mix)
- TYP-22: no outside source; the owner added it on 2026-12-28

## Decision: a small subset of C++20

- **What:** the [engine rules](../.claude/rules/bfrost/bfrost.md).
- **Why:** agents write more code than you can read, so fewer ways to write it matters. Rejected: the whole language with review as the only guard.
- **How:** compiler flags, `clang-format`, `clang-tidy` and [checks](design/build/safety-and-testing.md); a rule with no tool is reviewed.
- **Impact:** some libraries need a wrapper to fit.

## Decision: no exceptions and no RTTI

- **What:** compile with `-fno-exceptions -fno-rtti`.
- **Why:** smaller web builds and visible failure paths. Rejected: exceptions, which cost size on the web and must match in every library.
- **How:** `Result` everywhere; a library that throws is built apart and caught at its wrapper. Jolt's RTTI option must match.
- **Impact:** a library that reports errors only by throwing is a poor choice.

## Decision: kebab-case files

- **What:** C++, shader and folder names use `kebab-case`.
- **Why:** it is your rule for new files, and C++ does not require another form. Rejected: `snake_case` from the earlier design.
- **How:** `source/tools/checks` rejects other names; CMake's own file names stay.
- **Impact:** the trial's files are renamed when they move.
- **Since:** superseded by [PascalCase C++ files](#decision-pascalcase-c-files-and-module-folders) and [camelCase folders](#decision-camelcase-folders). Do not follow it.

## Decision: PascalCase names, no prefixes

- **What:** types, concepts, enum values, template parameters, functions and all class and struct members are `PascalCase`; locals and parameters `camelCase`; constants `UPPER_CASE`; macros `BFROST_` upper case. No `m_`, `s_` or `k` prefix and no trailing underscore. Booleans are questions. The [naming rule](../.claude/rules/bfrost/naming.md) has the forms.
- **Why:** you chose it on 2026-12-27, for readable code. Rejected: `camelCase` functions with `m_`, `s_` and `k` prefixes.
- **How:** `readability-identifier-naming` in `.clang-tidy`, once the build runs it; until then, review.
- **Impact:** a member cannot share its name with a type or method it sits beside, so some take a longer name: `ViewCamera`, `DenseValues`.

## Decision: PascalCase C++ files and module folders

Supersedes: [kebab-case files](#decision-kebab-case-files)

- **What:** `.cpp`, `.h` and `.hlsl` files are `PascalCase`, named after their main type. `main.cpp` and tool-required names stay. Python stays `snake_case`.
- **Why:** you chose it on 2026-12-27, to avoid `kebab-case` in C++ and game engines. Shaders follow because they sit beside the C++. Rejected: `kebab-case`.
- **How:** the `names` [check rule](design/build/safety-and-testing.md#rules-from-step-1).
- **Impact:** file names carry capitals, and a wrong case builds on macOS but fails on a case-sensitive disk.
- **Since:** the folder part is [superseded](#decision-camelcase-folders); the file part stands.

## Decision: camelCase C++ files

Supersedes: the file part of [PascalCase C++ files and module folders](#decision-pascalcase-c-files-and-module-folders).

- **What:** `.cpp`, `.h` and `.hlsl` files are `camelCase`, after their main type, in full words. Types, functions and members stay `PascalCase`.
- **Why:** you chose it on 2026-12-28, so files follow the same form as folders. Rejected: `PascalCase` and `snake_case` file names.
- **How:** [naming](../.claude/rules/bfrost/naming.md), NAM-01.
- **Impact:** `PackReader` lives in `packReader.h`. The case must match exactly, or a build fails on a case-sensitive disk.

## Decision: the namespace is bfrost

- **What:** C++ code sits in `bfrost::<module>`, and CMake targets are named `bfrost::<module>`. Macros, CMake names, presets and tools use `bfrost` too. Include paths do not: the whole repository is Blackfrost.
- **Why:** you chose it on 2026-12-28. It replaces `engine`.
- **How:** [naming](../.claude/rules/bfrost/naming.md), NAM-06.
- **Impact:** an include reads `<base/types.h>`; you chose the shorter path on 2026-12-29. A change of name touches every file. Plain text still says "engine" for the thing itself.

## Decision: Visual Studio layout

- **What:** an opening brace sits at the end of its line, namespace contents are indented, `case` labels sit level with their `switch`, and preprocessor lines are indented inside `#if`, with `\` beside the code.
- **Why:** you chose it on 2026-12-28.
- **How:** `.clang-format`; run `clang-format -i` on changed files.
- **Impact:** matches the examples in the rules and design docs.

## Decision: Visual Studio braces on their own line

Supersedes: the brace position in [Visual Studio layout](#decision-visual-studio-layout).

- **What:** every opening brace starts its own line. The rest of the earlier layout stays.
- **Why:** you asked on 2026-12-30 for the formatting Visual Studio applies. Rejected: braces at the end of the line.
- **How:** `.clang-format` is based on the `Microsoft` style with Allman braces; `make format` applies it.
- **Impact:** every C++ file changed once. Code examples in the rules and notes still show the old braces.

## Decision: camelCase folders

Supersedes: the folder part of [PascalCase C++ files and module folders](#decision-pascalcase-c-files-and-module-folders).

- **What:** every folder in the engine and game repositories starts lower case, with `camelCase` for more than one word, and so do `.cmake` file names. Include paths follow. Python stays `snake_case`; tool-required names stay.
- **Why:** you chose it on 2026-12-27. Rejected: `PascalCase` module folders, and `kebab-case` for folders.
- **How:** the `names` [check rule](design/build/safety-and-testing.md#rules-from-step-1).
- **Impact:** a folder and the type named after it differ in case: `renderer/` holds `renderer.h`.

## Decision: `.h` headers that hold only the contract

- **What:** headers are `.h`. A header holds declarations, types and constants; bodies are in `.cpp`, except templates and functions that must be `constexpr`.
- **Why:** you chose it on 2026-12-27: you include the `.h` to read the contract, never the implementation. Rejected: `.hpp`, and one-line accessors in headers.
- **How:** [files and modules](../.claude/rules/bfrost/files-and-modules.md#rules), reviewed.
- **Impact:** `math` is no longer header-only unless all of it is `constexpr` or templates; a tool that reads `.h` as C must be told it is C++. Without link-time optimisation a small accessor costs a call. The [web trial](design/research/web-trial.md#where-it-stands) keeps `.hpp`.

## Decision: the log is the one singleton

- **What:** `Log::Instance()` is the only singleton and the only mutable global.
- **Why:** you chose it on 2026-12-27; a log must work before anything is built and from any module. Rejected: passing a log to every constructor, and singletons for the renderer or assets, which tests cannot replace.
- **How:** [logging](../.claude/rules/bfrost/runtime.md#logging).
- **Impact:** it is the named exception to "no mutable globals". Its state is shared by every test case in a program, so tests reset it. Two cases that check the log cannot run in parallel in one program.

## Decision: no [[nodiscard]]; access is written out

- **What:** no `[[nodiscard]]` anywhere. Every class and struct writes `public:` or `private:`, and a class keeps its variables in a last `private:` section.
- **Why:** you chose both on 2026-12-29. Rejected: marking every query, and leaving access to the language default.
- **How:** `modernize-use-nodiscard` is off in `.clang-tidy`; review covers the access labels.
- **Impact:** the compiler no longer warns when a result such as `Config::Save` is dropped; review must catch it.

## Decision: no comments in code or configuration

- **What:** no file that holds code or configuration has a comment. The exception is the header of each CMake file. Lines a tool reads stay: shebangs, `NOLINT`, `clang-format` markers, the closing `// namespace` lines that `clang-format` writes, and the version after a pinned action.
- **Why:** you asked on 2026-12-29. A comment goes stale and then misleads. Rejected: comments that explain why, which move to these notes.
- **How:** review; ENG-05 states the rule. No check enforces it yet.
- **Impact:** what a setting means is written in [app](design/modules/app.md#settings), not in `config/engine.ini`.

## Decision: one word for one thing

- **What:** one word names one thing across code and docs, and a member is named after its type.
- **Why:** you asked on 2026-12-30: `Graphics`, `SceneRenderer` and `Renderer` meant one thing.
- **How:** rule NAM-16; review.
- **Impact:** a second word is renamed when found.

## Decision: format C++ compactly

- **What:** not built. `.clang-format` will not indent a namespace with a closing comment and will keep short functions inside a class on one line; braces stay on their own line and every body keeps them.
- **Why:** you chose this on 2026-12-30.
- **How:** task RV-30 in [open work](TODO.md).
- **Impact:** every C++ file is reformatted once.

## Decision: the engine settings file may hold comments

- **What:** `config/engine.ini` may have comments. Every other rule of [no comments in code or configuration](#decision-no-comments-in-code-or-configuration) stays.
- **Why:** you asked on 2026-12-30. People edit this file by hand, and the comment sits next to the value it explains. Rejected: stripping them and explaining the values only in the notes.
- **How:** ENG-05 names the file.
- **Impact:** a settings change also checks its comment.
