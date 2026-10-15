# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **127 retail functions** cited (40,160 of 938,608 game bytes, 4.28%), 74 with an rhost hook — `docs/port-ledger.md`.
- PORT-DEBT: **30** open — `docs/port-debt.md`.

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
- ✅ Corpus = `newgame-intro` + `field-combat` (2026-10-15; fresh start → prologue → Quatera Woods
  combat, title options menus, saved slot 1) + its resolution variants `field-combat-720p` /
  `-5x4` (same input, other ini). Saves chain between scenarios: `"savefile": "@scenario:NAME"` /
  `record --from NAME`; variants: `"inputs"` + `"ini"` (`tools/rhost/README.md` § Variants, Profiles).
- ☐ Retail's play depends on the backbuffer size: the RNG position drifts between frames 6000 and
  6600 of field-combat (+3 draws at 720p, −1 at 5:4; plays part ways by f26000). Attribute the draw
  (`--hash-every` / `--watch-write` on the RNG index between f6000–6600) before porting that code.
- ☐ Phase 1 — the title screen, then the field. Port what runs between boot and the idle title,
  in retail order, each piece verified in rhost before the next. Done: CRandom, the draw-list
  allocators + sorts, the dynamic VB/IB wrappers (`src/d3dbuf.c`), the D3D state shadow setters,
  the render-mode select `0x4e1880` + defaults `0x4e1220` (`src/rstate.c`, device block
  `src/rdevice.h`; combiner 6 first runs in field-combat — 389 calls = pure; 3, 4, 5, 7 never run),
  the vertex-shader loader / release (`src/rshader.c`; release unexercised: no reset in the corpus),
  the per-draw VS constants + material shader choice (`src/rxform.c`; only the `_lN` + additive paths
  run in the corpus, always 0 lights), **the draw-list flush `0x4dd9b0`** (`src/rflush.c`; retail callees through rhost's
  retail call gates; radial blur unexercised), the mesh material `0x4e3e80` (`src/rmesh.c`; flat and
  skinned paths unexercised by the corpus), the model trees `0x4e4e70` / `0x4e4ee0` and their
  renderers + the frustum test (`src/rmesh.c`; skinned / culled paths unexercised), the 2D screen
  channel `0x425500` + the screen scale `0x4d9460` + the 4:3 fit `0x4d71e0` (`src/rsprite.c`; x
  fit verified at 720p; text channels, y-anchored ones — quirk #16 — and the fit's `cover` never
  run). **★ NEXT:** the channel's text path, hit in the corpus by other callers (`0x417200`,
  `0x41d700`, `0x49a9f0`, `0x49e040`): the text quads `0x4e0720` (1.7 KB x87; callees `0x4d93c0`,
  `0x42c970`) then the glyph cache `0x4dfcd0` (2.6 KB, GDI outlines into the text texture); then
  the 35 HUD callers of the channel. Not exercised by the corpus (port when a scenario runs
  them): the resolve pass `0x4f17f0` (`0x5e634c` never set), the credits roll (`0x40bd20`,
  `0x40bfc0`). `0x436500` is the object pools' dead-object sweep (virtual destructors), not
  rendering. Gate = `rhost.py hybrid`.
  Then D3D config validation (`0x4d8100`, quirk #4), the frame-pre hook `0x4461d0`, the update
  `0x4390c0`, the rest of the render chain (`0x436500`, `0x40bfc0`, `0x40bd20`), the title scene.
  Work list: `rhost.py coverage` (2026-10-15, corpus: 1,304 of 4,175 non-library functions =
  459,513 of 938,608 game bytes; field-combat alone adds 109 = 50,785; `coverage_union.tsv` in the
  run dir).
- ☐ rhost: log the x87 CW at hooks (quirk #5: which precision each function really runs under); a port-side
  determinism mode so port and rhost runs align by frame number (siblings' Phase 0 item);
  `verify` takes ~20 min on newgame-intro (the pacer's full-state shadows copy 44 MB twice per
  call): sample them (`@N`) or shadow on a state subset.
- ✅ P0-9 CI: `.github/workflows/ci.yml` = `tools/ci/build_all.sh` in the `.#ci` shell (port, rhost,
  asset gate, host suite, derived-status freshness).

### Human queue
- **A field-menus recording** (field-combat covered the title options menus, not the in-game
  ones; unblocks the menu / inventory UI and more 2D-channel callers):
  `python3 tools/rhost/rhost.py record field-menus --from field-combat`, focus the game window; the
  title cursor starts on Load Game → load slot 1 (`Lv. 1 Normal 04/12/2018 12:06:25`, you appear at
  the Quatera Woods save crystal). Open the field menu and visit every tab (items, equipment,
  status, map, system …), equip / use something, talk to an NPC or a shop if one is near, save to
  slot 2, ~3–5 min, close the window. Look for: `recorded → tests/scenarios/field-menus/trace.jsonl`
  and `profile → …/profiles/field-menus: ys6_00.nacci, ys6_01.nacci, ys6_win.ini`; then
  `rhost.py corpus --bless --only field-menus` + `rhost.py hybrid`.
