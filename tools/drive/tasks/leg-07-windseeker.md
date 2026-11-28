---
name: leg-07-windseeker
start: save:a75315d6b2fd
steps:
  - Gaposdhala (#5) beaten in the NW Woods of Quatera: gaposdhala_done == 1
  - the Seed of Power from Olha at Windseeker Heights: seed_power_got >= 1
  - Adol at Lv27 or higher: level >= 27
  - a sword at Lv7: max(livart_lv, brillante_lv, ericcil_lv) >= 7
  - saved at the leg's end: saved_leg07
forbid: []
---
**Campaign leg 7** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 6's end save
`a75315d6b2fd` (`rd new leg07 --from save:a75315d6b2fd`): load **slot No.18** (`Rehdan`, Lv24, Brillante Lv6, Ericcil Lv3,
Livart Lv5; Rainbow Fragment, Grattheos Talisman, Runed Earring, Magic Talisman owned). Route = `docs/game/walkthrough.md`
§10 rest (read every `[RD leg06]` note there and in `mechanics.md` first: maps 22 → 25 → 26 → 27 "Grave Road 2").

1. **§10.2–3:** through 26 → 27 and on W / NW / N (⚠ red enemies) to the **NW room: ⚔ Gaposdhala** (miniboss #5,
   `docs/game/bosses.md`). Fight it out: a boss fight is the coverage this leg is for (a new boss class). Find its
   actor / HP in state (`rd map R actors`, `bosshp`-style name) and define `gaposdhala_done` (its defeat flag or the boss
   actor's death: say which).
2. **§10.3–4:** back one screen, exit NE → **Windseeker Heights**; Olha at the altar (talk twice) → **Seed of Power**
   (define `seed_power_got`: item count, id from 0x57dc08's names). **Use it** from the Inventory (a seed's use is coverage).
3. Grind toward **Lv27+** and enough Emel for one sword at **Lv7** (Brillante: 600 Emel) — then Wing to Rimorge, Leav's
   upgrade. More levels / a second Lv7 if cheap. Optional: the Moon Beach Capla Water (leg 6's searches failed W of
   x≈−22.5 even with the Grattheos Talisman owned — try equipping it if it is equippable; skip if not cheap).
4. Save at a monument or the camp menu: define `saved_leg07` (a save row with its place, like `saved_leg06`).

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): **dash jumps as travel and as a fight dodge** (owner's
tip, `mechanics.md` §1b: tap a direction, wait ~12–30 frames, Z+X → a boosted jump that way — put dash-jump macros in
search `--actions`), a **sword switch** and each sword's **magic** (C, full gauge: Maelstrom, Explosion, Lightning — at
least one not cast before), **Brillante's charge** (hold Z) and **Ericcil's rapid-tap lightning dash** if unlocked,
**poison** + a cure if an enemy inflicts it, an up-thrust and a down-thrust on a boss.

Names: `rd ram define … --shared` for every name the steps use. Searches: `-j 2` max; `--hold 40` for fights; never `V`
in a boss search's actions. **No call blocks past ~4 min** (DRIVER.md: `rd wait JOB` on `PENDING`). Split (`leg-07b`) at a
save point past ~70k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot, looks, guide corrections (`[RD leg07]` in `docs/game/`), tool gaps.
