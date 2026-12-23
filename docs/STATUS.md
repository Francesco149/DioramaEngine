# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **2162 game functions** cited (851,336 of 958,891 game bytes, 88.78%) + 314 library (CRT) functions (68,524 B), 1616 with an rhost hook — `docs/port-ledger.md`.
- Felghana: **2021 game functions** cited (1,200,478 of 1,219,354 game bytes, 98.45%), 2186 with a row in the bench — `docs/port-ledger-ysf.md`.
- PORT-DEBT: **95** open — `docs/port-debt.md`.

## Current front

**Methodology:** in-process retail host (rhost), sibling-proven
(`docs/plans/phase0-foundation.md`). Project started 2026-10-14. **Since 2026-11-18: agents drive retail (`rd`,
`docs/plans/rd-agent-play.md`)** — the siblings' autonomous-play method; agent-authored traces through the whole game
become the corpus the hybrid (and later the standalone) is gated on.

**State** (narrative: `PROGRESS.md`). **Ys VI:** the campaign is played to the ending by agents (legs 1–19). **Standalone**
(`docs/plans/standalone.md`): ready, the product runs live; since 2026-12-22 every play runs under a normal installation's settings
(`tools/rhost/ys6_win.ini`), re-recorded: `corpus --check` and `--check --standalone` **132/132 PASS** on the farm. The farm (ampere, wine) gives the
Windows box's own hashes on every scenario (`docs/findings/headless-devices.md` §5), so the box is needed for real-device samples and new
recordings only. Coverage counts game functions only: **88.78%** of game bytes.
**Felghana** (`docs/plans/felghana.md`): F0–F1, F3 done, F4 under way: areas ported side by side (`docs/plans/ysf-porting.md`; count in STATUS),
legs 1–7 (next: Chester 1) and the menu scenarios filed (`docs/game-ysf/README.md` §Handover), the farm = the box. After every merge: the hybrid of all
ported functions on **all** filed scenarios; a new leg finds what the older ones cannot (quirk 92, leg-06).
**Release gate:** the record in `tools/ci/standalone_gate.json` goes stale with every merge that touches `src/`, `tools/rhost/`, `tests/scenarios/`: record it once
a day, just before the nightly is due (> 24 h after the last; `rhost.py corpus --check --standalone --target farm`, ~22 min), commit it alone.

## Open, ranked
1. Never-run ported game fns: 114 (14.1 KB), **none open**: each has its proof in `docs/findings/unreached.md` (data side: `tools/formats/reach.py --check`).
   ★ Next level down, basic blocks (`tools/rhost/blocks.py`, `docs/findings/unrun-blocks.md`): 4,643 of 31,380 never run; 1,043 compared by altered
   calls (`tools/rhost/perturb.py`), **1,668 open** (31 KB). Next: `perturb.py --open` on more plays; `nightmare-leg-17a` died in `rs_flush`; `anim_ctl_init` 0x4e8b10 unread.
2. Box flakes: two one-off flakes on 2026-11-29 under heavy load (standalone menus-wide state only; hybrid
   leg-06-quatera d3d only), cause unknown; the box's RAM is clean since 2026-11-30. A d3d flake keeps nothing yet:
   next tool step = per-call hashes for a frame that differs from a reference stream.
   Since 39d3404 one cause of d3d-only flakes is gone: a buffer offset equal to the run's window handle was hashed as "HWND"
   (`boss-rush`, `galba-roa-hard-death` on the farm; perhaps the leg-06-quatera one).
   A loss while fullscreen: Windows and wine give the 1280x720 window other client rectangles after a style change (`my_GetClientRect`).
3. Live-only: D3D device loss under fullscreen alt-tab is untested; one live run wrote no screenshot (unreproduced).
4. rhost: log the x87 CW at hooks (quirk #5); a port-side determinism mode so port and rhost runs align by frame number.
5. Glyph recording: only the cell sizes in use (20, 30, 42, 45:18); another resolution with HighResoText = `glyph_miss`, record it then.
6. rd: a server-side settle (tools/drive README request 5).
7. Error paths not reached: a throw mid-game (only corrupt data), a std::bad_alloc, the config tool's open window
   (0x407310's atom path), a rethrow through retail's STL catch (...) blocks.
8. Legacy plain build (`build/diorama.exe`): placeholders only; plan if a non-rhost exe is ever wanted:
   `docs/port-debt-notes.md`.

## Unclear, check
- rhost flake 2026-11-28 "sound pool reservation failed" (apphelp.dll mapped inside the pool): no recorded fix.

## Decisions in force
- **Owner policy (2026-11-18):** agents progress through the whole game autonomously by default — the route, levels,
  sword upgrades and gear from `docs/game/` (wikis / walkthroughs: make reasonable upgrade choices as a player would),
  each leg chosen to exercise as much as possible (`docs/game/exercise-checklist.md`, FRONT's "never run" lists,
  `rhost.py coverage`). Human recordings: later, low volume, never a blocker.
- Steam / Galaxy glue: not ported (owner policy; `docs/port-debt-notes.md`).

### Human queue
- (empty) **Owner policy 2026-11-18: gameplay is the agents' job** — no human recording is a prerequisite any more; human
  play comes later, in low volume, as a cross-check. The former `shop-upgrade` recording: done by leg-03-rimorge (the quantity box: dead in retail, quirk #68).
