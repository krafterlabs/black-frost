---
title: "Safety, Testing and Checks"
description: "How mistakes and leaks are caught at compile and run time, what is tested, and what each rule of engine.py check fails on (check rules)."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# Safety, Testing and Checks

> **Context**: How mistakes and leaks are caught at compile and run time, what is tested, and what each rule of `engine.py check` fails on (check rules). Up: [Blackfrost](../overview.md).

Built at step 1 of the [build plan](../plan/build-plan.md#step-1-core-math-jobs-and-checks).

## The short answer

Catch mistakes as early as possible: type, compiler, assertion, sanitiser, test. Single ownership prevents leaks, counters prove it. Apple's compiler lacks leak detection and fuzzing, so use the web build or Linux.

The check reads what Git would track, `git ls-files --cached --others --exclude-standard`, so the root's `/build/` and `/thirdParty/` are never read. Each rule has its own file set and named exceptions. The code is in `tools/checks/`, and any finding exits 4.

## Compile time

| Mistake | Stopped by |
|---|---|
| Wrong kind of id | `Id<Tag>` types |
| Ignored failure | `[[nodiscard]]` on `Result` |
| Missing `switch` case | `enum class`, no `default`, `-Wswitch` |
| Silent narrowing | `-Wconversion -Wsign-conversion` |
| Wrong struct layout | `static_assert` on size and offset |
| Member used without its lock | Clang `-Wthread-safety` on annotated mutexes |
| Forbidden dependency | [configure fails](build-system.md#how-you-know-a-build-is-right) |
| Header that needs another first | header verification |

Warnings, as errors in the engine's own build:

```text
-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wold-style-cast
-Wnon-virtual-dtor -Woverloaded-virtual -Wimplicit-fallthrough -Wnull-dereference
-Wdouble-promotion -Wundef -Wthread-safety -Wframe-larger-than=16384
```

Every platform builds with Clang, `clang-cl` on Windows, so one warning list serves. The `clang-cl` spelling of it is not written. Third-party code is included as `SYSTEM`. `-Wpadded` is for [layout files](../rules/cpp-rules.md#layout-padding-and-alignment) only. To silence a warning, narrow the pragma to one line and say why.

For thread-safety analysis, `std::mutex` is already annotated on Apple clang 21 and Emscripten 7.0.5, so no define is needed.

## Run time

| Layer | On in | Catches |
|---|---|---|
| `ENGINE_VERIFY` | every kind | states that must never continue |
| libc++ hardening, fast mode | every kind | out-of-range on standard containers |
| `ENGINE_ASSERT` | debug, development, sanitize | broken contracts |
| handle generation check | every kind | use after destroy |
| GPU validation | debug, development | wrong graphics calls |
| sanitisers | sanitize | memory and undefined behaviour |
| `Result` at boundaries | every kind | bad files and messages |

Hardening stays on for players because it costs little and turns silent corruption into a clean stop. Automatic variables are filled with a pattern in debug and sanitize builds (`-ftrivial-auto-var-init=pattern`) and with zero in shipping.

Every file and message is [untrusted](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-every-file-and-message-is-untrusted): check the magic number, version, total size, each offset and count before use. Compute `offset + size` in 64 bits so it cannot wrap.

## Memory leaks

A leak in a game is usually not a lost pointer. It is something still held: an asset, a GPU object, a listener or a JavaScript reference.

| Source | Prevention | Proof |
|---|---|---|
| Heap | containers and `unique_ptr`; no `new` | leak detector |
| Assets | an `AssetScope` per level releases together | counters return to the start |
| GPU objects | handles owned by the renderer; deletion queued until the GPU is done | object counts per type |
| Events, callbacks | registration returns a token that unregisters when destroyed | listener count |
| Jobs | every job belongs to a group that is waited for | no groups open at frame end |
| Web | release JavaScript objects with their owner | browser memory snapshot |

Every module allocates through a named memory resource, so the overlay and tests see bytes per owner. GPU bytes are counted by `gpu`, separately.

A budget is checked before a large load: evict or refuse then. With exceptions off, an allocator that runs out can only stop the program.

```cpp
TrackedResource physicsMemory{"physics", budgetBytes};
std::pmr::vector<Body> bodies{&physicsMemory};
```

The **load loop test** is the main one: load and unload a level 50 times, and require every counter to equal its value after the first pass. It finds leaks that a leak detector cannot, because nothing was lost, only kept.

| Leak detector | Where it works |
|---|---|
| LeakSanitizer | Linux, and web builds under Node; tried on the web |
| LeakSanitizer | not on Apple silicon; tried |
| `leaks --atExit` | macOS; needs a local re-sign with `get-task-allow`; tried |
| MSVC debug heap or AddressSanitizer | Windows; not tried |

## Data leaks

This means information that reaches someone who should not have it.

| Risk | Rule | Check |
|---|---|---|
| Secrets in a build | no secret is ever compiled or packed | packager scans for key patterns |
| Your paths and name in binaries | `-ffile-prefix-map`, stripped symbols | packager scans for the home folder |
| Source files shipped | the package is built from a list, not a folder copy | compare with the manifest |
| Player data in logs | log ids and counts, never names, text or tokens | review; log fields are typed |
| Data sent home | nothing without consent | one module, `services`, may send |
| Developer server | local address, a token per run, origin check, not in shipping | symbol scan |
| Old memory in saves and packets | padding is explicit and zeroed | layout asserts |

[Asset protection](../lld/formats.md#what-can-and-cannot-be-protected) covers extraction of your own content.

## Sanitisers

| Sanitiser | Finds | Platforms |
|---|---|---|
| Address | bad reads and writes, use after free | all four desktop and web |
| Undefined behaviour | overflow, bad shifts, misalignment | macOS, Linux, web |
| Thread | data races | macOS, Linux; not with Address, not on the web |
| Leak | lost blocks | Linux, web |

Address and Thread are two separate runs: `ENGINE_SANITIZER` chooses. Run the thread build with real workers and the job system's stress test.

## Static analysis

| Tool | Runs | State |
|---|---|---|
| compiler warnings | every build | ready |
| `clang-format` | `engine.py check` | installed; check not built |
| `clang-tidy` | changed files per change, all files nightly | installed at `/opt/homebrew/opt/llvm/bin/clang-tidy`, not on `PATH`; not wired in |
| `clang --analyze` | nightly | ships with Apple clang; not tried |

Start `.clang-tidy` with `bugprone-*`, `performance-*`, `cppcoreguidelines-owning-memory`, `modernize-use-nullptr` and `readability-identifier-naming`. Add a check after it has found a real fault; a noisy list gets ignored.

## Tests

| Kind | Proves | When |
|---|---|---|
| Unit | one module's behaviour | every change |
| Contract | every renderer path and storage back end obeys its interface | every change |
| Layers and canaries | the rules and checks are on | every change |
| Smoke, headless | the program starts, loads, runs 60 frames, quits | every change |
| Replay | same input gives the same state hash | every change |
| Compatibility | old files of each format still load | every change |
| Image | pictures match within a tolerance | renderer changes |
| Fuzz | parsers survive random bytes | saved inputs every change; random nightly on Linux |
| Performance | [budgets](performance.md) hold | before a merge, on one fixed machine |
| Browser | the web build runs in a real browser | before a release |
| Device and soak | heat, memory, 30 minutes of play | before a release |

- Tests are deterministic: fixed seed, fixed time step, no network, no sleeping.
- Use doctest, built with `DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS`.
- Fix a fault by first adding the test that fails.
- A fuzz target is one function taking bytes. Locally a normal test feeds it the saved inputs, because Apple clang has no libFuzzer library.

## Decision: prove each check with a planted fault

- **What:** a canary per check: a false assertion, an out-of-bounds read, a data race, a wrong dependency.
- **Why:** the trial's sanitiser build passed while its assertions were removed. Rejected: trusting that a flag did what its name says.
- **How:** `engine_add_test(... EXPECT_CRASH "text")`.
- **Impact:** a few tiny programs in the test list.

## Decision: counters catch leaks, sanitisers confirm

- **What:** named memory resources and object counts, checked by the load loop test.
- **Why:** it works on all four platforms and finds kept memory. Rejected: leak detection alone, which is missing on your Mac.
- **How:** allocations go through `TrackedResource`; libraries get its allocator where they allow it.
- **Impact:** every module names its memory.

## What is read

| Word | Means |
|---|---|
| C++ | `.cpp` and `.h` |
| source | C++, `.py`, `.hlsl`, `.cmake`, `CMakeLists.txt` |
| test folder | any folder named `tests` or `bench` |
| stripped text | comments, string literals and `#include <new>` removed |

`tools/checks/fixtures/` holds one planted fault per rule. The repository run skips it; each rule's own test reads it and must fail.

## Rules from step 1

| Rule | Reads | Fails when | Passes on purpose |
|---|---|---|---|
| includes | C++ inside a module | `<engine/x/...>` where `x` is not the module or in its `DEPENDS`; tests may add their `engine_add_test` `DEPENDS` | `player/`, `editor/`, `tools/`, top `tests/`, which are not modules |
| file length | source | over 500 lines, unless line 1 says it is generated | copied notes in `docs/design/`, some over 500 lines |
| function length | C++ | over 80 lines from `{` to `}`, where the head ends a parameter list and is not `if`, `for`, `while` or `switch` | |
| secrets | every file | a private key header; `AKIA` and 16 characters; a `gh?_` or `xox?-` token; `key`, `secret`, `token` or `password` assigned a quoted string of 8 or more. Prints file and line, never the value | the rule's description in `docs/design/`, which holds no value |
| allocation | C++, stripped | the word `new` or `delete`, or a call to `malloc`, `calloc`, `realloc` or `free` | `= delete`; `operator new` and `operator delete`; a method call such as `pool.free(`; `SDL_free`; `core/include/engine/core/memory/`, `core/src/memory/`; test folders (`canary-asan`, the allocation test) |
| shared ownership | C++ under `engine/`, `player/`, `samples/`, `src/` | `shared_ptr` or `weak_ptr` | `editor/`, `tools/` |
| vector member | C++, stripped, with comments kept for the marker | a `.h` declaration of a `vector<` member (no `(` on the line) and no `// limit:` on that line | plain struct fields, reviewed; test folders |
| slow containers | C++ | `std::list` or `std::deque` with no `// measured:` | |
| threads | C++, stripped | `std::thread`, `std::async` or `.detach()` | `engine/foundation/jobs/`; `std::this_thread`; a method named `Detach` that takes arguments |
| output | C++, stripped | `printf`, `fprintf`, `puts`, `std::cout` or `std::cerr` | `snprintf`; `tools/`; `core/src/Assert.cpp`; `core/src/Log.cpp`, the default sink; test folders (`canary_bounds` prints) |
| names | every path, file and folders | a `.cpp`, `.h` or `.hlsl` file that is not `PascalCase`; a Python file or folder that is not `snake_case`; any other folder or `.cmake` file that is not `camelCase`; any other file that is not `kebab-case` | `README.md`, `CLAUDE.md`, `AGENTS.md`, `CMakeLists.txt`, `CMakePresets.json`, `CMakeUserPresets.json`, `main.cpp`; any part starting with `.`; `__init__.py`, `__main__.py`; anything inside a game's `assetsSrc/`, named by artists |
| cmake place | every path | a `CMakeLists.txt` below the root, or a `.cmake` file outside `cmake/` | `samples/*/` and the game template folder, each a game project with its own root `CMakeLists.txt` and `cmake/`; its test writes the planted file into a temporary folder, not into `tools/checks/fixtures/` |
| job names | every path | a file or folder named `utils`, `common`, `misc` or `helpers` | `shaders/common/`, shared shader code in the [layout](../architecture/layout.md#systems) |
| headers | `.h` | `using namespace`; under `include/`, a `<...>` include that has a `/` or ends `.h`, other than `engine/` and `glm/` | standard headers, which have neither |
| format, static analysis | C++ | a finding | a missing `clang-format` or `clang-tidy` reports `skipped` |

## Rules added at step 7

| Rule | Reads | Fails when |
|---|---|---|
| overlay isolation | C++ in `engine/framework/debug/` | an include of `<engine/gpu/`, `<webgpu` or `<dawn/` |
| shipping scan | link maps and demangled symbols | the [four proofs](../lld/debug.md#proof-that-shipping-cannot-enable-it) do not hold |

## Key takeaways

- A green check means nothing until it has failed on purpose (its fixture).
- Every exception is a named path or form; a new one is added here with the file that needed it.
