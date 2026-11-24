---
name: leg-06-quatera
start: end:leg-05b
steps:
  - the Rainbow Fragment owned (the Ruins entrance's N gate, opened by the Ericcil): rainbow >= 1
  - the Grattheos Talisman owned (Baslam, Port Rimorge): grattheos >= 1
  - a sword at Lv6 or higher: max(livart_lv, brillante_lv, ericcil_lv) >= 6
  - the Woods of Quatera entered (Moonset Shore, NW of Rehdan): map == quatera_map
  - the Runed Earring owned: runed_earring >= 1
  - saved at the leg's end: saved_leg06
forbid: []
---
**Campaign leg 6** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 5b's end: load
**slot No.17** (page 3, row 1: `Ruins - Depths`, Lv23, 694 G, 8 Emel; Livart / Brillante Lv5, Ericcil Lv1; Galba Hand worn,
Bloody Nail owned and unworn, 2 Herbs, 1 Honey). Route = `docs/game/walkthrough.md` §8.10 → §9 → §10 (read the `[RD leg05]`
notes first: the Wing's targets, the Leav menu's dropped input, the level curve).

1. **§8.10:** Wing to the Ruins entrance, exit E: the Ericcil opens the N gate → the **Rainbow Fragment** (+ the Red Tabula).
2. **§9 Rimorge:** Breast Plate / Kite Shield if affordable (grind gold if not — the shop's armour and the equip preview are
   good coverage); swords toward **Lv6** at Leav (Emel: kill what drops it); **Baslam → Grattheos Talisman**; the inn
   (Auguste reads the tabulas); Raba's hut (the bridge).
3. **§10:** Wing to Rehdan, NW into the Woods of Quatera (Moonset Shore: wade W for the Capla Water), the **Runed Earring**,
   the Limurian Shroom on the way; Gaposdhala (#5, optional — take it if the leg is short: a boss fight is coverage);
   Windseeker Heights / Olha's Seed of Power if reached.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): equip the **Bloody Nail** if an Accessory Slot is found
(64's ledge via 69 — leg 5b's search failed from 67; skip unless cheap), a **sword switch** and **Ericcil's magic** once (C,
full gauge), **poison** + a cure if an enemy inflicts it, the Rainbow Fragment's reveal, the shop's sell / quantity box,
the menus' Status / Options once.

Names: define `rainbow`, `grattheos`, `runed_earring` (item counts: `s32(0x579ac8 + 4*id)`, the id from 0x57dc08's names —
`rd ram R str "0x57dc08 + 184*ID"`), `quatera_map` (the map record's index), `saved_leg06` (a save row with its place, like
`saved_depths`). Use `rd ram define … --shared` (leg 5b's driver: without `--shared` names stay in the run). Searches: `-j 2`
max; long ones in the background; `--hold 40` for fights; never `V` in a boss search's actions. Split (`leg-06b`) at a save
point past ~70k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot, looks, guide corrections (`[RD leg06]` in `docs/game/`), tool gaps.
