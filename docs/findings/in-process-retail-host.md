# Retail inside rhost — boot, pacing, threads, config (ys6_win_dx9.exe)

> **Status:** verified (IDA reading + rhost runs on the Windows box)  \
> **Checked 2026-12-23:** every address, constant and condition against the disassembly; open: the measured section (runs of 2026-10-14, not repeated)  \
> Tool: `tools/rhost/` (README = operational guide). This file = what we learned about retail.

## Boot path (dx9 VAs)

`WinMain` `FUN_0040abe0`: `setlocale(LC_ALL, "jpn")`; `IsDebuggerPresent()` ? `FUN_0040aa50`
direct : same under `_set_se_translator(0x4074a0)` (via `0x40abd0`).

`FUN_0040aa50`:
1. `FUN_004cfcf0(0xA00000)` — system startup: CPUID / CPU-feature detection (`0x4ed790`), OS
   identification (`0x4cf300`, → `DAT_005dac1c`), `timeBeginPeriod`, **`srand(timeGetTime())`**,
   **`FUN_004dee40(timeGetTime())`** (discards `t & 0x3ff` outputs of the game's `CRandom`, an
   MT-style generator with N = 351, index `DAT_005e6a9c`), new-handler, disk info,
   `VirtualAlloc(0xA00000)` = the unpack scratch block.
2. On OS index ≥ 0xB: `SetProcessWorkingSetSize(32 MB, 128 MB)`.
3. `FUN_0040a320` — app init: `common.ini` (`BaseDir`, `UserProfileHere`), profile dir
   (`FUN_004c72b0`), `ys6_win.ini` (applied only when `IniVersion` = 259), single instance
   (`FindWindowA("Falcom")`, mutex `MutexYs6Game` unless `[kernel] Don'tUseMutex`), command line,
   `FUN_00406960` (all engine config → window → `FUN_004cff00` subsystem startup: archives, D3D,
   DInput, OS, DSound, audio manager, resource manager, timer `FUN_004dd2a0`, renderer), first
   clear/present, IME off.
4. `FUN_0040ad10`, `SleepEx(500, TRUE)`, the pump `FUN_0040b0a0`, shutdown `FUN_0040a820`
   (writes `ys6_win.ini` back).

## Pacing — `FUN_004dd060` / `FUN_004dcf10` / pump `FUN_0040ae90`

- Per pump iteration: `TestCooperativeLevel`; `0x4461d0`; every 16th iteration
  `SleepEx(WaitVSync ? 1 : 0, TRUE)`; `FUN_004dd060` measures the time since the previous
  iteration **in 60ths of a second**: QPC Δ·60/freq (or `timeGetTime` Δ·0.06 without QPC),
  optionally quantized (`FUN_004dcec0`), at least 60 / `ClampInternalFrameRateMax` (0.006). Over
  60 / `ClampInternalFrameRateMin` (12) it is **not** clamped to that: a stall counts as exactly 1.0 and the
  input state is cleared (`0x4d3bf0`); the 12 would need > 2.0 left undealt, and the pump deals everything out.
  `0x5e651c` = 1 forces the same 1.0 once (`0x40ae20` from the fullscreen switch `0x408720`; `0x4461d0`). Ini `[kernel]`: Max default
  10000, held in 60..10000; Min default 5, at most Max.
- `FUN_004dcf10` deals the measured amount out in sub-steps of ≤ 1.0 (`flt_56A030`); each sub-step
  adds it to an accumulator (`flt_578C04`); crossing 1.0 = a logic tick (`byte_578C01`), the first
  tick of the iteration also polls input (`0x4d3fe0`). Every sub-step runs the update
  (`0x4390c0`), Steam/Galaxy callbacks when present, and — when rendering is on — renders,
  `EndScene`, `Present` and counts the frame (`DAT_005e6518`, reset every second for the FPS
  display).
- ⇒ The game is **variable-step at 60 Hz granularity**: elapsed real time decides how many logic
  ticks run per rendered frame. Under rhost's clock (exactly 1/60 s per Present) it is exactly
  one tick per frame.

## Threads and timers

- One worker thread: the sound thread `FUN_004d59b0` (16 ms loop; command queue under a critical
  section; stream refills; `SleepEx(16 − elapsed)`), created by `FUN_004d5b90` through
  `ThreadObj::Start` `FUN_004edc70` → `_beginthreadex`. Pause/stop protocol: `FUN_004edcc0`
  (flag 1 → `_endthreadex`, flag 2 → `SuspendThread(self)`), `FUN_004edd70` (flag 1 + resume +
  `WaitForSingleObject(500)`).
- `timeSetEvent(20 ms, periodic)`: the credits-roll control (`FUN_0040c0c0`, `.\YOSHI\cedrollctrl.cpp`). Two more
  call sites, `0x40bc90` and `0x4ec8c0` (timer classes' setters), have no caller in the export.

## Config facts (`ys6_win.ini`)

- Parser starts in the unnamed section: `IniVersion=0x103` (259) must precede any `[section]`.
- Profile dir: `SHGetKnownFolderPath(FOLDERID_RoamingAppData)` + `\FALCOM\` + `ys6_win\`
  (`FUN_004f1050`, Windows 6.0+; older: `0x4f1100`, `SHGetSpecialFolderLocation`) — or `user\<GetUserName>\` with `common.ini` `UserProfileHere=1`.
- The D3D config struct (0x88 bytes, copied to `0x5da328` by `FUN_004d8710`): `+0x04` behavior
  flags, `+0x08` `[renderer] Device` (−1 = unset), `+0x0C` `Adapter`, `+0x10/14` back-buffer
  size, `+0x35` **Windowed**, `+0x3E` "simple windowed path". With `Device` unset (−1)
  `FUN_004d8100` resets the whole struct to defaults (`FUN_004d7df0`) — **fullscreen** — even when
  the ini says `Windowed=1`; so do a `DeviceIdentifier` that is not the adapter's and a size no display mode
  fits (windowed: none at least as large). An all-zero `DeviceIdentifier` skips the adapter GUID check.
- `WaitVSync`: 0 when the key is missing (`0x4d2c90`) ⇒ `D3DPRESENT_INTERVAL_IMMEDIATE`; the reset above sets it to **1**;
  `[kernel] AccessArchiveViaMemoryMappedFile` = the overlay-archive map flag.
- Steam / GOG Galaxy are enabled only if `fopen("steam_api.dll")` / `fopen("Galaxy.dll")` succeed
  in the working dir (`FUN_00408180`); without them the language stays "english".

## Measured under rhost (2026-10-14, Windows 11 en-US)

- `CreateDevice(adapter 0, HAL, flags 0x50 = HARDWARE_VERTEXPROCESSING | PUREDEVICE)`: no
  `FPU_PRESERVE` ⇒ x87 control word `0x027F → 0x007F` (**24-bit precision**) at the call;
  `cw=037f` at the first Present, `cw=007f` at every later status line. (Not DirectShow: no call of the movie class
  changes the word, `headless-devices.md` §3.)
- Boot → Falcom logo (DirectShow: `CLSID_AMMultiMediaStream` + `CLSID_FilterGraph`; the file is MPEG-1) → title
  in ~450 frames; the title idles to f3000+.
- 7 runs, one semantic state hash at f600 (`7640eeabe7087a7a`; no longer today's: more host properties are pinned since 2026-11-18); 2,356 masked slots (external
  pointers + window handles).
