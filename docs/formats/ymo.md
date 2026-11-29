# Models (`.ymo`)

> Source: the port of the model loader (`src/gmodel.c`: `FUN_004e7910` parse, `FUN_004e6b60` model, `FUN_004e7750` track,
> `FUN_004e6520` node, `FUN_004e6b00` point, `FUN_004e6400` material textures), verified by rhost hybrid 2026-11-24
> (~90 models a scenario loaded by the port, state = pure). Supersedes `../ys-rendering`'s layout where they differ (below).

A sequential little-endian image (usually inside an archive, `.z`-packed). The loader's context is `rmesh_ctx` (0x1F0 bytes).

1. **Header**, 0x170 bytes (copied to context +0x40): +0x00 magic `0x004F4D59` "YMO\0"; +0x04 version 9; +0x14 materials;
   +0x18 motions; +0x1C models; +0x20 nodes; +0x24 tracks; +0x2C points; +0x38 flags (bit 0: a wave pair at the end).
   Nothing else in the header is read by the loader. Three 80-byte collision names at +0x7C / +0xCC / +0x11C (context
   +0xBC / +0x10C / +0x15C; not +0x78 as ys-rendering has it) are read by GoMesh's set-up (`src/gwnddemo.c` `mesh_setup`
   `FUN_0048f1c0`): the `__S` / `__W` / `__C` collision sets, [`yco.md`](yco.md).
2. **Motions:** 64 bytes each (`ranim_seq`).
3. **Materials:** 0x184 bytes each (`rmaterial`); texture names at +0x94, 3 × 80 bytes — a name starting with '.' is
   kept whole, else its basename is joined to the model's directory (loaded through the resource cache, `rc_tex_load`).
4. **Nodes:** 240 bytes in the file, 0x170 in memory: +0x00 name (8), +0x08 child, +0x10 next, +0x18 parent, +0x20 model
   name; +0x30 the local matrix (→ node +0x80); +0x70 a second matrix (→ node +0x00); +0xB0 base position, +0xBC scale,
   +0xC8 position, +0xD4 rotation quaternion; +0xE4..+0xEF unread.
5. **Models**, variable length: a 96-byte header (+0x00 ten bounds floats, +0x40 submeshes, +0x44 vertex streams, +0x48
   index buffers, +0x4C bones per submesh, +0x50 vertex-shader base, +0x54 bone names, +0x58 name (8)); the bone names
   (8 bytes each); the submeshes (32 bytes, each followed by its bone slots, 4 bytes each); every vertex-stream descriptor
   (32 bytes: +4 count, +8 FVF, +0xC stride) then each stream's count × stride bytes; the same for index buffers (+8 the
   D3DFORMAT). The model's kind: stream 0's FVF, or 106 with bone names. A failed Create*Buffer does not advance the data
   pointer (the rest of the parse shifts: retail quirk).
6. **Tracks:** a 28-byte header (name 8, then key counts: combined, scale, rotation, position, matrix), then the keys —
   matrix keys 80 bytes; else combined 44; else scale 16, rotation 20, position 16, in that order.
7. **Points:** 52 bytes: name (8), three dwords, three floats (the last two: the pull and on values), one dword.
8. **Flag bit 0:** two floats, the water shader's wave pair.

Against ys-rendering: header 0x24..0x44 are not bounds (0x24 tracks, 0x2C points, 0x38 flags); motions are 64 bytes, not
68; node names are 8 bytes with the parent at +0x18; its mesh layout does not match the exe's model records.
