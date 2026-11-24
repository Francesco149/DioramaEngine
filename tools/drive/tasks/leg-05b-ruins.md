---
name: leg-05b-ruins
start: end:leg-05a
steps:
  - grind to Lv22 or higher: level >= 22
  - Brillante tempered to Lv5 at Leav: brillante_lv >= 5
  - back at the Ruins Boss arena with the boss up: map == 80 and boss_on == 1
  - Ud-Meiyu beaten: udmeiyu_done
  - the Ericcil Sword owned: ericcil_lv >= 1
  - saved after Zemeth: saved_after_zemeth
forbid: []
---
**Campaign leg 5b** (rd plan R9; leg 5 split at the Ruins Depths monument). Start = leg 5a's end: load **slot No.16**
(`Ruins - Depths`, map 75, Lv19, STR 136 with Brillante Lv4 + Galba Hand, 12 G, 34 Emel). Route = `docs/game/walkthrough.md`
§8 steps 7–10 (its [RD leg05] notes are leg 5a's findings: read them first), `bosses.md` #4.

**Grind first:** Ud-Meiyu has DEF 175 (`udmeiyu` +0xE0): at STR 136 Adol deals ~0 (`0x46ce00`, formula in `bosses.md`).
Aim ≈ STR 160+: levels (Geidoirs, kind-32, DEF 99, 423 Exp at Lv19: 65 / 71 / 72, the 68 Fall 3 Mark respawn hill) and
Emel for Brillante Lv5–6 at Leav (Wing → Rimorge; Lv6 = 318 Emel). Use the Wing (Depths / Entrance targets) between the
grind and Leav. If kind-32 hits stay at 0 / a white one, read the hit chain in state (`ram mark/diff`, the damage call) and
report before grinding blind. Keep the movie lean; split (`leg-05c`) at a save point if this leg passes ~70k frames.

Then: Ud-Meiyu (map 80, `bosses.md` #4: leap / slam → energy wave — jump it; spin — run; up-thrust after the slam; the lava
burns ~4 a tick), Zemeth Sanctum's statue scene, the **Ericcil Sword** (right stand), Geis, save (a monument or the camp
menu). Exercise on the way when cheap (`docs/game/exercise-checklist.md`): **Accessory Slot** + **Bloody Nail** (equip
both: the 2nd accessory slot), **Capla Water**, a dash jump, poison + a cure, a sword switch to Ericcil and its magic once
(`C`, full gauge), a Brillante charge (hold Z). The Rainbow Fragment (§8.10) only if the leg is still short.

Names: reuse vars.json (`udmeiyu`, `boss_on`, `bosshp`, `brillante_lv`, `wsword`, `bgauge`, `wing_alma`, `warp_cur`, save
rows …); define `udmeiyu_done` (a flag diff around the kill — `ram mark` before, `diff` after), `ericcil_lv` (sword index
2: check `pequip` sword[2] like `brillante_lv`, item count 0x579ac8 + 4*2?), `saved_after_zemeth` (a save row with its
place, like `saved_depths`). Searches: never put `V` in a boss search's actions; `-j 2` at most (leg 5a: `-j 4` crashed the
host, `c0000005` in a system DLL); long searches in the background (shell calls are cut at ~175 s).

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels, looks,
guide corrections ([RD leg05] in `docs/game/`), tool gaps.
