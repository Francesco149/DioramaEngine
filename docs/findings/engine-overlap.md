# Engine overlap: Ys VI ↔ Felghana ↔ Origin

> **Status:** measured 2026-12-22 (`tools/xgame/crosswalk.py`, IDA 9.4 exports of all three by `tools/ida/ida.py export dx9 ysf yso`).
> Every pair is a **lead** for porting, never evidence. Checked 2026-12-23: the binaries' table, function and `__usercall` counts;
> open: the twin percentages (the crosswalk was not re-run).

## The three binaries

| | Ys VI (`dx9`) | Felghana (`ysf`) | Origin (`yso`) |
|---|---|---|---|
| exe | `ys6_win_dx9.exe`, 2018-04-12 | `ysf_win_dx9.exe`, 2020-02-18 | `yso_win.exe`, 2024-01-09 |
| toolchain | MSVC 2008 (linker 9.0), x87, `/MT` | **the same** | MSVC 2017 (linker 14.16), SSE2, UCRT |
| imports | d3d9, d3dx9_43, dinput8, dsound, … | **the same** minus OLEAUT32 | + COMDLG32, COMCTL32 (config UI built in) |
| relocations | stripped, base 0x400000 | stripped, base 0x400000 | stripped, base 0x400000 |
| `.text` | 1.22 MB | 1.37 MB | 2.59 MB |
| source tree | `sara\src` (`game\g_scene.cpp`, `object\go_*.cpp`, `yoshi\*`, `gfx\ani_script.cpp`, `lowlv\d3d\*`) | `SRC\ys3`: **the same files, same names** | the same families, moved (`main\object`, `lib\core`), bosses rewritten (`go_mesh_boss01..08`) |
| classes (RTTI) | GoActor, GoBoss1–5, 7, 8, GoWnd*, GoXx, GoEffect, … (86) | every Go* class, one for one; no RegionBase, CCallbackBase, 4 of `std::` (80) | the Go* core, no GoBoss*; + WndMain / WndTP_* (config), PNGFile |

## Function twins (≥ 8 B, no thunks)

| pair | game code with a twin | exact bytes / opcodes | library (CRT, zlib-like) |
|---|---|---|---|
| Felghana → Ys VI | **1,102 / 1,997 fns, 32.1 % of bytes** (945 fns / 368 KB already ported here) | 193 fns, 40.6 KB | 96 % of bytes: the same CRT, function for function |
| Origin → Ys VI | 201 / 3,648 fns, 1.1 % | 34 fns, 0.9 KB | none (UCRT) |
| Origin → Felghana | 99 / 3,648 fns, 1.0 % | 9 fns | none |

The percentages are what a matcher proves from machine code; Origin's source is far closer than 1 % (same files, same
strings), but another compiler generation leaves no instruction-level twin to check against.

**Where Felghana overlaps** (share of the Ys VI module's bytes with a twin): script start 100 %, dialogs 97–100 %, inflate 100 %,
shaders 100 %, images 100 %, particles 99 %, shadows 97 %, actor movement 96 %, text layout 90 %, mesh draw 90 %, AniScript 89 %,
idle / locomotion 88 %, GoActor's shells 87 %, `File` 82 %, title 81 %, tables 69 %, audio 64 %, objects 61 %. **Where it does not:**
bosses, enemies, menus, shops, the script VM's switch (0x490d80, 18 KB, against Ys VI's 11 KB): the game itself.

**Felghana was linked with link-time code generation** (Ys VI was not): 681 of its 2,618 functions take arguments in registers no
convention names (IDA `__usercall`; Ys VI: 155 of 5,315), and inlining halves the function count. So most twins differ in every
instruction's registers while the C is the same: with addresses mapped, 177 game twins (26 KB) are identical, 67 more differ in ≤ 5 % of
their instructions, 482 (227 KB) in more than half (`tools/xgame/pair.py --ls`). Reading decides, not the percentage. A hook has to
hand over and preserve every register.

**Data layouts drift.** Of 670 game-code pairs with structure accesses, 294 use identical displacements; the others differ
by a few constant shifts (+8, +16, +48 .. +64): members added in the middle of `GoActor` / `GoBase` / the motion channel. So a
shared C file needs the game's own structure header, not another algorithm.

## Decision (2026-12-22)

- **Felghana goes into this repository, as a second game beside Ys VI** (`docs/plans/felghana.md`): same compiler, same
  CRT, same system DLLs, same classes, same archive and data formats; rhost, the CRT port, the tools and ~a quarter of the
  port carry over. A separate project would fork all of that and lose every later fix.
- **Origin: later, on top of Felghana, and measured again then.** Formats and class structure carry over as knowledge; the
  code does not carry over as evidence (SSE2 codegen, UCRT, another optimizer), so each function has to be read anew.

Reproduce: `python3 tools/ida/ida.py export ysf yso`, `python3 tools/xgame/crosswalk.py ysf dx9 --by-file` (pairs with scores in
`$DIORAMA_EPHE/xgame/ysf-dx9.tsv`: Felghana VA → Ys VI VA → the port's file).
