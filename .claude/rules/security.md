---
description: Secrets, CI, untrusted input and reporting.
---

# Security

## Repository and CI

- Never commit secrets or personal tokens, and never ask anyone to create one for CI.
- Workflows declare `permissions` explicitly, least first.
- Pin actions by full commit SHA with the version in a comment.
- Never put untrusted values (titles, bodies, branch names) inside `run:`; pass them through `env`.
- Report vulnerabilities as `SECURITY.md` says, never in a public issue.

## Engine code

**Governs:** code that reads outside data: `engine/foundation/{formats,reflect,platform}/`, `engine/systems/{assets,scene}/`, `engine/framework/{remote,services,project,control}/`, `tools/`, `player/` and data files.

Design: [safety and testing](../../docs/design/build/safety-and-testing.md).

### Input

Untrusted: packs, scenes, saves, settings, scripts, network messages, remote commands and the address bar.

| Must | Never |
|---|---|
| check magic, version, total size, then every offset and count before use | assert, crash or read past the end on bad input |
| compute `offset + count * size` in 64 bits and compare with the real length | let it wrap |
| set a maximum for every count, string length and depth | allocate from a size in a file before checking it |
| keep data paths relative, normalised and under the asset root | follow `..` or an absolute path |
| give every parser a fuzz entry and saved bad inputs | ship a parser with no broken-input test |

```cpp
if (offset + count * size > length) { return Fail(); }                        // bad: u32 maths can wrap
if (u64{offset} + u64{count} * u64{size} > u64{length}) { return Fail(); }    // good
```

### Code and secrets

| Must | Never |
|---|---|
| `reinterpret_cast` only in `formats` and `gpu`, after size and alignment checks | `strcpy`, `sprintf`, `alloca`, unchecked index arithmetic |
| zero padding before bytes leave the program | put a key, token or password in code, data, logs or packages |
| decide scores, purchases and accounts on a server | trust a client's claim |
| send nothing without consent; store as little as works | give scripts file, process or network access |
| keep the development server local, token-protected and out of shipping | |
| pin each dependency by hash and record its licence | |
