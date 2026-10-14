# Engine quirks — the Napishtim engine as shipped in Ys VI

Weird, charming or surprising retail behaviour found while reverse-engineering
`ys6_win_dx9.exe`. **Retail ground truth only** — offsets, formats, control flow, timing
facts read off the exe or measured on retail. Not for port status, tool limitations or
deferred work (those go to FRONT / port-debt / plans).

Each entry: what, where (`FUN_00xxxxxx` / VA), evidence, and why it matters for parity.

---

## 1. Archive lookups depend on the Windows code page

The archive lookup (`FUN_004d36e0`) upper-cases the requested path with the CRT's
`_mbsupr` (`FUN_004fcf08`). MSVC 2008's static CRT takes its multibyte code page from the
system ANSI code page at startup, and WinMain's `setlocale(LC_ALL, "jpn")` does **not**
change it. The stored names were normalized on a Japanese (cp932) machine; 12 test textures
in `MAP\S_HIDDEN2\{H,L}\` have SJIS names. On cp932 `_mbsupr` skips SJIS trail bytes and all
12 resolve. On an English (cp1252) system it upper-cases single bytes instead: `TEST地面`
(`…92 6E 96 CA…`, a lowercase `n` trail) and `TEST壁奥` (`…89 9C`, cp1252 `œ`) change hash and
are **not found** (8 files); `TEST壁左` (`95 C7 8D B6`) has no byte with case and still
resolves. The path normalizer next to it uses the game's own fixed SJIS lead-byte table
(`DAT_00569930`), so only the upper-casing varies.

Evidence: a VC9 `libcmt` probe built with the original toolchain and run on the Windows box
(en-US, ACP 1252): `_getmbcp()` = 0 before and after `setlocale(LC_ALL,"jpn")`
(→ `Japanese_Japan.932`), `_mbsupr` maps `6E`→`4E`, `9C`→`8C`, and `_mbsrchr` treats an SJIS
trail `5C` as a separator. Port: `src/mbcs.c`; full-archive check:
`DIORAMA_SLOW=1 make -C tests run T=archive_data` (8 unfindable on cp1252).

## 2. One archive entry is all zeros

`data.na` entry `MAP\S_90\S_9021\S_9021__W.YCO.Z` (92,562 bytes at `0x85e38bc`) is
zero-filled: its `.Z` header says `usize = 0` and the zlib header is invalid, so retail's
unpacker (`FUN_004c1f00`) would throw "Archive is corrupt" if the game ever loaded it.
Every other one of the 13,951 `.Z` entries inflates cleanly.

## 3. The archive reader throttles itself

`FUN_004d3240` counts bytes read into `DAT_005db110`; past 2 MiB it calls
`SleepEx(1, TRUE)` and resets the counter — a deliberate yield during big loads. Under a
virtual clock (rhost) this is a source of `Sleep` calls tied to load volume.
