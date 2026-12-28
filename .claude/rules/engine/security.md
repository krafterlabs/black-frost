---
description: Untrusted input, secrets and the dev server; use when code reads files, messages or network data.
paths:
  - "engine/foundation/{formats,reflect,platform}/**"
  - "engine/framework/{remote,services,project,control}/**"
  - "engine/systems/{assets,scene}/**"
  - "tools/**"
  - "player/**"
  - "**/scenes/**/*.json"
  - "**/game.json"
---

# Security

> **Context**: Outside data, secrets and the developer server. Part of the [engine rules](engine.md).

**Governs:** `engine/foundation/{formats,reflect,platform}/`, `engine/systems/{assets,scene}/`, `engine/framework/{remote,services,project,control}/`, `tools/`, `player/`, scenes and `game.json`.

**Does not govern:** error reporting ([memory and errors](memory-and-errors.md)), dependency pins ([CMake](cmake.md)).

## Folder layout

```text
engine/foundation/   formats/ reflect/ platform/     readers of outside data
engine/systems/      assets/ scene/
engine/framework/    remote/ services/ project/ control/
tools/  player/
```

## Short answer

1. Every file and message is untrusted.
2. Check every offset, count and size in 64 bits before use.
3. Give every count, length and depth a maximum.
4. No secret in code, data, logs or packages.
5. The server decides anything that matters.

Untrusted: packs, scenes, saves, settings, scripts, network messages, remote commands and the address bar.

## Rules

### SEC-01 · MUST check magic, version and total size before reading the rest

**Why:** anyone can edit a web game's files, and the reader then walks off the end.

```cpp
const u32 count = header.SectionCount;                                     // Bad: first
if (header.Magic != EBLB || header.Size != bytes.size()) { return Invalid(path); }   // Good
```

**Checked by:** broken-input and fuzz tests. **Source:** [run time](../../../docs/design/build/safety-and-testing.md#run-time)

### SEC-02 · MUST compute `offset + count * size` in 64 bits and compare with the real length

**Why:** 32-bit arithmetic wraps to a small number that passes the check.

```cpp
if (offset + count * size > length) { return Fail(); }                             // Bad
if (u64{offset} + u64{count} * u64{size} > u64{length}) { return Fail(); }         // Good
```

**Checked by:** undefined-behaviour sanitiser does not catch unsigned wrap; fuzz tests and review. **Source:** [formats](../../../docs/design/lld/formats.md#pack-file), [^1]

### SEC-03 · MUST check a count against its maximum before allocating from it

**Why:** a four-byte field can ask for four billion items.

```cpp
names.resize(header.Count);                                            // Bad
if (header.Count > MAX_ENTITIES) { return OutOfBudget(path, header.Count); }   // Good
```

**Checked by:** broken-input test. **Source:** [at a limit](../../../docs/design/subsystems/memory-and-limits.md#at-a-limit)

### SEC-04 · MUST stop recursion on file data at its depth limit

**Why:** deeply nested input overflows a 64 KB web stack.

```cpp
Result<void> ReadNode(const JsonValue& v) { return ReadNode(v); }              // Bad: no bound
Result<void> ReadNode(const JsonValue& v, u32 depth);   // Good: fails past 32
```

**Checked by:** broken-input test. **Source:** [reflect](../../../docs/design/lld/reflect.md#module-contract)

### SEC-05 · MUST keep a data path relative and inside its root

A `..` part or a leading `/` fails with `InvalidData`.

**Why:** otherwise a scene file reads any file the player can.

```cpp
platform.Read(scene.ImagePath);                                        // Bad: unchecked in a new reader
if (!IsInsideRoot(path)) { return InvalidData(path); }                 // Good (name illustrative)
```

**Checked by:** path test: `../x` and `/x` fail. **Source:** [platform](../../../docs/design/lld/platform.md#rules-and-limits)

### SEC-06 · MUST NOT assert, crash or read past the end on bad input

Return a `Result`.

**Why:** an asserted file check is removed in shipping.

```cpp
ENGINE_ASSERT(offset < bytes.size());                        // Bad
if (offset >= bytes.size()) { return Invalid(path); }        // Good
```

**Checked by:** fuzz tests under sanitisers. **Source:** [architecture](../../../docs/design/architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-every-file-and-message-is-untrusted), [^2]

### SEC-07 · MUST NOT cast bytes to a type outside the one checked function in `formats` or `gpu`

That function checks size and alignment first.

**Why:** misaligned or short data is undefined behaviour.

```cpp
auto* table = reinterpret_cast<const Section*>(bytes.data() + offset);   // Bad, anywhere else
auto sections = ViewSections(bytes, offset, count);                      // Good (name illustrative)
```

**Checked by:** review; address and undefined-behaviour sanitisers. **Source:** [formats](../../../docs/design/lld/formats.md#cooked-formats), [^3]

### SEC-08 · MUST NOT use `strcpy`, `sprintf`, `alloca` or unchecked index arithmetic

Use `std::string_view`, `std::format_to_n` and `std::span`.

**Why:** they write past the buffer when the input is long.

```cpp
char name[32]; strcpy(name, input);                             // Bad
std::array<char, 32> name{}; std::format_to_n(name.data(), name.size() - 1, "{}", input);   // Good
```

**Checked by:** review; address sanitiser. **Source:** [^4]

### SEC-09 · MUST zero padding before bytes leave the program

**Why:** old memory, possibly a token, goes into the save or packet.

```cpp
struct Entry {   // Bad: hidden padding
public:
    u8 Codec;
    u32 Size;
};

struct Entry {   // Good
public:
    u8 Codec = 0;
    std::array<u8, 3> Reserved{};
    u32 Size = 0;
};
```

**Checked by:** layout `static_assert`; `-Wpadded` on format files. **Source:** [data leaks](../../../docs/design/build/safety-and-testing.md#data-leaks), [^5]

### SEC-10 · MUST NOT put a key, token or password in code, data, logs or packages

**Why:** a player can read everything a game ships.

```cpp
constexpr std::string_view API_KEY = "sk-...";     // Bad
request.PlayerScore(score);                        // Good: the server holds the key (name illustrative)
```

**Checked by:** `engine.py check` secrets rule and the packager scan (not built). **Source:** [check rules](../../../docs/design/build/safety-and-testing.md#rules-from-step-1)

### SEC-11 · MUST decide scores, purchases and accounts on a server you control

**Why:** the client's owner can change any value.

**Checked by:** review. **Source:** [protection](../../../docs/design/lld/formats.md#what-can-and-cannot-be-protected)

### SEC-12 · MUST NOT send data without the player's consent

Only `services` may send.

**Why:** players' data is not yours to take.

**Checked by:** review. **Source:** [one log](../../../docs/design/architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-one-log-and-nothing-leaves-without-consent)

### SEC-13 · MUST keep the development server local, token-protected, origin-checked and out of shipping

It starts read-only.

**Why:** any web page can otherwise drive your running game.

```cpp
server.Listen("0.0.0.0");       // Bad (names illustrative)
server.Listen("127.0.0.1");     // Good
```

**Checked by:** shipping symbol scan (not built). **Source:** [agents](../../../docs/design/architecture/02-assets-and-content-tools.md#driving-it-with-agents)

### SEC-14 · MUST NOT give scripts file, process or network access

**Why:** a mod or edited file then runs as the player.

**Checked by:** review. **Source:** [scripting](../../../docs/design/subsystems/subsystems.md#scripting)

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| SEC-13 | a game built with `REMOTE_IN_SHIPPING` (designed, not built) | a compiled-in allow-list |

No other exceptions.

## Checklist

- [ ] Every new parser has a fuzz entry and broken inputs.
- [ ] No secret or local path in the diff.

```bash
python3 tools/engine.py check
```

```bash
python3 tools/engine.py test --kind sanitize
```

Not built yet; say what you could not run.

## References

- [Safety, testing and checks](../../../docs/design/build/safety-and-testing.md)
- [formats design](../../../docs/design/lld/formats.md)
- Siblings: [memory and errors](memory-and-errors.md), [entities and formats](entities-and-formats.md)

## Footnotes

[^1]: [SEI CERT CTR50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/containers-ctr/ctr50-cpp)
[^2]: [SEI CERT EXP54-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/expressions-exp/exp54-cpp)
[^3]: [C++ Core Guidelines ES.48](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#res-casts)
[^4]: [SEI CERT STR50-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/characters-and-strings-str/str50-cpp)
[^5]: [SEI CERT DCL55-CPP](https://cmu-sei.github.io/secure-coding-standards/sei-cert-cpp-coding-standard/rules/declarations-and-initialization-dcl/dcl55-cpp)
