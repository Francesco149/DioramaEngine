---
name: leg-10-orjugan
start: save:551c4eff2841
steps:
  - Brillante at Lv8 (Leav, Rimorge): brillante_lv >= 8
  - Orjugan (#8) beaten: orjugan_done == 1
  - aboard the pirate ship (Sunrise Inlet): on_ship
  - the Pirates' Firewater owned: firewater >= 1
  - back in Port Rimorge: in_rimorge
  - saved at the leg's end: saved_leg10
forbid: []
---
**Campaign leg 10** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 9's end save
`551c4eff2841` (`rd new leg10 --from save:551c4eff2841`): load **slot No.24** (`Limewater C. - Lake`, Lv35, HP 260,
Brillante Lv7 worn, Livart Lv5, Ericcil Lv3; 19,247 G, 2,413 Emel; Galba Armor + Shield, Bell of Silence + Galba Hand in
the two accessory slots; permanently poisoned by the Galba Armor — harmless). Route = `docs/game/walkthrough.md` §11.3
(the upgrade) and §12.1–5 (read every `[RD …]` note in walkthrough.md, mechanics.md and bosses.md first: legs 8–9's
Limewater / Cave Lake map graph, the Midpoint, the monument facing, the Wing's Yes/No box).

1. **Brillante Lv8** (its magic is Orjugan's win condition, §12.1): grind Emel (the shelled fliers N/W of the Midpoint — the
   Bell worn; leg 9's grind went Lv29 → 34 there) to Leav's Lv8 price; Wing to Rimorge, upgrade at Leav (define
   `brillante_lv`: the sword's level byte — leg 3 / 5's upgrade notes). Buy heals with the gold (Herbs / Honey: leg 9 ended
   with 0 Herbs). Upgrade others if cheap; buy the **Silver Armlet** if sold (cancels the Galba Armor's poison, §11.3).
2. **§12.1–2:** Wing back to the Limewater / Lake monument, the right-side chest (Blue Potion: stand on the rock, dash jump
   to the pillar — `mechanics.md` §1b), N → the monument, N: the **Mirror Fragment (3)** → ⚔ **Orjugan** (#8, `bosses.md`):
   plain actor or GoBoss pool object? kind / HP; define `orjugan_done` (flag diff across the kill, as legs 8–9 did).
3. **§12.4–5:** climb out N via a boss arm, examine the wall, try to leave → the pirate ship (**Sunrise Inlet**; define
   `on_ship`: its map records). Room E, downstairs, E door → **Pirates' Firewater** (`firewater`: item count, id from
   0x57dc08's names). Off the ship: Captain Ladoc → ride to Rimorge (`in_rimorge`: Rimorge's map records).
4. Save in Rimorge (the inn / a monument): define `saved_leg10`. Stop there (§12.6+ — Terra's Seed, Rehdan, the Ruins'
   Black Tabula — is leg 11).

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): **Brillante Lv8's magic** (that's the fight's point:
say how it's cast and what it does to Orjugan), **Ericcil's Lightning** (C with a full gauge: legs 8–9 never filled it —
Ericcil hits fill it; try it on weak enemies), a game over + continue if one happens naturally, the shop's buy / sell.

Names: `rd ram define … --shared` for every name the steps use. Searches: `-j 1`; `--hold 40` for fights and map changes
when the avoid tests HP; never `V` in a boss search's actions; add `map not in (…)` to an avoid when the score is in one
map's coordinates; `--min-score` with `--apply-best` so a poor partial path isn't applied. **No call blocks past ~2.5 min**
(`RD_CALL_BUDGET` is 150 s now: `rd wait JOB` on `PENDING`; never end your turn to wait; keep single searches ≲120 s).
Split (`leg10b`, `rd new leg10b --from save:<digest>`) at a save point past ~50k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, looks, guide corrections (`[RD leg10]` in `docs/game/`), tool gaps.
