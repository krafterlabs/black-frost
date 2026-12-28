---
title: "ADR 0017: Libraries chosen and rejected"
description: "Add a library only when a game needs it, from the chosen list."
updatedAt: 2026-12-28
---

# ADR 0017: Libraries chosen and rejected

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [research/stack.md](../design/research/stack.md#decision-libraries-chosen-and-rejected)

- **What:** add a library only when a game needs it, from the chosen list.
- **Why:** each one adds download size, build time and a licence. Rejected libraries are below, so they are not proposed again.
- **How:** follow the [rules for adding one](../design/research/stack.md#rules-for-adding-one).
- **Impact:** you write a few small parts yourself.

| Need | Chosen | Rejected, and why |
|---|---|---|
| JSON | [yyjson](https://github.com/ibireme/yyjson), MIT | nlohmann/json: [aborts](https://json.nlohmann.me/home/exceptions/) on errors without exceptions |
| Pack compression | zstd, BSD | zlib: slower to decode; LZ4: larger files |
| Meshes | meshoptimizer, MIT | Draco: slower decode, larger decoder |
| Hashes, later signing | xxHash (BSD-2-Clause) and Monocypher (BSD-2-Clause or CC0) | OpenSSL: far larger than needed |
| PNG read and write (builder, screenshots, image tests) | [stb_image and stb_image_write](https://github.com/nothings/stb), MIT or public domain | libpng: more code and its own zlib |
| Font to distance-field atlas (builder only, own fonts) | stb_truetype, from the same repository | msdf-atlas-gen with FreeType: sharper at large sizes, two more libraries |
| Audio import and playback | [miniaudio](https://github.com/mackron/miniaudio), MIT-0 or public domain, decodes WAV; stb_vorbis (same stb repository) reads Ogg | libsndfile: LGPL. An Ogg encoder: not added, so music is supplied as `.ogg` |
| Textures in the game | [Basis transcoder](https://github.com/BinomialLLC/basis_universal), Apache-2.0 | all of KTX-Software: more than a game reads |
| Tests | doctest, MIT | GoogleTest: slower to compile |
| Logging and text | own log, `std::format` | spdlog, fmt, iostream: size or duplication |
| Containers and base | standard library and a few of ours | Boost, Abseil, EASTL: large, and a second vocabulary |
| Data formats | own small structs | FlatBuffers, Protocol Buffers: a generator for few types |
| Profiler | own scopes; Tracy optional | Tracy only: no web |

Versions are not pinned yet; pin each when adopted. yyjson's handling of type errors must be tried before adoption.
