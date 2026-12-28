---
title: "Safety and testing: how mistakes are caught"
description: "What stops a mistake at compile time and at run time, how leaks are found, what is tested, and what each check fails on."
updatedAt: 2026-12-28
---

# Safety and testing: how mistakes are caught

> **Context**: What stops a mistake at compile time and at run time, how leaks are found, what is tested, and what each check fails on. Up: [start here](../start-here.md).

## The short answer

Catch each mistake as early as possible, in this order: a type that forbids it, the compiler, an assertion, a sanitiser, a test. A sanitiser is a special build that stops at a memory or thread fault. Giving every object one owner prevents leaks, and counters prove there are none. Apple's compiler cannot find leaks or feed random input (fuzzing), so those run in the web build or on Linux.

The check script, `.github/scripts/check.py`, will look for broken rules in the source text. It reads the files Git would track, `git ls-files --cached --others --exclude-standard`, so the root's `/build/` and the files inside `vendor/` submodules are never read. Any finding fails the run. Today it checks documents, secrets, rule IDs and submodules; the code rules below are not built.

Each rule has its own set of files and named exceptions. Every rule has a fixture, a small wrong file: a green check means nothing until it has failed on purpose. Every exception is a named path or form; a new one is added here with the file that needed it.

It is built at step 1 of the [build plan](../plan/build-plan.md#step-1-base-math-jobs-and-checks).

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

Warnings are errors in the engine's own build. The list is in [`clang.cmake`](build-system.md#cmake-files).

Every platform builds with Clang, `clang-cl` on Windows, so one warning list serves. The `clang-cl` spelling of it is not written. Third-party code is included as `SYSTEM`. `-Wpadded` is for [layout files](../../coding-conventions.md#layout-padding-and-alignment) only. To silence a warning, narrow the pragma to one line and say why.

For thread-safety analysis, `std::mutex` is already annotated on Apple clang 21 and Emscripten 7.0.5, so no define is needed.

## Run time

| Layer | On in | Catches |
|---|---|---|
| `BFROST_VERIFY` | every kind | states that must never continue |
| libc++ hardening, fast mode | every kind | out-of-range on standard containers |
| `BFROST_ASSERT` | develop, sanitize | broken contracts |
| handle generation check | every kind | use after destroy |
| GPU validation | develop | wrong graphics calls |
| sanitisers | sanitize | memory and undefined behaviour |
| `Result` at boundaries | every kind | bad files and messages |

Hardening stays on for players because it costs little and turns silent corruption into a clean stop. Automatic variables are filled with a pattern in develop and sanitize builds (`-ftrivial-auto-var-init=pattern`) and with zero in release builds.

Every file and message is [untrusted](#decision-every-file-and-message-is-untrusted): check the magic number, version, total size, each offset and count before use. Compute `offset + size` in 64 bits so it cannot wrap.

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
| Developer server | local address, a token per run, origin check, not in release builds | symbol scan |
| Old memory in saves and packets | padding is explicit and zeroed | layout asserts |

[Asset protection](../modules/formats.md#what-can-and-cannot-be-protected) covers extraction of your own content.

## Sanitisers

| Sanitiser | Finds | Platforms |
|---|---|---|
| Address | bad reads and writes, use after free | all four desktop and web |
| Undefined behaviour | overflow, bad shifts, misalignment | macOS, Linux, web |
| Thread | data races | macOS, Linux; not with Address, not on the web |
| Leak | lost blocks | Linux, web |

Address and Thread are two separate runs: `BFROST_SANITIZER` chooses. Run the thread build with real workers and the job system's stress test.

## Static analysis

| Tool | Runs | State |
|---|---|---|
| compiler warnings | every build | ready |
| `clang-format` | `.githooks/pre-commit`, `.github/scripts/format.sh` | built |
| `clang-tidy` | changed files per change, all files nightly | installed at `/opt/homebrew/opt/llvm/bin/clang-tidy`, not on `PATH`; not wired in |
| `clang --analyze` | nightly | ships with Apple clang; not tried |

[`.clang-tidy`](../../../.clang-tidy) holds a short list: `bugprone-*`, `performance-*`, and the checks that enforce a written rule, such as naming, braces, `explicit` and `override`. A finding fails the run. Add a check after it has found a real fault or for a new rule; a noisy list gets ignored. [`.clang-format`](../../../.clang-format) holds the layout and [`.editorconfig`](../../../.editorconfig) what any editor applies while typing.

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
| Device | 60 frames a second and heat, 10 minutes of play | before a release |
| Soak | memory growth, 30 minutes of play | before a release |

- Tests are deterministic: fixed seed, fixed time step, no network, no sleeping.
- Use doctest, built with `DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS`. `cmake/programs.cmake` gives each test program doctest's `main`, so a test file holds only cases.
- Fix a fault by first adding the test that fails.
- A fuzz target is one function taking bytes. Locally a normal test feeds it the saved inputs, because Apple clang has no libFuzzer library.

### Where tests run

- Unit tests also run in web builds under Node. Keep `-sENVIRONMENT` on the game program only.
- Node lets the main thread block and a browser does not, so add a headless browser test before relying on threads.
- Image tests use a tolerance, with one set of pictures per graphics back end.
- Both workflow presets are the gate. Checks before a merge need a remote, which does not exist yet.

## What is read

| Word | Means |
|---|---|
| C++ | `.cpp` and `.h` |
| source | C++, `.py`, `.hlsl`, `.cmake`, `CMakeLists.txt` |
| test folder | any folder named `tests` or `bench` |
| stripped text | comments, string literals and `#include <new>` removed |

`.github/scripts/check.py` holds one planted fault per rule, and every run fails if a rule misses its own.

## Rules from step 1

| Rule | Reads | Fails when | Passes on purpose |
|---|---|---|---|
| includes | C++ inside a module | `<x/...>` where `x` is a module that is not the module or in its `DEPENDS`; tests may add their `bfrost_add_test` `DEPENDS` | `source/runtime/`, `source/editor/`, `source/tools/`, top `tests/`, which are not modules |
| file length | source | over 500 lines, unless line 1 says it is generated | none |
| function length | C++ | over 80 lines from `{` to `}`, where the head ends a parameter list and is not `if`, `for`, `while` or `switch` | |
| secrets | every file | a private key header; `AKIA` and 16 characters; a `gh?_` or `xox?-` token; `key`, `secret`, `token` or `password` assigned a quoted string of 8 or more. Prints file and line, never the value | the rule's description in `docs/design/`, which holds no value |
| allocation | C++, stripped | the word `new` or `delete`, or a call to `malloc`, `calloc`, `realloc` or `free` | `= delete`; `operator new` and `operator delete`; a method call such as `pool.free(`; `SDL_free`; `base/include/base/memory/`, `base/src/memory/`; test folders (`canary-asan`, the allocation test) |
| shared ownership | C++ under `source/engine/`, `source/runtime/`, `samples/`, `src/` | `shared_ptr` or `weak_ptr` | `source/editor/`, `source/tools/`; `base/src/log/`, where spdlog's interface needs it |
| threads | C++, stripped | `std::thread`, `std::async` or `.detach()` | `source/engine/core/jobs/`; `std::this_thread`; a method named `Detach` that takes arguments |
| output | C++, stripped | `printf`, `fprintf`, `puts`, `std::cout` or `std::cerr` | `snprintf`; `source/tools/`; `base/src/assert.cpp`; `base/src/log/`, the sinks; test folders (`canary_bounds` prints) |
| names | every path, file and folders | a `.cpp`, `.h` or `.hlsl` file that is not `camelCase`; a Python file or folder that is not `snake_case`; any other folder or `.cmake` file that is not `camelCase`; any other file that is not `kebab-case` | `README.md`, `CLAUDE.md`, `AGENTS.md`, `CONTRIBUTING.md`, `SECURITY.md`, `SKILL.md`, `TODO.md`, `CODEOWNERS`, `CMakeLists.txt`, `CMakePresets.json`, `CMakeUserPresets.json`, `main.cpp`; any part starting with `.`; `__init__.py`, `__main__.py`; anything inside a game's `assetsSrc/`, named by artists |
| cmake place | every path | a `CMakeLists.txt` below the root, or a `.cmake` file outside `cmake/` | `samples/*/` and the game template folder, each a game project with its own root `CMakeLists.txt` and `cmake/`; its test writes the planted file into a temporary folder, not into `source/tools/checks/fixtures/` |
| job names | every path | a file or folder named `utils`, `common`, `misc` or `helpers` | `shaders/common/`, shared shader code in the [layout](layout.md#systems) |
| headers | `.h` | `using namespace`; under `include/`, a `<...>` include that has a `/` or ends `.h`, other than an engine module's folder and `glm/` | standard headers, which have neither |
| format, static analysis | C++ | a finding | a missing `clang-format` or `clang-tidy` reports `skipped` |

## Rules added at step 7

| Rule | Reads | Fails when |
|---|---|---|
| overlay isolation | C++ in `source/engine/application/debug/` | an include of `<gpu/`, `<webgpu` or `<dawn/` |
| release scan | link maps and demangled symbols | the [four proofs](../modules/debug.md#proof-that-release-cannot-enable-it) do not hold |

## How each rule is enforced

| Rule | Enforced by | State |
|---|---|---|
| Layer direction and no cycles | `bfrost_add_module` at configure time | not built |
| Declared includes | `tests/layers`, which also scans `#include <...>` lines | not built |
| No compiler warnings | warnings as errors | not built |
| 500 lines a file, 80 a function | check script, approximate for functions | built; `make check` |
| Memory and undefined behaviour | a sanitize build and `ctest`, assertions on | built; run by hand |
| Format and naming | `.clang-format`, `clang-tidy` | built; `make check` and the pre-commit hook |
| Principles, patterns, comments | review | by hand |
| All tests on four platforms | continuous integration | none; the repository has no remote |

## Decision: no check asks for a marker comment

- **What:** no rule requires a comment such as `// limit:` or `// measured:`.
- **Why:** you chose this on 2026-12-28; code here carries no explanatory comments. Rejected: the two rules that did.
- **How:** review checks that a list has a known maximum and that a slow container has a reason.
- **Impact:** those two points are no longer checked by a tool.

## Decision: prove each check with a planted fault

- **What:** a canary per check: a false assertion, an out-of-bounds read, a data race, a wrong dependency.
- **Why:** the trial's sanitiser build passed while its assertions were removed. Rejected: trusting that a flag did what its name says.
- **How:** `bfrost_add_test(... EXPECT_CRASH "text")`.
- **Impact:** a few tiny programs in the test list.

## Decision: counters catch leaks, sanitisers confirm

- **What:** named memory resources and object counts, checked by the load loop test.
- **Why:** it works on all four platforms and finds kept memory. Rejected: leak detection alone, which is missing on your Mac.
- **How:** allocations go through `TrackedResource`; libraries get its allocator where they allow it.
- **Impact:** every module names its memory.

## Decision: clang on every platform

- **What:** Apple clang, Emscripten's clang, clang on Linux and `clang-cl` on Windows. MSVC is not a target compiler.
- **Why:** one warning list, one set of sanitisers and one meaning for the flags. The notes record no rejected option beyond MSVC being untried.
- **How:** `cmake/clang.cmake` holds the only compiler settings.
- **Impact:** Windows needs `clang-cl`, which is untried.

## Decision: every file and message is untrusted

- **What:** check packs, scenes, saves, scripts, network messages and remote commands before use.
- **Why:** anyone can change a web game's files. Rejected: trusting files the engine wrote.
- **How:** loaders check sizes, versions and ranges and return a `Result`, never `assert`; scripts get no file or network access; fuzz each parser; no secret goes into a game, as players can read it.
- **Impact:** more checking code. The [remote server rules](../modules/editor.md#agents-and-mcp) stand.
