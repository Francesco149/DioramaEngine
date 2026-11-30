# Save files (`ys6_NN.nacci`)

> Source: the port of the save / load / summary / delete functions (`src/gsave.c`: `FUN_0043c3d0`, `FUN_0043ca80`,
> `FUN_0043c740`, `FUN_0043c2c0`), verified by rhost hybrid 2026-11-24 (the port's written files hash equal to retail's
> over the 15-scenario corpus). NN = page × 8 + slot (00..63), in the save directory (`0x4c72b0`: AppData, or the game dir
> with `UserProfileHere=1`). Steam / GOG cloud copies (when present) hold the same bytes.

The file is exactly **0x96C bytes**: the game block (`0x579818`, 0x96C bytes) with its first 0xB4 bytes used as the header.
Little-endian.

| offset | content |
|---|---|
| 0x00 | magic `0x00367359` ("Ys6\0") |
| 0x04 | version 4 (3 accepted: 0x954-byte files without the flags block +0x954..+0x96B; a load zeroes them and sets flag 0) |
| 0x08 | size 0x96C (0x954 accepted) |
| 0x0C | header seed |
| 0x10 | header CRC-32 over the **enciphered** bytes 0x30..0x5F (0x30 bytes) |
| 0x14 | 3 random dwords, never read |
| 0x20 | 16 bytes `(o'-`o)Nacci,Thx` (plain; .rdata 0x52ffb8 holds them enciphered, seed 0xF4BC6579) |
| 0x30..0xB3 | enciphered with the header seed; plain 0x30..0xA3 = the summary (`rm_saveinfo` +0..+0x73, below) |
| 0xA4 | body seed |
| 0xA8 | body CRC-32 over the **enciphered** body 0xB4..0x96B (0x8B8 bytes; version 3: 0x8A0) |
| 0xAC | 0 |
| 0xB0 | random dword, never read |
| 0xB4..0x96B | the game block from +0xB4, enciphered with the body seed |

Summary (plain, file offsets): 0x30 a 0 byte (then leftover block bytes); 0x34 level; 0x38 / 0x3C / 0x40 HP / max HP / Exp
(float → int, truncated); 0x44 gold; 0x48 difficulty + 1; 0x50 Catastrophe; 0x54 a copy of block +4 (a read replaces it
with the file's version: 3 tints the slot); 0x60 `MM/DD/YYYY`; 0x6B `hh:mm:ss`; 0x74 the place's name (0x30 bytes, from
0x577d10).

- **Tool:** `tools/formats/nacci.py show|patch` (decode / encode keeping the seeds: byte-identical on every save in the corpus;
  rhost's `{"save_patch"}`). The body's difficulty: block +0x414 = pstate 0x579c2c (0 Normal, 1 Hard, 2 Nightmare; the
  load derives 0x57a144 from it, gload.c); Catastrophe block +0x7FC = 0x57a014.
- **Cipher:** `nnk_encrypt` / `nnk_decrypt` (`src/nnk.c`): seed ×= 15625 per byte, byte ± (seed >> 16).
- **Seeds:** `0x4e5a30(11, 21)` — CRandom draws until one has 11..21 bits set (`random_bits`).
- **CRC:** CRC-32 (IEEE, reflected 0xEDB88320, init and final ~0; `crc32_of` = zlib's crc32).
- **Errors** (the summary's status / the load's result): 0x80FF0003 version mismatch, 0x80FF0006 corrupt (CRC).
- The save sets live HP to max HP before copying the block (permanent). The load caps gold to 999,999 only within
  (999,999, 9,999,999]; it rebuilds the entrance record from the continue point (quirk #73).
