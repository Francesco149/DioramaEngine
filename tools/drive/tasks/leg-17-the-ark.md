---
name: leg-17-the-ark
start: save:c76d2ea74c15
steps:
  - the Ark's Seed of Power taken (Ark Base): seed_power3
  - ⚔ #14 Galba-Roa defeated (both phases): galbaroa_dead
  - ⚔ #15 Ernst defeated: ernst_dead
  - ⚔ #16 the Ark of Napishtim defeated: ark_dead
  - the ending reached (the credits / the clear save prompt): game_clear
forbid: []
---
**Campaign leg 17 — the finale** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg
16's end save `c76d2ea74c15` (`rd new leg17 --from save:c76d2ea74c15`; `rd load-slot leg17 35` from the title): slot
**No.35** (`Ark of Napishtim - Base`, map 196; Lv50, HP 403, STR 287 / DEF 266; Livart / Brillante / Ericcil Lv10,
Brillante worn; Emelas Shield + Emelas Armor; Rainbow Fragment, Galba Hand, Lucky Silver Coin, Winged God Emblem, Emelas
Gloves; 4,555 G, 9,431 Emel; Honey 9, Herb 9, Blue Potion 6 (readied), Capla Water 3, Kamio 1, Limurian 1; the Mirror of
Zeme). No.34 (Wyvern Corridor, before the point of no return) is the fallback. Route = `docs/game/walkthrough.md` §16 and
`bosses.md` #14–16 (read every `[RD …]` note in walkthrough.md, mechanics.md and bosses.md first — leg 16's Ark Base
layout and the Exp / damage formulas; leg 12's from-behind rule and boss-search method; legs 14–15's Kishcarin notes).

1. **§16.1:** walk straight → the **Seed of Power** (right; use it: `seed_power3`, STR +). The monument (left): save in a
   new slot. N → **⚔ #14 Galba-Roa** (2 phases). New boss: its object class / pool / HP address / phases in the report.
2. **§16.2:** the lift → Capla Water (right), the monument (left): save → **⚔ #15 Ernst**.
3. **§16.3:** save at the last monument; up the stairs → **⚔ #16 the Ark of Napishtim** (the central shaft) → the ending
   (achievement "The Ark Lost" — say whether anything is set with Steam hidden). Let the credits run (`game_clear`: the
   state that marks the clear — the credits' scene / the clear-time save / the save-after-clear prompt) and **save after
   the clear** if the game offers it (side-content.md §6–7: what unlocks — record what the title offers afterwards).

The bosses come close together and heals don't refill between them: stock is Herb 9 / Blue Potion 6 / Capla Water 3 /
Honey 9. A game over + continue is fine (Retry reloads the last save); if a fight is hopeless at Lv50, say so with
the numbers (damage dealt / taken per hit, the boss's DEF) before grinding — the Exp halves per level above an enemy
(leg 16), so the Ark's own enemies are the only farm left.

Rooms: **`rd map leg17`** before each new room (from `__C`; allies `A`, hostiles `M`; in mid-air it draws the floor under
Adol's feet). Side-view rooms: take a picture. `rd walk` reports STALLED (`--sidestep`). `rd text R` for the talk window.
Names: `rd ram define … --shared --note "…"`; check `rd ram list` first (`boss_on`, the leg-12 `lana*` pattern for a boss
object's HP, items `s32(0x579ac8+4*id)`). Boss fights by scored searches (leg 12: about 100 boss HP per 110 s call; keep
each call to 2–3 searches; `--hold 40`; avoid = HP below a floor; the score quantised). **No call blocks past ~2.5 min**
(`RD_CALL_BUDGET` 150 s: `rd wait JOB` on `PENDING`; never end your turn to wait; single searches ≲120 s). Saves: there is
no `rd save-slot` yet — on the save list, check the cursor row before Z (leg 16 nearly overwrote No.25). Split (`leg17b`,
`rd new leg17b --from save:<digest>`) at a save point past ~50k frames (each boss's monument is a natural one).

Report: runs, frames, steps' frames, named state (address, meaning, validation), each boss's object (class / pool / HP /
phases / what hurt it), end stats / items / save slot(s) and end-save digest, what the clear unlocked, looks, guide
corrections (`[RD leg17]` in `docs/game/`), tool gaps.
