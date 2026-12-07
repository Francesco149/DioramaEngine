---
name: boss-rush
start: end:boss-1
ini: game.GameClearFlag=1
steps:
  - the title's Time Attack list is up: map == 1 and tscreen == 2 and clearflag >= 1
  - Boss Rush (row 0) started: ta_on == 1 and ta_row == 0 and boss_on == 1
  - past the first stage (the rush's advance 0x4a0a20 ran): ta_stage >= 2
  - the rush finished, back on the title's list with its record: map == 1 and tscreen == 2
forbid: []
---
**Probe: the Time Attack's Boss Rush** (post-game content; never run by the corpus). CRAFTED START as `time-attack.md`:
boss-1's end profile + ini `GameClearFlag=1` (`rd new R --from end:boss-1 --ini game.GameClearFlag=1`) — the title then
offers `Time Attack`. Read `tools/drive/tasks/time-attack.md` and `docs/game/side-content.md` §6 first ([RD ta1] [RD ta2]
[RD ta-go]: the list's rows, the names `ta_*`, `boss_on`, Retry restarts the fight).

Title → `Time Attack` → difficulty **Normal** → **Standard** → list row 0 **`Boss Rush`**. Retail chains the 17 stages
(`0x4a0a20` / `0x4a0980`) with a fixed Adol loadout per boss; the record of a finished rush is `0x49efa0`. Beat as many
stages as you can, in order: Demi-Galba, Geis, Zonplas, Ud-Meiyu, Gaposdhala, Piana-Pius, Noodollon, Orjugan, Lanaluna,
Gaposasura, Kishcarin, Deadollon, Piana-Pullus, Galba-Roa, Ernst, Napishtim (the Ark), Majunun. Boss tactics:
`docs/game/bosses.md` (every `[RD …]` note: the corpus legs beat each of them once, except Majunun). A game over inside the
rush: note what Retry does here (restart the stage? the rush?) — that is part of the finding; Retry and continue.

Name every new state you use (`rd ram R define … --shared --note`): the stage index / the boss of the current stage, the
rush's running clock, the record file write. `rd look` at: the list with the cursor on Boss Rush, the first stage, a stage
change, the end (the ranking). If the rush cannot be finished (a stage out of reach — Majunun was not beatable at Lv50 in
leg 18), stop after the furthest stage you can clear, then let a game over → `Return to Title` end the run on the list,
and report where it stopped and why.

Split: one trace may run long; if it passes ~120k frames, report and ask (a rush can't be resumed from a save).

Report: run name, frames, each stage's start / kill frame, Retry behaviour, the named state (address, meaning, validation),
the end (record written? `record.ta` / `record.ta2` change), the loadout per stage as seen in state, tool gaps.
