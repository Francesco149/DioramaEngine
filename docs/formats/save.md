# Save files (`ys6_NN.nacci`; Felghana `ysf_NN.nacci`: last section)

Checked 2026-12-23: 168 Ys VI and 43 Felghana saves (rhost profiles) decoded by this page, CRCs, header and summary
fields; Felghana's header writer against `0x420d20`'s pseudocode. Version 3 from the load `0x43ca80` (no such file seen). Open: Ys VI's offsets
against the exe (port, hash-equal over the corpus); 5 older files in `$DIORAMA_EPHE/saves`, writer unknown, fail the header CRC.

A save slot: one file holding the game's whole persistent block (level, flags, items, place), behind a header the save
list is drawn from. Written by the save menu, read by the load menu; both parts enciphered and CRC-checked.

> Source: the port of the save / load / summary / delete functions (`src/gsave.c`: `FUN_0043c3d0`, `FUN_0043ca80`,
> `FUN_0043c740`, `FUN_0043c2c0`), verified by rhost hybrid 2026-11-24 (the port's written files hash equal to retail's
> over the 15-scenario corpus). NN = page × 8 + slot (00..63), in the save directory (`0x4c72b0`: Saved Games\FALCOM, or the game dir
> with `UserProfileHere=1`). Steam / GOG cloud copies (when present) hold the same bytes.

The file is exactly **0x96C bytes**: the game block (`0x579818`, 0x96C bytes) with its first 0xB4 bytes used as the header.
Little-endian.

| offset | content |
|---|---|
| 0x00 | magic `0x00367359` ("Ys6\0") |
| 0x04 | version 4 (3 accepted; its body CRC is shorter, +0xA8). The size at +0x08 may be 0x96C or 0x954 with either version: 0x954 = no flags block +0x954..+0x96B, the load zeroes those flags and sets flag 0 |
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
(float → int, truncated); 0x44 gold; 0x48 difficulty + 1; 0x50 Catastrophe; 0x54 a copy of block +4 (0 in every save seen;
a read replaces it with the file's version: 3 tints the slot); 0x60 `MM/DD/YYYY`; 0x6B `hh:mm:ss`; 0x74 the place's name (0x30 bytes, from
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

### Two fields depend on the graphics settings (retail's own behaviour)

- **Cloud scroll** `0x5799a0` / `0x5799a4` (+0x188 / +0x18C, `gvisit.unk_9a0` / `unk_9a4`): advances only with CloudVS (0x438ba1).
- **Lantern's strength** `0x57999c` (+0x184, `gvisit.lantern`), dark maps (Limewater Cave): 0x438230 takes it toward 1 with
  PointLightVS (0x438942 → 0x438a2c), sets 0 without (0x43909e).
- Proof (2026-12-22, every Ys VI scenario's saves before / after the base ini got the options): 1,705 of 1,730 equal; 20 differ only
  in +0x188..+0x18F, 5 only in +0x184..+0x187 (0.0 → 1.0), each with the body CRC. `noshader-leg-08` / `-17b` (options off): every
  save = the old `leg-08` / `leg-17b`.

## Felghana (`ysf_NN.nacci`)

> Source: `ysf_win_dx9.exe` 0x420d20 (save), 0x4213e0 (load), 0x4218c0 (summary), disassembly + runs 2026-12-22. Port: `src/ysf/ysave.c`.

Exactly **0x1C28 bytes** = the game block `0x5c4118`; file offset + 0x5c4118 = the global. Cipher, CRC-32 and `random_bits(11, 21)` as
Ys VI. Header 0xBC bytes; **CRC and seed swapped against Ys VI** (0x0C / 0x10). One version, one size.

| offset | content |
|---|---|
| 0x00 / 0x04 / 0x08 | magic `0x00337359` ("Ys3\0") / version 1 / size 0x1C28 |
| 0x0C | header CRC-32 over the enciphered 0x30..0x5F |
| 0x10 | header seed |
| 0x14 | 3 random dwords, never read |
| 0x20 | the 16-byte tag, plain |
| 0x30..0xBB | enciphered with the header seed; 0x30..0xAB = the summary (124 bytes) |
| 0xAC / 0xB0 | body seed / body CRC-32 over the enciphered 0xBC..0x1C27 (0x1B6C bytes) |
| 0xB4 / 0xB8 | 0 / random dword, never read |
| 0xBC..0x1C27 | the block, enciphered with the body seed |

Summary: 0x34 level, 0x38 HP, 0x3C MP, 0x40 max HP, 0x44 max MP, 0x48 Exp (floats truncated), 0x4C gold, 0x50 difficulty + 1, 0x54 the
block's own dword, 0x58 Easy, 0x5C Very Easy, 0x60 Inferno (flags), 0x64 play time in 1/60 s, 0x68 `MM/DD/YYYY`, 0x73 `hh:mm:ss`,
0x7C the place's name (from 0x593744). The save refills HP and MP live first.

Body (block offset = VA): +0x19C / +0x1A0 cloud scroll (below), +0x1A4 its scale, +0x1A8 / +0x1AC its rates; +0x264 max HP `0x5c437c`,
+0x268 HP, +0x26C max MP, +0x270 MP, +0x280 Exp (all f32); +0x294 gold, +0x298 level, +0x152C Easy `0x5c5644`, +0x1530 difficulty
`0x5c5648` (0 Normal, 1 Hard, 2 Nightmare), +0x1578 Raval, +0x1610 play frames `0x5c5728`, +0x1618 Inferno, +0x1620 Very Easy `0x5c5738`.

### +0x19C..+0x1A3 depends on the graphics settings (retail's own behaviour)

- **Field:** `0x5c42b4` / `0x5c42b8`, the cloud shadow's texture scroll (Ys VI `0x5799a0` / `0x5799a4`, `gvisit.unk_9a0` / `unk_9a4`).
- **Writer:** `game_update` 0x41aa10, 0x41b5e3..0x41b634: `if (scale 0x5c42bc && CloudVS 0x596149) { if (!paused 0x59373b) scroll += rate × dt; … }`,
  rates 0.0005 / 0.00015. The scale comes from script opcode 228 (0x4b7ebd; 0.01 in leg-01). `0x596149` = ini WindVS **and** CloudVS (0x512e80).
- **Read** only there, copied to `0x6064d8` → vertex shader constant c3 (0x51cbd0, 0x522c10). No game logic reads it: cosmetic.
- **Not garbage:** a map change zeroes it (0x422470), the load copies it back, the map entry right after zeroes it again (leg-02: loaded
  f588, 0 at f589).
- **Proof:** leg-01, options off / on: script writes the scale at f35614 in both; the scroll's first non-zero write is f35614 with them
  on, never with them off. End state (f53397): the whole block differs in these 8 bytes only. `CloudVS=0` alone, the rest on, gives the
  options-off hashes of leg-01's two saves and leg-05's No.07.
- All 12 scenarios' saves, before / after `ysf_win.ini` got the options: equal, or only these 8 bytes + the body CRC.
