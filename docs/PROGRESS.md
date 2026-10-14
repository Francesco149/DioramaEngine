# DioramaEngine — progress log

Reverse-chronological, dated narrative. Append-only; never source current status from it
(that is `FRONT.md` and the derived status files).

## 2026-10-14 — project start
- Repo created in the openrecet / OpenSummoners mould: MIT, flake devshell (openrecet's
  nixpkgs pin), commit-msg / pre-commit hooks, docs skeleton, `CLAUDE.md`.
- Target pinned: `ys6_win_dx9.exe` sha256 `8f759b02…16b7ef` (Steam 312540 build 2683341;
  MSVC 2008, D3D9, RTTI, no SteamStub). `ys6_win.exe` (dx8) kept as a cross-reference.
- Headless IDA 9.4 export on `ssh win` (`tools/ida/`): dx9 4,858 functions / 0 decompile
  failures / 86 RTTI vtables in ~2 min; dx8 3,390 / 0 / 80. Knowledge pack: 2,963 names
  from the archived ys6-decomp as leads.
