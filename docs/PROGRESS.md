# DioramaEngine — progress log

Reverse-chronological, dated narrative. Append-only; never source current status from it
(that is `FRONT.md` and the derived status files).

## 2026-10-14 — archive VFS verified + ported (P0-4)
- `docs/formats/archive.md` from the exe (`FUN_004cff00` mount order, `FUN_004d2d80` index,
  `FUN_004d3850` overlay merge, `FUN_004d36e0` lookup, `FUN_004d3240` read, `FUN_004c1f00` `.Z`).
  ys-rendering's spec confirmed; new: the hash (`FUN_004d2d30`), 4 overlay slots with the slot
  in offset bits 30–31, `.Z` header = {CRC-32 (unread), usize}, base `data.na` always mapped
  (map flag = `names_size`), `.nu` never opened, 2 MiB read throttle, one global unpack block.
- Engine quirks #1–#3: lookups depend on the Windows code page (VC9 libcmt probe on the Windows
  box: `setlocale(LC_ALL,"jpn")` leaves the multibyte code page alone — 8 SJIS-named test
  textures unreachable on en-US); one zero-filled entry; the read throttle.
- Port: `src/nnk.c`, `src/unpack.c`, `src/inflate.c`, `src/mbcs.c` (VC9 `_mbsupr`/`_mbsrchr`
  semantics rebuilt from the same OS calls). Host suite 15/15; `DIORAMA_SLOW=1` sweep: all
  12,656 `.Z` entries of the merged table unpack with CRC-32 = header except the zero-filled one,
  and every stream ends exactly at its entry's end.

## 2026-10-14 — project start
- Repo created in the openrecet / OpenSummoners mould: MIT, flake devshell (openrecet's
  nixpkgs pin), commit-msg / pre-commit hooks, docs skeleton, `CLAUDE.md`.
- Target pinned: `ys6_win_dx9.exe` sha256 `8f759b02…16b7ef` (Steam 312540 build 2683341;
  MSVC 2008, D3D9, RTTI, no SteamStub). `ys6_win.exe` (dx8) kept as a cross-reference.
- Headless IDA 9.4 export on `ssh win` (`tools/ida/`): dx9 4,858 functions / 0 decompile
  failures / 86 RTTI vtables in ~2 min; dx8 3,390 / 0 / 80. Knowledge pack: 2,963 names
  from the archived ys6-decomp as leads.
