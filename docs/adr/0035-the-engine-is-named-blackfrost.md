---
title: "ADR 0035: The engine is named Blackfrost"
description: "The engine is Blackfrost. Its emblem is three faceted ice spikes inside a bevelled black-ice hexagon, with BLACKFROST over a spaced ENGINE in Archivo, wide and extra bold."
updatedAt: 2026-12-28
---

# ADR 0035: The engine is named Blackfrost

- **Status:** Accepted
- **Date:** 2026-12-27
- **Full record:** [overview.md](../design/overview.md#decision-the-engine-is-named-blackfrost)

**What:** the engine is Blackfrost. Its emblem is three faceted ice spikes inside a bevelled black-ice hexagon, with `BLACKFROST` over a spaced `ENGINE` in Archivo, wide and extra bold.

**Why:** you chose the name for its cold, strong sound, and the emblem to carry it.

**How:** use the name in documents and on anything a person sees. Code keeps `engine::`, `ENGINE_` and `engine.py`. Logo files are in `assets/`:

| File | Use |
|---|---|
| [logo](../design/assets/blackfrost-logo.svg) | emblem and name side by side: documents, sites, the editor |
| [emblem](../design/assets/blackfrost-mark.svg) | the emblem alone |
| [mono mark](../design/assets/blackfrost-mark-mono.svg) | one colour, taken from the text around it |
| [icon](../design/assets/blackfrost-icon.svg) | app icon, 64 pixels and up |
| [small icon](../design/assets/blackfrost-icon-small.svg) | favicon and 16 to 32 pixels |
| [splash](../design/assets/blackfrost-splash.svg) | the reference animation for the [splash screen](../design/lld/app.md#splash-screen-and-version-stamp) |
| [animated splash page](../design/assets/splash-animated.html) | the same animation with the right lettering, in a browser while online |
| [splash image](../design/assets/png/splash-1920x1080.png), [logo on dark](../design/assets/png/logo-on-dark.png), [on light](../design/assets/png/logo-on-light.png), [transparent](../design/assets/png/logo-transparent-for-dark.png) | finished images with the right lettering |
| [emblem](../design/assets/png/emblem-1024.png) and [icons](../design/assets/png/icon-1024.png) in `assets/png/` | 16 to 1024 pixels |
| `assets/splash/` | the separate pieces the engine draws the splash from |
| `assets/appIcons/`: [macOS](../design/assets/appIcons/macos/blackfrost.icns), [Windows](../design/assets/appIcons/windows/blackfrost.ico), `linux/`, `web/`, `ios/`, `android/` | the engine's desktop, phone and web app icons |
| [identity board](../design/assets/identity-board.html) | the whole design on one page |
| everything in one zip | a copy of `assets/` |

Colours: black ice `#03060b`, frost white `#f4fbff`, ice blue `#8fd0f2`, deep ice `#1d6597`. Typeface: Archivo, width 125, weights 800 and 500 (Open Font License).

In the SVG files the lettering is live text: without Archivo installed it falls back to Helvetica or Arial until converted to shapes.

**Impact:** trademarks, domains and repository names are not checked; check them before anything is public.
