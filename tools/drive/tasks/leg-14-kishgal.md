---
name: leg-14-kishgal
start: save:94a059cb5693
steps:
  - the first Kishcarin defeated (SE door from the entrance monument): kishcarin1_dead
  - Lv ≥ 43 (the bomb-enemy farm, §15.2): lv >= 43
  - the White Tabula owned (§15.3): white_tabula >= 1
  - the second Kishcarin defeated (§15.4): kishcarin2_dead
  - Kishgal's Midpoint monument touched + saved: saved_leg14
forbid: []
---
**Campaign leg 14** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 13's end save
`94a059cb5693` (`rd new leg14 --from save:94a059cb5693`): load **slot No.30** (page 4 row 6, `Kishgal - Entrance`; Lv39,
HP 288, STR 237 / DEF 209, Brillante Lv8 worn, Livart / Ericcil Lv6; 20,469 G, 1,241 Emel; Galba Armor + Shield, the
Rainbow Fragment + Galba Hand + Lucky Silver Coin, the Daylight Stone held; Herb ×5, Blue Potion 1, Capla Water 2).
Route = `docs/game/walkthrough.md` §15.1–4 (read every `[RD …]` note in walkthrough.md, mechanics.md, bosses.md and
side-content.md first — leg 13's title-Load warning and its Kishgal monument / Wing notes, leg 12's from-behind damage
rule and how leg 12 fought a boss with scored searches).

1. **§15.1:** the monument, S; fire-beam enemies (down-thrust); SE past the razor enemies, the door → **⚔ #10 Kishcarin**
   (`bosses.md`: stays close, jump as it hits the floor, down-thrust spam; the guide's level is 43 — we are 39: if the
   fight stalls, farm first (step 2) and come back). New boss: its actor class / pool / HP address / phases in the
   report (`rd map leg14 actors`); a game over + continue is fine.
2. **§15.2:** N door (blades + a healer), W stairs, down to the open wall → drop. The **bomb enemies** (re-enter the NE door
   to respawn them) = the EXP / Emel farm: to **Lv43** at least (the guide says Lv47 / 42,700 Emel — as far as fits);
   upgrade swords to **Lv9** (4,010 Emel each — Brillante first) when the Emel is there (Leav in Rimorge: Wing out and
   back, or note where an upgrade can be done).
3. **§15.3:** the NE door room: run, drop repeatedly → Blue Potion (right); the bottom, exit S → the **White Tabula**
   (all 5 → an achievement: say whether the game sets anything for it with Steam hidden).
4. **§15.4:** back up past the bombs; E, climb the fallen wall, E up stairs → Seed of Vitality (NW: use it). E down past 2
   fire circlers, W into a doorway → **⚔ the 2nd Kishcarin** (down-thrust). N opening: the crystal, stand mid-platform,
   **Yes** → the lift down. W → Capla Water. The **Midpoint** Silver Monument: save (`saved_leg14`, a new slot). **Stop
   there** (§15.5's riches room / the Emelas gear is leg 15).

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): a sword to Lv9 (a gauge or damage change in state?),
Ericcil's C magic (its gauge fills only from its own hits), a seed use, a game over + continue if it happens naturally.

Rooms: **`rd map leg14`** before each new room (drawn from `__C`, the set actors walk on; allies `A`, hostiles `M`;
same-map exits show their landing as `+`) — plan waypoints on it instead of writing your own .YCO parser. `rd walk`
follows the camera yaw (`--no-cam` = the old behaviour) but stalls on small obstacles without saying so: check the end
position. Steering expressions (`pad()` / `toward()`) are NOT camera-relative yet (leg 13: backwards in map 35). Names:
`rd ram define … --shared --note "…"` for every name the steps use (`lv` may already exist: `rd ram list`). Searches:
`-j 1`; `--hold 40` for fights and map changes when the avoid tests HP; **`--settle 20–40` for jumps, ledges, drops and
fights near edges** (put the fall itself in `--avoid`); `--min-score` with `--apply-best`; keep a time-rising score
quantised; a Z-goal search near several NPCs must check the speaker or the distance. `rd tap --until` stops at 3000
frames by default (`--max N`). Keep each shell call to 2–3 searches. **No call blocks past ~2.5 min** (`RD_CALL_BUDGET`
150 s: `rd wait JOB` on `PENDING`; never end your turn to wait; single searches ≲120 s). The title's Load list has no state
marker: take a picture before pressing Z there. Split (`leg14b`, `rd new leg14b --from save:<digest>`) at a save point
past ~50k frames (the farm will be long: split after it).

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, Kishcarin's actor (class / pool / HP / phases), looks, guide corrections (`[RD leg14]` in
`docs/game/`), tool gaps.
