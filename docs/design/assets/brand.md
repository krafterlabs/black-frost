---
title: "Brand assets: which logo file to use"
description: "Logo, icons, splash and editor screens, and the decision that names the engine."
updatedAt: 2026-12-28
---

# Brand assets: which logo file to use

Use the images in `png/` first: their lettering is correct. SVG lettering falls back to Helvetica without Archivo installed.

```text
assets/
  appIcons/   macOS, Windows, Linux, web, iOS, Android
  editor/     editor screens
  png/        logo, icon and splash images
  splash/     the splash pictures and sound the engine plays
  *.svg       vector sources
```

- [Identity board](identity-board.html): the design on one page.
- [Animated splash](splash-animated.html): open in a browser; needs internet for the font.

Colours, type and the files to use are in the [brand rule](../../../.claude/rules/brand.md) and the decision below.

## Decision: the engine is named Blackfrost

**What:** the engine is Blackfrost. Its emblem is three faceted ice spikes inside a bevelled black-ice hexagon, with `BLACKFROST` over a spaced `ENGINE` in Archivo, wide and extra bold.

**Why:** you chose the name for its cold, strong sound, and the emblem to carry it.

**How:** use the name in documents and on anything a person sees. Code keeps `bfrost::`, and `BFROST_`. Logo files are in `assets/`:

| File | Use |
|---|---|
| [logo](blackfrost-logo.svg) | emblem and name side by side: documents, sites, the editor |
| [emblem](blackfrost-mark.svg) | the emblem alone |
| [mono mark](blackfrost-mark-mono.svg) | one colour, taken from the text around it |
| [icon](blackfrost-icon.svg) | app icon, 64 pixels and up |
| [small icon](blackfrost-icon-small.svg) | favicon and 16 to 32 pixels |
| [splash](blackfrost-splash.svg) | the reference animation for the [splash screen](../modules/app.md#splash-screen-and-version-stamp) |
| [animated splash page](splash-animated.html) | the same animation with the right lettering, in a browser while online |
| [splash image](png/splash-1920x1080.png), [logo on dark](png/logo-on-dark.png), [on light](png/logo-on-light.png), [transparent](png/logo-transparent-for-dark.png) | finished images with the right lettering |
| [emblem](png/emblem-1024.png) and [icons](png/icon-1024.png) in `assets/png/` | 16 to 1024 pixels |
| `assets/splash/` | the pictures and sound the engine plays as the splash |
| `assets/appIcons/`: [macOS](appIcons/macos/blackfrost.icns), [Windows](appIcons/windows/blackfrost.ico), `linux/`, `web/`, `ios/`, `android/` | the engine's desktop, phone and web app icons |
| [identity board](identity-board.html) | the whole design on one page |

Colours: black ice `#03060b`, frost white `#f4fbff`, ice blue `#8fd0f2`, deep ice `#1d6597`. Typeface: Archivo, width 125, weights 800 and 500 (Open Font License).

In the SVG files the lettering is live text: without Archivo installed it falls back to Helvetica or Arial until converted to shapes.

**Impact:** trademarks, domains and repository names are not checked; check them before anything is public.
