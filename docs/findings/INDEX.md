# Findings index

Durable RE writeups (evidence + conclusions). Retail-ground-truth oddities also get a
short entry in [`engine-quirks.md`](engine-quirks.md).

| finding | subsystem | status |
|---|---|---|
| [`engine-quirks.md`](engine-quirks.md) | all | living list |
| [`engine-overlap.md`](engine-overlap.md) | Ys VI ↔ Felghana ↔ Origin: how much is the same engine, and what follows | measured 2026-12-22 |
| [`rhost-hook-evidence.md`](rhost-hook-evidence.md) | what each hook row was checked with when it was ported | as written 2026-10-14 .. 11-30 |
| [`../formats/archive.md`](../formats/archive.md) | VFS: `.ni`/`.na`/`.Z`, mount order, lookup | verified 2026-10-14 |
| [`../formats/aia.md`](../formats/aia.md) | sprite-animation archives: table, load, lookups, RLE frames | verified 2026-10-15 |
| [`../formats/map.md`](../formats/map.md) | the map table (scenelist.sl), map load, room assembly, `.sen` exits, `.sct` / `.sef` / `.sfo` / `.scm` | port-cited, all files checked 2026-11-29 |
| [`../formats/yco.md`](../formats/yco.md) | collision: `__C` actors' floors / walls, `__S` shadow / effect / tone surface, `__W` water; triangles, octree | port-cited, all files checked 2026-11-29 |
| [`../formats/sob.md`](../formats/sob.md) | placed objects: record, types, transform, talk scripts | port-cited, all files checked 2026-11-29 |
| [`../formats/xso.md`](../formats/xso.md) | event scripts: container, bytecode, funcid table (generated: `tools/formats/xso_ops.py`), `S_BOXn` chests | port-cited, all files checked 2026-11-29 |
| [`../formats/tables.md`](../formats/tables.md) | `data\misc\*.dat` (castinfo field by field), the effect lists | port-cited 2026-11-29 |
| [`constant-folding.md`](constant-folding.md) | gcc folds constant FP operations at 53 / 64 bits, retail runs them at 24: the audit, the check | closed 2026-12-22 |
| [`in-process-retail-host.md`](in-process-retail-host.md) | boot path, pacing, threads, config, x87 CW | checked 2026-12-23 |
| [`headless-devices.md`](headless-devices.md) | host properties retail reads, the headless D3D9 / movie fakes, savestates, what the farm (wine) pins to equal the Windows box | corpus = `expected.json` on the farm 2026-12-22 |
| [`ysf-boot.md`](ysf-boot.md) | **Felghana** (`ysf_win_dx9.exe`): boot path beside its Ys VI twins, config / profile, RNG, pacing, every address of `ed_ysf.h` | measured headless on the farm 2026-12-22 |
| [`ysf-enemy-states.md`](ysf-enemy-states.md) | **Felghana**: the 85 updates by state of 0x591350 against one template, their AIs, kinds, maps, scenarios (`.tsv`) | `tools/port/enemystates.py`, `rhost.py coverage` 2026-12-23 |
| [`msvc-crt.md`](msvc-crt.md) | the MSVC 2008 CRT: system heap, start-up order, setlocale("jpn"), stdio for Vorbis | ported 2026-11-29 |
| [`renderer-state.md`](renderer-state.md) | draw lists, dynamic VB/IB, the D3D state shadow 0x5d9568.. | ported; checked 2026-12-23 |
| [`resource-cache.md`](resource-cache.md) | textures and models by name: ids, records, the texture path order | checked 2026-12-23 |
| [`unreached.md`](unreached.md) | every ported game function no scenario has run (114), each with the proof that nothing asks for it; none open | coverage 2026-12-22 |
| [`unrun-blocks.md`](unrun-blocks.md) | basic blocks no run has executed: classes, rules, the open ones; other frame rates; full object pools | coverage 2026-12-22 |
| [`../ysf-port/`](../plans/ysf-porting.md) | **Felghana** porting notes by task (traps, layouts, probes, enemies, bosses, effects, menus): index = the manual's §7 | split 2026-12-23 |
| [`../ysf-port/not-ours.md`](../ysf-port/not-ours.md) | **Felghana**: what of the exe is not ours (functions by group, who reaches them); the start-up, a throw | counted 2026-12-23 |
| [`ysf-script-funcs.md`](ysf-script-funcs.md) | **Felghana**: script functions no scenario has run, the scripts that call them (generated) | hybrid 2026-12-23 |
