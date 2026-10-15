# Sprite-animation archives — `data\ani\NAME.aia` (`.z`-packed)

> **Status:** verified against `ys6_win_dx9.exe` (IDA, dx9 VAs) and against every shipped `.aia`
> (`tests/test_ani.c`; rhost shadows of the loader and the decoder on the corpus)  \
> **Last verified:** 2026-10-15  \
> **Lead:** none (ys-rendering does not cover it). Port: `src/ani.c` (load, lookups), `src/image.c`
> (RLE decoders, clears), `src/rani.c` (the texture object).

Retail source file name (assert string): `.\gfx\ani_dat.cpp`. Users: GoWndText's face (`0x49e040`),
ChannelSubObj's sprites (`0x4023c0` …), actor / entity animation setup (`0x4042c0`, `0x449b20`, …).

## Names and the table — `FUN_00401cd0`
239 archives by id; names `.data 0x557000` (`c_NNN`, `m_NNN`, `f200`…`f800` = the faces from id 154). The
table `0x57a1d8` holds one 32-byte record per id (ctor `0x4010a0`: id −1, the rest 0; static init
`0x529970`). `0x401cd0(id)` loads on first use (a negative status throws, line 429), then sets the
record's `used` byte; the map change's sweep `0x4405c0` frees records not used since.
29 names are not shipped (`c_000`–`c_050`, `m_000`–`m_050`, `m_099`, `c_120`–`c_122`, `c_131`–`c_133`, `c_230`,
`c_320`, `c_790`, `f440`, `f500`, `f530`, `f740`, `f780`, `c_980`, `c_990`): asking for one throws.
Right after loading, archive 48's frames get `+0x08 = 0.3f` and archive 42's `+0x14 = −20.0f`.

## Load — `FUN_00401540` (thiscall on the record, `retn 4`)
- Path: with `renderer.LowResoTexture` (`0x5da362`) first `data\ani\l\NAME.aia.z` if the OS file
  exists (`0x4c1cf0`: `CreateFileA` on the real file system, not the archives — inside the archives it
  never does), else `data\ani\NAME.aia.z`; unpacked by `0x4c1f00` (`.Z`, `archive.md`).
- Not found: `0x80FF0009`. The bytes are copied into a `new[]` block (kept in the record), the scratch
  block released.
- `version != 0x140`: `0x80FF0003` (the block stays allocated, unreferenced on the throw path).
- Without 32-bit textures (`0x5da31b` = 0) every palette dword becomes `0xF000 | R>>4<<8 | G>>4<<4 | B>>4`
  of its top nibbles (alpha forced F; the frames' alpha comes from the streams).

| off | type | field |
|---|---|---|
| 0x00 | u32 | unread |
| 0x04 | u16 | version `0x140` |
| 0x06 | u16 | flags — bit 0: paired frames (two per step, `0x401120`; GoWndText creates a second texture) |
| 0x08 | u32 | `npal` — palettes, 256 ARGB dwords (1 KiB) each |
| 0x0C | u32 | `nent` — entries |
| 0x10 | u32 | `nframe` — frames |
| 0x14 | u16 × 2 | the texture's width, height (every face: 256 × 128) |
| 0x18 | f32 | scale (the texture object's `w × scale`, `scale × h`) |
| 0x1C | u32 | unread |
| 0x20 | ent[nent] | 16 bytes: `{i32 id; u32 first frame; u32 directions; u32 frames per direction}` |
| … | frame[nframe] | 32 bytes: `{u32 stream offset; u16 palette; u16; f32 +0x08; u32; u32; f32 +0x14; u16 x0, y0, x1, y1}` |
| … | pal[npal] | 256 dwords each |
| … | streams | RLE, addressed by the frames' offsets |

The record's fallback entry (`+0x18`): the first entry with id 0; an archive without one (1 shipped)
keeps the record's 0 (entry 0).

## Lookups
- `FUN_004010e0` (thiscall, `retn 4`): the entry with `id`, else the fallback. **Callers keep ECX
  across it** (`0x401120` reads the record through ECX after the call — the function leaves ECX alone).
- `FUN_00401120` (thiscall, `retn 0Ch`): `(id, dir, k)` → frame index: `dir ≥ ndir` → `dir % ndir`;
  `k ≥ nframe` → `nframe − 1`; `first + 2·(nframe·dir + k)` paired, else `nframe·dir + first + k`.

## RLE frames — `FUN_00401960` (32-bit) / `FUN_00401ab0` (16-bit)
Decoded into the frame's rectangle `[x0, x1) × [y0, y1)` of the texture (`0x401ef0`, after clearing the
previous frame's rectangle: `0x4c24c0` / `0x4c4750`). Per row, big-endian u16 run headers until the row's
pixel count reaches the width (signed compare; a run may overshoot — the next row then starts at the
next pitch regardless):

| header | run |
|---|---|
| bit 15 set | `n & 0xFFF` palette indices (1 byte each): the palette colour |
| bit 14 set | `n & 0xFFF` pairs (alpha, index): 32-bit `pal & (alpha << 24 | 0xFFFFFF)`; 16-bit the alpha byte's high nibble over the palette's low 12 bits |
| else | `n` (14 bits) pixels skipped (left as cleared) |

The 16-bit literal pairs are stored as one dword `(pal[second] << 16) + pal[first]`. Empty frames
(8,391 of 46,184; zero-width or zero-height) may point at the streams' end.
