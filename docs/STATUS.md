# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **120 retail functions** cited (38,074 of 938,608 game bytes, 4.06%), 67 with an rhost hook — `docs/port-ledger.md`.
- PORT-DEBT: **28** open — `docs/port-debt.md`.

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
  newgame-intro), **the draw-list flush `0x4dd9b0`** (`src/rflush.c`; retail callees through rhost's
  retail call gates; radial blur unexercised), the mesh material `0x4e3e80` (`src/rmesh.c`; flat and
  skinned paths unexercised by newgame-intro), the model trees `0x4e4e70` / `0x4e4ee0` and their
  renderers + the frustum test (`src/rmesh.c`; skinned / culled paths unexercised). **★ NEXT:** the
  2D sprite channel `0x425500` (172-byte channels, 35 callers: the HUD) bottom-up — `0x4d9460`,
  `0x4d7110` / `0x4d7130`, `0x4d74d0` / `0x4d74f0` (screen scaling), `0x4dfcd0`, `0x4e0720`; x87:
  read the store points in the asm. Not exercised by newgame-intro (port when a scenario runs
  them): the resolve pass `0x4f17f0` (`0x5e634c` never set), the credits roll (`0x40bd20`,
  `0x40bfc0`). `0x436500` is the object pools' dead-object sweep (virtual destructors), not
  rendering. Gate = `rhost.py hybrid`.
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
- **A second recording** (unblocks verification of paths newgame-intro never runs: render
  combiners 3–7, the radial blur, skinned / flat mesh materials, the cover-map and `_sN` shader
  families): `python3 tools/rhost/rhost.py record field-combat`, focus the game window, walk out of
  town into a field area, fight a few enemies, take a hit, open the menu and the map, ~3–5 min,
  close the window. Look for: the run ends and `tests/scenarios/field-combat/trace.jsonl`
  exists; then `rhost.py corpus --bless` + `rhost.py hybrid`.
