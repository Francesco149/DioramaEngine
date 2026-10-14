# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **57 retail functions** cited (19,329 of 938,608 game bytes, 2.06%), 9 with an rhost hook — `docs/port-ledger.md`.
- PORT-DEBT: **25** open — `docs/port-debt.md`.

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
- ☐ **★ NEXT: P0-5 port skeleton** — WinMain (`FUN_0040abe0` → `FUN_0040aa50`): system
  startup `FUN_004cfcf0` (scratch 0xA00000, OS index, time/RNG seeding), app init
  `FUN_0040a320` (ini, window), subsystem startup `FUN_004cff00` (mount order already
  ported), D3D9 device (`FUN_004d8800`; the `Device`/windowed quirk #4), the pump
  `FUN_0040b0a0`/`FUN_0040ae90` + pacer `FUN_004dd060`. Verify each piece against rhost.
- ☐ rhost: virtualize the DirectShow movie clock (logo plays at ~40 fps wall); log the x87 CW
  at hooks (quirk #5: which precision each function really runs under).
- ✅ P0-9 CI: `.github/workflows/ci.yml` = `tools/ci/build_all.sh` in the `.#ci` shell (port, rhost,
  asset gate, host suite, derived-status freshness).

### Human queue
- **P0-7 first scenario recording** (unblocks input-driven verification past the title):
  `python3 tools/rhost/rhost.py record newgame-intro` — a window opens on the Windows desktop;
  New Game → play ~2 min of the intro; close the window to stop. Silent (no `--audible` yet).
