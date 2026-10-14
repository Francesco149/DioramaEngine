# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **69 retail functions** cited (21,155 of 938,608 game bytes, 2.25%), 18 with an rhost hook — `docs/port-ledger.md`.
- PORT-DEBT: **24** open — `docs/port-debt.md`.

## Current front

**Methodology:** in-process retail host (rhost), sibling-proven
(`docs/plans/phase0-foundation.md`). Project started 2026-10-14.

### Phase 0 — foundation (in progress)
- ✅ repo, devshell, hooks, docs; reference binary pinned (`docs/reference/vendor-exe.md`).
- ✅ headless IDA export, dx9 + dx8 (`tools/ida/ida.py`), RTTI classes, ys6-decomp names
  as leads (`--kb`).
- ✅ P0-4 archive VFS: `docs/formats/archive.md` (verified vs the exe + every shipped entry),
  `src/{nnk,unpack,inflate,mbcs}.c`, host suite incl. a real-data sweep.
- ✅ P0-6 rhost (`tools/rhost/`, README): boot → logo → title deterministic (7 runs, one
  semantic hash at f600); `det boot` PASS.
- ✅ P0-8 first hybrid proof: `nnk_hash`/`nnk_decrypt`/`nnk_find` shadow 0 divergences over boot;
  `replace:` keeps the end state identical.
- ✅ P0-5 port skeleton: `src/app.c` boots like retail to a windowed D3D9 device and runs the
  paced pump (`rhost.py port`); the pacer (`src/pacer.c`) and the ini reader (`src/ini.c`) are
  verified in-game (0 divergences); the game itself is PORT-DEBT (`docs/port-debt.md`).
- ☐ **★ NEXT: make `newgame-intro` deterministic** (the owner's recording, 26,634 frames: new
  game → intro → first save, NPC talks, menus, houses). `det newgame-intro -n 2 --frames 26634`
  (2026-10-14): both replays complete with the recording's RNG position (`mt=201`), but 31
  non-pointer dwords differ: counter `0x569f08` (0x68 vs 0x70) and the table
  `0x5e037c..0x5e041c` holding the SAME arena pointers in a different ORDER (a list ordered by
  something run-dependent — sound-thread scheduling is the first suspect); + 375 new external-
  pointer slots to calibrate. No direct xrefs: find the owner with
  `--watch-write 5e037c@0` / `--watch-write 569f08@0` on a replay. Then `det … --calibrate`,
  `corpus --bless`, and use the scenario for Phase 1 (rendering + movement).
- ☐ Phase 1 — the title screen, then the field. Port what runs between boot and the idle title,
  in retail order, each piece verified in rhost before the next: the CRandom generator
  (`0x4dee40` / `0x40c550`), D3D config validation (`0x4d8100`, quirk #4), the frame-pre
  hook `0x4461d0`, the update `0x4390c0` and render chain (`0x4dd9b0`, `0x436500`,
  `0x40bfc0`, `0x40bd20`), the title scene. Work list: `rhost.py coverage --frames 1500`
  (2026-10-14: boot → idle title runs 692 non-library functions = 177,490 of 938,608 game
  bytes; `coverage_union.tsv` in the run dir).
- ☐ rhost: virtualize the DirectShow movie clock (logo plays at ~40 fps wall); log the x87 CW
  at hooks (quirk #5: which precision each function really runs under); a port-side
  determinism mode so port and rhost runs align by frame number (siblings' Phase 0 item).
- ✅ P0-9 CI: `.github/workflows/ci.yml` = `tools/ci/build_all.sh` in the `.#ci` shell (port, rhost,
  asset gate, host suite, derived-status freshness).

### Human queue
- (none) — P0-7 done 2026-10-14: `tests/scenarios/newgame-intro` recorded by the owner.
  Next recordings via `python3 tools/rhost/rhost.py record NAME` (focus the game window; silent).
