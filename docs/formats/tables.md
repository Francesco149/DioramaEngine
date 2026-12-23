# Boot-time data tables (`data\misc\*.dat`, the effect lists)

Checked 2026-12-23: `tools/formats/tables.py --check` over every table and `.ef2` of both games; `castinfo` offsets against
`actor_init` `FUN_00449d20`'s pseudocode. Open: the `enemyinfo` / `invinfo` fields not named below (not traced, not
claimed unread).

The game's number tables: actor kinds, enemy stats, items and prices, level curves, and the effect (particle) lists.
Stored as `data\misc\*.dat` and `data\effect\eft\*`; fixed-size records behind a small header.
Read once at boot; `.ef2` effect definitions as their lists name them. Readers: `src/gdata.c`.

## 1. The scenario tables — `scn_data_load` (`src/gdata.c` `FUN_00440c00`)

Five `.dat[.z]` files under `data\misc\`, one header each (16 bytes): +0x00 u32 0x5AD9882A and +0x04 u32 0x0013F7B8
(the same in all five; copied to dead locals: **unread**), +0x08 u32 record size — must equal the engine's (else
RuntimeError `g_scn_data.cpp:100`, 0x80FF0003; missing file: the same line, 0x80FF0009), +0x0C u32 count.

| file | record | count | destination | record struct |
|---|---|---|---|---|
| `castinfo.dat` | 0x80 | 166 | `new[]` `0x578bf0`, count `0x577cec` | `gakind` `src/gactnew.h` (§2) |
| `enemyinfo.dat` | 0x108 | 70 | `new[]` `0x578a9c`, count `0x577ce4` | `gai_rec` `src/gai.h` (+0x90 the move terms → `gai.mv`, +0xB0 the hover terms → `gai.hv`, `FUN_00453b00` / `FUN_00453b30`; stats, `0x42f5e0`: +0xC8 / +0xCC / +0xD0 / +0xDC f32 HP / STR / DEF / Exp exponents (the Lv1..60 curve × 2^((x − 50)/20)), +0xD8 likewise (another curve), +0xE8 i32 level; the rest not traced here) |
| `invinfo.dat` | 0xB8 | 73 | copied over the static `0x57dc08` (no count kept, unbounded) | `pitem` `src/pstats.h` (+0x00 name, +0x20 price, +0x24 power, +0x28 param; the rest not traced here; +0x14..+0x1F, +0x2C..+0x33 zero) |
| `gameinfo.dat` | 0x150 | 1 | copied over `0x578aa0` (unbounded) | `pcurve` `src/pstats.h` (the status curves) |
| `eex.dat` | 0x40 | 18 | `new[]` `0x578a98`, count `0x577ce8` | boss stats (`0x446af0`): f32 +0x00 HP, +0x04 STR, +0x08 DEF, +0x0C, +0x10, +0x14 Exp exponent; i32 +0x18 level; +0x1C..+0x3F zero. Hard / Nightmare factors in the exe (`0x530c34`..) |

## 2. `castinfo.dat` — the actor kinds (`gakind`, 128 bytes)

Looked up by name (`kind_find` `src/gactnew.c` `FUN_00440ac0`, `strcmp`: case-sensitive) from the `.sct` placements
and scripts; applied by `actor_init` (`src/gactnew.c` `FUN_00449d20`) and its callers (`map_place` `FUN_0043f670`,
`player_place` `FUN_0043f4a0`).

| off | type | field | reader |
|---|---|---|---|
| +0x00 | char[0x30] | name (`"CAST_NONE"` first, `"CAST_ADOL"` at 13) | `kind_find` |
| +0x30 | f32 | collision radius → coll.r | `actor_init` |
| +0x34 | f32 | radius × 0.9 → radius | `actor_init` |
| +0x38 | f32 | base + 0.075 → +0x408 (the feet's offset, e.g. the water probe) | `actor_init` |
| +0x3C | f32 | shadow size | `actor_init` |
| +0x40 | f32 | cull radius (`rs_frustum_sphere`, `src/gactdraw.c`) | `actor_init` |
| +0x44 | f32 | hover → +0x4D8; > 0: no gravity (+0x46F) | `actor_init` |
| +0x48 | f32 | speed | `actor_init` |
| +0x4C | f32 | knock-back factor | `actor_init` |
| +0x50 | f32 | jump speed | `actor_init` |
| +0x54 | f32 | centre height (the volume's centre above pos) | `actor_init` |
| +0x58 | f32 | collision half-height → coll.h | `actor_init` |
| +0x5C | i32 | cylinder (non-zero) or sphere → coll.cyl | `actor_init` |
| +0x60 | i32 | kind = the record's own index (all 166) → +0x164; 13 the player | `map_place`, `player_place` → `actor_init` |
| +0x64 | i32 | state (the update's state) → +0x160 | same |
| +0x68 | i32 | the motion `.aso` index → +0x3A8 | same |
| +0x6C | i32 | side → the volume's flags (2 the player, 4 / 16 enemies, 0 `CAST_NONE`) | same |
| +0x70 | u32 | live count — runtime (`actor_init` +1, `0x448ed0` −1, `map_load` zeroes it); 0 in the file | `actor_init`, `map_load` `src/gload.c` |
| +0x74 | i32 | HP: max HP / HP, STR = × 1.13, DEF = × 0.615, level (HP − 15) / 8 + 1 (≤ 60) | `actor_init` |
| +0x78 | 8 bytes | zero in every record; no named reader | — |

## 3. The effect lists — `src/gdata.c` (`0x427ed0`, `0x42a070`, `0x429dc0`)

Header 8 bytes: +0x00 u32 0 (else 0x80FF0003), +0x04 u32 count (efttex < 200, eftmesh ≤ 200, eftlist ≤ 256, else
0x80FF0004; missing: 0x80FF0009, RuntimeError `eft_new.cpp`), then count × 84 bytes `{u32 id; char name[80]}` (""
skipped; ids unchecked). efttex → image-name rows `367 + id` (`"data\\effect\\eft\\<name>"`); eftmesh → model rows
(`"data\\effect\\eft\\<name>.z"`); eftlist → each `<name>` with its extension replaced by `.ef2` loaded into effect `id`.
The `.ef2` container (header `"EF2\0"`, 5, 0x10, 1, the body size, npairs, n, 0; npairs × 2 bytes, n × 240-byte
templates, n × 0x91C-byte definitions with 17 key curves each): `src/gdata.c`'s header comment, which this doc does
not duplicate.

## 4. Results (`python3 tools/formats/tables.py --check`)

- The five `.dat`: record sizes 0x80 / 0x108 / 0xB8 / 0x150 / 0x40 = the engine's; counts 166 / 70 / 73 / 1 / 18; each
  file exactly 16 + size × count; the +0 / +4 magic dwords identical in all five.
- castinfo: kind = index in all 166; `CAST_ADOL` at 13; sides 4 × 91, 16 × 73, 2 × 1, 0 × 1; +0x70 and +0x78.. zero.
- efttex 175 records (ids 0..199), eftmesh 81 (6 empty names), eftlist 254 (ids 0..253, 6 empty names; every named
  `.ef2` present); 250 `.ef2`, every header and size consistent with the loader.
- `enemyinfo`: +0x00..+0x1F, +0x38, +0x48, +0xC4, +0xE4 and +0xEC.. are zero in every record.

## 5. Felghana

Same headers, magic dwords and record sizes except:
- `castinfo.dat`: records of **0x200** bytes (177; `CAST_ADOL` at 13); +0x60 = the index in 167, index + 10 in
  `CAST_C900`..`C990`; +0x78.. not all zero; sides 16 × 84, 4 × 79, 0 × 13, 2 × 1.
- Counts: enemyinfo 81, invinfo 90, gameinfo 1, eex 18; efttex 181, eftmesh 95, eftlist 256 (no empty names).
- `.ef2`: definitions are 0x924 bytes (key curves from +0x1A0, `0x410ce0`); 412 of 419 files; the other 7 have Ys VI's
  0x91C and none is in `eftlist`.
