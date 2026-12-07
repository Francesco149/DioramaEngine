---
name: save-delete
start: end:menus-wide
steps:
  - the title's Load Game list is up: map == 1 and main2_state == 21 and loadlist
  - the title's delete question for No.06 answered No: map == 1 and loadslot == 6 and delpanel == 2 and delpanel_row == 1 and loadslot_ok
  - No.06 deleted at the title (Yes; its row reads -- No Data --): map == 1 and main2_state == 21 and loadslot == 6 and delpanel == 0 and not loadslot_ok
  - in game (No.01 loaded), the camp menu's Load list is up: map == 22 and main2_state == 19 and loadlist
  - No.05 deleted from the in-game Load list: map == 22 and main2_state == 19 and loadslot == 5 and delpanel == 0 and not loadslot_ok
forbid: []
---
**Probe: deleting a save** — the save delete 0x43c2c0 (`sv_delete`, src/gsave.c: Steam Cloud's / Galaxy's / the local file's
DeleteFileA) never ran in the corpus. menus-wide's end profile holds saves 1–6 (tests/scenarios/menus-wide header). At the
title open `Load Game` (the cursor starts on it when saves exist), move to a slot, open its delete (`Delete this data?` —
find the key: the list's other button, e.g. X / C / Delete; `docs/game/mechanics.md` title / menus notes), answer No once,
then delete it for real (Yes). Then also delete one from the in-game camp menu's Load / Save panel if the camp menu offers
it (load another slot first). End on the list. Name the list cursor / dialog state you use (`rd ram define --shared`).
Steps in `label: EXPR` form once you know the names (rewrite this file's steps).
Report: run name, frames, which slot(s) deleted (file gone in the profile), named state, tool gaps.
