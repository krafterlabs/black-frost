---
title: "services: saves and settings"
description: "Low-level design of services: saves and settings."
updatedAt: 2026-12-27
tags: [type/lld, topic/game-engine, topic/architecture]
status: active
---

# services: saves and settings

> **Context**: Low-level design of services. Up: [module designs](index.md). Shape of the whole: [high-level design](../architecture/hld.md).

## The short answer

Versioned JSON save slots and a separate settings file, written so a whole old or new file always exists.

## Module contract

| Item | Design |
|---|---|
| Responsibility | saves and settings; later ads, purchases, analytics |
| May use | `platform`, `reflect`, `formats`, `core` |
| Main types and ownership | `Engine` owns `SaveStore`; the game decides what `state` holds |
| Lifecycle | saves at checkpoints and when hidden; `Commit` resolves when durable |
| Errors | a damaged file is reported, the `.bak` offered, never overwritten silently |
| Threading | main thread; the web answers through tickets |
| Tests | the write is stopped after each step and a loadable save remains; `tests/compat` |
| Built at | [step 9](../plan/build-plan.md#steps-2-to-11) |

## Public headers

`engine/framework/services/`: `saves/` now; `ads/`, `analytics/`, `purchases/` later. The game implements `Game::Save` and `Game::Load`, shown under Save files.

## Save files

```json
{
  "format": "save",
  "version": 3,
  "game": "my-game",
  "step": 18422,
  "seed": 90125,
  "random": [1234567, 7654321],
  "state": { "level": "cave", "coins": 12 }
}
```

The game writes and reads `state`, through two members of [`Game`](app.md#where-modules-meet):

```cpp
class Game : public Module {
public:
    virtual void Save(reflect::Writer& out) const = 0;
    [[nodiscard]] virtual Result<void> Load(reflect::Reader& in, u32 version) = 0;
};
```

| Rule | Detail |
|---|---|
| Slots | `save-1.json` to `save-3.json`, plus `autosave.json` |
| Safe write | every slot, autosave too, in the [order below](#safe-write) |
| Damaged file | report it, offer the `.bak`, never overwrite it silently |
| Limits | 1 MB, nesting depth 32 |
| When | at checkpoints and when the page is hidden, never every frame |

A hidden web page gets no more frames, so nothing can be polled then. `SaveStore` keeps the newest valid save bytes in memory, and `platform`'s hidden handler calls `Write` with `Backup::CopyOld` and `Commit` at once.

On the web a save is durable only after [commit](#saving-on-the-web). Settings are a separate `settings.json`, so deleting progress keeps volume and controls.

## Safe write

The order matters: at every moment a whole old file or a whole new file must exist.

Desktop:

1. Write `save-1.json.tmp` and flush it to disk.
2. If `save-1.json` exists and reads as a valid save, **copy** it to `save-1.json.bak.tmp`, flush, and rename that to `save-1.json.bak`. A damaged file never replaces a good backup.
3. Rename `save-1.json.tmp` over `save-1.json` in one step (`rename` on macOS and Linux, replace-existing on Windows), then flush the folder.

Web: there is no rename, so use two keys. In **one** storage transaction, set `save-1.json.bak` to the old value (only if it is valid) and `save-1.json` to the new one. The browser applies both or neither. `Commit` resolves when the transaction completes.

Loading reads `save-1.json`; if it is missing or damaged, it offers the `.bak`. Leftover `.tmp` files are ignored and overwritten. The test stops the write after each step and requires a loadable save.

## Upgrading

```cpp
using Upgrade = Result<void> (*)(JsonValue& document);
constexpr std::array<Upgrade, 2> SAVE_UPGRADES{Upgrade1To2, Upgrade2To3};
```

A file at version 1 runs both, in order, then loads as version 3. `tests/compat` keeps one real file per old version.

## Decision: saves hold chosen state, as JSON

- **What:** the game writes what it needs; the engine adds header, step, seed and random state.
- **Why:** files stay small, readable and stable while components change. Rejected: dumping every entity, which ties saves to internal layout; a binary format, unreadable while developing; a database.
- **How:** yyjson behind `reflect::Reader` and `Writer`.
- **Impact:** each game writes two functions and upgrades them.

## Saving on the web

On the web the saving calls of [`platform::Platform`](platform.md#interface) write browser storage keys directly, not files copied later. A write is durable only when its transaction finishes, so saving has two steps:

```cpp
storage.Write("save-1.json", bytes);
Ticket saved = storage.Commit();   // done only when the data is durable
```

`Commit` follows the [safe write](#safe-write) order; show "saved" only when it resolves. A browser may still delete data, so the game [asks for persistent storage and offers export](../architecture/03-decision-scenes-are-versioned-json-shipped.md#decision-saves-and-settings-are-versioned-files).

## Settings

`settings.json`: volumes, controls, language, fullscreen. It is separate from saves, ignores unknown fields and falls back to defaults when damaged ([save files](#save-files)). Built at step 9.

## Not designed

- `SaveStore`'s signatures and slot selection.
- The settings schema.
- Ads, analytics and purchases: folder names only.

## Key takeaways

- Never replace a good file with an unfinished one.
