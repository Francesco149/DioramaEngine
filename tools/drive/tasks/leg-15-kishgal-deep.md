---
name: leg-15-kishgal-deep
start: save:8a2c916e9743
steps:
  - the riches room's chest: the Accessory Slot / Emelas Shield owned (§15.5): emelas_shield >= 1
  - the Blue Tabula owned (Grana-Vallis, missed in leg 4): blue_tabula >= 1
  - Auguste given all 5 tabulas → the Winged God Emblem: winged_emblem >= 1
  - Kishgal's four crystals hit, the bridge up (§15.6–7): kishgal_bridge
  - the Wyvern Corridor monument touched + saved (§15.8): saved_leg15
forbid: []
---
**Campaign leg 15** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 14's end save
`8a2c916e9743` (`rd new leg15 --from save:8a2c916e9743`; **`rd load-slot leg15 31`** loads it safely from the title):
slot **No.31** (`Kishgal - Midpoint`; Lv43, HP 312, STR 258 / DEF 222, Brillante Lv9 worn, Livart Lv8, Ericcil Lv9;
36,367 G, 3,341 Emel; Honey 9, Herb 1, Blue Potion 1, Capla Water 3; the Daylight Stone, Red / Gold / Black / White
Tabulas held, the Blue one never picked up). Route = `docs/game/walkthrough.md` §15.5–8 + side-content #7 (read every
`[RD …]` note in walkthrough.md, mechanics.md, bosses.md and side-content.md first — legs 13–14's Kishgal maps 40–50,
the bomb farm loop, the Wing / Leav menus; leg 4's Grana-Vallis map list for the Blue Tabula, §6.7).

1. **§15.5:** from the Midpoint S, E up stairs, the N doorway → 80,000 Emel, an **Accessory Slot**, the **Emelas Shield**
   (equip it if DEF rises). Wing to Rimorge: swords to **Lv10** (or as far as the Emel goes; Livart to 9 first), and/or
   the Emelas Armor (100,000 Emel to Leav: say which the guide's numbers favour and what you chose). Stock heals.
2. **Blue Tabula (side-content #7):** Wing to Grana-Vallis; §6.7: the first drop-down → E (Rehdan Shield chest, taken), back up,
   E across, N past the holes → the NW exit, drop right → the **Blue Tabula** (leg 4 thought map 156). Then Rimorge's inn:
   **Auguste** reads them → give all 5 → the **Winged God Emblem** (blocks all ailments; "Tabula Amassa" — say whether
   anything is set with Steam hidden). Equip it in the new slot.
3. **§15.6–7:** back to the Kishgal Midpoint: the four crystals (the bridge pieces) by the guide's drops and climbs, the
   Blue Potions / 10,000 Emel on the way. Also try the two chests leg 14 couldn't reach if a route shows: 44's BOX1
   (15, y8, 17) on the y12 plateau (the Seed of Vitality?) and 46's BOX1 at y16 behind the stone block (a Blue Potion).
4. **§15.8:** all four → the bridge N → the **Wyvern Corridor** Silver Monument: save (`saved_leg15`, a new slot). **Stop
   there**: the point of no return; the Lv50 / Lv11-swords farm + side content and Galba-Roa are leg 16.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): a sword to Lv10, the Emelas gear, Ericcil's C magic
(its gauge fills only from its own hits), a game over + continue if it happens naturally.

Rooms: **`rd map leg15`** before each new room (from `__C`; allies `A`, hostiles `M`; same-map exits' landings `+`).
Side-view rooms (Kishgal 46) don't read well top-down: take a picture there. `rd walk` reports STALLED with its end point
(`--sidestep` tries both sides; not a pathfinder); chests are solid. `pad()` / `toward()` are camera-relative (`cam=0` =
the old form). `rd text R` = the text window (speaker, lines, dialog rows); `--watch` takes `text()` / `speaker()`.
Names: `rd ram define … --shared --note "…"`; check `rd ram list` first (items: `s32(0x579ac8+4*id)`, the name table at
0x57dc08 + 184·id). Searches: `-j 1`; `--hold 40` for fights and map changes when the avoid tests HP; **`--settle 20–40`**
for jumps, drops and edges (the fall itself in `--avoid`); `--apply-best` shortens the path (`--no-shorten`); a Z-goal
near several NPCs checks the speaker; if every branch hits `--avoid` the "one cell" message means the avoid, not your
actions. Keep each shell call to 2–3 searches; `rd look` goes through a queue and can take minutes — use it sparingly.
**No call blocks past ~2.5 min** (`RD_CALL_BUDGET` 150 s: `rd wait JOB` on `PENDING`; never end your turn to wait;
single searches ≲120 s). If `savestate pool exhausted` persists after `rd ck drop`, `rd stop` and continue (a replay).
Split (`leg15b`, `rd new leg15b --from save:<digest>`) at a save point past ~50k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, looks, guide corrections (`[RD leg15]` in `docs/game/`), tool gaps.
