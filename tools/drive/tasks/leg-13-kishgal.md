---
name: leg-13-kishgal
start: save:cec2c5012684
steps:
  - the Wyvern Medaille owned (Rehdan, the room where the chief lay): wyvern_medaille >= 1
  - Windseeker Heights' altar touched, Kishgal reached: kishgal_entered
  - the Daylight Stone owned (the last Pikkard returned): daylight_stone >= 1
  - saved at the leg's end (Kishgal's first monument): saved_leg13
forbid: []
---
**Campaign leg 13** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 12's end save
`cec2c5012684` (`rd new leg13 --from save:cec2c5012684`): load **slot No.29** (`Port Rimorge - Plains`, Lv39, HP 283,
STR 237 / DEF 209, Brillante Lv8 worn, Livart / Ericcil Lv6; 40,387 G, 1,211 Emel; Galba Armor + Shield, the Rainbow
Fragment + Galba Hand + Lucky Silver Coin; Herb ×5, Blue Potion 1, Capla Water 2; the Romun Key, the Starlight Medal).
Route = `docs/game/walkthrough.md` §14 and `side-content.md` §1 (the Pikkards). Read every `[RD …]` note in
walkthrough.md, mechanics.md, bosses.md and side-content.md first (leg 12's: the fleet's aftermath, the item-grid
cursor, `V` heals; leg 11's Rehdan / Toksa layout; leg 7's Windseeker Heights).

1. **§14.1:** Rimorge: Leav (special armour, 100,000 Emel — note only). **Emilio** (town centre) asks for 4 Pikkards
   (`side-content.md` §1: where each one is; define a name per Pikkard returned). Kevin now sells the **Seed of Vitality**
   (20,000 G): buy and use one if the gold holds (40k G now; heals first).
2. **§14.2:** Rehdan: the room where the chief lay → Ord / Olha / Ur → the **Wyvern Medaille** (`wyvern_medaille`). NW
   through Quatera → Windseeker Heights (the 4th Pikkard is there).
3. **§14.3:** touch the altar (Medaille) → stairs → the **Ruined City of Kishgal** (`kishgal_entered`): touch its
   monument first (`saved_leg13` = a save there, a new slot); return the last Pikkard → the **Daylight Stone**
   (`daylight_stone`). If the last Pikkard is turned in at Emilio, not in Kishgal, do the step order the game allows and
   write the correction. **Stop at Kishgal's first monument** (§15, Kishcarin, is leg 14).

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): a stat seed bought + used (Vitality = MaxHP?), Swords
to Lv9 if the Emel comes (4,010 each now), Ericcil's C magic (its gauge fills only from its own hits), a shop sale.

Rooms: **`rd map leg13`** before each new room (the walk map; known bugs from leg 12: it may draw the wrong layout in
rooms that share a model — check the room name it prints; allies show as `M`, hostile soldiers as `N`; intra-map exits
don't show their landing) — plan waypoints on it instead of writing your own .YCO parser. Names: `rd ram define …
--shared` for every name the steps use. Searches: `-j 1`; `--hold 40` for fights and map changes when the avoid tests HP;
**`--settle 20–40` for jumps, ledges and fights near edges** (put the fall itself in `--avoid`, e.g. `py < LEVEL`);
`--min-score` with `--apply-best`; keep a time-rising score quantised; add `map not in (…)` to an avoid when the score
is in one map's coordinates. `rd tap --until "wscr == 0"` can run away in maps with an ambient script (leg 12): give
it a frame cap. **No call blocks past ~2.5 min** (`RD_CALL_BUDGET` 150 s: `rd wait JOB` on `PENDING`; never end your turn
to wait; single searches ≲120 s). Split (`leg13b`, `rd new leg13b --from save:<digest>`) at a save point past ~50k
frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, each Pikkard's place, looks, guide corrections (`[RD leg13]` in `docs/game/`), tool gaps.
