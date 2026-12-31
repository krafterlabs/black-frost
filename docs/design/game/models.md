---
title: "Rime Run: models and materials"
description: "The jet game's 3D models, how they are made, their sizes and material values, and what the engine cannot draw yet."
updatedAt: 2026-12-30
---

# Rime Run: models and materials

> **Context**: Every model in the jet game and the values its materials carry. Up: [Rime Run](rime-run.md).

Each model is a script in `games/jetFighter/models/`, written for [Sculta](https://github.com/wrong-nebula/sculta) 0.6.0. To rebuild all of them, or one by name:

```bash
python3 games/jetFighter/models/export.py
```

```bash
python3 games/jetFighter/models/export.py jet
```

It needs Node, and writes two things:

- `models/glb/`: the master model, with every part, its hinge point, UVs, tangents and material values.
- `assetsSrc/`: the `.obj` and `.mtl` the game packs. It holds shape and colour only, and leaves out `gear_`, `cockpit_` and `bay_` parts.

A part named `move_` in the player's jet gets its own file, so the game can turn it on its hinge.

**The game still flies the old jet.** The new Rafale fails the old jet's limits in `tests/tooling/test_assets.py`: 12,000 triangles, its length, left-right symmetry and a closed surface. It is in `models/` only, and `view/surfaces.h`, which turns its control surfaces, is tested and not wired in. Running `export.py` without a name writes over `assetsSrc/jet.obj`; restore that file until the limits change.

## Models

| Model | What it is | Size |
|---|---|---|
| `jet` | Rafale C: cockpit, pilot, gear, canards, elevons, slats, rudder, tanks, missiles | 15.27 m long, 10.90 m span |
| `enemy`, `ace` | Su-57, and the same airframe in black and gold: cockpit, gear, weapon bay, nine pairs of moving parts | 20.1 m long, 14.1 m span |
| `missile-mica`, `missile-r77` | air-to-air missiles with fins, seeker, motor nozzle and flame | 3.1 m, 3.6 m |
| `spruce-a`, `spruce-b`, `pine`, `birch-gold`, `birch-rust`, `shrub`, `rock-a`, `rock-b` | plants and rocks, stamped into the land within 320 m of the channel | about 10 m tall, scaled when placed |
| `house-red`, `house-yellow`, `house-white` | timber houses with windows, shutters, porch and chimney | 7 to 11 m |
| `boathouse`, `dock`, `boat` | the harbour beside each village | dock 26 m |
| `lighthouse`, `watchtower`, `menhir` | landmarks | lighthouse 39 m |

Aircraft sizes: [Dassault](https://www.dassault-aviation.com/en/defense/rafale/specifications-and-performance-data/) for the Rafale; the Su-57 has no official figures, so [published estimates](https://migflug.com/afterburner/aircraft/su-57-felon/). The shapes are our own reading of the aircraft, not measured drawings. The names and national markings are real ones; ask whether to keep them before the game is sold.

## Materials

Metal is 1 for bare metal and 0 for everything else. Colours and the values marked below come from [physicallybased.info](https://physicallybased.info), whose colours are linear; the scripts hold them converted to sRGB. The rest are estimates, and bare metals are kept rougher than the database's polished 0.

| Material | Metal | Roughness | From |
|---|---|---|---|
| `band-brown` | 0.0 | 0.5 | our estimate |
| `band-yellow` | 0.0 | 0.5 | our estimate |
| `bark` | 0.0 | 0.8 | our estimate |
| `bark-mark` | 0.0 | 0.8 | our estimate |
| `bark-pale` | 0.0 | 0.8 | our estimate |
| `batten` | 0.0 | 0.5 | our estimate |
| `body` | 0.0 | 0.5 | our estimate |
| `bough` | 0.0 | 0.8 | our estimate |
| `brick` | 0.0 | 0.9 | Brick, colour and roughness |
| `cockpit-blue` | 0.0 | 0.65 | our estimate |
| `cockpit-grey` | 0.0 | 0.65 | our estimate |
| `dark` | 0.0 | 0.5 | our estimate |
| `deep` | 0.0 | 0.5 | our estimate |
| `door` | 0.0 | 0.5 | our estimate |
| `edge` | 0.0 | 0.5 | our estimate |
| `flame-orange` | 0.0 | 0.3 | our estimate |
| `flame-white` | 0.0 | 0.3 | our estimate |
| `flight-suit` | 0.0 | 0.9 | our estimate |
| `frame` | 0.0 | 0.5 | our estimate |
| `glass` | 0.0 | 0.05 | our estimate |
| `glass-canopy` | 0.0 | 0.03 | our estimate |
| `glass-dark` | 0.0 | 0.05 | our estimate |
| `glass-hud` | 0.0 | 0.02 | our estimate |
| `glass-seeker` | 0.0 | 0.02 | our estimate |
| `heath` | 0.0 | 0.75 | our estimate |
| `heath-light` | 0.0 | 0.75 | our estimate |
| `heath-rust` | 0.0 | 0.75 | our estimate |
| `helmet-white` | 0.0 | 0.3 | our estimate |
| `hull` | 0.0 | 0.5 | our estimate |
| `lamp` | 0.0 | 0.3 | our estimate |
| `lamp-green` | 0.0 | 0.3 | our estimate |
| `lamp-red` | 0.0 | 0.3 | our estimate |
| `lamp-white` | 0.0 | 0.3 | our estimate |
| `leaf` | 0.0 | 0.75 | our estimate |
| `leaf-dark` | 0.0 | 0.75 | our estimate |
| `leaf-light` | 0.0 | 0.75 | our estimate |
| `masonry` | 0.0 | 0.85 | our estimate |
| `menhir` | 0.0 | 0.85 | our estimate |
| `metal` | 1.0 | 0.4 | Titanium, colour |
| `missile-fin` | 0.0 | 0.5 | our estimate |
| `missile-white` | 0.0 | 0.4 | our estimate |
| `moss` | 0.0 | 0.75 | our estimate |
| `needle` | 0.0 | 0.75 | our estimate |
| `needle-dark` | 0.0 | 0.75 | our estimate |
| `needle-light` | 0.0 | 0.75 | our estimate |
| `paint-blue` | 0.0 | 0.5 | our estimate |
| `paint-deep` | 0.0 | 0.5 | our estimate |
| `paint-grey` | 0.0 | 0.55 | our estimate |
| `paint-panel` | 0.0 | 0.55 | our estimate |
| `panel` | 0.0 | 0.5 | our estimate |
| `panel-line` | 0.0 | 0.6 | our estimate |
| `plank` | 0.0 | 0.8 | our estimate |
| `post` | 0.0 | 0.8 | our estimate |
| `radome` | 0.0 | 0.6 | our estimate |
| `red` | 0.0 | 0.5 | our estimate |
| `ridge` | 0.0 | 0.5 | our estimate |
| `roof` | 0.0 | 0.5 | our estimate |
| `rubber` | 0.0 | 0.7 | Tire, colour and roughness |
| `screen-green` | 0.0 | 0.2 | our estimate |
| `seat-black` | 0.0 | 0.8 | our estimate |
| `shutter` | 0.0 | 0.5 | our estimate |
| `soot` | 0.0 | 0.4 | Charcoal, colour |
| `steel` | 1.0 | 0.4 | Stainless Steel, colour |
| `steel-burnt` | 1.0 | 0.4 | our estimate |
| `stone` | 0.0 | 0.85 | our estimate |
| `stone-dark` | 0.0 | 0.85 | our estimate |
| `stone-moss` | 0.0 | 0.75 | our estimate |
| `tank` | 0.0 | 0.5 | our estimate |
| `titanium-burnt` | 1.0 | 0.4 | Titanium, colour |
| `trim` | 0.0 | 0.5 | our estimate |
| `visor-dark` | 1.0 | 0.1 | our estimate |
| `visor-gold` | 1.0 | 0.12 | Gold, colour |
| `wall` | 0.0 | 0.5 | our estimate |
| `white` | 0.0 | 0.5 | our estimate |
| `window` | 0.0 | 0.05 | our estimate |

## Textures

Not downloaded and not used. When the engine draws them, these [ambientCG](https://ambientcg.com) sets fit the surfaces, and the master models already have UVs:

| Surface | Set |
|---|---|
| bark | Bark016 |
| planks, boathouse, dock | Planks040 |
| chimney brick | Bricks113A |
| rock | Rock064 |
| roofs | RoofingTiles013A |
| bare metal | Metal064 |
| tyres | Rubber004 |
| ice and snow | Snow014 |
| ground | Ground111 |
| concrete | Concrete049 |

## What the engine cannot draw yet

The game shows each face in one flat colour. The master models hold the rest.

| In the model | Needs |
|---|---|
| textures and UVs | [#86](https://github.com/krafterlabs/black-frost/issues/86) |
| metal and roughness for each material, shadows | [#87](https://github.com/krafterlabs/black-frost/issues/87), [#103](https://github.com/krafterlabs/black-frost/issues/103) |
| glTF loading and animation | [#88](https://github.com/krafterlabs/black-frost/issues/88) |
| smoke, exhaust and explosion particles | [#90](https://github.com/krafterlabs/black-frost/issues/90) |
| bloom and colour grading | [#92](https://github.com/krafterlabs/black-frost/issues/92) |
| reflections | [#93](https://github.com/krafterlabs/black-frost/issues/93) |
| clouds | [#94](https://github.com/krafterlabs/black-frost/issues/94) |
| clear glass, glowing lamps and flames | [#120](https://github.com/krafterlabs/black-frost/issues/120) |
