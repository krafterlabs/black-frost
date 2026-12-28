---
title: "ADR 0018: Own pack container, standard codecs"
description: "A small pack and blob format of ours around KTX2, meshoptimizer, zstd and Ogg."
updatedAt: 2026-12-28
---

# ADR 0018: Own pack container, standard codecs

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/formats.md](../design/lld/formats.md#decision-our-own-container-standard-codecs)

- **What:** a small pack and blob format of ours around KTX2, meshoptimizer, zstd and Ogg.
- **Why:** you need offsets that load directly and a versioned layout you control. Rejected: ZIP, which lacks typed, aligned entries; FlatBuffers, a code generator for a few fixed structs; and glTF at run time, which needs parsing.
- **How:** `foundation/formats` is shared by builder and engine; every parser is fuzzed.
- **Impact:** you write and version the format.
