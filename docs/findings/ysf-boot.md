# Felghana inside rhost — boot, config, RNG, pacing (`ysf_win_dx9.exe`)

> **Status:** verified (disassembly / IDA reading + rhost runs on the Windows box, real device and headless, = the farm)  \
> **Last verified:** 2026-12-22 (exe md5 `ce30313ea706dba1c974fbf29af03e8b`)  \
> Tool: `tools/rhost/README.md` §Editions. The Ys VI side: `in-process-retail-host.md`. `A ← B` = Felghana VA ← its Ys VI twin.

## Results

The Windows box is the reference; the farm (wine, headless) gives the same hashes. 2026-12-22, two equal runs a side:

| run | frame | mt | state_sem | d3d | box real / box headless / farm |
|---|---|---|---|---|---|
| boot, no input | 3000 | 229 | `ec75a3840a968b82` | `d9c12a0ef7800fdf` | equal (one run each) |
| `newgame-boot` | 7085 | 302 | `7b6aeeda46c329a0` | `83706298ae9029b6` | equal |
| `quit-title` (retail's own exit) | 469 | 229 | `4b08422fb00cf77b` | `fb40b7b52af5a415` | equal |
| `leg-01` (played through, saves) | 52611 | 153 | `13cd5dd29ac11973` | `40eb31c0a99ffe1b` | box real = farm (one run each), same profile files |
| `leg-02` | 30757 | 333 | `c7b10f48fa0a5dc3` | `eb7e683dc3920a01` | the same |

All `cw=007f`, farm `glyph_miss=0`, the box `dev: ref misses 0`. Earlier farm-only numbers (`newgame-boot` mt 322, d3d
`92319a69…`) were wine's d3dx9 math and fonts.

D3D calls per frame of the boot: f0 956 (device, state), f1 6548 (all loads), f2..f361 66 / 58 (the logo), f362 66 / f363 64 (movie over, map
change), f383 821 (the title scene's load; 59 functions entered for the first time in f383–f385), f385.. 67, f402.. 59, f403–f404 the menu's text (glyph
rasterizer), f418.. 91 = the idle title. Coverage: 779 functions entered, 532 of them game code (non-FLIRT).
Pictures (wine d3d9 / llvmpipe, `--real`): title with New Game / Load Game / Options / Exit; difficulty list (Very Easy .. Nightmare) with the ranking;
the harbour; Dogi's dialogs; the first fight with the HUD.

## Boot path

| step | Felghana | Ys VI |
|---|---|---|
| CRT entry | `0x5325f4` | `0x4fc75b` |
| WinMain: `setlocale(0,"jpn")`; `IsDebuggerPresent` ? direct : under `_set_se_translator(0x408800)` | `0x4089f0` | `0x40abe0` |
| app main | `0x4086c0` | `0x40aa50` |
| system startup: CPUID, OS, `timeBeginPeriod`, `srand(timeGetTime())`, RNG discard, disk info, the 10 MB block | `0x50f670` | `0x4cfcf0` |
| app init | `0x407ab0` | `0x40a320` |
| engine config from the ini | `0x406ae0` | `0x406960` |
| window (class `Falcom`, wndproc `0x409230`) | `0x405df0` | `0x408f40` |
| subsystem startup (archives, D3D, DInput, DSound, audio, resources, renderer) | `0x50f880` | `0x4cff00` |
| game init: tables, icons, text font, first map (`title\`) | `0x42a870` | — (no twin in the crosswalk) |
| pump / frame | `0x40a840` / `0x40a5d0` | `0x40b0a0` / `0x40ae90` |
| device reset | `0x40a910` | `0x40ae30` |
| shutdown (writes the ini) | `0x408300` | `0x40a820` |

`SleepEx(500, TRUE)` before the pump as in Ys VI. Present is the one frame boundary (`0x40a5d0`, device slot 17).

## Config and profile

- `0x407ab0`: `common.ini` beside the exe: `BaseDir`, `UserProfileHere`; the directory `0x50a520` (← `0x4c72b0`): `user\<user>\` when
  `UserProfileHere`, else `0x512cc0` (← `0x4d8b40`): roaming AppData + `\FALCOM\` (`0x5281f0` ← `0x4f1050`, SHGetKnownFolderPath) + `ysf_win\`.
  Fallbacks on older Windows: `0x528070` (← `0x4f1100`: fsetup.dll walk, SHGetSpecialFolderLocation), `0x5282a0` (← `0x4f0f40`).
- `ysf_win.ini` there: same format and `IniVersion` = 259 (0x103) as Ys VI; without it the window / `[kernel]` / `[game]` keys are not applied (`0x406090`,
  `0x406180`). Written at shutdown: `0x408290` (version, window position), `0x407fd0`: `[game]` BloodyEffectLevel, SaveFileNo, TitleCursorIndex,
  TitleGameDifficulty, GameFirstPlay, GameClearFlag / …NightMare / …Easy, PikaLove, TitleTimeAttackIndex, PlayerName, TextFilter_*;
  `[renderer]` ShowFPS; `[audio]` BgmVolume, EffectVolume, VoiceVolume, BGMPack; `[input]` PadAnalog, DashControl, AtkBtnMagic, AlwaysDashOK.
- Same folder: saves `ysf_%02d.nacci` (`0x4c3f80`, `0x4cd690`, `0x4ce2c0`), records `record.ta`, `record.ta2` (opened at frame 1).
- Single instance: `FindWindowA("Falcom")`, mutex `MutexYsFGame` unless `[kernel] Don'tUseMutex`. SSTP (`SSTPEnable`): mutex `sakura`, or `ssp`.
- Screenshot `0x415780` (← `0x430410`): mapping `ysf_win_share`, then `config_dx9.exe -s` (Ys VI: `config.exe -s`), or message 0x402 to a window of
  class `ClassYsFConfig`; error report `config_dx9.exe -o -v"…"`. The hand-off is mapped in rhost, not yet exercised by a run.

## RNG and pacing

- `CRandom`, N = 351: state `0x601540`, index `0x601abc` (= state + 351·4), regeneration `0x405640`, draw `0x4058e0` (← `0x429050`). Startup discards
  `timeGetTime() & 0x3ff` draws (`0x50a390` ← `0x4dee40`): fixed by the virtual clock. The boot ends at mt 229.
- Pacer `0x517530` (← `0x4dd060`), sub-step `0x517790` (← `0x4dcf10`, byte-identical), step / rest / cap floats `0x57c774` / `0x57c778` / `0x57c77c`
  (1.0, 1.0, 12.0 as Ys VI): one Present = one logic tick on the virtual clock.
- x87: `CreateDevice` flags 0x50 without FPU_PRESERVE: cw 027f → 007f; in-game and at the title `007f`.

## What differs from Ys VI

- **Text font:** `release\im02.dt` is a TrueType file ("Felghana"), not a movie. `0x42a870` deletes `Release\im02.fot`, writes it anew
  (`CreateScalableFontResourceA`), adds it to the session (`AddFontResourceA`), then `CreateFontW` (20 px, charset 128). rhost: the .fot goes to the run
  dir, the font is added to this process only (`rh_gdi.c`). Rasteriser: `GetGlyphOutlineA` (formats 0 and 5) +
  `GetTextMetricsA`, as Ys VI. One font, height 20, or 20 × backbuffer height / 480 with `[kernel] HighResoText`. The farm answers
  from `$DIORAMA_EPHE/glyphs/ysf.glyphs` (20 / 30 / 42; `<scale:>` 0.8 0.9 1.1 1.2 1.3 1.4 + 1.0: all 13383 entries of
  `data.ni` + `data_us.ni` and the exe). Another size or transform = `glyph_miss`: record it (`--fonts` / `--scales`).
- **Movies** are 512×384 MPEG-1 (Ys VI 640×320): `logo.avi`, `opening.avi`, `im01.dt`, `im03a.dt` (the exe also names `im03b.dt`,
  absent from this install). The headless reference (`rh_movie_ref_ysf.h`) is probed on the box: `MS_S_ENDOFSTREAM` on Update
  #361 / #5011 / #2250 / #6881, 333333 per frame. Pictures are 360 / 5010 / 2250 / 6880: **not pictures + 1 for `im01.dt`**.
  Only `logo.avi` plays without progress; the others were probed by giving `release\logo.avi` their content in a game dir of
  hard links (`boot --extra="--d3d-probe --exe … --game …"`). Under wine the real stream does not open (`80040217`, no decoder)
  and retail goes on.
- The movie class: open `0x40c140`, release `0x40c4a0`, update `0x40c530` (← `0x425ab0`), copy `0x40c5c0` (← `0x425e00`), texture `0x40c7c0` (← `0x426000`);
  the run / state calls are inlined into GoWndDemo `0x4c0f60` / `0x4c12c0`.
- No `timeSetEvent`, `TerminateThread`, `FindFirstFileA`, `RegCreateKeyExA`, `GetTimeZoneInformation` imports.
- The D3D reference table (`rh_dev_ref.h`) answers everything asked so far: 0 misses in both scenarios.

## `ed_ysf.h`: every address and how it was found

Crosswalk = `$DIORAMA_EPHE/xgame/ysf-dx9.tsv` (tier); operands = the same instruction of a twin pair, aligned (votes); all read in the disassembly.

| name | Felghana | Ys VI | found by |
|---|---|---|---|
| SizeOfImage / entry | `0x22b000` / `0x5325f4` | `0x1ed000` / `0x4fc75b` | PE header |
| IDirect3D9 / device | `0x596100` / `0x5960fc` | `0x5da324` / `0x5da320` | `Direct3DCreate9`'s store; operands (356 votes) |
| HWND copies | `0x593488`, `0x596108` | `0x56eea4`, `0x5da328` | operands (24, 3) |
| Presents this second | `0x5b8a18` | `0x5e6518` | pump `0x40a5d0`, pacer |
| RNG index / state | `0x601abc` / `0x601540` | `0x5e6a9c` / `0x5e6520` | operands (21, 7) |
| cookie / its init | `0x5796e0` / `0x53dc55` | `0x56c064` / `0x511b89` | operands (592); tier B |
| CPUID helper | `0x5270c0` | `0x4ece20` | tier B (callers `0x5270e0`, `0x5273a0`, `0x527a20`) |
| `_errno` | `0x534c5c` | `0x501280` | tier B |
| client origin | `0x5b67cc` | `0x5daba8` | WM_MOVE `0x50efb0`: ClientToScreen's POINT |
| movie texture code | `0x40c5c0..0x40ca04` | `0x425e00..0x426241` | tier A ×2 |
| scrub-after | `0x40c140 0x40c4a0 0x40c530 0x40c5c0 0x4c0f60 0x4c12c0` | the class's 7 | callers read: each reloads ecx after the call |
| GUIDs | `0x55444c 0x5543dc 0x5543fc 0x55442c 0x553d78 0x553d68 0x553cd8 0x553d58 0x553da8 0x553d98` | | byte search of the image (unique) |
| GUID_Button, IID_IDirectSoundBuffer(8) | SDK literals | `0x5480d8 0x548388 0x548398` | not in Felghana's image |

Uninit-fix sites (`rh_uninit.c`; quirk numbers: `engine-quirks.md`), all seven present: `0x41d2c9` (#10), `0x52e14a` (#14), `0x51948e` + `0x51947c` (#15),
`0x4bf64f` (#65), `0x51a979` (#71), `0x42178e` (#73). The other five functions that copy into the entrance record `0x5c3fa0` (`0x41a400`,
`0x41a490`, `0x4d0850`, `0x4e2290`, `0x4e2420`) clear their 100-byte local first; `0x41f740` copies stored records.

## Host properties pinned or masked (on top of Ys VI's: `headless-devices.md` §5)

| retail | what | fix |
|---|---|---|
| `0x601eb4`, `0x601ec4` | the mapped views of `data.na` (910 MB) and `data_us.na` (24 MB) | both held from the start: `0x7fff0000`, `0xC0000000` (`rh_handles.c`). `0x025f0000` is taken on the box; with one pin a real device (no DEV region) put `data.na` on it |
| `0x57992c` | `__tlsindex` (← `0x56c514`): an OS slot number (box 15, wine 23) | masked (`volatile.ysf.txt`), as Ys VI |
| `0x593488`, `0x596108`, 5 more | the HWND's copies | masked |

A real device adds no COM pointer to the list: `newgame-boot` / `quit-title` hash as headless does.

## Open

- Quit dialog, screenshot, saves, pad: not run here.
- `tests/scenarios-ysf/leg-01`, `leg-02`: `expected.json` still wine's (`corpus --check` fails): `leg-01`'s inputs no longer reach its
  save (profile: ini only) and need re-authoring; `leg-02` differs in `state_sem` and d3d only — re-bless after `leg-01`.
- `rh_scrub.c` scrub-before sites, hooks, `--standalone`, `--crtcheck`: with the port (F1).
