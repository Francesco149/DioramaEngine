---
name: leg-19-majunun
start: end:leg-18   # + --save-patch ys6_35.nacci:level=60 / exp=530850 / sword1..3=11 (No.36 Lv60, the time attack loadout)
steps:
  - Majunun killed in the story: map == 66 and manju_beaten == 1 and boss_on == 0 and difficulty == 0
  - saved at the end of the leg (No.37 Lv60 Majunun beaten): saved_leg19
forbid: []
---
**[RD leg19] The Moon Beach step was dropped: unreachable in the story.** `BIKINI.XSO` runs on Moon Beach's load only with
var 0x95 != 0, written only by `MANJU_WARPCOMMON.XSO`, which only `WARP0..3.XSO` / `MANJU_WARP0..3.XSO` start; nothing starts
`MANJU_WARPn` (no script, no .SCT entry, no exe string), and `WARPn` is started only by funcid 277 `scr_warp` (FUN_0042e4f0) —
called only by `TIMEATTACK.XSO` (pc 282), and it returns unless the TA stage byte 0x578c12 == 0 (**Boss Rush**) and the player's
hit count 0x579d10 >= 20. So Olha's beach reward belongs to a Boss Rush finish (Majunun last), not the story kill (leg19p:
CONGRATULATIONS popup, then nothing; 600 idle frames in 66, no warp glow).

**OWNER DECISION 2026-12-07 (option b): a CRAFTED START, not a grind** — leg 18's end save No.36 patched to the time
attack's loadout: `rd new leg19 --from end:leg-18 --save-patch ys6_35.nacci:level=60 --save-patch ys6_35.nacci:exp=530850
--save-patch ys6_35.nacci:sword1=11 --save-patch ys6_35.nacci:sword2=11 --save-patch ys6_35.nacci:sword3=11` (tools/formats/
nacci.py; Lv60 = Exp 530850 on gameinfo's curve), then load No.36. Wear the Emelas Glove / Guards / Crown + the Lucky Silver
Coin (the TA's set), heal at the monument, carry Capla Waters, go to Majunun. The grind text below is superseded.

**Campaign leg 19 — Majunun in the story, and its reward** (rd plan R9; side content). Start = leg 18's end (`rd new leg19
--from end:leg-18`; its saved slot No.36 `Ruins - Entrance`, Lv50; read leg-18's task + every `[RD leg18]` /
`[RD majunun-ta]` note in docs/game/bosses.md and side-content.md).

Why: Majunun's story kill runs content nothing else reaches — `S_2009.XSO` → `MANJU_WARPCOMMON.XSO` → **Moon Beach
(map 32) `BIKINI.XSO`**: Olha's reward scene (graded by the difficulty, var 0x59), Olha as actor state 73 (0x44e520),
funcid 278 (0x42e600, an ini write). Disassemble them: `python3 tools/formats/xso.py --dis 'MAP\S_20\S_2009\S_2009.XSO'`
(also MANJU_WARPCOMMON.XSO, CHECKKILLMANJU.XSO, `MAP\S_05\S_0550\BIKINI.XSO`).

The numbers: leg 18 at Lv50 (STR ~285) did 0 damage except criticals; the time attack's loadout (Lv60, all swords Lv11, STR
320–325, Emelas Glove / Guards / Crown, Lucky Silver Coin) did 40–41 a hit and won (majunun-ta: 7610 HP, its hits 106).
So: **grind to ~Lv58–60 and raise the swords toward Lv11 at Leav** (Emel: Kishgal's bomb enemies + Emel Mallet + Starlight
Medal, side-content.md §5; Leav's prices `mechanics.md`), wear the Emelas set + Lucky Silver Coin, carry Capla Waters, then
Majunun (Ruins 4-pillar room, map 66). Let the scene after the kill play out fully (warp, Moon Beach, Olha's lines), then
save at a monument in a NEW slot. Split the leg at a save past ~50k frames (`leg19b`). Report numbers if the grind would
take more than ~3 legs; don't grind blindly.

Report: runs, frames, the grind (where, Exp / Emel rates), levels / sword levels / STR at the fight, the kill frame, what
the scene showed (texts, map ids), end save slot + digest, named state, tool gaps.
