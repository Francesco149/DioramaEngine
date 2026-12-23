# Placed objects (`.sob`)

Checked 2026-12-23: `tools/formats/sob.py --check` over every `.sob` of both games; record offsets against
`map_objs_load` `FUN_0043ecd0`'s pseudocode. Open: what `mesh_setup` and `pl_talk` do with them rests on the port.

The objects placed in a map: the room itself (record 0), doors, chests, platforms, switches, the sky box. Each record
names a model, where it stands and the script a check of it starts. Loaded by the map's script on every map change.

**Lead:** `../ys-rendering/docs/FORMAT_SPECS.md` §4 (header, model path, position, radians rotation, scale: confirmed).

Loaded by the map script's funcid 40 (`map_objs_load`, `src/gscr_scene.c`, `FUN_0043ecd0`) from
`data\map\<map dir><name>.sob.z` through `scene_file_load` (`src/gactnew.c` `FUN_0043d210`); absent: RuntimeError
(`g_scene.cpp` 585). Header 16 bytes: `"SOB\0"` (0x424F53), version 0, record size 0x2A8, count (checked in that order:
591 / 594 / 597). Records copied out (`new[]`) and each made an object in file order — **record 0 is the room**
([`map.md`](map.md) §2).

## 1. Record (0x2A8 bytes)

| off | type | field | reader → where it goes |
|---|---|---|---|
| +0x000 | char[0x104] | model path (`"data\\map\\s_02\\s_0203\\s_0203.ymo"`, `"data\\map\\mapobj\\box_00\\box_00.ymo"`) → GoMesh +0x20C; `"…save_00.ymo"` (`_stricmp`) also spawns effect 198 | `mesh_setup` `src/gwnddemo.c` `FUN_0048f1c0` (model load `0x4e7f80`; none: RuntimeError `go_mesh.cpp` 36); `map_objs_load` |
| +0x104 | f32[3] | position → the translation (GoMesh +0x20, +0x1E8) | `mesh_setup`; `map_objs_load` (the save effect at y + 0.02) |
| +0x110 | f32[3] | rotation x, y, z, **radians** → `D3DXMatrixRotationYawPitchRoll(y, x, z)` (GoMesh +0x1F4) | `mesh_setup`; the save effect takes them × π/180 (as if degrees: retail quirk) |
| +0x11C | f32[3] | scale → `D3DXMatrixScaling`; the mean scales the collision volume (flag 4) | `mesh_setup`; `map_objs_load` |
| +0x128 | char[0x20] | object name → GoMesh +0x25C: what scripts find a mesh by (`mesh_find` `src/gxx.c` `FUN_0043eba0`, `_stricmp`: the funcids on a mesh by name, [`xso.md`](xso.md)) | `mesh_setup` (`strcpy`) |
| +0x148 | i32 | type: 2 a GoSkyBox (no other field read); 0 the room / static (drawn directly, `mesh_queue0` `src/gupdate.c` `FUN_0048f800`); 1 an object mesh (`mesh_queue1` `FUN_0048f720`; GoBase +0xDC / +0xE0 = 999); < 2: every material's mode \|= 0x100000 (`mdl_mats_flag` `src/gmodel.c` `FUN_004e6870`) | `map_objs_load`; `mesh_setup` → GoMesh +0x1E4; `mesh_update` `src/gupdate.c` |
| +0x14C | u32 | flags: bit 2 (4) the stats and collision volume below; bit 8 (0x100) on record 0 only: the visit's +0x940 = 1. Passed to `mesh_setup`, which ignores it | `map_objs_load` |
| +0x150 | u32 | 0 / 1 / 3 / 8 — **unread** | — |
| +0x154 | i32[3] | flag 4: max HP / HP, STR, DEF (each when non-zero, as floats) → GoBase stats +0xD4 | `map_objs_load` |
| +0x160 | 8 bytes | **unread** | — |
| +0x168 | f32 | flag 4: collision radius × the scale's mean | `map_objs_load` → `mesh_coll_set` `src/gscr_scene.c` `FUN_0048ec70` |
| +0x16C | f32[3] | flag 4: the volume's offset × the mean → GoMesh +0x394 | `mesh_coll_set` |
| +0x178 | f32 | flag 4: half-height × the mean | `mesh_coll_set` |
| +0x17C | i32 | flag 4: non-zero a cylinder, else a sphere | `mesh_coll_set` |
| +0x180 | i32 | talkable → GoMesh +0x2D4 (forced 1 when 0 and +0x188 is set) — 0 in every record | `mesh_setup` |
| +0x184 | 4 bytes | **unread** | — |
| +0x188 | char[0x20] | **talk script** → GoMesh +0x27C: the player's check (`pl_talk` `src/gplstate.c` `FUN_0044dea0`: +0x2D4 = 1, the mesh within its collision radius + 1.5 of the point 0.5 ahead, its position 1 below the player's ± 0.25, within 70° of the player's yaw) starts it as `script_start(name)` in the map's directory — `S_BOX1` (the chests, [`xso.md`](xso.md) §4), `SAVE`, `SWITCH`, doors … | `mesh_setup`; `pl_talk` |
| +0x1A8 | char[0x100] | → GoMesh +0x29C (`strcpy`); no reader named in the port; empty in all but 3 records | `mesh_setup` (copy only) |

Skybox (type 2): `sky_new` + `skybox_setup` (`src/gmisc2.c` `FUN_00497bd0`), which ignores the record and loads the
fixed `data\map\b_010\b_010.sbx` (+0x10..+0x1F of it: the scale).

## 2. The transform

`mesh_setup`: `pre` (GoMesh +0x60) = Scaling(+0x11C) × RotationYawPitchRoll(rot.y, rot.x, rot.z); `xform` (+0x20) =
Translation(+0x104); world = pre × xform (D3DX row vectors: a model point p → ((p · S) · R) + T). The collision sets are
queried in this frame ([`yco.md`](yco.md) §4). Measured: every record 0 sits at the origin unscaled, unrotated; 40 records
turn about y, 3 about x / z.

## 3. Collision per object

Each GoMesh loads its own model's `__S` / `__W` / `__C` ([`yco.md`](yco.md) §1) at its transform: platforms, doors,
chests, switches collide like the room. Without a `__C` (the model names none, or the file is absent) actors pass
through it; without `__S`, shadows and effects ignore it.

## 4. Results over the shipped data (`python3 tools/formats/sob.py --check`)

- 229 files, 542 records, 0 structural failures; every header `SOB\0` / 0 / 0x2A8; sizes = 16 + 0x2A8 n.
- Types: 0 × 255, 1 × 281, 2 × 6. Flags: 0 × 288, 0x100 × 139, 4 × 113, 0xA4 × 1, 2 × 1. +0x180: 0 everywhere.
- Talk scripts: `S_BOX1` 50, `SAVE` 23, `S_BOX2` 9, `SWITCH` 6, … 14 name a script absent from the map's directory
  (s_6600 = demo2's map, s_9011 / s_9050 debug maps): the check then does nothing (`script_start` quiet).
- Models: one missing (`s_hidden1` #1, `data\map\b_000\b_000.ymo`: RuntimeError if loaded — a debug map). `__S` named
  277 times, all present; `__C` 290, 17 absent (all `mapobj\asiba_02*`: its name is a bare `".yco"`); `__W` 290, 196
  absent (normal: no water).
- Felghana: 231 files, 799 records, same header and record size; types 0 × 430, 1 × 366, 2 × 3; more flag bits (0x10,
  0x20, 0x200, 0x400); +0x150 1..11; +0x160 non-zero in 1 record, +0x180 in 3, +0x184 in 1; all models present; 6 talk
  scripts absent.
