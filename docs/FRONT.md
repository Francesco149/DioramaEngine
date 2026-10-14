<!--
  The ONE hand-edited "what we're doing now" block. Keep it short (60-second read) and
  ONLY open/forward-looking: when an item resolves, move its story to PROGRESS.md /
  findings in the same edit. PORT-DEBT: docs/port-debt.md.
-->
<!-- FRONT:BEGIN -->
**Methodology:** in-process retail host (rhost), sibling-proven
(`docs/plans/phase0-foundation.md`). Project started 2026-10-14.

### Phase 0 — foundation (in progress)
- ✅ repo, devshell, hooks, docs; reference binary pinned (`docs/reference/vendor-exe.md`).
- ✅ headless IDA export, dx9 + dx8 (`tools/ida/ida.py`), RTTI classes, ys6-decomp names
  as leads (`--kb`).
- ✅ P0-4 archive VFS: `docs/formats/archive.md` (verified vs the exe + every shipped entry),
  `src/{nnk,unpack,inflate,mbcs}.c`, host suite incl. a real-data sweep.
- ☐ **★ NEXT: P0-5 port skeleton** — WinMain (`FUN_0040abe0` → `FUN_0040aa50`): system
  startup `FUN_004cfcf0` (scratch 0xA00000, OS index, time/RNG seeding), window, subsystem
  startup `FUN_004cff00` (mount order already ported), D3D9 device.
- ☐ P0-6 rhost for ys6 (design table in the plan).
- ☐ P0-9 CI.

### Human queue
- (none yet) — P0-7 will need the owner to record scenarios on the Windows desktop.
<!-- FRONT:END -->
