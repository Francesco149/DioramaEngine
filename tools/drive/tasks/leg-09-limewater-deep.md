---
name: leg-09-limewater-deep
start: save:5bf2cf29293f
steps:
  - the Midpoint Silver Monument touched (Limewater, §11.5): midpoint_on
  - the Gold Tabula owned (shelled bats killed with the Bell worn): gold_tabula >= 1
  - the second Accessory Slot owned: acc_slots >= 2
  - Noodollon (#7) beaten: noodollon_done == 1
  - Cave Lake reached: in_cave_lake
  - saved at the leg's end: saved_leg09
forbid: []
---
**Campaign leg 9** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 8's end save
`5bf2cf29293f` (`rd new leg09 --from save:5bf2cf29293f`): load **slot No.21** (`Limewater C. - Entrance`, Lv29, HP 226,
Brillante Lv7 worn, Livart Lv5, Ericcil Lv3; 2,199 G, 43 Emel; Galba Armor + Shield + Hand worn, Rainbow Fragment owned,
Bell of Silence owned; permanently poisoned by the Galba Armor — harmless). Route = `docs/game/walkthrough.md` §11.5–11
(read every `[RD …]` note in walkthrough.md, mechanics.md and bosses.md first: leg 8's Limewater map graph, chest table,
red-chest height rule, monument facing).

1. **§11.5:** Limewater 162 → N … platform room → Wild Fowl Meat → drop into the water → the **Midpoint** Silver Monument
   (define `midpoint_on`: its activation flag — diff the flag block across the touch). Save there once (the save menu is
   cheap coverage).
2. **§11.6:** back to the drop, the gap (dash jump — `mechanics.md` §1b), equip the **Bell of Silence** (an accessory swap:
   the Galba Hand off), kill the shelled bats (they're invulnerable without it: say whether that holds), platforms N →
   **Gold Tabula** (`gold_tabula`: item count, id from 0x57dc08's names). Grind the bats toward **Lv34+** and Emel — leg 8
   found nothing worth Exp near the entrance; these should be.
3. **§11.7:** the coloured platforms → the **Accessory Slot** (black enemies need the Rainbow Fragment: equip it — define
   `acc_slots`, the number of accessory slots). With two slots, wear the Bell + the Galba Hand.
4. **§11.8–9:** the waterfall's Wild Fowl Meat, the **Seed of Defense** (use it: a stat-seed use), the Blue Potions, the
   **Capla Water**.
5. **§11.10:** ⚔ **Noodollon** (#7, `docs/game/bosses.md`; optional miniboss — fight it: coverage). Plain actor or a GoBoss
   pool object? say which, its kind / HP; define `noodollon_done` (flag diff across the kill).
6. **§11.11:** on to **Cave Lake** (define `in_cave_lake`: the map record is one of Cave Lake's). Save at its first
   monument (§12.2's 💾, before Orjugan; **don't** take the Mirror Fragment / start Orjugan — that's leg 10, which needs
   Brillante Lv8): define `saved_leg09`.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): **Ericcil's Lightning** (C with a full gauge — leg 8
never had a full gauge; say what fills it), Brillante's charge (hold Z: confirm it fires — leg 8 couldn't), a Blue Potion
use, dash jumps, an up-thrust, a game over + continue if one happens naturally (don't force it).

Names: `rd ram define … --shared` for every name the steps use. Searches: `-j 1`; `--hold 40` for fights and for map
changes when the avoid tests HP; never `V` in a boss search's actions; add `map not in (…)` to an avoid when the score is in
one map's coordinates (leg 8: the search otherwise exits and comes back). **No call blocks past ~4 min** (`rd wait JOB` on
`PENDING`; never end your turn to wait; keep single searches ≲150 s). Split (`leg09b`, `rd new leg09b --from save:<digest>`)
at a save point past ~60k frames — long movies make replays slow.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, looks, guide corrections (`[RD leg09]` in `docs/game/`), tool gaps.
