# Models (`.ymo`)

Checked 2026-12-23: `tools/formats/ymo.py --check` parses all 424 (Ys VI) and 491 (Felghana) by this page to the last byte;
header and section order against `FUN_004e7910`. Motions, materials and keys from their readers (`0x4e8850`, `0x4e3e80`, `0x4e3250`). Open: motion +0x14.., material +0x10 / +0x94 on after the names, submeshes.

A model: a skeleton of nodes, meshes (vertex and index buffers), materials naming textures, animation tracks, attachment
points. Characters, map rooms, map objects and effect meshes are all `.ymo`; a map's collision files are named in its
header. Little-endian, `.z`-packed in the archives.

Port: `src/gmodel.c` (`FUN_004e7910` parse, `FUN_004e6b60` model, `FUN_004e7750` track, `FUN_004e6520` node,
`FUN_004e6b00` point, `FUN_004e6400` material textures), rhost hybrid. The loader's context is `rmesh_ctx` (0x1F0 bytes).

## Header (0x170 bytes, copied to context +0x40)

| off | type | name | meaning |
|---|---|---|---|
| 0x00 | u32 | magic | `"YMO\0"` (0x004F4D59), else 0x80FF0001 |
| 0x04 | u32 | version | 9, else 0x80FF0003 |
| 0x14 | u32 | materials | count |
| 0x18 | u32 | motions | count |
| 0x1C | u32 | models | count |
| 0x20 | u32 | nodes | count |
| 0x24 | u32 | tracks | count |
| 0x2C | u32 | points | count |
| 0x38 | u32 | flags | 0 or 1; bit 0: a wave pair ends the file |
| 0x7C, 0xCC, 0x11C | char[80] × 3 | collision names | read by GoMesh's set-up (`mesh_setup` `FUN_0048f1c0`): the `__S` / `__W` / `__C` sets, [`yco.md`](yco.md) |

The loader reads nothing else. Values met: +0x08 0xFFFE0000 / 0xFFFE0101; +0x0C 0xFFFF0000 (all); +0x10 0 / 1; +0x28
0 / 1 / 2 / 4; +0x30 0; +0x34 0..120 (Felghana: to 460).

## Sections, in file order

| what | size | layout |
|---|---|---|
| motions | 64 each | u32 first key, count; +0x08 i32 at the end: −1 hold, −2 from its other end again (a loop), else the next motion; +0x0C f32 speed, +0x10 blend rate |
| materials | 0x184 each | +0x00 flags, +0x04 colour factor RGB, +0x08 render-mode bits, +0x0C f32 alpha, +0x18 f32[4] shader constant c2, +0x28 / +0x48 its waves (what each flag does: `docs/findings/renderer-state.md`); +0x94 char[80] × 3 texture names: one starting with `.` is kept whole, else its basename joins the model's directory (`rc_tex_load`) |
| nodes | 240 each (0x170 in memory) | below |
| models | variable | below |
| tracks | variable | char[8] node name; u32 key counts at +0x08 combined, +0x0C scale, +0x10 rotation, +0x14 position, +0x18 matrix; 28 bytes. Then matrix keys (80 each); else combined (44); else scale (16), rotation (20), position (16), in that order. A key: combined = f32 time, scale[3], quaternion x y z w, position[3]; the separate ones = the value, then the time; matrix: time at +0x40. Matrix keys occur in no shipped file |
| points | 52 each | char[8] name; +0x08 u32 × 3; +0x14 f32 × 3 (the last two: pull, on); +0x20 u32 |
| wave pair | 8, flag bit 0 | two f32 for the water shader |

Node record: +0x00 / +0x08 / +0x10 / +0x18 / +0x20 char[8] name, child, next, parent, model name; +0x30 the local matrix
(→ node +0x80); +0x70 a second matrix (→ node +0x00); +0xB0 base position, +0xBC scale, +0xC8 position (f32 × 3 each),
+0xD4 rotation quaternion; +0xE4..+0xEF zero in every node, unread.

Model record:

| part | layout |
|---|---|
| header, 96 bytes | +0x00 f32 × 10 bounds; u32 +0x40 submeshes, +0x44 vertex streams, +0x48 index buffers, +0x4C bones per submesh, +0x50 vertex-shader base, +0x54 bone names; +0x58 char[8] name |
| bone names | 8 bytes each |
| submeshes | 32 bytes each, each followed by its bone slots (u32 each) |
| vertex streams | all descriptors (32 bytes: +4 count, +8 FVF, +0xC stride), then each one's count × stride bytes |
| index buffers | the same; +8 the D3DFORMAT (101, 16-bit, in every file) |

FVF met: 0x1D2, 0x152, 0x142, 0 (all skinned models and some rigid ones); Felghana also 0x1C2. The model's kind: 106 with
bone names, else from stream 0's FVF (0x152 → 0x49, 0x42 → 1, 0x142 → 0x11, 0x1C2 → 3, 0x1D2 → 0x1A). A failed
`Create*Buffer` does not advance the data pointer (the rest of the parse shifts: retail quirk).

## Against `../ys-rendering`

Header 0x24..0x44 are not bounds (0x24 tracks, 0x2C points, 0x38 flags); motions are 64 bytes, not 68; node names are 8
bytes with the parent at +0x18; the collision names are not at +0x78; its mesh layout does not match the model records.
