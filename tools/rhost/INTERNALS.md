# rhost inside — what makes a run repeat, and the D3D9 call stream

For who changes the host or hunts a difference between two runs. Using it: `README.md`; the port's hooks: `HOOKS.md`.

## What makes a run deterministic

| source of run-to-run difference | ys6 specifics | rhost layer |
|---|---|---|
| clocks | the pacer `FUN_004dd060` reads QPC (frames = Δ·60/freq), sound + timers read `timeGetTime`, the CRT reads `GetTickCount`/`GetSystemTimeAsFileTime` | ONE virtual clock advanced only at `IDirect3DDevice9::Present`: exactly 1/60 s per Present (QPF 6,000,000 ⇒ Δ·60/freq = 1.0 exactly ⇒ one logic tick per frame); after 2000 reads without a Present it creeps 1 ms/read (busy-wait breaker) |
| the sound thread `FUN_004d59b0` (`_beginthreadex` → `CreateThread`) | 16 ms loop under a critical section; pause = `SuspendThread(self)`; stop = flag + `WaitForSingleObject` | a real Win32 **fiber** on the main thread (per-fiber FLS keeps the VC9 CRT's per-thread data apart), run once per Present; `SleepEx`/`SuspendThread`/`ExitThread` yield; alertable INFINITE `SleepEx` stays real (ReadFileEx completions) |
| `timeSetEvent` (credits roll, 20 ms) | callback thread | fired on the main thread at Present when virtual time passes its period |
| thread/process ids | the CRT stores `_tid`; the `/GS` cookie mixes pid/tid/time | fixed ids (main 0x1000, fibers 0x1001+); `___security_init_cookie` call redirected (cookie stays at its default) |
| `EncodePointer` | the VC9 CRT encodes its pointer tables with a per-process OS secret (fetched by `GetProcAddress`) | fixed-key XOR |
| heap placement | VC9 CRT heap (`HeapCreate`/`HeapAlloc`), the 10 MB unpack block (`VirtualAlloc`) | fixed-address arena 0x20000000.. (`rh_heap.c`) |
| kernel / GDI handle numbers | archive file + mapping handles, the thread handle, glyph-rasterizer font/DC | sequence-numbered fakes (`rh_handles.c`, `rh_gdi.c`) |
| stack garbage from system DLLs | retail reads uninitialized stack: `FUN_00437d30` uploads 4 vertices from a 3-vertex local (the 4th = whatever lies below) | every IAT call runs on a separate system stack (`rh_scrub.c`); every proxied D3D9 call too (`rh_d3dpx.c` thunks); the movie class's entry points (`Object_425A10`, DirectShow/DirectDraw through raw vtables) zero retail's dead stack on return (scrub-after); the dead stack below the Present call is zeroed every frame |
| movies | `logo.avi` / `opening.avi` play on the stream's reference clock: a loop slower than the movie drops frames, so a movie's length in game frames followed wall-clock speed (engine quirk #11) | `rh_movie.c`: `IAMMultiMediaStream::OpenFile` always gets `AMMSF_NOCLOCK` — every frame shown, one per game frame (and the loop is no longer paced by the movie: ~1,300 fps) |
| window messages | WM_ACTIVATEAPP drives the pump's active flag; Alt+Enter / SC_MAXIMIZE toggle fullscreen | WndProc filter drops OS activation/focus/input/timer/paint; one synthetic WM_ACTIVATEAPP(1) at first show; WM_CLOSE only when retail posted it (PostMessageA counted: the title's Exit 0x4984d0, the camp menu's Quit 0x41b23f) — the run then ends in retail's ExitProcess: `RESULT status=exit reason=game-exit`, state hashed / dumped there, after the shutdown 0x40a820 (ini written back into the run's AppData = the profile) and the CRT's exit; `ended_ok` counts it as a planned end (scenarios `quit-title`, `quit-menu`) ; WM_KEYUP VK_SNAPSHOT only when rhost posted it: the trace's DIK_SYSRQ (0xB7) release (rh_dinput.c level_to) — Print Screen = the window procedure's screenshot 0x430410 (scenario `screenshot`) |
| single instance | `FindWindowA("Falcom")`, mutex `MutexYs6Game` | FindWindowA finds nothing; unnamed mutex |
| files | archives read-only; config + saves under `%APPDATA%\FALCOM\ys6_win\` | overlay: game dir read-only, writes copy-on-write into the run dir; `SHGetKnownFolderPath` (fetched by `GetProcAddress`) → `<game>\appdata` (whited-out unless the run dir has it); `steam_api.dll` / `Galaxy.dll` whited out ⇒ retail runs without Steam/GOG |
| config | `ys6_win.ini` read only when `IniVersion` = 259; the D3D path keeps `Windowed=1` only when `Device`/`Adapter` are configured (else it resets to fullscreen defaults) | `tools/rhost/ys6_win.ini` staged into every run (retail defaults + windowed 640×480) |
| input | DirectInput8 keyboard + mouse + game pad (0x4d0500); numpad via `GetAsyncKeyState`/`keybd_event` | fake DirectInput8 fed by the trace (`rh_dinput.c`); the mouse moves only with `{"mouse"}` lines; a virtual game pad only when the trace declares one (`{"gamepad"}`, levels in `{"pad"}` lines) |
| the screenshot 0x430410 | sizes a front-buffer copy by the screen (GetDeviceCaps HORZRES / VERTRES), reads the window's client rect in screen coordinates, hands the pixels to `config.exe -s` through the named mapping `ys6_win_share` and sleeps until its done flag | HORZRES / VERTRES = the reference display mode (rh_gdi.c); GetFrontBufferData = black (rh_d3dpx.c, as headless); ClientToScreen = the identity inside it (the window sits at -8000); named mappings get the pid appended (parallel runs); `config.exe -s` emulated (rh_handles.c rh_config_shot: the PNG into the run's `screenshot\`, the flag set) — rhost.py hashes the run's `screenshot\` = `screenshots` in expected.json |
| sound | DirectSound8 + 3D listener; streams refilled from `GetCurrentPosition` | silent fake DirectSound8, cursors on the virtual clock, fixed-address buffer pool (`rh_sound.c`); EAX reported absent |
| registry / system info | D3D `LoadDebugRuntime` probe; memory / disk-space queries | registry keys absent; fixed `GlobalMemoryStatus` / `GetDiskFreeSpaceA` |
| D3D device | `CreateDevice` without `FPU_PRESERVE` (x87 → 24-bit, as on a real launch) | wrapped: retail's params kept, the real call gets `PresentationInterval = IMMEDIATE`; Present/Reset patched |
| COM pointer values | the draw-list sort keys on `IDirect3DTexture9*` (engine quirk #9) | every D3D9 object retail sees is a **proxy at a fixed address** (`rh_d3dpx.c`, 0x5f100000.., slots in creation order): counting forwarder thunk per (interface, slot), wrappers unwrap/wrap interface arguments; D3DX loaders run on the real device; `--no-d3dpx` = real objects |

Residual run-to-run differences: slots holding system-DLL/COM pointers and copies of the
window handle, listed in `volatile.dx9.txt` (calibrated by `rhost.py det SCEN --calibrate`,
masked in `state_sem` by ADDRESS; `state_full` hashes every byte).

**A flake that can't be re-run (2026-11-29):** every run ends with `STATE-BLOCKS lo hi step h…` lines (the semantic hash
per 4 KB of .data, per 64 KB of the arena). `corpus --check` passes each run its expected `state_sem` (`--expect-sem`): a
run that ends elsewhere logs `STATE-MISMATCH` and writes its own `state_mismatch.rhs` (fetched); a passing run's blocks are
kept in `$DIORAMA_EPHE/state-blocks/<scen>/<sem>.log`, and a regression prints the blocks that differ from them.
`rhost.py diff A/rhost.log B/rhost.log` compares two runs' blocks. `det SCEN --standalone` = the standalone gate's runs.

**Stable across rhost rebuilds:** anything retail may point at that rhost owns lives at a fixed VA
— fake COM objects and the command line / environment (`rh_fixed_alloc`, 0x5f080000), host code
retail keeps the address of (the CRT caches `EncodePointer`/`DecodePointer` per thread:
`rh_fixed_code` thunks on the stub page 0x5f000000). Check: `RHOST_CFLAGS=-DRHOST_PERTURB_LAYOUT`
shifts every host function by 4 KB — the hash must not move (verified 2026-10-14).

**Observer effects (measured 2026-10-14):** two channels let an observer change the replay.
(1) Host code on retail's stack changes what retail later reads below its ESP (see "stack
garbage"): the old shadow wrappers drifted a full-speed replay; hooks now run on the stack-neutral
trampoline (below) and a 15-shadow replay ends with the pure run's state hash and D3D stream.
(2) Wall-clock speed reached retail through the clocked movies (quirk #11): every slow run drifted
— 18 shadows at 24 fps (`mt=143`/`289`), four hot watchpoints (`mt=91`), `--slow-ms 40` (`mt=347`),
even periodic `--hash-every` stalls, sometimes — until `rh_movie.c` removed the movie clock; a
24 fps replay now ends exactly like a 1,300 fps one, stream included. `--watch-write` / `--trap`
still dispatch exceptions on retail's stack (channel 1): use them to find writers, never to
compare state.

## D3D9 call stream (`--d3d`; `--extra "--d3d-log A-B"`)

Every proxied call passes `px_log` (`rh_d3dpx.c`): the (interface, slot), the proxy, every
argument (the run's window handles and addresses inside the stack reservation masked — so a port
function calling from the hook stack hashes like retail), the data argument pointers name (matrices,
viewports, lights, constants, UP vertex/index data, rects, declarations, shader tokens — such an input
pointer itself counts only as DATA / NULL: D3D copies the data during the call, so where a caller keeps
it, retail's .rdata or a port's own table, is not part of the stream; out-pointers keep their value), and at
Unlock/UnlockRect the bytes retail wrote into the mapped region (texture rows = width × bytes per
pixel, never pitch padding) fold into a per-frame hash: `d3d_stream.txt` = one line
`frame calls hash` per Present, `RESULT … d3d=` the hash over all frames, `det --d3d` compares two
runs frame by frame. `--d3d-log A-B` writes every call of frames A..B to `d3d_log.txt` with
retail's return address (`@va`), the bytes of each unlocked region and, under a call, the first 64 bytes of its first two data arguments (`arg[n]`: constants, matrices, viewports … as hex words). The rendering gate: a
hybrid run must reproduce pure retail's stream. Slot names and argument counts come from the
toolchain's `d3d9.h` (`gen_d3dtab.py` → `rh_d3dtab.h`).

## Not yet

- With a real device the movie graph itself still runs (headless: a fake, `rh_dev_movie.c`; real decode threads; an audio stream, when retail adds one
  — flag `0x5676aa` — goes to DirectShow's own audio renderer, not rhost's fake DirectSound); only
  its clock is gone.

- DirectShow/DirectDraw COM calls still run on retail's stack (only scrubbed after the movie
  class's entry points): wrap their vtables if another uninitialized read ever shows up.
