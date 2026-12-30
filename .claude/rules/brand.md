---
description: Name, logo, colours, type and splash rules for anything a person sees.
paths:
  - "docs/design/assets/**"
  - "source/editor/**"
  - "source/runtime/**"
  - "**/*.{html,css,svg}"
---

# Brand

Source: [decision and file list](../../docs/design/assets/brand.md#decision-the-engine-is-named-blackfrost).

## Name

- **BRD-01 · MUST** write **Blackfrost** on anything a person sees, and `bfrost` in every code name: namespaces, macros, CMake names and tools. Include paths are `<module/file.h>`, without it.

## Colours and type

| Name | Hex |
|---|---|
| black ice | `#03060b` |
| frost white | `#f4fbff` |
| ice blue | `#8fd0f2` |
| deep ice | `#1d6597` |

Archivo, width 125, weights 800 and 500 (Open Font License).

## Files

All in `docs/design/assets/`.

| Need | Use |
|---|---|
| emblem and name | `blackfrost-logo.svg`, or `png/logo-*.png` |
| emblem alone | `blackfrost-mark.svg`; one colour: `blackfrost-mark-mono.svg` |
| icon, 64 px and up | `blackfrost-icon.svg` |
| favicon, 16 to 32 px | `blackfrost-icon-small.svg` |
| platform app icons | `appIcons/` |

- **BRD-02 · MUST NOT** redraw, recolour or retype the logo. Copies drift apart, and retyped lettering changes shape.

  - SVG lettering is live text and falls back to Helvetica without Archivo. Where lettering must be exact, use `png/`.

## Splash

- **BRD-03 · MUST NOT** let a game skip or replace the splash. Every game built with Blackfrost starts with it in `release` and `dist` builds; `debug` skips it. See [splash screen](../../docs/design/modules/app.md#splash-screen-and-version-stamp).

Trademarks and domains are not checked. Check them before anything is public.
