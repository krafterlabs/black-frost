---
description: Name, logo, colours, type and splash rules for anything a person sees.
paths:
  - "docs/design/assets/**"
  - "editor/**"
  - "player/**"
  - "**/*.{html,css,svg}"
---

# Brand

Source: [decision and file list](../../docs/design/overview.md#decision-the-engine-is-named-blackfrost).

## Name

- Write **Blackfrost** in documents and on anything a person sees.
- Code keeps `engine::`, `ENGINE_` and `engine.py`.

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

- Use these files. Never redraw, recolour or retype the logo.
- SVG lettering is live text and falls back to Helvetica without Archivo. Where lettering must be exact, use `png/`.

## Splash

Every game built with Blackfrost starts with the splash, and nothing may skip or replace it. See [splash screen](../../docs/design/lld/app.md#splash-screen-and-version-stamp).

Trademarks and domains are not checked. Check them before anything is public.
