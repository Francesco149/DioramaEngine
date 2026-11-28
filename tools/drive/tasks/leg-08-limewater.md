---
name: leg-08-limewater
start: save:eae64ebb79b5
steps:
  - the Galba Armor owned (Limewater Cave): galba_armor >= 1
  - Piana-Pius (#6) beaten at the Canaan Plains bridge: piana_done == 1
  - the Bell of Silence owned: bell_silence >= 1
  - saved at the leg's end: saved_leg08
forbid: []
---
**Campaign leg 8** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 7's end save
`eae64ebb79b5` (`rd new leg08 --from save:eae64ebb79b5`): load **slot No.20** (`Rehdan Village`, Lv27, Brillante Lv7,
Livart Lv5, Ericcil Lv3; 1,220 G, 42 Emel; Galba Hand worn). Route = `docs/game/walkthrough.md` §11.1–4 (read every
`[RD …]` note in walkthrough.md, mechanics.md and bosses.md first — leg 7's notes on the Wing, the menus after a title
load, map routing).

1. **§11.1–2 Limewater Cave:** Wing to the Limewater monument (or Plains → W → N); equip the **Rainbow Fragment** in the
   dark (an accessory equip is coverage); the Wild Fowl Meat, the Herbs, the **Galba Armor** and the **Galba Shield** —
   equip both (armour / shield equips + the Galba Armor's self-poison are coverage: cure it once with an item).
2. **§11.3:** grind toward **Lv30+** and Emel for a sword at Lv8 if cheap (the slimes S of the shield room); Wing to Rimorge
   if you can afford Leav's upgrade (Lv8: gauge regeneration — coverage).
3. **§11.4:** Canaan Plains: N, at the bridge W → ⚔ **Piana-Pius** (boss #6, `docs/game/bosses.md`). Find its actor /
   HP in state (`rd map R actors`; bosses may be plain actors — leg 7's Gaposdhala was kind 70, not a GoBoss pool object:
   say which it is) and define `piana_done` (its defeat flag: diff the flag block across the kill, as leg 7 did). Then the
   chest N → the **Bell of Silence** (`bell_silence`: item count, id from 0x57dc08's names).
4. Save at a monument or the camp menu: define `saved_leg08`.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): **poison + a cure** (the Galba Armor poisons you),
**Ericcil's Lightning** (C with a full gauge) and Brillante's charge (hold Z), dash jumps as travel / dodge (`mechanics.md`
§1b), an up-thrust and a down-thrust on the boss, a sword switch mid-fight.

Names: `rd ram define … --shared` for every name the steps use. Searches: `-j 1` (leg 7: `-j 2` replays from boot and is
slower on long movies); `--hold 40` for fights and for map changes when the avoid tests HP; never `V` in a boss search's
actions. **No call blocks past ~4 min** (`rd wait JOB` on `PENDING`; never end your turn to wait). Split (`leg08b`) at a
save point past ~70k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, looks, guide corrections (`[RD leg08]` in `docs/game/`), tool gaps.
