# Reference binaries — Ys VI: The Ark of Napishtim (Steam)

> **Status:** authoritative identity record  \
> **Checked 2026-12-23:** PE headers, imports, hashes, file sizes of the copies on maximus (Origin's too); open: the Steam build id

The port targets **`ys6_win_dx9.exe`**. Everything DioramaEngine claims about "retail" is
about this exact file unless a doc names another edition.

**The second game (2026-12-22):** Ys: The Oath in Felghana (Steam app 207320), `ysf_win_dx9.exe`, 1,782,784 B, sha256
`94e33171740a94896fffde4c20a9c6c3ea43de69aa7fdf0b69a69e2002f7d393`: PE32, MSVC 2008 (linker 9.0), 2020-02-18 (UTC), base 0x400000, no relocations,
`.text 0x401000+0x14f758`, `.rdata 0x551000`, `.data 0x578000` (to 0x608000 with its zero tail), `.rsrc 0x608000`, SizeOfImage 0x22b000, entry
0x5325f4, no DRM wrapper. Its Direct3D 8 sibling `ysf_win.exe` is not used. Origin (`yso_win.exe`, sha256 `092c735f…`): assessed only,
`../findings/engine-overlap.md`. Ys VI below.

## Install

- Steam app **312540**, buildid **2683341**, install dir
  `C:\Program Files (x86)\Steam\steamapps\common\Ys VI\` (`ssh win`).
- maximus copy (pristine, from the same install): `/mnt/ephemeral/ys6-decomp/game/`
  (staged by the archived ys6-decomp repo; read-only for us).
- **No SteamStub / DRM wrapper**: the shipped exes are the reference binaries as-is
  (no Steamless step, unlike openrecet / OpenSummoners).

## Editions in the package

| tag | file | sha256 | role |
|---|---|---|---|
| `dx9` | `ys6_win_dx9.exe` (1,510,400 B) | `8f759b0238796d5eb978c2dd347b711ea9ac4087bde9e67732a01445e116b7ef` | **port target** |
| `dx8` | `ys6_win.exe` (1,481,216 B) | `44e0e3fa888d8549af34021d915e06da3147cfc1713ab0eed360bb645f2ee8e0` | Direct3D 8 sibling build, cross-reference only |

Also shipped: `config.exe` / `config_dx9.exe` (settings tools), `steam_api.dll`,
`Galaxy.dll`, `common.ini`, `release\programs\{ogg,vorbis,vorbisfile,wuvorbis}.dll`,
`release\xvid.{ax,dll}`.

## `ys6_win_dx9.exe` — PE facts

- PE32, i386, GUI subsystem, **relocations stripped** (must load at ImageBase
  `0x400000`), large-address-aware. SizeOfImage `0x1ed000`, entry `0x4fc75b`.
- Linker 9.0 = **MSVC 2008**. TimeDateStamp `0x5acfd0a8` (2018-04-12 21:33:28 UTC).
- CodeView RSDS PDB path:
  `z:\Ys_Napishtim\source\ys6_win\sara\src\builds\20180412-gogfixes\ys6\Release9\ys6_win_dx9.exe.pdb`
  (an XSEED "gogfixes" rebuild; no PDB ships).
- Sections:

  | name | VA | vsize | note |
  |---|---|---|---|
  | `.text` | `0x401000` | `0x12996e` | |
  | `.rdata` | `0x52b000` | `0x2b33a` | IAT at `0x52b000` (`0x47c`) |
  | `.data` | `0x557000` | `0x91978` | no `.bss`: the zero-init tail is inside `.data` (raw `0x17e00`) |
  | `.rsrc` | `0x5e9000` | `0x3a50` | |

- **C++ with MSVC RTTI**: 86 classes recovered by `tools/ida/de_ida_export.py`
  (`rtti_ida.tsv`), e.g. `GoBase`, `GoActor`, `GoBoss1..5`, `GoBoss7`, `GoBoss8` (no 6), `GoWnd{Demo,Dialog,Main2,Shop2,Text,Zzz}`,
  `GoEffect`, `GoParticle`, `GoMesh`, `GoSkyBox`, `File`, `ImageHandler`, `Image16/32`,
  Steam `CCallResult<CSteamLeaderboards,…>`, GOG `galaxy::api::*` listeners.
- CRT: statically linked MSVC 2008 (`libcmt`), x87 FPU code (no `/arch:SSE2`).

### Imports (272 slots, 15 DLLs) + 2 delay-loaded DLLs

| DLL | slots | notes |
|---|---|---|
| KERNEL32 | 140 | threads (`CreateThread`, `SuspendThread`, `ResumeThread`, `TerminateThread`, affinity, priority), critical sections, `QueryPerformanceCounter/Frequency`, `GetTickCount`, file I/O incl. `ReadFileEx`/`WriteFileEx`, `CreateFileMappingA`/`MapViewOfFile`, `CreateMutexA`/`OpenMutexA`, `LoadLibraryA` |
| USER32 | 47 | window, message pump (`PeekMessageA`, `WaitMessage`), `GetAsyncKeyState`, `keybd_event`, cursor |
| GDI32 | 12 | font rasterising: `CreateFontA`, `GetGlyphOutlineA`, `AddFontResourceA`, `CreateScalableFontResourceA` |
| WINMM | 6 | `timeGetTime`, **`timeSetEvent`/`timeKillEvent`** (the credits' 20 ms callback), `timeBeginPeriod` |
| d3d9 | 1 | `Direct3DCreate9` |
| d3dx9_43 | 26 | math (matrices, quaternions, `D3DXVec3Hermite`), `D3DXCreateTextureFromFileInMemoryEx`, `D3DXCreateTextureFromFileExA` |
| DINPUT8 | 1 | `DirectInput8Create` |
| DSOUND | 2 | ordinals 2 (`DirectSoundEnumerateA`) and 11 (`DirectSoundCreate8`) |
| ole32 / OLEAUT32 | 4 / 7 | `CoCreateInstance` (DirectShow movie playback) |
| ADVAPI32 | 9 | registry (`Software\Microsoft\Direct3D\` probe), `GetUserNameA` (save dir) |
| SHELL32 | 3 | `SHGetSpecialFolderLocation`: save dir before Windows 6.0; later `SHGetKnownFolderPath` by `GetProcAddress` |
| WSOCK32 | 11 | by ordinal: SSTP, error text sent to a "sakura" / "ssp" desktop mascot on localhost (`0x4ba4f0`, `0x4ba240`) |
| IMM32 | 2 | IME off |
| dbghelp | 1 | `MiniDumpWriteDump` (crash dumps) |
| **delay** `steam_api.dll` | 11 | IAT `0x56ec48..0x56ec70`: `SteamAPI_Init`, `RunCallbacks`, `RegisterCallResult`, `SteamInternal_CreateInterface`, … (leaderboards, Steam Cloud) |
| **delay** `Galaxy.dll` | 3 | IAT `0x56ec38..0x56ec40`: `GalaxyFactory::{GetInstance,CreateInstance,ResetInstance}` |

Ogg Vorbis is loaded at runtime (`LoadLibraryA` of `release\programs\vorbisfile.dll`;
string `failed: load vorbisfile.dll`).

## `ys6_win.exe` (dx8) — PE facts

Same timestamp (`0x5acfd0a8`) and linker 9.0; no debug directory. SizeOfImage `0x1e6000`,
entry `0x4dc414`. Sections `.text 0x401000+0x1239be`, `.rdata 0x525000`, `.data 0x54c000`,
**`.data1 0x5e1000+0x8e0`**, `.rsrc 0x5e2000`. Imports `d3d8.dll` instead of d3d9/d3dx9, no OLEAUT32
(222 slots, 13 DLLs); the same two delay-loaded DLLs. VAs differ from dx9 — a crosswalk is needed before any dx8 citation.

## Game data (`release\`)

| file | size | role (`docs/formats/archive.md`) |
|---|---|---|
| `data.na` / `.ni` / `.nu` | 834,961,103 / 642,365 / 268,040 | main archive: `.ni` encrypted index, `.na` payload; `.nu` never opened by the exe |
| `data_us.na/.ni/.nu` | 26,122,006 / 62,046 / 26,860 | English overlay archive |
| `data_1201.na/.ni/.nu`, `data_a00.na/.ni` | small | patch overlays |
| `im01.dt`, `im02.dt`, `im03a.dt`, `im03b.dt` | 20.7–48.1 MB | movies, MPEG-1 system streams |
| `im04.dt`, `im04.fot` | 8.2 MB, 1,409 B | the game's TrueType font and its font resource |
| `logo.avi`, `opening.avi` | 5.7 / 40.5 MB | MPEG-1 system streams despite the name (DirectShow; `xvid.ax` is loaded, decodes nothing) |
| `music\ys6_NN.ogg`, `music\bgmdef.txt` | | BGM + its definition table |

Config: `common.ini` (`BaseDir`, `UserProfileHere` 0 = `%USERPROFILE%\Saved Games\FALCOM\<game>_win\`,
1 = `user\` next to the exe) → `ys6_win.ini`; saves under `user\<name>\`.
