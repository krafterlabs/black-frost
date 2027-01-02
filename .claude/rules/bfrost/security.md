---
description: Untrusted input, secrets and the dev server; use when code reads files, messages or network data.
paths:
  - "source/engine/core/{formats,reflect,platform}/**"
  - "source/engine/application/{remote,services,project,control}/**"
  - "source/engine/systems/{assets,world}/**"
  - "source/tooling/**"
  - "source/runtime/**"
  - "source/engine/core/base/src/config/**"
  - "tools/**"
  - "**/scenes/**/*.json"
  - "**/game.json"
---

# Security

Outside data, secrets and the developer server. Part of the [engine rules](bfrost.md).

**Does not govern:** error reporting ([memory and errors](cpp.md#memory-and-errors)), dependency pins ([CMake](cmake.md)).

Design: [Safety, testing and checks](../../../docs/design/build/safety-and-testing.md), [formats design](../../../docs/design/modules/formats.md).

## Folder layout

```text
source/engine/core/   formats/ reflect/ platform/     readers of outside data
source/engine/systems/      assets/ world/
source/engine/application/    remote/ services/ project/ control/
source/tooling/  source/runtime/
```

Most of the `source/engine/` folders here are not built. The outside data read today, and how each is handled, is listed in [SECURITY.md](../../../SECURITY.md#outside-data-read-today).

## Rules

- **SEC-01 · MUST** check magic, version and total size before reading the rest. Anyone can edit a web game's files, and the reader then walks off the end. *Check: broken-input tests; fuzz tests (not built).*
- **SEC-02 · MUST** compute `offset + count * size` in 64 bits and compare with the real length. 32-bit arithmetic wraps to a small number that passes the check. *Check: fuzz tests (not built) and review.*

  ```cpp
  // Bad
  if (offset + count * size > length) {
      return Fail();
  }

  // Good
  if (u64{offset} + u64{count} * u64{size} > u64{length}) {
      return Fail();
  }
  ```

- **SEC-03 · MUST** check a count against its maximum before allocating from it. A four-byte field can ask for four billion items. *Check: broken-input test.*
- **SEC-04 · MUST** stop recursion on file data at its depth limit. Deeply nested input overflows a 64 KB web stack. *Check: broken-input test.*
- **SEC-05 · MUST** keep a data path relative and inside its root. A `..` part or a leading `/` fails with `InvalidData`. Otherwise a scene file reads any file the player can. *Check: path test: `../x` and `/x` fail.*

  ```cpp
  platform.Read(scene.ImagePath);                                        // Bad: unchecked in a new reader

  // Good (name illustrative)
  if (!IsInsideRoot(path)) {
      return InvalidData(path);
  }
  ```

- **SEC-06 · MUST NOT** assert, crash or read past the end on bad input. Return a `Result`. An asserted file check is removed in `dist` builds. *Check: fuzz tests (not built).*
- **SEC-07 · MUST NOT** cast bytes to a type outside the one checked function in `formats` or `gpu`. That function checks size and alignment first. Misaligned or short data is undefined behaviour. *Check: review.*
- **SEC-08 · MUST NOT** use `strcpy`, `sprintf`, `alloca` or unchecked index arithmetic. Use `std::string_view`, `std::format_to_n` and `std::span`. They write past the buffer when the input is long. *Check: review.*
- **SEC-09 · MUST** zero padding before bytes leave the program. Old memory, possibly a token, goes into the save or packet. *Check: layout `static_assert`; `-Wpadded` on format files (not set).*
- **SEC-10 · MUST NOT** put a key, token or password in code, data, logs or packages. A player can read everything a game ships. *Check: review (no automated check yet).*
- **SEC-11 · MUST** decide scores, purchases and accounts on a server you control. The client's owner can change any value.
- **SEC-12 · MUST NOT** send data without the player's consent. Only `services` may send. Players' data is not yours to take.
- **SEC-13 · MUST** keep the development server local, token-protected, origin-checked and out of release builds. It starts read-only. Any web page can otherwise drive your running game. *Check: release symbol scan (not built).*
- **SEC-14 · MUST NOT** give scripts file, process or network access. A mod or edited file then runs as the player.

## Exceptions

| Rule | Who | The code must carry |
|---|---|---|
| SEC-13 | a game built with `REMOTE_IN_RELEASE` (designed, not built) | a compiled-in allow-list |

No other exceptions.
