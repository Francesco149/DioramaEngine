# Maps: the map table and how a room is assembled

Checked 2026-12-23: `tools/formats/scene.py --check` over every map record and scene file of both games; the offsets of
the `.sen` / `.sct` / `.sfo` / `.sef` loaders against the exe's pseudocode. The camera spec's fields from `0x439ac0`. Open: the map record's
readers (from the port); unread scenelist fields rest on the port having no reader.

The map table (`scenelist.sl`) lists every map: directory, name, music, light set. Each map's directory holds its script
and its scene files (`.sen` exits, `.sct` actors, `.sfo` fog, `.scm` cameras, `.sef` effects, `.sob` objects).
The engine loads the table at boot and the files on every map change. Unread = no reader in the port.

**Leads:** `tools/drive/walkmap.py` (cross-checked below), `../ys-rendering/docs/FORMAT_SPECS.md` (§ errors).
> Related: [`sob.md`](sob.md) (placed objects), [`yco.md`](yco.md) (collision), [`xso.md`](xso.md) (scripts),
> [`ymo.md`](ymo.md) (models), [`archive.md`](archive.md) (the VFS: every path below is looked up `"%s.z"` first).

## 1. The map table — `data\map\scenelist.sl[.z]`

Loader `scene_list_load` (`src/gdata.c`, `FUN_004418f0`), once at boot; records → `new[]` `0x578bfc`, count `0x578bf8`.
Missing entry: nothing loaded. Little-endian.

| off | type | field | reader |
|---|---|---|---|
| 0x00 | u32 | 0 — else RuntimeError `g_scn_data.cpp:159` (0x80FF0003) | `scene_list_load` |
| 0x04 | u32 | count (shipped **236**) | `scene_list_load` |
| 0x08 | 232 × count | map records; record *i* is map index *i* | |

Map record (232 = 0xE8 bytes):

| off | type | field | reader |
|---|---|---|---|
| +0x00 | u16 | map id (= its index in all 236) — what a lookup by directory returns | `map_find` `src/gscr_scene.c` `FUN_00440b30` callers (`map_goto` `FUN_00490df0`, `map_exits_load` `FUN_004402c0`, demo / title windows `src/gwnddemo.c`) |
| +0x02 | u8 | light set → `0x57a110` (the sound environment's set too) | `map_load` `src/gload.c` `FUN_0043fac0` |
| +0x03 | u8 | music id → `0x57a118` (bgmdef.txt id; played when it differs from the current) | `map_load` |
| +0x04 | char[80] | directory, `"s_30\\s_3021\\"`; `""` record 0, `"title\\"`, `"demo1\\"`..`"demo6\\"` | `map_find` (`_stricmp`), every scene-file path (`"data\\map\\%s%s%s.z"`), `map_load` |
| +0x54 | char[48] | place name; rewritten at load to `"<dir, '\\'→'/'>: <name>"` (48 bytes) | `scene_list_load` only |
| +0x84 | char[80] | scene directory (4 distinct, 91 records) — with `0x578c0c` set, funcid 245 tests it non-empty and 246 changes map to it | `script_run` `src/gscript_vm.c` `FUN_00491660` |
| +0xD4 | f32[3] | non-zero exactly where +0x84 is set — **unread by the engine** | — |
| +0xE0 | i16 | 180 in every record — **unread** | — |
| +0xE2 | i16[2] | the map screen's marker x, y (999, 999: the last town's from a table) | inventory map page `src/gmlist.c` (`FUN_00418300` / `FUN_00419b20`) |
| +0xE6 | i16 | −1..10 — **unread** | — |

`map_find(name, slash)` (`FUN_00440b30`): `name` made a directory (`path_dir` `FUN_004c3c20`: `/`→`\`, trailing `\`),
then the first record whose +0x04 equals it (`_stricmp`).

## 2. Loading a map — `map_load` (`src/gload.c` `FUN_0043fac0`)

Run by the map change `gload` (`FUN_004405c0`) after it resets the per-visit state, regions, fog and entries:

1. Per-map state from the record (+0x02, +0x03; clip range 1 / 500, the HUD on, …).
2. `title\` → the title window (`title_start` `src/gwnddemo.c` `FUN_00499520`); `demo1\`..`demo6\` → a demo window on a fixed map; no script runs.
3. Else `script_start(last, 0, 0, 0, 0)` (`src/gscript.c` `FUN_0043e070`) with `last` = the directory's last component
   (`map_dir` `FUN_0043d020`: `"s_46\\s_4699\\"` → `"s_4699"`): the file `data\map\<dir><last>.xso` (`.xso` appended when
   the name has no `.`), run at once to its first wait (`script_run` `FUN_00491660`). Missing: RuntimeError
   (`StartScript target doesn't exist`). A script may chain another map (funcid 49, `scene_chain` `src/gscr_sys.c`
   `FUN_0043d460`: the record's id into the chain slot `0x5676f8`; `map_load` then loads that record instead).
4. No player after the script and no busy counter held: `player_place` (`src/gactnew.c` `FUN_0043f4a0`) at the visit's
   spawn. `player_place` itself takes the visit's spawn and yaw whenever the visit's mode is non-empty (§3), so a
   `.sct` `CAST_ADOL` record's position (§4) counts only when the map is entered with an empty mode.

The map script builds the room through funcids 40..46 (each takes one string operand, the file's base name, resolved
in the map's own directory — `"data\\map\\<dir><name><ext>.z"`), all through `scene_file_load` (`src/gactnew.c`
`FUN_0043d210`): 16-byte header `{u32 magic; u32 version 0; u32 record size; u32 count}` checked in that order
(RuntimeError `g_scene.cpp` 591 / 594 / 597), then `count` records.

| funcid | ext | magic | record | absent | reader | doc |
|---|---|---|---|---|---|---|
| 40 | `.sob` | `SOB\0` | 0x2A8 | RuntimeError (585) | `map_objs_load` `src/gscr_scene.c` `FUN_0043ecd0` | [`sob.md`](sob.md) |
| 41 | `.sef` | `SEF\0` | 0x5C | none | `map_fx_load` `src/gscr_scene.c` `FUN_0043f110` | §5 |
| 42 | `.sfo` | `SFO\0` | 0x40 | none | `map_sfo` `src/gscr_sys.c` `FUN_0043f2e0` | §6 |
| 43 | `.scm` | `SCM\0` | 0x410 | RuntimeError | `map_scm` `src/gscr_sys.c` `FUN_00440940` | §7 |
| 44 | `.sen` | `SEN\0` | 0x25C | none | `map_exits_load` `src/gscr_scene.c` `FUN_004402c0` | §3 |
| 45 | `.sct` | `SCT\0` | 0x2B0 | none | `map_place` `src/gactnew.c` `FUN_0043f670` | §4 |
| 46 | `.sbe` | `SBZ\0` | 0x1B0 | none | `map_sbe` `src/gscr_sys.c` `FUN_0043f980` — copied and freed, **unread**; no `.sbe` ships | — |

**The room itself** = `.sob` record 0 (a GoMesh, pool 12): its model (`mesh_setup` `src/gwnddemo.c` `FUN_0048f1c0`,
name kept at GoMesh +0x20C) and that model's three collision files (`<dir of the model><name>.z`, names at `.ymo` header
+0x7C / +0xCC / +0x11C → `__S` / `__W` / `__C`, [`yco.md`](yco.md)). The other `.sob` records place further meshes the
same way, each with its own collision.

Measured (all 236 records, `scene.py --check`): 8 records have no room (record 0, `title\`, `demo1..6\`); the other
**228** each have a script that names a `.sob` directly (funcid 40; none needs a started sub-script), and record 0 of
it is `<dir><last>.ymo` in all but one: `s_battle1\` (229) uses `s_55\s_5599\s_5599.ymo`. Every room model names
`__S` and `__C` (both present); 93 also have `__W`.

## 3. Exits — `.sen` (funcid 44)

`map_exits_load` (`FUN_004402c0`): each record with a target map becomes a RegionEntry (`gentry`, `src/gregion.h`) in
the 32 entries `0x57980c` (`gentries_add` `FUN_0043b070`; full: the load returns 0x80004005). Record 0x25C bytes:

| off | type | field | reader → where it goes |
|---|---|---|---|
| +0x000 | char[0x50] | entrance label ("LABEL0", cp932 names …) → entry +0x5C → on exit the visit's **mode** `0x5798e0` | `gentry_setup` `FUN_0043aad0` (`ini_strncpy_mb`, 0x50) |
| +0x050..+0x103 | | **unread** (zero in every record) | — |
| +0x104 | f32[3] | the region's origin | `gentries_add` → `region_bounds` `FUN_0043ae30` |
| +0x110 | f32[3] | box corner a (relative to the origin) | `region_bounds` (corners ordered, `box_order` `FUN_004c6580`) |
| +0x11C | f32[3] | box corner b | `region_bounds` |
| +0x128 | char[0x50] | target map directory (`"s_00\\s_0000\\"`); `""`: record skipped. Not a map: RuntimeError `g_scene.cpp` 893 (0x80FF000F) | `map_exits_load` (`map_find`) → entry +0x40 the map's id, +0xAC the directory |
| +0x178..+0x22B | | **unread** (zero) | — |
| +0x22C | f32[3] | landing position → entry +0x48 → visit spawn `0x5798cc` | `gentry_setup` |
| +0x238 | i32 | landing yaw, script degrees (`ang_from_deg` `FUN_00446eb0`: 90 − deg … radians) → entry +0x54 | `map_exits_load` |
| +0x23C | i32 | the box's turn about y, degrees (`deg_wrap_rad` `FUN_00445700`) | `map_exits_load` → `region_bounds` |
| +0x240 | i32 | spawn argument → entry +0x58 → visit `0x5798dc` → `0x579c6c`; selects the `.sct` placements (§4) | `gentry_setup`; `map_load`; `map_place` |
| +0x244 | i32 | non-zero: a kill zone (actors other than the player and GoXx sub 1 inside are killed) | `gentry_setup` → entry +0x38; `gentries_update` `src/gregion.c` `FUN_0043aeb0` |
| +0x248 | i32 | kind: 1 a GoScript starts on exit; else the player walks out (100 along its heading) | `gentry_exit` `FUN_0043acd0` |
| +0x24C..+0x25B | | **unread** (zero) | — |

The in-memory **landing** (entry +0x48, 0x64 bytes) is what `gentry_exit` copies to the visit (`0x5798cc`): +0x48 x,
y, z; +0x54 yaw (radians); +0x58 the argument; +0x5C the label. On the next map: the label (the visit's mode) is only
compared with `"continue"` / `"load"` / `"timeattack_init"` (`gload`); non-empty, the player is placed at the spawn
(`player_place`). Every shipped record has a non-empty label.

## 4. Actor placements — `.sct` (funcid 45)

`map_place` (`FUN_0043f670`), record `gact_sct` (`src/gactnew.h`), 0x2B0 bytes:

| off | type | field | reader |
|---|---|---|---|
| +0x000 | char[0x20] | actor kind name — `kind_find` (`strcmp`, case-sensitive) in `castinfo.dat` (§8); unknown: skipped | `map_place` |
| +0x108 | i32 | yaw, script degrees (`ang_from_deg`) | `map_place` |
| +0x10C | f32[3] | position | `map_place` |
| +0x104 | i32 | the kind's index in `castinfo.dat` (all 1,324 records) — **unread** (the name is looked up) | — |
| +0x118 | u32 | patrol point count (8 at most; 0 in every record) | `actor_path_set` `FUN_00448fb0` |
| +0x120 | f32[8][3] | patrol points (the position appended while fewer than 7) | `actor_path_set` |
| +0x184 | f32 | placed only when it truncates to the visit's spawn argument (§3 +0x240) | `map_place` |
| +0x188 | i32 | script id (0: `actor_id` `FUN_0043ec30` picks one) | `map_place` |
| +0x2A0 | i16[4] | wander box min z, min x, max x, max z | `map_place` |
| +0x2A8 | i32 | non-zero: the wander stands | `map_place` |
| other | | **unread** by `map_place`; non-zero in data: +0x180 (f32 1 / 4 / 5 in 165 records) | — |

Kind 13 (`CAST_ADOL`, the player) places the player instead (`player_place`); 227 of the 229 files hold one.

## 5. Map effects — `.sef` (funcid 41)

`map_fx_load` (`FUN_0043f110`), 0x5C bytes: +0x00 i32 effect id (198 skipped), +0x04 f32[3] position, +0x10 f32[3]
rotation in degrees (× π/180), → `fx_spawn` with unit scale. +0x1C..+0x5B **unread** (zero in every record).

## 6. Fog zones — `.sfo` (funcid 42)

`map_sfo` (`FUN_0043f2e0`), `sfo_rec` (`src/gscr_sys.c`), 0x40 bytes; only the first 16 records: +0x00 f32[3] origin,
+0x0C / +0x18 f32[3] box corners, +0x24 / +0x28 f32 fog start / end, +0x2C u32 colour, +0x30 i32 keep (record 0's value
used for every zone: quirk), +0x34..+0x3F **unread**. Record 0 = the map's default fog (`fog_put`); the rest
positioned zones (`fog_zone_new` `FUN_0043b370`, angle 0). Blend rate 0.02 fixed. Unread bytes: zero.

## 7. Camera regions — `.scm` (funcid 43)

`map_scm` (`FUN_00440940`) → `gcam_spawn` (`FUN_00439200`): the first 0x3E0 bytes copied whole to RegionCamera +0x60
(`gcam`, `src/gregion.h`): +0x000 the look-at spec, +0x1D4 the eye spec (`gcam_spec`, 468 bytes: shape, +0x30 xform,
+0x34 mode, +0x38 yaw / pitch / dist, +0x44 aim, +0x54 fixed point), +0x3A8 bit 0 keep, +0x3AC f32[3] offset, +0x3B8
fovy, +0x3BC blend rate; the region's own shape from +0x3E0 / +0x3EC (corners), +0x3F8 (origin), +0x408 (angle). The
camera update (`src/gregion.c`) reads those named fields; the evaluator `0x439ac0` takes +0x30..+0x44 and +0x54 of a spec and its shape;
spec bytes +0x48..+0x53 and +0x60.. have no reader found (not claimed unread). Up to 64 regions.

## 8. Actor kinds

The `.sct` kind names resolve in `data\misc\castinfo.dat`: [`tables.md`](tables.md) §2.

## 9. Results over the shipped data (`python3 tools/formats/scene.py --check`)

- scenelist: header 0, 236 records, 54,760 bytes = 8 + 232 × 236; ids = indices; light sets {0 2 4 9 10 12 13 15 17};
  music ids 0..31; +0x84 set in 91 records (4 directories, all resolve); marker (999, 999) once, (0, 0) 45 times.
- 228 rooms (above). Named but absent (all optional kinds): `.sef` 168, `.sen` 19 — no required file missing.
- Scene files: `.sob` 229 / 542 records, `.sct` 229 / 1,324 (every kind known), `.scm` 229 / 459, `.sfo` 228 / 295,
  `.sen` 210 / 576, `.sef` 60 / 336, `.sbe` 0. Every header and size matches its loader.
- `.sen`: 2 records without a target (skipped); every target resolves; kind 0 × 380, 2 × 194 (2 = walk out, as 0);
  5 kill zones; every unread range zero.

Felghana (same record sizes and headers): 241 maps, 231 rooms; `s_hidden1` and `s_battle1` have no script; 2 rooms take
another map's model; no +0x84 scene set; `.sen` kinds 0 / 1 / 2 / 3, 23 kill zones; 3 `.sbe` files (5 records); `.sef`
+0x1C / +0x20 non-zero in 120 records; `castinfo.dat` records are 0x200 bytes ([`tables.md`](tables.md)).

## 10. Against the leads

- `tools/drive/walkmap.py` agrees on: the table (232-byte records, directory +4, name +0x54), the room rule (script →
  funcid 40 → record 0's model → the `.ymo` slots at file +124 / +204 / +284, ctx +188 / +268 / +348), the `.sob`
  offsets, skyboxes (type 2) skipped. It differs from the engine on **which collision set is the floor**: it draws
  `__S`, but actors stand on and collide with `__C` (ground ray, ceiling ray and sweep at `col_a`: `actor_move` `src/gactmove.c`
  `FUN_0044a810`; [`yco.md`](yco.md)). `__S` is the shading / shadow / effects surface. Its chest marker (`\box` in the
  model path) is a heuristic: the engine knows a chest only by its talk script (`.sob` +0x188, `S_BOXn`).
- `../ys-rendering`: `__s` "walkable", `__w` "walls", `__c` "camera" — wrong (§ [`yco.md`](yco.md)); the `.ymo`
  collision names at "+0x78" — they are at +0x7C / +0xCC / +0x11C ([`ymo.md`](ymo.md)).
