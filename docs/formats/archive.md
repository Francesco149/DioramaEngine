# Archive format — `.ni` index + `.na` payload (+ `.Z` entries)

Checked 2026-12-23: `tools/formats/gamefs.py --check` over every record of Ys VI's and Felghana's archives (every `.na` byte
in exactly one record, every `.Z` inflated); mount, lookup, read and unpack against the exe's pseudocode. Open: `FUN_004d3660`'s
path collapsing and the `.nu` files' purpose (no shipped name exercises the first; no reader for the second).

All of the game's files (maps, models, textures, scripts, sounds) sit in `release\*.na`, one blob per archive.
`*.ni` beside it indexes them: name, size, offset, the index enciphered. Most entries are zlib-packed (`.Z`).
The engine mounts them at start-up and every loader asks it for files by name.

Port: `src/nnk.c` (index, merge, lookup), `src/unpack.c` (`.Z`), `src/inflate.c`. Lead `../ys-rendering` §1: confirmed, but
its `file_id` is the name hash below and its `.Z` "CRC32" is unread. Retail source file names (from assert strings): `.\core\nnk_file.cpp`, `.\core\unpack.cpp`.

## Mount sequence — `FUN_004cff00` (engine subsystem startup)

The base dir comes from `a1[10]`; flag `a1[11]` = map the `.na` into memory.

| order | call | archive | on failure (string copied to the caller's error buffer) |
|---|---|---|---|
| 1 | `FUN_004d3450` | `data.ni` + `data.na` | `failed: release\data.? not found(1).` (and a thrown `RuntimeError` with a reinstall message) |
| 2 | `FUN_004d3850("data_1201")` | `data_1201.ni/.na` | `failed: release\data_1201.? not found(3).` |
| 3 | `FUN_004d3850("data_a00")` | `data_a00.ni/.na` | `failed: release\data_a00.? not found(3).` |
| 4 | `FUN_004d3850("data_us")` | `data_us.ni/.na` | `failed: release\data_us.? not found(2).` |

At most **4 slots** (`this+420` counter; `FUN_004d3850` returns `E_FAIL` at ≥4). The VFS
object is a singleton at `DAT_005db118` (set by `FUN_004d3450`).

`.nu` files (`data.nu`, …) are **never opened by the exe** (no format string or path builds
one): 20-byte records `{u32 hash; SYSTEMTIME}` (year, month, weekday, day, hour, minute, second, ms) —
one per `.ni` record, the same hashes; file timestamps (years 1998..2015). Ignore.

## `.ni` file — `FUN_004d2d80` (LoadNNKFile)

Whole file read into memory.

| off | type | field |
|---|---|---|
| 0x00 | u32 | magic `0x00494E4E` "NNI\0" — **not checked** |
| 0x04 | u32 | `count` — number of records |
| 0x08 | u32 | `names_size` — bytes in the name pool |
| 0x0C | u32 | `flags` — bit 0 set ⇒ throws `vfs::Startup: No incremental linking support.` |
| 0x10 | rec[count] | 16-byte records, **encrypted** |
| 0x10+16·count | u8[names_size] | NUL-terminated names, **encrypted** |

**Cipher** (`FUN_004e5b00(seed, begin, end)`), applied **separately** to the record table
and the name pool, each starting from the same seed `0x7C53F961`:

```c
for (p = begin; p < end; p++) { s *= 15625; *p -= (uint8_t)(s >> 16); }   /* seed 0 = no-op */
```

**Record** (decrypted):

| off | type | field |
|---|---|---|
| 0x00 | u32 | `hash` of the stored name (below) — the table is sorted ascending by it |
| 0x04 | u32 | `size` — bytes in the `.na` |
| 0x08 | u32 | `offset` — bits 0–29 = byte offset in that archive's `.na`; bits 30–31 = **slot** (0–3), OR-ed in at mount time (0 in the files) |
| 0x0C | u32 | `name` — byte offset into the name pool |

Stored names are already normalized (upper case, `\` separators, no leading `DATA\`);
compressed entries carry a `.Z` suffix (e.g. `MAP\S_55\S_5525\H\_C_A_TUNO.DDS.Z`).

Measured on the shipped files: `data` 13,402 records, `data_us` 1,343 (1,288 of them replace a `data` entry),
`data_1201` 7, `data_a00` 1 (all replace) — every stored hash = hash(stored name), every table sorted, flags 0, no name
twice in one index, records tile each `.na` with no gap and no overlap.

## Overlay merge — `FUN_004d3850`

For each record of the new archive, look its name up in the current table (`FUN_004d36e0`):
- **found** → overwrite that entry's `size` and `offset` (`slot << 30 | offset`), and zero
  the new record's `size` (= consumed);
- **not found** → count it (+ name length + 1).

Then, if anything was new: grow both arrays (`FUN_004d2f50`), append each record whose
`size != 0` (offset OR-ed with the slot, name copied into the grown pool) and **`qsort`
the whole table by `hash`** (comparator `FUN_004d2f40`: `a->hash - b->hash`). Records with
`size == 0` in an overlay are therefore never appended. The base `data.ni` is not re-sorted
(it ships sorted). Equal hashes keep MSVC `qsort` order — irrelevant to lookup, which
disambiguates by name.

## Name normalization + hash — `FUN_004d36e0` (lookup)

1. copy the request; `_mbsupr` it (CRT, `FUN_004fcf08`) — **code-page dependent**, see quirks;
2. if it starts with `DATA\`, drop those 5 bytes;
3. `FUN_004d3660`: collapse path segments, SJIS-aware via the game's own lead-byte table
   `DAT_00569930` (lead bytes `0x81–0x9F`, `0xE0–0xFB`; a lead byte copies itself + its
   trail unconditionally):
   - `\.\` → `\` (the `.` segment is dropped);
   - `\..\` → truncate the output at its last `\` (`_mbsrchr`); if there is none, the
     output becomes `..`;
4. `hash` (`FUN_004d2d30`):

```c
uint32_t h = 0; int sh = 0;
for (; *s; s++) { h += (uint32_t)(uint8_t)(*s - 32) << sh; sh += 5; if (sh >= 25) sh = 0; }
return h % 0xFFF1;
```

5. search: `i = n/2, n/4, …, 1: if (tab[pos + i].hash < h) pos += i;` then scan forward
   from `pos` while `hash <= h`, returning the first entry with `hash == h` and
   `strcmp(name, normalized) == 0`; else NULL.

## Reading — `FUN_004d3820` (open) / `FUN_004d3240` (read)

A file handle is `{entry *e; uint32_t pos;}` (`FUN_004d31e0` resets it). Open = lookup
(fails with `0x80FF0009` when absent). Read clamps to `e->size - pos`, then by slot:
- mapped `.na` (slot's view at `+268`) → `memcpy`;
- `.na` opened `FILE_FLAG_OVERLAPPED` (`+12` flags bit 30, chosen when `DAT_005dac1c >= 0xB`)
  → `ReadFileEx` + `SleepEx(INFINITE, TRUE)`;
- else `SetFilePointer` + `ReadFile`.

Every read adds to `DAT_005db110`; past 2 MiB the reader **`SleepEx(1, TRUE)`s and resets
the counter** (I/O throttling — matters for rhost's virtual clock).

`.na` open (`FUN_004d3020`): `CreateFileA(GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING,
FILE_FLAG_RANDOM_ACCESS [| FILE_FLAG_OVERLAPPED])`, optional `CreateFileMappingA` +
`MapViewOfFile`.

## `.Z` entries — `FUN_004c1f00` / `FUN_004c1df0` (unpack.cpp)

Callers ask for `name + ".z"` first (`FUN_004c36d0`: `sprintf("%s.z")`) and fall back to
the plain name.

| off | type | field |
|---|---|---|
| 0x00 | u32 | CRC-32 (zlib polynomial) of the unpacked bytes — **never read by the exe** |
| 0x04 | u32 | `usize` — unpacked size |
| 0x08 | … | zlib stream (RFC 1950 header + deflate), zlib **1.1.4** statically linked |

Unpack target = **one global scratch buffer** (`FUN_004cf8f0(usize)`: returns the
preallocated block only when it is free and `usize` fits its capacity, else NULL;
`FUN_004cf920` releases it). Inflate runs in 64 KiB steps through static buffers
`0x5c9568` (in) / `0x5b9568` (out). Any read/inflate error throws
`"%s read error.\r\nArchive is corrupt.\r\nPlease reinstall the game."`.

Measured: 13,951 `.Z` entries inflate to exactly `usize` with CRC-32 = header dword, nothing after the stream; 801
entries are stored raw (`.VSO` 482, `.WAV` 304, `.SL2` 8, `.DDS` 5, `.BMP`, `.TXT`); one entry is
all zeros (`MAP\S_90\S_9021\S_9021__W.YCO.Z`, see quirks).

## Felghana

Same `.ni` / `.na` / `.Z` / `.nu` layout and cipher seed. Two archives: `data` (13,383 records) and `data_us` (1,785, all
replace a `data` entry), the second mounted only if `release\data_us.na` opens (`0x50f880`). 14,198 `.Z` entries, all clean;
970 raw (`.SFK` 3 besides Ys VI's kinds); no all-zero entry.
