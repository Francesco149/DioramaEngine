---
name: ta-catastrophe
start: end:boss-1
ini: game.GameClearFlag=1
steps:
  - the Time Attack list in Catastrophe: map == 1 and tscreen == 2 and cata == 1
  - a Catastrophe time-attack fight started: tscreen == 6 and map == 39 and ta_row == 1 and cata == 1 and bosshp > 0 and hp > 0
  - Demi-Galba killed: tscreen == 6 and map == 39 and bosshp < 1 and hp > 0
  - back on the list, the Catastrophe record kept (recordc.ta written): map == 1 and tscreen == 2 and ta_record_c1 > 0 and ta_record_n1 == 0
forbid: []
---
**Probe: a Catastrophe time attack's record** — Catastrophe's record file `recordc.ta` save (0x441e10) never ran.
As `time-attack.md` (same crafted start: `rd new R --from end:boss-1 --ini game.GameClearFlag=1`) but at the mode picker
choose **Catastrophe** (title → Time Attack → Normal → Catastrophe), then the `Demi-Galba` row, kill it, back on the list.
Then once more: open the same row, and let a game over → `Return to Title` happen only if cheap (skip otherwise).
Check the profile's `recordc.ta` appeared / changed (rd's profile listing or `rd ram`) and the list's ranking shows the time.
Report: run name, frames, kill frame, the record, named state, tool gaps.
