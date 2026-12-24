# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **2165 game functions** cited (851,563 of 958,891 game bytes, 88.81%) + 314 library (CRT) functions (68,524 B), 1616 with an rhost hook — `docs/port-ledger.md`.
- Felghana: **2024 game functions** cited (1,200,703 of 1,219,354 game bytes, 98.47%), 2190 with a row in the bench — `docs/port-ledger-ysf.md`.
- PORT-DEBT: **95** open — `docs/port-debt.md`.

## Current front

**Methodology:** in-process retail host (rhost), sibling-proven
(`CLAUDE.md` §Methodology). Project started 2026-10-14. **Since 2026-11-18: agents drive retail (`rd`,
`docs/plans/rd-agent-play.md`)** — the siblings' autonomous-play method; agent-authored traces through the whole game
become the corpus the hybrid (and later the standalone) is gated on.

**State 2026-12-24** (narrative: `PROGRESS.md`; counts: `STATUS.md`).
- **Ys VI:** campaign played to the ending by agents (legs 1–19). Standalone ready, the product runs live; `corpus --check --standalone`
  166/166 PASS on the farm (172 plays since), proof PROVEN (2026-12-24, `tools/ci/standalone_gate.json`; `tools/rhost/ys6_win.ini` settings). Coverage 88.78 % of game bytes (`STATUS.md`). The farm (ampere, wine) gives
  the box's hashes (`findings/headless-devices.md` §5): box = real-device samples and new recordings only.
- **Felghana** (`plans/felghana.md`): F0, F1, F3–F5 done: 2021 / 2103 game functions, 98.45 % of bytes (`port-ledger-ysf.md`); hybrid = pure on all
  124 plays, standalone too, its product in the nightly since 2026-12-24 (113/113, PROVEN); every row of the developers' menus too (118 + 139 scenes, the ending: `tools/drive/evmenu.py`). Story at leg-44 (Lv 51, before Galbalan = boss 15 of 15; `tools/drive/beam.py`). Porting notes: `plans/ysf-porting.md` §7.
**Release gate** (Ys VI): `tools/ci/standalone_gate.json` goes stale with every merge touching `src/`, `tools/rhost/`, `tests/scenarios/`: record it once a day,
just before the nightly is due (> 24 h; `rhost.py corpus --check --standalone`, ~10 min at `-j 8`), commit it alone.

## Open: Felghana
1. Release: `diorama-standalone-felghana.exe` ships with the nightly when both records are fresh (record both on the day, `plans/standalone.md`). Tried on real Windows 2026-12-24 (`winlive.py`: = the original). Open: a real pad.
2. ★ Story after leg-44 to the ending (`game-ysf/README.md` §Handover).
3. Unproven: 210,484 function bytes no filed play enters, 127,005 of them not compared by altered calls either (`game-ysf/unrun.md`: each group with its reason; most cannot be reached). Next: `yxx_pic_draw`'s `v_10*` (the mayor's study after Galbalan: the ending's leg enters it),
   `ym_book_fill` (a save with the book's entries), boss 3's effect 86 made again, boss 5's blast killing Adol.
4. After every merge: the hybrid of all ported functions on **all** filed scenarios (a new leg finds what older ones cannot: quirk 92).

## Open: Ys VI, ranked
1. Basic blocks (`rhost/blocks.py`, `findings/unrun-blocks.md`): **223 open** (3.2 KB; 693 on 2026-12-23), the rest run, compared or with its reason; left: `rs_mesh_material`, `0x4de6e0`, the font's `&lt;` markup,
   the bosses' textures after a reset, `rs_flush`, `script_run`; three aspect-ratio branches; why `tmp-p1-w-title-modes` ends in another state under block coverage. Never-run functions: 114 (14.1 KB), none open
   (`findings/unreached.md`; `tools/formats/reach.py --check`).
2. Box flakes, cause unknown: two on 2026-11-29 under load (standalone menus-wide state; hybrid leg-06-quatera d3d, perhaps since fixed); box RAM clean since
   2026-11-30. A d3d flake keeps nothing: next tool step = per-call hashes against a reference stream. Also a loss while fullscreen: Windows and wine give
   the 1280x720 window other client rectangles after a style change (`my_GetClientRect`).
3. Live-only: D3D device loss under fullscreen alt-tab untested; one live run wrote no screenshot (unreproduced).
4. rhost: log the x87 CW at hooks (quirk #5); port-side determinism mode (port / rhost runs align by frame).
5. Glyphs recorded for cell sizes in use only (20, 30, 42, 45:18); another resolution with HighResoText = `glyph_miss`: record then.
6. rd: server-side settle (`tools/drive` README request 5).
7. Error paths not reached: a throw mid-game (corrupt data only), std::bad_alloc, the config tool's open window (0x407310's atom path), a rethrow through
   retail's STL catch (...).
8. Legacy plain build (`build/diorama.exe`): placeholders only (`port-debt-notes.md`).

## Unclear, check
- PrintWindow on our window during a movie = black, and black on the screen until the movie ends; the original's is not (`tools/standalone/README.md`; Felghana; which capture programs see it: unknown).
  Read 2026-12-24: the movie = a texture + Present in both (`src/gmovie.c`), nothing of ours differs. Next test: ours under the original's file name (Windows' shims and the drivers' profiles go by it; it ran as `<sha>.exe`).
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
