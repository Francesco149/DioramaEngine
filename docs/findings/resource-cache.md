# The resource cache (textures, models)

> Source: `src/gcache.c` (`FUN_004dccd0` load, `FUN_004dc450` release, `FUN_004de640` / `FUN_004de6e0` the texture load),
> verified by rhost hybrid 2026-11-24. Checked 2026-12-23 against the disassembly; open: the texture-info fields, the vector's growth. Engine quirk #15 covers its never-written record bytes.

- **`0x5e64c8`**: a heap array of 2 vectors (`0x4dcc20`: `new[]` 0x34 bytes, count 2 at −4) — list 0 textures, list 1 models.
  **`0x5e64c0`** each list's id sequence (0..0xFFFFFF, wraps); **`0x5e64cc`** the last load's HRESULT (9 game functions read it).
- **Ids:** `((list | 0x40) << 24) + seq` (bit 30: never 0); lookups take the list from `id >> 24 & 0x3F`. `0x4dbef0` returns
  the first free id but bumps `seq` only on a collision.
- **A list** is VC9's `std::vector<rc_rec>` (`_SECURE_SCL`, 24 bytes: +0 aux (a 4-byte block pointing back), +0xC first,
  +0x10 last, +0x14 end); records in load order, appended; growth `cap + cap/2`; erase copies the tail down; every lookup
  linear (by name — `_stricmp` —, by id, by resource pointer).
- **`rc_rec`**, 136 bytes: +0 id, +4 the resource (`IDirect3DTexture9*` or the model context), +8 type (= the list), +9
  keep (2 = resident: only the purge `0x4dc250` frees it, at refs ≤ 1), +0xC refs (starts at `(keep == 2) + 1`), +0x10
  name[80], +0x60 the texture info (28 bytes: level-0 width / height, levels, usage, format, pool, the image's u16 width /
  height), +0x7C..+0x87 never written.
- **The texture path order** (`0x4de6e0`): `l\` (only with `LowResoTexture`), then `h\` (always), then the bare name; in `l\` and
  `h\` the `_c_` name first, only with `CompressedTexture`; each candidate as `.z`, then plain. Both kinds go through the
  engine's own DDS decoder first (`0x4f18e0`, for a plain file by `0x4f2350`; the texture: `0x4f1bd0`; DXT1 / DXT3 by device
  caps, no DXT5); D3DX is the fallback for what it refuses (`.z`: `D3DXCreateTextureFromFileInMemoryEx`, plain: `…FromFileExA`),
  never needed by the shipped data (`headless-devices.md` §2: 0 calls).
