---
name: leg-18-optional-bosses
start: save:c76d2ea74c15
steps:
  - ⚔ #11 Gaposasura defeated → the Emelas Crown: emelas_crown >= 1
  - ⚔ #13 Deadollon defeated → the Emelas Guard: emelas_guard >= 1
  - ⚔ Majunun attempted (fought; defeated if the numbers allow): majunun_seen
  - saved at the leg's end (a new slot, before the point of no return): saved_leg18
forbid: []
---
**Campaign leg 18 — the optional bosses** (rd plan R9; owner policy: agents play the game, maximum coverage). This leg
branches off the main line **before** the point of no return: start = leg 16's end save `c76d2ea74c15`
(`rd new leg18 --from save:c76d2ea74c15`) but load **slot No.34** (`Kishgal - Wyv. Corridor`, Lv50, before Olha's
question; **`rd load-slot leg18 34`** from the title). Gear / items as in leg 16's report (Lv50, all swords Lv10,
Emelas Shield + Armor, Emelas Gloves; read the rest from state). Route = `docs/game/bosses.md` #11 / #13 / ★ and
`side-content.md` §2 (read every `[RD …]` note first — leg 7's Gaposdhala island in Quatera, leg 9's Noodollon at
Limewater, leg 10's Ruins notes, leg 11's Rainbow-Fragment platform / Ericcil lightning dash, leg 16's Exp formula:
these bosses are Lv48 / Lv57–60, so they also give real Exp at Lv50).

1. **⚔ #11 Gaposasura** (NW Woods of Quatera, Gaposdhala's room: Wing to Quatera; the leg-7 route): as Gaposdhala,
   stronger (Explosion finished Gaposdhala in leg 7). → the **Emelas Crown** (Max HP +50%: equip it; `emelas_crown`).
2. **⚔ #13 Deadollon** (Limewater Midpoint → N, E, N, NE, N, W, S; don't drop the ledge): as Noodollon. → the **Emelas
   Guard** (DEF +5, regen standing still; `emelas_guard`). Leg 16 noted the room's box_01 holds it.
3. **⚔ Majunun** (the Ruins of Lost Time: drop between the 4 pillars, dash jump N or the Rainbow Fragment platform; a
   death Retries in the room): the guide wants Lv57–60, all swords Lv11 (100,000 Emel each) and max STR. Fight it at
   least once with what Adol has (`majunun_seen`: its boss object live); report its object (class / pool / HP / phases)
   and the damage numbers; beat it if the numbers allow within the leg (a farm on these bosses' Exp is in scope; say how
   far the level gets), otherwise stop with the numbers. On the way, the Ruins chests the guide lists (side-content:
   the Bloody Nail behind a blind dash jump, the Accessory Slot 2 jumps N) when cheap.
4. Save in a **new** slot (not No.34 / No.35: `saved_leg18`). This leg does not go past Olha.

Exercise on the way when cheap: Ericcil's C magic (Lightning was cast in leg 17: its gauge), the Emelas set ("For the
Hoard" needs the Kite Shield / Ring Mail / Breast Plate from Rose's, 11,470 G — buy them if the gold allows and say
whether the achievement's state shows anything with Steam hidden).

Rooms: **`rd map leg18`** before each new room (from `__C`; allies `A`, hostiles `M`; in mid-air it draws the floor under
Adol's feet). `rd walk` reports STALLED (`--sidestep`). `rd text R` for the talk window. Names: `rd ram define …
--shared --note "…"`; check `rd ram list` first (the boss-object pattern `lana*` / `galba*`, items
`s32(0x579ac8+4*id)`). Boss fights by scored searches (`--hold 40`, an HP-floor avoid, a quantised score; 2–3 searches
per shell call; `--time-limit` does not include the path-shortening pass, up to 30 s more). `rd tap --until` stops at
`--n` taps (default 40) — pass `--n`. **No call blocks past ~2.5 min** (`RD_CALL_BUDGET` 150 s: `rd wait JOB` on
`PENDING`; never end your turn to wait; single searches ≲120 s). Saves: check the cursor row before Z on the save list.
Split (`leg18b`, `rd new leg18b --from save:<digest>`) at a save point past ~50k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), each boss's object (class / pool / HP /
phases / what hurt it), end stats / items / save slot and end-save digest, looks, guide corrections (`[RD leg18]` in
`docs/game/`), tool gaps.
