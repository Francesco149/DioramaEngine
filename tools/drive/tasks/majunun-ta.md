---
name: majunun-ta
start: end:boss-1
ini: game.GameClearFlag=1
steps:
  - the Time Attack list is up on Majunun's row: map == 1 and tscreen == 2 and clearflag >= 1 and ta_cursor == 17
  - Majunun's stage started: map == 66 and tscreen == 6 and ta_stage == 17 and boss_on == 1 and majunun_hp == 7610
  - Majunun killed: map == 66 and manju_beaten == 1 and boss_on == 0
  - back on the list, the record written: map == 1 and tscreen == 2 and ta_record_majunun_n1 > 0
forbid:
  - game over: hp < 1
---
**Probe: Majunun killed** (never done: leg 18 lost to it at Lv50). Its kill runs scripts nothing else runs:
`MAP\S_20\S_2009\TIMEATTACK.XSO` (funcids 275 actor popup, 277 the warp `warp<k>` with a time and ≥ 20 hits, 0x42e4f0),
`CHECKKILLMANJU.XSO` (achievement event 7, 0x4c0390), and — in the story — `MANJU_WARPCOMMON.XSO` → **Moon Beach
`s_05\s_0550\` `BIKINI.XSO`**: Olha's reward scene graded by var 0x59 (0/1/2), Olha as actor state 73 (0x44e520), funcid
278 (0x42e600, an ini write). Disassemble them first: `python3 tools/formats/xso.py --dis 'MAP\S_20\S_2009\TIMEATTACK.XSO'`.

CRAFTED START as `time-attack.md` (`rd new R --from end:boss-1 --ini game.GameClearFlag=1`): title → `Time Attack` →
Normal → Standard → the list's **`Majunun`** row (the last before `Cancel`; side-content.md §6 [RD ta2]). The time attack
gives Adol a fixed strong loadout (TIMEATTACK.XSO sets sword levels / flags). Tactics: `docs/game/bosses.md` (Majunun +
[RD leg18]: only criticals hurt at STR ~285 — see what the TA loadout does). Game over → Retry restarts the fight.
Then let what follows the kill play out fully (popup, warp, any beach scene, the list) and report which of the scripts
above ran (watch the map id and `rd text`).

If Normal proves impossible, say why with numbers (damage per hit, Majunun HP) — don't grind for hours.
Report: run name, frames, kill frame, what followed (map ids, texts), named state, tool gaps.
