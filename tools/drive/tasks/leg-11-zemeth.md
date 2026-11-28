---
name: leg-11-zemeth
start: save:eeab0e18c2f8
steps:
  - Terra's Seed of Power taken (Rimorge docks): seed_power2
  - the Gold Locket owned (Toksa, Rehdan: the Firewater traded): gold_locket >= 1
  - the Black Tabula owned (the Ruins' entrance, Ericcil's lightning dash): black_tabula >= 1
  - the Zemeth Sanctum scenes seen (Ruins Depths): zemeth_done
  - the Lucky Silver Coin owned (Carmine, Rimorge): lucky_coin >= 1
  - saved at the leg's end: saved_leg11
forbid: []
---
**Campaign leg 11** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 10's end save
`eeab0e18c2f8` (`rd new leg11 --from save:eeab0e18c2f8`): load **slot No.25** (`Port Rimorge - Plains`, Lv36, HP 266,
Brillante Lv8 worn, Livart Lv6, Ericcil Lv6; 6,697 G, 291 Emel; Galba Armor + Shield, Bell of Silence + Galba Hand;
6 Herbs, 7 Wild Fowl Meat; the Mirror Fragment (3) and the Pirates' Firewater held). Route = `docs/game/walkthrough.md`
§12.6–10 (read every `[RD …]` note in walkthrough.md, mechanics.md and bosses.md first — leg 10's Rimorge / Wing notes,
how to read the text window's speaker / line from RAM, the Wing's cursor).

1. **§12.6:** Rimorge docks SW → **Terra** → the **Seed of Power** (use it: `seed_power2` = the seed used / STR +; leg 7
   defined the first Seed's names — reuse the pattern). Grind Emel toward **Lv9 swords** (12,030 each, §12.3 — the shelled
   fliers N/W of the Limewater Midpoint; leg 9 grinds there) if it fits the leg; at least one sword at Lv9 is a goal, not a
   step. Stock heals; buy the **Silver Armlet** at 20,000 G if affordable (cancels the Galba Armor's poison).
2. **§12.7:** Rehdan: **Toksa** (house on the right, up a level) trades the Firewater → the **Gold Locket** (before the Romuns
   invade). Olha's room scene; give the last fragment → Capla Water; the mirror → the Zemeth Sanctum vision.
3. **§12.8:** Wing to the Ruins **entrance** (not Depths): the 4-pillar room NE, the chest; with the Rainbow Fragment worn a
   platform appears; climb to the floating pillar, switch to **Ericcil** (Lv6), stand at its right edge, rapid-tap the combo
   → the lightning dash carries you under the pillar (that's Ericcil's Lightning at last: say what fills its gauge and how
   it's cast). N room: open the chest → 3 enemies → open again → the **Black Tabula**.
4. **§12.9:** Wing to the Ruins Depths → N to the Zemeth Sanctum, climb → the scene sequence (`zemeth_done`: a flag diff
   across it). Back out, Wing to Rimorge.
5. **§12.10:** Carmine (the man in blue outside the inn) takes the Gold Locket → the **Lucky Silver Coin** (equip it if it
   helps). Rehdan: talk to the chief; Rimorge: Baslam's scene. **Stop before talking to Terra** (the Romun Fleet is leg 12):
   save (`saved_leg11`).

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): Ericcil's Lightning (above), a sword at Lv9 (gauge
regeneration at Lv9?), a stat-seed use, a game over + continue if one happens naturally, Toksa / Carmine trade dialogues.

Names: `rd ram define … --shared` for every name the steps use. Searches: `-j 1`; `--hold 40` for fights and map changes
when the avoid tests HP; `--min-score` with `--apply-best`; keep a time-rising score quantised (leg 10: `bgauge // 300`, a
raw rising score freezes the search at "1 cells"); add `map not in (…)` to an avoid when the score is in one map's
coordinates. **No call blocks past ~2.5 min** (`RD_CALL_BUDGET` 150 s: `rd wait JOB` on `PENDING`; never end your turn to
wait; single searches ≲120 s). Split (`leg11b`, `rd new leg11b --from save:<digest>`) at a save point past ~50k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, looks, guide corrections (`[RD leg11]` in `docs/game/`), tool gaps.
