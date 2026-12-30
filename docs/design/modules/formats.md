---
title: "formats: packs, manifests and cooked data"
description: "The file layouts shared by the asset builder and the game, how they are packed, and what can be protected."
updatedAt: 2026-12-30
---

# formats: packs, manifests and cooked data

> **Context**: The file layouts shared by the asset builder and the game, how they are packed, and what can be protected. Up: [start here](../start-here.md).

## The short answer

This module says how built files are laid out, so the asset builder and the game agree on every byte. It covers blobs (one asset each), packs (many blobs in one file), manifests (the list of what is where) and the views the renderer reads. It never opens a file. Slow work, such as converting pictures, is done once at build time.

## Module contract

| Item | Design |
|---|---|
| Responsibility | file layouts and pure readers over bytes |
| Libraries | zstd (private) |
| Main types and ownership | views borrow bytes and own nothing, except `ImageData` |
| Lifecycle | none: pure functions over bytes the caller owns |
| Errors | every range is checked before use; wrong format or newer version is rejected with `Result` |
| Threading | pure readers, so a job may call them on its own bytes |
| Tests | broken pack files return errors; every parser is fuzzed; `tests/compat` keeps old files |
| Built at | [steps 3 and 5](../plan/build-plan.md#steps-2-to-11) |

## Public headers

Under `source/engine/core/formats/include/formats/`: `ids/`, `pack/`, `manifest/`, `mesh/`, `texture/`, `audio/`, `scene/`, `save/`. The data views (`TextureView`, `MeshView`, `ShaderView`, `FontView`, `ImageData`) are declared with [the renderer types](renderer.md#the-data-types).

## Cooking

The cache key is the source, the settings, the builder version and the target, so only real changes rebuild. A bad source fails the build with its file name.

## Cooked formats

| Asset | Cooked form | At load |
|---|---|---|
| Mesh | quantised vertices and indices in GPU layout | decode, then upload |
| Texture | KTX2 with Basis Universal | transcode to the device's format, upload |
| Sprite sheet | one texture and a rectangle table | upload, read table |
| Font | distance-field atlas and glyph table | upload |
| Short sound | 16-bit WAV | play |
| Music | Ogg Vorbis | stream and decode |
| Scene | JSON at first; binary after measuring | parse |
| Physics shape | the library's own saved form | restore |
| Shader | WGSL and a binding table | create pipeline |

WebGPU guarantees either BC compression, or both ETC2 and ASTC, so one [Basis](https://github.com/BinomialLLC/basis_universal) file serves every device. Compressed textures stay compressed in GPU memory, which PNG cannot do.

Every cooked blob starts the same way, and uses offsets, never pointers:

```cpp
struct BlobHeader {
public:
    std::array<u8, 4> Magic{'E', 'B', 'L', 'B'};
    u16 Type = 0;          // mesh, texture, ...
    u16 Version = 0;       // of this type
    u32 Size = 0;          // whole blob
    u32 SectionCount = 0;
};
struct Section {
public:
    u32 Kind = 0;
    u32 Offset = 0;        // from the blob start, 16-byte aligned
    u32 Size = 0;
    u32 Count = 0;
};
static_assert(sizeof(BlobHeader) == 16);
static_assert(sizeof(Section) == 16);
```

"Loading without parsing" means: check the header and every section's range, then view the bytes as an array. That cast lives in one function in `formats`, which checks size and alignment first. All targets are little-endian.

A mesh stores positions as 16-bit values inside its bounding box, normals in two values and texture coordinates as half floats. Check the visual error per model; large models keep floats.

## Pack file

```text
header      24 bytes
entries     each aligned to 16 bytes
table       entryCount records of 56 bytes, 8-byte aligned, sorted by asset id
```

| Header field | Type | | Table field | Type |
|---|---|---|---|---|
| magic `E P A K` | `u8[4]` | | asset id | `u8[16]` |
| version | `u16` | | type | `u16` |
| reserved, zero | `u16` | | codec: 0 none, 1 zstd, 2 meshoptimizer then zstd | `u8` |
| table offset | `u64` | | reserved, zero | `u8[5]` |
| entry count | `u32` | | offset, stored size, size | `u64` each |
| reserved, zero | `u32` | | XXH3-64 of the stored bytes | `u64` |

All integers are little-endian. The table is at the end so the builder writes entries as they arrive. A reader checks that every range lies inside the file before using it. Entry hashes are XXH3, from [xxHash](https://github.com/Cyan4973/xxHash), which finds damage, not attackers.

## Compression

| Data | Method | Why |
|---|---|---|
| WebAssembly and JavaScript | Brotli by the web server | the browser undoes it |
| Meshes and animation | [meshoptimizer](https://github.com/zeux/meshoptimizer) encoding, then zstd | small and very fast to decode |
| Textures | KTX2's own supercompression | do not compress twice |
| Ogg audio | none | already compressed |
| Scenes, tables | zstd | good ratio, fast |

The builder spends time so the player does not: highest zstd level, decoded on a job. Store an entry uncompressed if compression saves under 5%.

## Packing and delivery

| Pack | Holds | Downloaded |
|---|---|---|
| start | first screen, shared fonts and sounds | before play |
| level or cell | what one area needs | on demand, the next one early |
| language | text and voice | when chosen |

- File names include a content hash, so a server can cache them for a year.
- Only `manifest.json` is fetched fresh. It lists each pack's name, size and BLAKE2b hash, from [Monocypher](https://monocypher.org/).
- The game checks a pack's hash before mounting it.
- An update downloads only packs whose hash changed. Patching inside a pack is not designed.
- A release keeps its packs and symbols, so rollback is [uploading the previous one](../build/build-and-ship.md#decision-releases-are-numbered-and-kept).

## What can and cannot be protected

| Aim | Web | Installed game |
|---|---|---|
| Stop copying of textures, models, sound | no | no |
| Stop reading the code | no; WebAssembly disassembles | no; binaries disassemble |
| Make casual copying awkward | yes, somewhat | yes, somewhat |
| Detect damaged or swapped files | yes | yes |
| Stop a determined cheater changing the game | no | no |
| Keep a secret key inside the game | no | no |
| Protect scores, purchases, accounts | only on a server you control | the same |

On the web, a player can save every download from developer tools, and capture textures and meshes as they are drawn. On a device, graphics capture tools and memory dumps do the same.

What you do:

- Ship cooked formats only, with no source files, `.meta` files, comments or symbols.
- Later, sign the manifest (Monocypher also signs) and check it in the game. An attacker can patch the check. The first release only checks hashes.
- Keep anything that matters on a server, and treat the client's claims as untrusted.
- Protect your work with its licence and by dating your sources.

Encrypting packs would put the key beside the lock. It adds load time and code, and a tool written once opens every release.

## Common header

```json
{ "format": "scene", "version": 1 }
```

A reader rejects a wrong `format`, a newer `version` and any missing required field. Unknown fields are an error in scenes and ignored in settings.

## Not designed

- The reader functions' signatures.
- The manifest's field names and types.
- The vertex attribute layout of `MeshView`: fixed when the first mesh is cooked.
- Tile map layout, and patching inside a pack.

## Decision: our own container, standard codecs

- **What:** a small pack and blob format of ours around KTX2, meshoptimizer, zstd and Ogg.
- **Why:** you need offsets that load directly and a versioned layout you control. Rejected: ZIP, which lacks typed, aligned entries; FlatBuffers, a code generator for a few fixed structs; and glTF at run time, which needs parsing.
- **How:** `core/formats` is shared by builder and engine; every parser is fuzzed.
- **Impact:** you write and version the format.

## Decision: no encryption or DRM

- **What:** integrity checks only.
- **Why:** it cannot work against the owner of the device. Rejected: encrypted packs and commercial protection.
- **How:** the table has a codec byte, so obfuscation could be added for a portal that asks.
- **Impact:** assume your art can be extracted.

## Decision: packed assets are converted, compressed and scrambled

Supersedes: [no encryption or DRM](#decision-no-encryption-or-drm).

- **What:** a game ships one `assets.pack`. Models are converted to our own vertex form, each entry is compressed and scrambled, and entries are found by a hash of their name, so the pack holds no names.
- **Why:** you chose this on 2026-12-29: a shipped game must not hand over its assets as files to open and reuse. Rejected: loose files; a cryptography library, because the game would still carry its key.
- **How:** `bfrostTool`'s cooker (`source/tooling/assets/`) writes the pack when a game is packaged and `systems/assets` reads it, both from `assets/packFormat.h`,, checking sizes and a checksum. The layout is a 12-byte header (`BFPK`, version, count), one 24-byte entry each, then the data. It is simpler than the designed pack above: no manifest, types or zstd yet.
- **Impact:** assets cannot be opened with ordinary tools. Someone who reads the program can still recover them; no client can prevent that.

## Decision: every stored format carries a version

- **What:** scenes, saves, settings, packs and manifests each hold their own whole-number version.
- **Why:** engine and old files change at different times. Rejected: one engine version for all.
- **How:** a loader reads its own version, upgrades older files a step at a time and refuses newer. The engine uses Git tags `major.minor.patch`; `game.json` pins one.
- **Impact:** each format change needs an upgrade step and an old-file test.
