---
title: "ADR 0019: No encryption or DRM"
description: "Integrity checks only."
updatedAt: 2026-12-28
---

# ADR 0019: No encryption or DRM

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [lld/formats.md](../design/lld/formats.md#decision-no-encryption-or-drm)

- **What:** integrity checks only.
- **Why:** it cannot work against the owner of the device. Rejected: encrypted packs and commercial protection.
- **How:** the table has a codec byte, so obfuscation could be added for a portal that asks.
- **Impact:** assume your art can be extracted.
