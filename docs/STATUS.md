# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **103 retail functions** cited (30,477 of 938,608 game bytes, 3.25%), 54 with an rhost hook — `docs/port-ledger.md`.
- PORT-DEBT: **27** open — `docs/port-debt.md`.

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
- ✅ `newgame-intro` deterministic (2026-10-14): `det newgame-intro -n 2 --d3d` PASS — one state
  hash and the whole D3D9 call stream identical over 26,754 frames (D3D COM proxies at fixed
  addresses, D3D/movie garbage off retail's stack); corpus blessed (`expected.json` incl. `d3d`).
- ✅ Gates for Phase 1 (2026-10-14): `--d3d` call-stream capture (rendering ground truth); hooks
  are stack-neutral; movies play without a clock (replays independent of wall-clock speed, quirk
  #11); `rhost.py hybrid` = every scenario with all replaceable port functions standing in for
  retail must reproduce `expected.json` (state hash AND D3D stream).
- ☐ Phase 1 — the title screen, then the field. Port what runs between boot and the idle title,
  in retail order, each piece verified in rhost before the next. Done: CRandom, the draw-list
  allocators + sorts, the dynamic VB/IB wrappers (`src/d3dbuf.c`), the D3D state shadow setters,
  the render-mode select `0x4e1880` + defaults `0x4e1220` (`src/rstate.c`, device block
  `src/rdevice.h`; combiners 3–7 unexercised by newgame-intro — a field scenario will cover them),
  the vertex-shader loader / release (`src/rshader.c`; release unexercised: no reset in the corpus),
  the per-draw VS constants + material shader choice (`src/rxform.c`; only the `_lN` path runs in
  newgame-intro).
  **★ NEXT: the draw-list flush `0x4dd9b0`** — its leaves are ported except the mesh path
  (`0x4e3e80` material setup 2.4 KB → `0x427600`, `0x4d8db0`, `0x4d8e40`; `0x4e4aa0` type-1
  records) and `0x4f17f0` (resolve); port the flush with those behind rhost-bound callee pointers
  (the `g_pacer_on_lag` pattern), then the mesh path as its own piece. The layer-12 effects use
  x87 (`fx_2ac` floats → bit tricks into RS 60): measure / mind the CW. Gate = `rhost.py hybrid`.
  Then D3D config validation (`0x4d8100`, quirk #4), the frame-pre hook `0x4461d0`, the update
  `0x4390c0`, the rest of the render chain (`0x436500`, `0x40bfc0`, `0x40bd20`), the title scene.
  Work list: `rhost.py coverage --frames 1500` (2026-10-14: boot → idle title runs 692
  non-library functions = 177,490 of 938,608 game bytes; `coverage_union.tsv` in the run dir).
- ☐ rhost: log the x87 CW at hooks (quirk #5: which precision each function really runs under); a port-side
  determinism mode so port and rhost runs align by frame number (siblings' Phase 0 item);
  `verify` takes ~20 min on newgame-intro (the pacer's full-state shadows copy 44 MB twice per
  call): sample them (`@N`) or shadow on a state subset.
- ✅ P0-9 CI: `.github/workflows/ci.yml` = `tools/ci/build_all.sh` in the `.#ci` shell (port, rhost,
  asset gate, host suite, derived-status freshness).

### Human queue
- (none) — P0-7 done 2026-10-14: `tests/scenarios/newgame-intro` recorded by the owner.
  Next recordings via `python3 tools/rhost/rhost.py record NAME` (focus the game window; silent).
