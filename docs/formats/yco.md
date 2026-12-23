# Collision (`.yco`): the `__S` / `__W` / `__C` sets

Checked 2026-12-23: `tools/formats/yco.py --check` over every `.yco` of both games (594, 585); header and triangle block
against `col_parse` `0x4eb110`'s pseudocode. Open: what the queries and their callers do with a hit rests on the port.

A map's or object's collision: a triangle list and an octree over it. Three sets per model: actors' walls and floors
(`__C`), the surface shadows and effects fall on (`__S`), water (`__W`). Loaded with the model that names them.

**Lead:** `../ys-rendering/docs/FORMAT_SPECS.md` §3.1 — its set meanings, triangle tail and tree are wrong (§6).

## 1. Who loads which set

A GoMesh's set-up (`mesh_setup`, `src/gwnddemo.c`, `FUN_0048f1c0`) reads three 80-byte names from its model's header
(model context +0xBC / +0x10C / +0x15C = `.ymo` file +0x7C / +0xCC / +0x11C; see [`ymo.md`](ymo.md)) and loads each as
`"<the model's directory><name>.z"` through `col_load` (`src/gres.c`, `FUN_004eb2c0`) into a collision part:

| `.ymo` +  | shipped suffix | part (GoMesh +) | collision object | cast flag | absent / failed |
|---|---|---|---|---|---|
| 0x7C  | `__S` | +0x438 | `col_c` (+0x440) | `cast_c` +0x2C0 | name set but the file fails: RuntimeError `go_mesh.cpp` 137 |
| 0xCC  | `__W` | +0x424 | `col_b` (+0x42C) | `cast_b` +0x2C1; also `0x579944` (`g_map_z`) = 1 | ignored |
| 0x11C | `__C` | +0x410 | `col_a` (+0x418) | `cast_a` +0x2C2 | ignored |

An empty name loads nothing. Measured over the 424 `.ymo`: 245 name all three, 6 only `__W` / `__C`, 2 name `__S`,
`__W` and a bare `".yco"` (→ `<dir>.yco.z`, absent: no `__C` — `mapobj\asiba_02`, placed 17 times in s_2007 / s_2008 /
s_9011), 171 none. The suffix is a naming convention only: the engine knows a set by its slot.

## 2. What each set is to the engine

Each query runs over every live GoMesh with that set's cast flag and `collides` (+0x2BC), the segment taken into the
mesh's space (`world_inv`), its octree's leaves collected, the triangles tested (`src/gcast.c`).

- **`__C` = the actors' collision** (`col_a`): `ray_cast_a` (`FUN_00437aa0`) and the sphere sweep `sweep_meshes`
  (`FUN_00437020`). `actor_move` (`src/gactmove.c`, `FUN_0044a810`): the ground ray (what an actor stands on: its
  ground height, normal, ground kind), the ceiling ray while rising, and the sweep that slides the actor along walls.
  The AI's line-of-sight and ledge / wall probes (`src/gai.c`, `src/genemy_c.c`, `src/genemy_e.c`, `src/genemy_f.c`,
  `src/gboss5.c`), a few GoXx (`src/gxx.c`, `src/gxx2.c`). **It is the walkable floor and the walls.**
- **`__S` = the scene surface** (`col_c`): `ray_cast_c` (`FUN_00437bd0`), `sweep_meshes_c` (`FUN_00437220`) and the
  decal query (`mesh_decal` `src/gshadow.c` `FUN_0048ece0`). Shadows are projected onto it (`shadow_decal`
  `FUN_00431990`, `decal_tris` `FUN_00430bc0`); effects, particles and GoXx bounce off / land on it (`src/gxx.c`,
  `src/gxx17.c`, `src/gxx2.c`, `src/gparticle.c`, `particle_sweep` `src/gupdate.c` `FUN_0048fe50`, `src/genemy_f.c`
  projectiles, `src/gboss4.c`); the lens flare's occlusion (`src/gxx.c`); and an actor's **tone**: `actor_move` casts
  down at `__S` and mixes that triangle's corner colours (§3 +0x56) at the `__C` hit's barycentrics. The AI's return
  path test (`src/gaistep.c`) also uses it.
- **`__W` = water surfaces** (`col_b`): `ray_cast_b` (`FUN_00437970`). Loading one sets `g_map_z` = 1 ("the map has
  water"), which turns on the per-sub-step water probe of every actor (`water` in `src/gacttick.c` `act_tick`
  `FUN_0044b810`: a ray up 50 from the feet; depth > 1.1 under, 0.35..2 wading: splashes, ripples, bubbles, wet prints;
  the footstep table's entry 3 while wading), floating items (`src/gxx.c`), splashes (`src/gxxnew.c`), boss probes
  (`src/gboss4.c`), the locus (`src/glocus.c`), and the shadow's alpha × 0.72 (`src/rlocus.c`).

## 3. File layout

Little-endian; parsed by `col_parse` (`src/gres.c`, `FUN_004eb110`), the triangles copied verbatim (96 bytes each,
`gtri` in `src/gcast.h`), the tree by `coct_load` (`FUN_004eaef0`).

Header (28 bytes):

| off | type | field | reader |
|---|---|---|---|
| 0x00 | u32 | `"YCO\0"` (0x004F4359) — else 0x80FF0001 | `col_parse` |
| 0x04 | u32 | version 1 — else 0x80FF0003 | `col_parse` |
| 0x08 | u32 | n, triangles | `col_parse` |
| 0x0C | u32 | = the octree's node count (all 593) — copied to tree +0x10, **unread** | `col_parse` (copy only) |
| 0x10 | u32 | 10 in every file — copied to tree +0x04, **unread** | (copy only) |
| 0x14 | f32 | 1.0 in every file — tree +0x08, **unread** | (copy only) |
| 0x18 | u32 | 8 in every file (the deepest node measured: depth 8) — tree +0x0C, **unread** | (copy only) |

Triangle (96 bytes, `gtri`):

| off | type | field | reader |
|---|---|---|---|
| +0x00 | f32[3] | corner 0 | `tri_has_point` `FUN_004ccb80`, `ray_tri` `FUN_004e8140`, the sweep `FUN_004cd810` |
| +0x0C | f32[3] | corner 1 | same |
| +0x18 | f32[3] | corner 2 (also the plane's point) | same |
| +0x24 | f32[3] | unit normal = unit((v0 − v1) × (v1 − v2)) | `plane_ray` `FUN_004cc9e0`, `tri_has_point`, the sweep |
| +0x30 | f32 | d = −n·v2 | `plane_ray` |
| +0x34 | f32 | len = \|(v0 − v1) × (v1 − v2)\| (twice the area) | the sweep (`tri_scale` `FUN_004cca70`, contact planes) |
| +0x38 | f32[3] | centre = the corners' mean | the sweep (`FUN_004cd810`: a contact plane's side test) |
| +0x44 | f32 | the corners' highest y (measured: all but rounding) | `decal_tris` `src/gshadow.c` `FUN_00430bc0` (the shadow's height window) |
| +0x48 | 12 bytes | zero in every triangle — **unread** | — |
| +0x54 | u8 | the cast's visited mark (runtime; 0 in the files) | written / tested by `cpairs_ray` `FUN_004cd0e0`, `decal_tris` |
| +0x55 | u8 | **surface kind** (`__C`: 0..14; `__S` / `__W`: always 0) → the actor's `ground_kind` (+0x57D) | `actor_move`; `act_step_se` `src/gacttick.c` `FUN_0044b710` (footstep sound table index; above 14: 0), `act_tick` (8: grey footprints), the player's state `src/gplstate.c` (10: slippery, blend 0.35); `src/genemy_f.c` (a warp ray stops on a non-zero kind) |
| +0x56 | u16[3] | the corners' colours, RGB565 (all three 0x8410: neutral, tone 0) | `actor_move` (from the `__S` triangle) |
| +0x5C | u32 | an ascending number: the triangle's index (403 files), the index + a constant (119), ascending with gaps (71) — **unread** (copied by `tri_scale`) | — |

Octree, after the triangles: nodes in pre-order, each 0x48 bytes read whole (`coct_node`, `src/gres.h`; the casts' view
`gcnode`, `src/gcast.h`) followed by its `ntri` u32 triangle indices:

| off | type | field | reader |
|---|---|---|---|
| +0x00 | f32[6] | box min x, y, z, max x, y, z | `cnode_ray` `FUN_004e9810` (`cbox_seg` `FUN_004e9090`), the sweep, `cnode_decal` `FUN_004e99f0` (`cbox_grown` `FUN_004e98b0`) |
| +0x18 | u32 | ntri: > 0 a leaf | `coct_load`, the casts |
| +0x1C | u32 | 0 in the file; becomes the index block's pointer (index i → tris + 96 i) | `coct_load` |
| +0x20 | u32 | the node's 1-based pre-order number — **unread** | — |
| +0x24 | u8 | its depth — **unread** | — |
| +0x25 | u8 | its octant in the parent (bit 0 x, 1 y, 2 z above the parent's centre) — **unread** | — |
| +0x26 | u8 | nchild: the casts walk child[0..nchild) | `cnode_ray`, the sweep, `cnode_decal` |
| +0x27 | u8 | 0 — **unread** | — |
| +0x28 | u32[8] | child slots: non-zero = a child follows (pre-order); the loader reads every non-zero slot | `coct_load` |

In every file the non-zero child slots are exactly the first `nchild`, and leaves have no children — so the loader's
"any non-zero slot" and the casts' "first nchild" agree on the shipped data.

## 4. Transform

The sets are in the model's space; the casts take the segment into each mesh's space with GoMesh +0x1A0 (`world_inv`;
`identity` +0x2C3: as is) and the hit back with its world matrix (`ray_hit_to_world` `FUN_004376b0`). The world matrix
= scale × yaw-pitch-roll × translation from the `.sob` record (see [`sob.md`](sob.md)).

## 5. Results over the shipped data (2026-11-29)

`python3 tools/formats/yco.py --check` (16 workers, ~11 s): 594 names, **593 parse, 0 structural failures**, 2,989,077
triangles; 248 `__S`, 93 `__W`, 252 `__C`. One entry does not unpack: `MAP\S_90\S_9021\S_9021__W.YCO.Z` is all zeros
([`archive.md`](archive.md) quirk; s_9021 is a debug map). Header 0x10..0x18 = (10, 1.0, 8) in all; 0x0C = node count in
all. Max depth 8, max leaf 770 triangles; every triangle is in some leaf; no index out of range.

Outliers: 206 degenerate triangles (zero area; `__C` 12 files, `__S` 8); 1 normal off its corners' cross product
(one `__C` file); 2,223 leaf triangles lie outside their leaf's box by more than 1e-3 (27 files) — a cast then misses
them where they stick out. +0x44 ≠ the highest corner y beyond 1e-4: none. Kinds in `__C`: 1 × 297,940, 2 × 53,467,
9 × 33,348, 6 × 15,546, 0 × 8,984, 7, 8, 5, 3, 4, 10..14 rarer; `__S` / `__W`: 0 only. Colours: read only from `__S` triangles (`__C` / `__W`
colours are unread); `__S` 40 % neutral.

**Felghana** (`DIORAMA_GAME=<its dir>`): 585 files, all parse (268 `__S`, 30 `__W`, 287 `__C`; 2,404,624 triangles; max leaf
255), same header values. Difference: leaf lists hold triangles far outside the leaf's box, in y only (534,257 of
2,633,739 references in `__C`); every `__C` triangle is still in a leaf it meets. 440 degenerate, 4 normals off.

## 6. Against ys-rendering

- Meanings: "`__s` walkable, `__w` walls, `__c` camera" — the engine: `__C` floors and walls for actors, `__S` the
  shadow / effect / tone surface, `__W` water.
- Header 0x0C "spatial_cell_count" is the octree's node count; 0x10..0x18 are unread by the engine.
- Triangle: +0x34.. is not a bounding box: +0x34 len, +0x38 centre, +0x44 max y, +0x48 zero; no u32 "surface_flags" at
  +0x48 — the kind is the byte +0x55, the colours +0x56, the index +0x5C.
- The tail is an octree of 0x48-byte nodes with index lists, not one AABB and a grid.
