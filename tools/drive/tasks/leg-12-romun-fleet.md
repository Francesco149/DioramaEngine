---
name: leg-12-romun-fleet
start: save:56eae79c215f
steps:
  - Terra talked to, the fleet reached (Rimorge): fleet_entered
  - the Admiral's Key owned (ship 1's prison, Ur): admiral_key >= 1
  - Lanaluna defeated (ship 2, behind the Admiral's Key door): lanaluna_dead
  - the Romun Key owned (the Admiral searched): romun_key >= 1
  - the Starlight Medal owned: starlight_medal >= 1
  - back in Rimorge after the fleet, the long scene seen: fleet_done
  - saved at the leg's end: saved_leg12
forbid: []
---
**Campaign leg 12** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 11's end save
`56eae79c215f` (`rd new leg12 --from save:56eae79c215f`): load **slot No.26** (the 95 Plains monument, Port Rimorge; Lv36,
Brillante Lv8, Livart / Ericcil Lv6, the Lucky Silver Coin in the 3rd slot; read the rest from state at the start and put
it in the report). Route = `docs/game/walkthrough.md` §12.10's last step (Terra) and §13 (read every `[RD …]` note in
walkthrough.md, mechanics.md, bosses.md and side-content.md first, above all leg 11's §12.6–10 notes: the Rimorge
layout, Terra on the docks (106), the text window's speaker / line from RAM, the Wing's cursor).

1. **§12.10 → §13:** talk to **Terra** (docks, map 106 area) → the Romun Fleet. Define `fleet_entered` (a map / flag diff
   across the transfer).
2. **§13.1, ship 1:** NE door, W past doors, downstairs, NE past the locked chest → the prison: kill the guard, talk to
   the prisoners → **Ur** gives the **Admiral's Key**. The AI allies follow you and die easily: healing yourself heals
   them [ABF] — say whether that holds in state.
3. **§13.2, ship 2:** deck → SE onto ship 2 → NE door → W, downstairs → the Silver Monument: **save** there (a spare slot
   from leg 11's No.26) and stock heals. NE metal door (Admiral's Key) → **⚔ #9 Lanaluna** (`bosses.md`: don't jump,
   stay close and slash; get behind it when it swells; hit it to reveal it when it's invisible; magic on a full gauge;
   the guide suggests Lv38 / Ericcil). A new boss: its actor kind, pool, HP address and phases go in the report
   (`rd map leg12 actors`); a game over + continue is fine if it happens.
4. **§13.3:** search the Admiral (Agares) → the **Romun Key**. Upstairs ×2 (Terra's spot) → the **Starlight Medal**. Back
   to the two-stair room, E, the 3rd room → 10,000 G.
5. **§13.4:** the next ship, inside, far W: upstairs → 10,000 G; downstairs → 10,000 G. Return to Rimorge → the long
   scene (`fleet_done`). Save (`saved_leg12`). **Stop there**: §14 (Emilio's Pikkards, the Wyvern Medaille) is leg 13.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): the AI allies (their deaths, healing them), Ericcil's
C magic (leg 11: its gauge fills only from its own hits; cast it once if the gauge gets there), a sword at Lv9 if the
Emel is there (12,030 each), a game over + continue if one happens naturally.

Rooms: **`rd map leg12`** before each new room (the walk map: heights relative to Adol's floor, walls, pits, exits with
their next map, chests, enemies / NPCs; `--radius 15` to zoom, `--png` for a picture to Read) — plan waypoints on it
instead of writing your own .YCO parser; the ships' decks and stairs are new layouts. Names: `rd ram define … --shared`
for every name the steps use. Searches: `-j 1`; `--hold 40` for fights and map changes when the avoid tests HP;
**`--settle 20–40` for jumps, ledges and fights near edges** (cells / scores / goals judged after the landing or
knockback; put the fall itself in `--avoid`, e.g. `py < LEVEL`, since a pit fall outlasts any short settle);
`--min-score` with `--apply-best`; keep a time-rising score quantised (a raw rising score freezes the search at "1
cells"); add `map not in (…)` to an avoid when the score is in one map's coordinates. **No call blocks past ~2.5 min**
(`RD_CALL_BUDGET` 150 s: `rd wait JOB` on `PENDING`; never end your turn to wait; single searches ≲120 s). Split
(`leg12b`, `rd new leg12b --from save:<digest>`) at a save point past ~50k frames (the ship 2 monument is the natural
one).

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, Lanaluna's actor (kind / pool / HP / phases), looks, guide corrections (`[RD leg12]` in
`docs/game/`), tool gaps (and how `rd map` / `--settle` held up).
