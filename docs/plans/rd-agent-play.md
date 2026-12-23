# rd — how a campaign of agents is run

> **Status:** in force (owner, 2026-11-18: agents play on their own; no leg waits for a human recording)  \
> **Checked 2026-12-23:** deliverables R0–R9 closed, story in `docs/PROGRESS.md`. Tool: `tools/drive/README.md`; devices, savestates: \
> `docs/findings/headless-devices.md`. Felghana's campaign: `docs/plans/felghana.md`, `docs/game-ysf/README.md`.

A trace is a program; a goal is ordered state predicates; the model names state and designs the search, a local search in the
process finds the inputs; done = checked on a fresh replay and looked at. Per leg:
- **Route + choices from the guides** (`docs/game/walkthrough.md`, `bosses.md`, `mechanics.md`; the web guides they cite
  when a step is unclear): grind to the recommended level, upgrade swords at Leav, buy / equip gear, take the optional
  loot that's on the way — reasonable player choices, not speedruns. Confirm each guide fact in state, tag it `[RD]`.
- **Coverage first:** a leg also takes the side trips that run unverified port code (shop quantity box, sword upgrade
  window, item use, sword switch, magic, status ailments, game over → retry, menus in new states). `rhost.py coverage`
  on the filed scenario says what it added.
- **Chain:** each leg ends saved (`rd endsave`) and the next starts `--from save:DIGEST` / `end:SCENARIO`; legs short
  enough to verify (~≤ 60k frames) so a hybrid split bisects fast.
- **Accept:** check → verify → file → det → bless → hybrid; a split goes to the porting loop before the next leg builds
  on it (or in parallel when it doesn't touch the leg's path). By hand: `rd accept` does not exist.
