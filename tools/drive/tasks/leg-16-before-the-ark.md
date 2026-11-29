---
name: leg-16-before-the-ark
start: save:60c7bc754e9e
steps:
  - Lv ≥ 50 (§15.8's farm): lv >= 50
  - the Emelas Armor owned (100,000 Emel to Leav, side-content #8): emelas_armor >= 1
  - Olha told "ready" at the Wyvern Corridor → the Mirror of Zeme (§15.9): mirror_zeme
  - saved past the point of no return's question, before the Ark: saved_leg16
forbid: []
---
**Campaign leg 16** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg 15's end save
`60c7bc754e9e` (`rd new leg16 --from save:60c7bc754e9e`; `rd load-slot leg16 32` from the title): slot **No.32**
(`Kishgal - Wyv. Corridor`, map 56; Lv43, HP 312, STR 260 / DEF 232; Livart / Brillante / Ericcil all Lv10, Brillante
worn; 7,920 G, 57,431 Emel; Emelas Shield + Galba Armor; Rainbow Fragment, Galba Hand, Lucky Silver Coin, Winged God
Emblem, one empty slot (the Daylight Stone was used up reviving Adol); Honey 9, Herb 6, Blue Potion 5, Capla Water 3).
Route = `docs/game/walkthrough.md` §15.8–9 + `side-content.md` (read every `[RD …]` note in walkthrough.md, mechanics.md,
bosses.md and side-content.md first — legs 13–15's Kishgal / bomb farm / Wing / Leav / Kevin notes).

⚠ **§15.8 is the point of no return.** Before step 3 everything optional that is cheap goes in; after step 3 the game may
never come back to the islands — read the guide on what is lost and say what you left undone.

1. **The farm (§15.2's bombs, or better if the guide's notes say so):** to **Lv50**; Emel to **100,000** for the
   **Emelas Armor** (Leav, Rimorge — with every shield / armour owned: "For the Hoard"; say whether that holds with what
   Adol owns), and swords past Lv10 if the game sells Lv11 (the guide says Lv11: confirm the cap and its cost in state).
   Split at a save point when the farm passes ~50k frames.
2. **Side content, cheap only:** Seeds of Vitality (Kevin, Rehdan, 20,000 G each: as many as the gold allows after the
   heals), fill the empty accessory slot with the best option (guide), stock heals (Croix: Herbs / Blue Potions / Capla
   Water — the final bosses are three fights in a row, §16). Skip anything that needs a long detour; list what was skipped.
3. **§15.9:** back to the Wyvern Corridor monument (map 56), save in a **spare** slot first (the guide: consider a spare
   slot), then N: tell **Olha** you're ready → the **Mirror of Zeme** (`mirror_zeme`: a flag / item diff). Save again if
   the game offers a monument before the Ark (`saved_leg16`). **Stop there**: §16 (Galba-Roa, Ernst, the Ark) is leg 17.

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): Ericcil's C magic (its gauge fills only from its
own hits — at Lv10 every sword magic is maxed: cast each once on the farm if the gauges fill), a seed use, a shop sale.

Rooms: **`rd map leg16`** before each new room (from `__C`; allies `A`, hostiles `M`; same-map exits' landings `+`; in
mid-air it draws the floor under Adol's feet — ledges at his height may not show). Side-view rooms: take a picture.
`rd walk` reports STALLED (`--sidestep`); it can stop past a ledge edge: check the end position. `rd text R` for the
talk window (full-screen pages are not readable there). Names: `rd ram define … --shared --note "…"`; check `rd ram list`
first (`lv`, `emelas_armor`, items `s32(0x579ac8+4*id)`). Searches: `-j 1`; `--hold 40` for fights and map changes when
the avoid tests HP; **`--settle 20–40`** for jumps, drops and edges (the fall in `--avoid`); a hand-typed jump (`LX*16
L*30`, the dash jump `R*2 .*3 ZX*2`) often beats a search across one gap; `--apply-best` shortens the path. Keep each
shell call to 2–3 searches; `rd look` queues behind other jobs (minutes): use it sparingly. **No call blocks past ~2.5
min** (`RD_CALL_BUDGET` 150 s: `rd wait JOB` on `PENDING`; never end your turn to wait; single searches ≲120 s). Split
(`leg16b`, `rd new leg16b --from save:<digest>`) at a save point past ~50k frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot(s) and end-save digest, what the point of no return closed off, looks, guide corrections (`[RD leg16]` in
`docs/game/`), tool gaps.
