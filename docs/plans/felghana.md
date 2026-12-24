# Plan — Ys: The Oath in Felghana, the second game (adopted 2026-12-22)

**Goal:** as Ys VI (`standalone.md`): `ysf_win_dx9.exe` played by the C port with no retail code, proven against the user's own exe.
Why this game and why here: `docs/findings/engine-overlap.md`. Tag everywhere: **`ysf`** (Ys VI stays `dx9` / `ys6`).

## Locked decisions

1. **One tree, two builds.** `DE_GAME_YSF` defined = Felghana; undefined = Ys VI, whose objects a Felghana change must not alter.
2. **Source.** `src/*.c` = shared or Ys VI; a Felghana function whose twin differs only in layout or a few lines shares the file (the
   structure header carries the difference; `#ifdef DE_GAME_YSF` around whole statements, never inside an expression).
   More different than that: its own file in `src/ysf/`. Never a copy of a shared file.
3. **Citations.** `YSF_00xxxxxx` = the Felghana function a port function mirrors (beside the `FUN_00xxxxxx` of its Ys VI twin);
   an unported callee stays a bare VA. The Felghana ledger is derived from those.
4. **rhost.** The core (`tools/rhost/`) is one source; everything that names a retail address, file or folder comes from
   `ed.h` → `ed_ys6.h` | `ed_ysf.h`. Output `build/rhost/` | `build/rhost-ysf/`.
5. **Hook glue is generated.** Felghana's rows, gates and binds live in `tools/rhost/ysf/ports/<module>.json`, one file per module, read by
   `portreg.py` (the model: `../chantelise-foss/tools/rhost/ports`, `tools/port/`). Nobody edits a central list, so modules
   can be ported side by side.
6. **Hosts.** Builds and runs go to the farm (`tools/farm/farm.py`, wine, headless). Expectations are the farm's; the Windows
   box checks a sample (real device, pictures).
7. **Corpus.** `tests/scenarios-ysf/`; authored by agents with `rd` as for Ys VI; game notes in `docs/game-ysf/`.

## Steps

| | deliverable | accepted when | state 2026-12-23 |
|---|---|---|---|
| F0 | rhost runs Felghana: boot → logo → title, headless (`docs/findings/ysf-boot.md`) | `farm.py scen --ed ysf boot --repeat 3`: one semantic hash | done 2026-12-22 |
| F1 | the port bench: registry, generic shadow / replace, gates | one module of byte-identical twins: shadow 0 divergences, replaced run = pure | done |
| F2 | names: the Ys VI knowledge pack carried over through the crosswalk | IDA export re-made with names as leads | not re-checked |
| F3 | `rd` for Felghana, first scenarios: new game → town → first field, menus, a save | `corpus --check` green | done |
| F4 | shared modules, in the crosswalk's order (runtime library first, then exact twins, then near twins) | hybrid = pure on the corpus | done, SSTP's send included (ae5a3d2); what has no port and why: `docs/ysf-port/not-ours.md` |
| F5 | Felghana's own modules, in the order the corpus reaches them | the same | done: 2021 of 2103 game functions, 98.45 % of bytes (`docs/port-ledger-ysf.md`); hybrid SAME on all 51 plays filed then (8dd0901) |
| F6 | the campaign to its ending, by agents; the standalone; the proof | as Ys VI | done 2026-12-24: the story to its credits (leg-45), New Game on Inferno (leg-46); standalone: all plays without retail's code, gate record of its own, static proof, product exe played live under wine (`standalone.md` §Felghana) and on Windows 11 beside the original |
