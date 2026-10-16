# tools/rhost — in-process retail host (Ys VI)

Runs the user's own `ys6_win_dx9.exe` **inside our process**, deterministically, so the retail
side of every comparison is a reproducible function of (save, input trace). Ported from
OpenSummoners' / openrecet's `tools/rhost` (their 2026-10-13/14 methodology) to ys6: MSVC 2008,
Direct3D 9, DirectInput8, DirectSound8 (+ Ogg Vorbis streaming), a sound thread, DirectShow
movies, QueryPerformanceCounter pacing. Findings: `docs/findings/in-process-retail-host.md`.

## Quick use (from maximus; runs on the Windows box)

```sh
python3 tools/rhost/rhost.py setup                       # one-time: build, stage, runner task, game copy
python3 tools/rhost/rhost.py boot --frames 600 --shot-at 300,599     # smoke: boot → logo → title
python3 tools/rhost/rhost.py det boot -n 3 --frames 600  # determinism gate
python3 tools/rhost/rhost.py verify                      # every scenario (or boot) × every shadow hook
                                                          # (pacer full-state shadows: every 1000th call; --pacer-every 1 = all)
python3 tools/rhost/rhost.py boot --hook replace:nnk_find    # hybrid: the port INSTEAD of retail
python3 tools/rhost/rhost.py run SCEN --shot-every 60    # replay tests/scenarios/SCEN/trace.jsonl
python3 tools/rhost/rhost.py record NAME                 # HUMAN PLAY on the Windows desktop → trace
python3 tools/rhost/rhost.py record NAME --from SCEN     # …starting with the saves SCEN ends with (Load Game)
python3 tools/rhost/rhost.py coverage                    # first-hit coverage of every IDA function
python3 tools/rhost/rhost.py boot --extra "--watch-write 5da35c@0"   # who writes this address? (@0 = from entry)
python3 tools/rhost/rhost.py boot --extra "--trap 4d8710"            # registers at an instruction
                                     # (both perturb retail: never compare state from these runs)
python3 tools/rhost/rhost.py port --frames 300           # the PORT on the desktop (own dir, UserProfileHere=1)
```
Results land in `$DIORAMA_EPHE/rhost-runs/<batch>/<run>/` (`rhost.log`, last line
`RESULT key=value…`; shots `shot_fNNNNNN.png`; dumps `state_*.rhs`). The driver rebuilds +
restages automatically when `tools/rhost/*.c|h|sh` or `src/*.c|h` change.

## Scenarios — `tests/scenarios/<name>/trace.jsonl`

```
# comments
{"meta": {"edition": "dx9"}}                 optional
{"savefile": "@scenario:field-combat"}       optional: the run starts with this AppData profile (below);
                                             "@fresh" (default) | "@scenario:NAME" | a path relative to the
                                             trace (a FALCOM\ys6_win tree or .tar.gz)
{"inputs": "@scenario:field-combat"}         a VARIANT: NAME's input lines (and NAME's start, unless a
                                             savefile is given) — no input lines of its own
{"ini": {"renderer": {"BackBufferWidth": 1280}}}   overrides in the run's ys6_win.ini (section "" = top)
{"frame": 620, "keys": [28]}                 from frame 620 on (620 Presents done), exactly DIK 0x1c is held
{"frame": 624, "keys": []}                   …released
```
A LEVEL format (sticky until the next line) of DirectInput scancodes keyed on the Present
count — the siblings' schema. `rhost.py record` writes the same format.

**Variants (2026-10-15)** replay a scenario's input under another config: `field-combat-720p` (1280×720)
and `field-combat-5x4` (1280×1024) run the virtual-640×480 screen scale and the 4:3 fit, which 640×480
never does. Retail's play is NOT resolution-independent: the RNG position drifts between frames 6000
and 6600 (+3 draws at 720p, −1 at 5:4) and the plays part ways later (by frame 26,000 Adol is elsewhere)
— each variant is its own deterministic play (`det -n 2 --d3d` PASS), blessed separately.

**Recording under another config (2026-10-15):** `record NAME --ini SECTION.KEY=VALUE` (repeatable) patches
the run's ys6_win.ini and writes the same `{"ini": …}` line into the trace, so replays run it too — a play
recorded at 1280×720 is its own scenario (not a variant: plays at other sizes part ways, quirk #20).

**Profiles — saves carried between scenarios (2026-10-15).** Retail keeps config + saves in
`%APPDATA%\FALCOM\ys6_win\` (`ys6_NN.nacci`, slot N+1; the title probes 64 names with `CreateFileA`
and puts the cursor on Load Game when one exists). Every run fetches the tree retail ends with
(`<run>/appdata_end/`); `expected.json` pins it by hash (`"profile": {file: sha256[:16]}`, part of the
corpus and hybrid gates); `corpus --bless` and `record` keep the bytes in `$DIORAMA_EPHE/profiles/<scenario>/`
(saves are never committed). A scenario with `"savefile": "@scenario:NAME"` starts from NAME's stored
profile; missing or not matching NAME's blessed hashes ⇒ rhost.py replays NAME (pure) to regenerate it,
which must reproduce the blessed hashes. So a chain needs only the traces: the save bytes are a
function of (exe, parent trace). Measured: the `field-combat` replay writes `ys6_00.nacci` byte-identical
to the recording's (`dfe94f32…`); a trace from it loads slot 1 into Quatera Woods. Retail never reads a
save's file times (`GetFileTime` / `_findfirst32` users `0x4c1d30`, `0x4c7800` are uncalled), and the save's
own date comes from the virtual clock (04/12/2018 12:06:25 in slot 1).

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
| window messages | WM_ACTIVATEAPP drives the pump's active flag; Alt+Enter / SC_MAXIMIZE toggle fullscreen | WndProc filter drops OS activation/focus/input/timer/paint; one synthetic WM_ACTIVATEAPP(1) at first show |
| single instance | `FindWindowA("Falcom")`, mutex `MutexYs6Game` | FindWindowA finds nothing; unnamed mutex |
| files | archives read-only; config + saves under `%APPDATA%\FALCOM\ys6_win\` | overlay: game dir read-only, writes copy-on-write into the run dir; `SHGetKnownFolderPath` (fetched by `GetProcAddress`) → `<game>\appdata` (whited-out unless the run dir has it); `steam_api.dll` / `Galaxy.dll` whited out ⇒ retail runs without Steam/GOG |
| config | `ys6_win.ini` read only when `IniVersion` = 259; the D3D path keeps `Windowed=1` only when `Device`/`Adapter` are configured (else it resets to fullscreen defaults) | `tools/rhost/ys6_win.ini` staged into every run (retail defaults + windowed 640×480) |
| input | DirectInput8 keyboard + mouse; numpad via `GetAsyncKeyState`/`keybd_event` | fake DirectInput8 fed by the trace (`rh_dinput.c`); mouse never moves; no joysticks |
| sound | DirectSound8 + 3D listener; streams refilled from `GetCurrentPosition` | silent fake DirectSound8, cursors on the virtual clock, fixed-address buffer pool (`rh_sound.c`); EAX reported absent |
| registry / system info | D3D `LoadDebugRuntime` probe; memory / disk-space queries | registry keys absent; fixed `GlobalMemoryStatus` / `GetDiskFreeSpaceA` |
| D3D device | `CreateDevice` without `FPU_PRESERVE` (x87 → 24-bit, as on a real launch) | wrapped: retail's params kept, the real call gets `PresentationInterval = IMMEDIATE`; Present/Reset patched |
| COM pointer values | the draw-list sort keys on `IDirect3DTexture9*` (engine quirk #9) | every D3D9 object retail sees is a **proxy at a fixed address** (`rh_d3dpx.c`, 0x5f100000.., slots in creation order): counting forwarder thunk per (interface, slot), wrappers unwrap/wrap interface arguments; D3DX loaders run on the real device; `--no-d3dpx` = real objects |

Residual run-to-run differences: slots holding system-DLL/COM pointers and copies of the
window handle, listed in `volatile.dx9.txt` (calibrated by `rhost.py det SCEN --calibrate`,
masked in `state_sem` by ADDRESS; `state_full` hashes every byte).

**Stable across rhost rebuilds:** anything retail may point at that rhost owns lives at a fixed VA
— fake COM objects and the command line / environment (`rh_fixed_alloc`, 0x5f080000), host code
retail keeps the address of (the CRT caches `EncodePointer`/`DecodePointer` per thread:
`rh_fixed_code` thunks on the stub page 0x5f000000). Check: `RHOST_CFLAGS=-DRHOST_PERTURB_LAYOUT`
shifts every host function by 4 KB — the hash must not move (verified 2026-10-14).

**Measured 2026-10-14 (Windows 11, en-US):** boot → Falcom logo movie → title, 600 frames:
one semantic hash across runs and rebuilds (`5d89abd26e867a7a`; `7640eeab…` before the
EncodePointer thunks moved to fixed addresses); `det` PASS with 0 non-pointer differing dwords.

**Measured 2026-10-14, `newgame-intro` (26,754 frames):** `det -n 2 --d3d` PASS — one semantic
hash (`c7fd890b69980627`) and the whole D3D9 call stream identical frame by frame
(`d3d=b59a23a9872a0316`).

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
retail's return address (`@va`) and the bytes of each unlocked region. The rendering gate: a
hybrid run must reproduce pure retail's stream. Slot names and argument counts come from the
toolchain's `d3d9.h` (`gen_d3dtab.py` → `rh_d3dtab.h`).

## Hooks — port functions vs retail on identical state (`--hook shadow:NAME[@N],replace:NAME`)

`rh_hooks.c` registry; port code is linked in with the port's own flags. A port function never
calls its own retail VA. Add one = `pre`/`post`/`rep` functions + a table row (with the bytes the
retail function pops) + `VERIFY_HOOKS` in `rhost.py`.

**Stack-neutral trampoline:** a hooked call site jumps to a stub that writes nothing below ESP,
switches to the hook stack (0x587f0000 down, inside the main stack reservation) for `pre`
(snapshots), then enters retail at the caller's exact ESP with only the return slot swapped for
the post stub; post puts the caller's return address back into the dead slot and runs `post` (the
port on the restored pre-state, compare, retail's outcome restored) on the hook stack. In
replace mode `rep` runs on the hook stack and the stub returns with the callee's pop count. So
shadows leave retail's stack byte-identical to a direct call. Hooks NEST: a stub entered while
ESP is already off retail's stack (the hook stack, a fiber's) stays there; one entered from
retail's stack switches to `g_hook_top` (HOOK_TOP, or just below the live port frames while a
port function is calling into retail); the single-slot globals are put back for the outer frame.

**Replace mode returns the caller's ECX / EDX (2026-10-15):** a replaced function hands back EAX (and
st0 for `fret`), EDX only when the port sets `r_edx`, and otherwise the ECX / EDX the caller passed. Retail
is built with whole-program optimization: callers keep live values in registers across calls to leaves
that never touch them — `0x41172b` loads a flag's group into EDX, calls `0x4107e0` and compares EDX after.
Before, replace returned EDX = 0 and ECX = the return address: town-shop-2 then placed one channel's UVs
differently (shadow saw nothing — the return value was right).

**Shadow mode returns retail's ECX (2026-10-15):** the post stub keeps EAX / ECX / EDX as retail's function
returned them (before, ECX came back as whatever the post handler left): `0x401120` reads its record through
ECX after calling `0x4010e0`, which leaves ECX alone — a shadow on `0x4010e0` crashed the replay at once.

**Entry hooks (2026-10-15):** a function reached only through pointers (a render task the flush calls by
register) has no call site to redirect; its row's `.entry = 1` makes replace mode also write a `jmp` to the
hook stub over its first instruction (the stack there is a call site's, so the stub is the same). Replace
only — shadow needs retail's body.

**d3dx9_43.dll is delay-loaded (2026-10-15):** a static import mapped it before `main()` reserved the fixed
ranges, and its ASLR base persists while any process maps it — once it sat at 0x66cb0000, inside the sound
pool. `build.sh` links a dlltool delay library; the DLL loads after the reservations.

**Retail call gates (2026-10-15):** a port function that calls retail code — an unported callee,
a draw callback — does it through a per-call-site pointer (e.g. `src/rflush.h` `g_rflush_calls`),
which rhost binds to a gate: the callee runs on retail's stack at the ESP retail's own call would
have (from the replaced function's entry ESP — the replace wrappers push it as a context — and
retail's frame layout at that site), after retail's dead stack below is zeroed. Every run zeroes
it at the same retail call sites too (`rh_scrub.c` scrub-before, pure runs included), so the
callee finds the same stack whether retail or the port made the call. Needed because retail
reads uninitialized stack and the system COM code it calls directly (the movie's DirectShow)
behaves by its stack: before gates, draw callbacks run under the port's flush on the hook stack
left stack-address halves in heap tables (quirk #14) and DirectShow allocated differently.
External calls (IAT, D3D) from the hook stack switch to the system stack like calls from
retail's stack; only calls already outside `[SYS_TOP, RETAIL_HI)` go direct.
A gate's ESP may come through a chain of port frames: the archive load `0x401540` (call site `0x401d09` in
`0x401cd0`) is gated from a replaced `0x401cd0` (context = its entry ESP) or from GoWndText's draw calling the
port's `ani_get` directly (context = the draw's entry ESP; `0x401cd0`'s entry = the draw's body ESP − 8, both its
call sites pushing one argument).

**Uninit-fix (`rh_uninit.c`, OpenSummoners origin):** sites where retail copies uninitialized
bytes into state or the D3D stream are zeroed in every run (quirks #10, #14, #15; the corpus is
blessed with them; `--no-uninit-fix` = raw retail). Census recipe for the next one: per-100-frame
`--hash-every` pure vs hybrid → `--dump-at` both → `rhs.py` → `--watch-write VA@F` on a differing
dword → read the writer.

| hook | retail | port | evidence (boot, 600 frames; `newgame-intro` = 26,754 frames, 2026-10-14) |
|---|---|---|---|
| `nnk_hash` | `FUN_004d2d30` | `src/nnk.c nnk_hash` | shadow 4,444 calls / 0 diverge |
| `nnk_decrypt` | `FUN_004e5b00` | `nnk_decrypt` | shadow 8 / 0; replace: end state identical |
| `nnk_find` | `FUN_004d36e0` (thiscall on the VFS at 0x5dac28) | `nnk_find` | shadow 4,444 / 0; replace: end state identical |
| `pacer_init` | `FUN_004dd2a0` | `src/pacer.c` (bound to retail's 0x56a030 / 0x5e64d0 + the virtual clock) | full-state shadow 1 / 0 |
| `pacer_measure` | `FUN_004dd060` | `pacer_measure` | full-state shadow 603 / 0 |
| `pacer_substep` | `FUN_004dcf10` | `pacer_substep` | full-state shadow 1,199 / 0 |
| `ini_int` / `ini_float` / `ini_str` | `FUN_004c8f10` / `FUN_004c8f80` / `FUN_004c8ca0` (thiscall, STL object) | `src/ini.c` — differential: the port parses the same file, selects the section retail has selected | boot: 76 / 4 / 40 queries, 0 diverge (also on an ini built to hit quirks #6–#8) |
| `crandom_init` / `crandom_reload` | `FUN_004dedf0` / `FUN_0040c550` (thiscall on 0x5e6520) | `src/crandom.c` (bound to retail's instance) — block shadow: the 0x580-byte state + result | newgame-intro: 1 / 225, 0 diverge |
| `random_u32` / `random_u15` / `random_discard` | `FUN_00429050` / `FUN_0040cfa0` / `FUN_004dee40` | `random_u32` / `random_u15` / `random_discard` | newgame-intro: 48,438 / 2,947 / 1, 0 diverge |
| `draw_alloc` / `draw_alloc_n` | `FUN_004dd6b0` / `FUN_004dd6f0` | `src/drawlist.c` (bound to the layer table 0x5e27b8) — layer entry + written headers | newgame-intro: 472,207 / 21,304, 0 diverge |
| `draw_sort_depth` / `draw_sort_batch` | `FUN_004dd4d0` / `FUN_004dd5c0` (+ insertion sorts `0x4dd3d0` / `0x4dd450`) | `draw_sort_depth` / `draw_sort_batch` — same input copy, same permutation | newgame-intro: 1,575,538 / 14,417 (recursion included), 0 diverge |
| `d3dvbuf_*` / `d3dibuf_*` (create, lock, lock_ring, unlock, release) | `FUN_004e0e10` `FUN_004e0ee0` `FUN_004e0df0` `FUN_004e10a0` / `FUN_004e0f70` `FUN_004e0fe0` `FUN_004e1030` `FUN_004e0f50` `FUN_004e10e0` (thiscall on retail's buffer objects) | `src/d3dbuf.c` — **replace only** (they call Direct3D) | hybrid newgame-intro: VB ring 574,002 locks, IB ring 170,495, creates 8 + 4 → state + D3D stream = pure (release: 0 calls) |
| `nnk_open` / `nnk_read` | `FUN_004d3820` / `FUN_004d3240` (thiscall on a `{entry, pos}` handle; the VFS pointer 0x5db118 and the read counter 0x5db110 bound) | `src/nnk.c` — replace | hybrid newgame-intro: 1,881 / 4,994 → = pure |
| `rs_load_shaders` / `rs_release_shaders` | `FUN_004ef700` / `FUN_004ef650` (cdecl; the source table 0x56a190 + prefix 0x5da520 bound; blocks from retail's `new[]` via `g_sys.new_arr`; at startup rhost checks the port's transcribed declarations + shader records equal retail's) | `src/rshader.c` — **replace only** | hybrid newgame-intro: load 1 → = pure (release: 0 calls) |
| `rs_flush`, `rs_draw_mesh_rec` | `FUN_004dd9b0` (the draw-list flush) / `FUN_004e4aa0` (cdecl; staging 0x5dd77c / 0x5e2930 bound; its retail callees through gates: callbacks, `0x4e3e80`, `0x4f17f0`) | `src/rflush.c` — **replace only** | hybrid newgame-intro: 26,754 flushes → = pure; records: callbacks 331,172, submeshes 44,141, quads 83,328, mesh triangles 15,426,183; overlay 1 frame, fade 66, radial blur never |
| `rs_draw_tree` / `_morphed`, `rs_draw_model` / `_culled`, `rs_walk_models` / `_culled`, `rs_frustum_sphere`, `rs_draw_indexed`, `rs_upload_light_world` | `FUN_004e4e70` `FUN_004e4ee0` `FUN_004e4b10` `FUN_004e4800` `FUN_004e4e20` `FUN_004e4e90` (thiscall) `FUN_00427720` `FUN_00427620` `FUN_004da0c0` (+ the record fillers `FUN_004e2f80` / `FUN_004e2f30`, unhooked) | `src/rmesh.c`, `src/rxform.c` — **replace only** | hybrid newgame-intro: trees 21,240 + 1,476 morphed (models: none skinned / untextured / frustum-tested; submeshes opaque 410,218, sorted alpha 20,996, layer 10 44,879), frustum 87,421 calls from retail (23,265 outside) → = pure |
| `rs_mesh_material`, `rs_set_stream` | `FUN_004e3e80` (thiscall, pops 16) / `FUN_004d8e40` (animation globals 0x5dd770 and the wind / water constants 0x56a090 bound; the 145-entry shader table and the constants checked against retail at startup) | `src/rmesh.c`, `src/rstate.c` — **replace only** | hybrid newgame-intro: 410,755 hooked calls (kind 26 410,218, kind 73 537) + the flush's own (mesh records: kind 26 only; wind 15.1 M, water 35,970, alpha 40,266) → = pure; flat and skinned paths never run |
| `rs_upload_world` / `_lights` / `_camera` / `_camera2`, `rs_material_shader`, `rs_mesh_end` | `FUN_004d9e80` `FUN_004da020` `FUN_0043bb30` `FUN_004a2990` `FUN_004dae80` `FUN_004e3e10` (camera block 0x5da630, scene state 0x5e6298, special textures 0x5e2780 bound; D3DX from the same d3dx9_43.dll) | `src/rxform.c`, `src/rmesh.c` — **replace only** | hybrid newgame-intro: world 533,506, lights 236,288, camera 35,400, camera2 26,754, material 88,404 (the `hook-note` line: only the `_lN` path, light counts 0 / 1), mesh_end 192,147 → = pure |
| `rs_screen_scale`, `rs_aspect_x` / `_y`, `rs_fit`, `rs_fit_x` / `_y` | `FUN_004d9460` `FUN_004d7110` `FUN_004d7130` `FUN_004d71e0` `FUN_004d74d0` `FUN_004d74f0` (cdecl; the fit and getters return in st0 — `fret` hooks: the post stub pops retail's st0 before host code runs and reloads it; the screen scale 0x569fd8 / 0x5e2898 bound) | `src/rsprite.c` | shadow (2026-10-15): screen scale 2.39 M calls, fit 1.37 M (720p: x, modes 1–3) + 1,248 (5:4: y, mode 0) + 96, 0 diverge, runs end = pure; cover and the y modes 1–3 never run |
| `rs_channel_draw` | `FUN_00425500` (thiscall, the 2D screen channel; the glyph pass through the retail call gate 0x4258ba → 0x4dfcd0 on the text object 0x573468; the text quads: the port's `rt_draw`) | `src/rsprite.c` — **replace only** | hybrid, 4 scenarios: 209,786 quads (720p: 66,345 screen-scaled, 54,793 x-fitted, 9,213 unscaled) → = pure; field-menus: 1,514 text channels → = pure; y-fitted never runs |
| `rt_layout`, `rt_measure`, `rt_glyph` (+ `_find`, `_slot`, `_compact`), `rt_blit`, `rt_set_font`, `rt_measure_spaces`, `rt_tag`, `str_parse_ints`, `str_prefix_nocase`, `rect_clip`, `crt_qsort` | `FUN_004dfcd0` / `FUN_004df680` (thiscall on a text object; the texture, the glyph cache 0x5e6b2c, the tables 0x5e6aa0 / 0x56a084 bound; GDI through retail's import slots = rh_gdi's fake handles) `FUN_004ecc90` `FUN_004ecab0` `FUN_004ecbb0` `FUN_004ecc10` `FUN_004df2f0` `FUN_004df550` `FUN_004df1b0` `FUN_004df470` `FUN_004c37a0` `FUN_004c3560` `FUN_004c2120` `FUN_004fbff0` (libcmt `_qsort`; retail comparators called directly — pure leaves) | `src/rtext.c`, `src/strutil.c`, `src/image.c`, `src/crt.c` — the tag reader, parser, prefix test, clip, glyph lookup and qsort: shadow + replace; the rest **replace only** | shadow (2026-10-15, 5 scenarios): qsort 386 calls (the archive merge `0x4d3850`: 13,457 records with 1,495 tied neighbours, byte-identical), prefix 336k, parser 104k, tag reader 105k, clip 145k, glyph lookup 415k → 0 diverge; transcribed tables (tag names 0x56a040, cosines 0x5377d0) and the character-class predicates (0x535920, 0x5358b4, 0x569930) checked = retail at startup; replace: layouts 15,582 / scenario (cached 13,037, cleared 2,697, stopped by the reveal 61), measures 10–212 / scenario (all scaled; 720p: aspect-widened advances) → state + D3D stream incl. texel bytes = pure. Never run: unscaled text objects, uncachable glyphs, failed rasterization, the tags x / rot / stpos / ldpos / code / font / ruby / endruby |
| `rm_*` (the pause menu's leaf drawers: panels, slot grids, status, tab bar, icon getters), `rs_channel_colors` / `_fade` | `FUN_0040ee70` `FUN_0040f680` `FUN_0040ff60` `FUN_00412c90` `FUN_00414590` `FUN_00415200` `FUN_00416040` `FUN_0041ab30` `FUN_0041f310` `FUN_0041b340` `FUN_0041e550` `FUN_0049b950` `FUN_0049b970` / `FUN_004247c0` `FUN_004247e0` (thiscall on retail's menu objects; the slot grids 0x558738 / 0x558c08 / 0x558d50 / 0x558e70 bound) | `src/rmenu.c`, `src/rsprite.c` — **replace only** (icons: shadow too) | hybrid (2026-10-15), field-menus: tab bar 5,602, status 1,596, grids 330 / 2,738 / 1,753, panels 1,306, fades 8,600 → state + D3D = pure; the 8-slot grid never runs |
| `rf_build`, `rf_measure`, `rf_draw`, `str_hexdigit` | `FUN_0042dae0` (12 args — hooks capture 16 stack dwords) / `FUN_0042e200` / `FUN_0042e360` (cdecl; the font objects are retail's) / `FUN_004c35b0` | `src/rfont.c`, `src/strutil.c` — the builder, the measure, the hex digit: shadow (the port writes into scratch, compared with what retail wrote) + replace; the draw **replace only** | shadow (2026-10-15, 5 scenarios): builder 174k calls = 1.45 M glyph quads (720p: anchored fits), measure 36k, hex digit 54k → 0 diverge; hybrid: 50k draws / scenario → = pure. Only the screen layout (FVF 0x144) is compared in the corpus's 14 direct builder calls |
| `rf_sys_measure`, `rf_sys_draw` | `FUN_0042c860` / `FUN_0042c9d0` (cdecl; the texture slot 0x578074 bound, the width table 0x52f968 transcribed and checked = retail at startup) | `src/rfont.c` — the measure: shadow + replace; the draw **replace only** | shadow (2026-10-15): measure 38,796 calls (field-menus 15,240, newgame-intro 864, town-shop-2 22,692) → 0 diverge; hybrid: town-shop-2 8,663 draws → = pure. Only 640×480: the anchored fits never run; no glyph-less string (quirk #21's leak) |
| `rs_color_mul`, `str_subst_find` / `str_subst_apply`, `rm_infobar_draw` | `FUN_00416da0` (the unit table 0x5373d0 transcribed + checked) / `FUN_00446f50` `FUN_00447270` (cdecl; the substitution table 0x5a0890 bound) / `FUN_00417200` (thiscall on 0x5b4730; the text object 0x57db48 and the font 0x57d378 bound) | `src/rsprite.c`, `src/strutil.c`, `src/rmenu.c` — colour and substitutions: shadow + replace; the bar **replace only** | shadow (2026-10-15): colour 2,990 calls (town-shop-2, the shop), substitutions 1,054 → 0 diverge; hybrid 113 functions → 7/7 = pure, the bar 17,474 draws (the price box shown 2,357). Never run: the substitution table loaded (`0x5a089c` = 0 in every scenario: the lookup never runs), the bar's price / "G" / top and bottom texts |
| `rm_cgrid12` / `32` / `24`, `rs_channel_rect` | `FUN_004142b0` `FUN_00418f60` `FUN_0041a7d0` (thiscall on retail's menu objects; the counted grids 0x558a58 / 0x5590c8 / 0x559548 and the active id 0x579a24 bound) / `FUN_00424630` (thiscall, pops 24) | `src/rmenu.c`, `src/rsprite.c` — the grids **replace only**, the rect setter shadow + replace | shadow (2026-10-15): rect 18,754 calls (all 7 scenarios) → 0 diverge; hybrid 117 functions → 7/7 = pure: 12-grid 655 (field-menus), 32-grid 1,980 (field-menus, newgame-intro, town-shop-2: its counts = the system font's 8,663 draws). The 24-grid never runs (tab 1 with `0x57a014` > 0) |
| `rm_flag_group`, `rm_flags_panel` | `FUN_004107e0` (stdcall; the flag bytes 0x57a16c bound) / `FUN_00410980` (thiscall on 0x5afb70; the flags' group table 0x558474 bound) | `src/rmenu.c` — the group test shadow + replace, the panel **replace only** | shadow (2026-10-15): group test 528 calls → 0 diverge; hybrid 119 functions → 7/7 = pure (needs replace's ECX / EDX hand-back: 0x41172b), the panel 1,980 draws — only its head: the body (+0x2C0 shown, states 3–4) never runs |
| `rm_save_list` | `FUN_0041d700` (thiscall; the save summaries 0x572e48 bound, the difficulty names 0x530b30 transcribed + checked) | `src/rmenu.c` — **replace only** | hybrid (2026-10-15) 120 functions → 7/7 = pure: 4,335 lists (loaded slots: town-shop-2 5, empty ones). Never run: a broken save, mode 3, a Catastrophe save |
| `ps_equip_fx`, `ps_stats_with`, `rs_channel_uv`, `rm_stats_panel` / `_preview` / `_preview_equip` | `FUN_0042e870` / `FUN_0042eca0` (cdecl; the player block 0x5799d0, the item table 0x57dc08, the Catastrophe flag 0x57a014 bound) / `FUN_00424860` (thiscall, pops 16) / `FUN_0041c330` (thiscall, 13 dwords by value, pops 0x34) `FUN_0041cea0` `FUN_0041d080` | `src/pstats.c`, `src/rsprite.c`, `src/rmenu.c` — the stat calculation, its wrapper and the UV setter shadow + replace (both output blocks compared); the panel and its builders **replace only** | shadow (2026-10-15): stat calc 20,560 calls (worn sword / shield everywhere, armor 1,292 in town-shop-2), wrapper 715, UV 126k → 0 diverge; hybrid 126 functions → 7/7 = pure (panel 7,876 draws). Accessories: not counted |
| `rm_menu_draw` | `FUN_0049c450` (cdecl render task; the menu's statics 0x5a1db0.. bound; **entry hook**: no direct call sites) | `src/rmenu.c` — **replace only** | hybrid (2026-10-15) 127 functions → 7/7 = pure: 14,882 menu frames, tabs 0–6 all drawn |
| `rs_quad`, `rs_channel_reset` / `_tex` / `_mode`, `hud_text`, `hud_time`, `hud_draw` | `FUN_004e5480` (cdecl) / `FUN_004245d0` `FUN_004248a0` `FUN_004248b0` (thiscall) / `FUN_00444040` `FUN_00444090` (cdecl; st0 returns the x: `fret`) / `FUN_004450b0` (thiscall, pops 4; the HUD globals `g_hud` bound) | `src/rsprite.c`, `src/rhud.c` — the quad and the channel setters shadow + replace; the HUD and its text helpers **replace only** | shadow (2026-10-15): quad 2.0 M calls (720p: 236k x-fitted), reset 4.9k, tex / mode 16.5k → 0 diverge; hybrid 134 functions → 7/7 = pure (HUD ~160k frames). Never run: the active item's icon, the time-attack timers, Catastrophe mode |
| `ps_item_price`, `rs_channel_text`, `sh_draw` + `sh_cgrid12` / `sh_cgrid4` / `sh_list` / `sh_panel` / `sh_panel2` / `sh_qty` / `sh_upgrade` / `sh_upanel` / `sh_uresult` | `FUN_00445960` (cdecl; item 22's two prices 0x530b3c transcribed + checked) / `FUN_004248c0` (thiscall, pops 8; the channel fonts 0x577790 bound) / `FUN_0049d520` (cdecl render task, **entry hook**; the shop's statics 0x5b5310.., the sword records 0x558280, the held grids 0x559960 / 0x559b10, the result texts 0x52d568 bound) + `FUN_004230e0` `FUN_00423b70` `FUN_00421ef0` `FUN_004243f0` `FUN_004210b0` `FUN_00420da0` `FUN_0040e9b0` `FUN_0040d570` `FUN_0040cc20` (thiscall) | `src/pstats.c`, `src/rsprite.c` (shadow + replace), `src/rshop.c` (**replace only**) | shadow (2026-10-15): price 22,994 calls, channel text 34,047 → 0 diverge; hybrid 146 functions → 8/8 = pure (shop 4,269 frames); the panels alone replacing retail (task retail) → town-shop-2 + menus-wide = pure: 21,345 list rows, 3,764 sold out. Never run: the quantity box's inner panel (price × quantity, "(1-N)"), the Catastrophe grid, the whole upgrade window (`sh_upgrade` / `sh_upanel` / `sh_uresult`), item 22 on Hard / Nightmare |
| `hud_task` + `hud_quads` / `hud_gauge` / `hud_bar`, `rs_bind_vb_quads_vs3`, `d3dvbuf_put2`, `credits_draw` | `FUN_00437d30` (cdecl render task, **entry hook**) + `FUN_004444e0` `FUN_00444c10` (thiscall, pops 8) `FUN_00444d60` (thiscall; the three HUD objects 0x567700, the rewritten quads 0x567628, ring / pulse / Exp-base / lift globals bound; the .rdata quads 0x5308d0..0x530aa0 transcribed + checked) / `FUN_004dad80` / `FUN_00428720` (= 0x42c970) / `FUN_0040bd20` (the credits' 94 channels 0x56ef20 bound) | `src/rhud.c`, `src/rstate.c`, `src/d3dbuf.c`, `src/rcredits.c` — **replace only** | hybrid (2026-10-15) 153 functions → 8/8 = pure: the task 212,414 frames; the builders alone (task retail) → 5 scenarios = pure, `hud_quads` 104,639 frames (HP trail 265); boss-1 (2026-10-15, 159 functions → 9/9 = pure): the second object's gauge 1,853 frames, the third object's bar 38,720 (the boss), the ring 1,680. Never run: the credits roll's body, the sword-less paths |
| `pic_draw`, `rs_channel_tex_id` | `FUN_004a5f50` (cdecl render task, **entry hook**; the event-script picture, GoXx state 8) / `FUN_00424880` (thiscall, pops 4; the cSprite texture table 0x573388 bound) | `src/rpicture.c` (**replace only**), `src/rsprite.c` (shadow + replace) | (2026-10-15) shadow texture-by-id 4,128 calls → 0 diverge; hybrid 155 functions → 8/8 = pure; 720p: 3,748 fitted frames (names v000–v003 with their pillar-box panels, v120/v122/v123, t220a/t240c/t240e, hint1). Never run: the 16:10 panels (aspect 1–1.21), v010 / v11x / v2x / t220b / t220c / t230b (quirk #23) / t250c |
| `title_draw` + `title_rank`, `fmt_time`, `approach` | `FUN_00498a20` (cdecl render task, **entry hook**; its call 0x498d75 → `0x49f300` through a **retail call gate** at the body ESP entry − 0x8C, scrub-before site added) + `FUN_004a0590` (ECX: the window; its function-static quad 0x5b8f08 + guard 0x5b8f78 bound) / `FUN_004459a0` (cdecl) / `FUN_004c6460` (cdecl, AL) | `src/rtitle.c` (**replace only**), `src/gmath.c` + `fmt_time` (shadow + replace) | (2026-10-15) shadow approach 4,947 calls (up / down; other callers) → 0 diverge; hybrid 159 functions → 8/8 = pure, pure corpus unchanged with the new scrub site; title frames 10,249 (720p: 3,179 fitted), ranking 751 frames (its static init run). Never run: the second overlay (gate), the 1024×768 title texture, `fmt_time` with a record (only the 0 placeholder), approach "already there" from a shadowed caller |
| `boss1_draw`, `rs_upload_glow`, `fx_spin_draw`, `fx_ribbon_draw`, `sky_draw`, `rs_bind_vb_tris_vs17` | `FUN_0046f900` (cdecl draw callback, **entry hook**; the first boss) / `FUN_004d8fc0` (cdecl; c23's staging 0x569918 and DP3Bump 0x5676ad bound) / `FUN_004b7b10` (entry hook; `0x4b73b0` / `0x4b73c0` as inline x87 fsin / fcos) / `FUN_004bb280` (entry hook; the image textures 0x578060 bound) / `FUN_00498010` (entry hook + its direct call site) / `FUN_004dad00` (9 call sites) | `src/ractor.c`, `src/rfx.c`, `src/rxform.c`, `src/rstate.c` — **replace only** | hybrid (2026-10-15) 165 functions → 9/9 = pure: boss-1 — boss models 39,315 (glow 3,407, flat glow 100), spin quads 155,289 (fading 25,037), ribbons 12,366 (160,758 segments), sky box 36,631; the binder 54k in boss-1 + 64k over 6 other scenarios. Never run: DP3Bump (ini off), a saturated ribbon alpha, the glow's retail callers (other bosses' draws) |
| `anim_pose` (+ `anim_track_sample`, `anim_node_world`), `actor_draw`, `boss1_part_draw` | `FUN_004e3b80` (thiscall on a model context, pops 0x18; 12 call sites) + `FUN_004e3250` `FUN_004e31c0` / `FUN_00429a00` → `FUN_00428790` (cdecl draw callback, **entry hook**; the model contexts 0x577d34 bound) + `FUN_00427770` `FUN_00427790` `FUN_00424a60` / `FUN_0046fa20` (entry hook) | `src/ranim.c` (drafted by a delegated implementer from the asm, reviewed against it), `src/ractor.c` — **replace only** | hybrid (2026-10-15) 172 functions → 9/9 = pure: the actor draw 2,841,440 records (models 96k, strips 16k, camera-facing 1.26 M, world quads 1.47 M), the pose's retail callers 396k calls (boss-1: 10.4 M tracks, 318 blended), the boss's part 5,720. Never run: a model's uv scroll, model 0xAB (its light and the 0x800 mode bit), untextured / kind-0 sprites, model ids past 200 |
| `fx_particle_draw`, `popup_draw`, `fx_bill_draw`, `fx_bill_shadow_draw` | `FUN_004a47c0` + `FUN_004a2c90` / `FUN_004905b0` (GoPopup; `0x4901a0` / `0x4901b0` = inline x87 fsin / fcos) / `FUN_004a4a00` / `FUN_004a4c20` (cdecl draw callbacks, **entry hooks**) | `src/rfx.c` — **replace only** | hybrid (2026-10-15, with the pose users left out, then all) → 9/9 = pure: particles 1.1 M (phases 0 / 1 / 2 all, yawed 57k, additive 71k), popups 71k (pairs: sine 34k, flat 39k, cosine 26k), the standing sprites 49k (near, back dimmed, back lit) and their shadows 46k |
| `rs_fit_wide`, `rs_fit_wide_y`, `title_preview_draw`, `flash_draw`, `banner_draw`, `locus_draw`, `locus_trail` | `FUN_004d7570` / `FUN_004d7850` (cdecl, st0: the fit for the 2:1 area) / `FUN_00499010` (the title load window's preview) / `FUN_004429d0` (a screen flash) / `FUN_004b7780` (the area banner; quirk #16's y swap) / `FUN_0048de70` + `FUN_004ba860` (GoLocusSword; thiscall, pops 0x14; the effects 0x57ca08 and the map flag 0x579944 bound; drafted by a delegated implementer, reviewed) — draw callbacks: **entry hooks** | `src/rsprite.c` (the fits: shadow + replace), `src/rtitle.c`, `src/rfx.c`, `src/rhud.c`, `src/rlocus.c` (**replace only**) | hybrid (2026-10-15) 179 functions → 9/9 = pure: previews 15.7k, flashes 20k, banners 9.6k (alt 2.6k, x-fitted 5.3k), sword trails 53k (blended 46k, dimmed 48k). The fits run only inside the preview (port → port) in hybrid; verify: 31,412 calls each under retail's preview → 0 diverge |
| `dialog_draw`, `dialog_cue_draw`, `particles_draw` | `FUN_0049a9f0` (GoWndDialog's draw callback, **entry hook**; the cue template 0x5687d0 bound, its transcription and the frame's indices 0x533a08 checked = retail at startup) / `FUN_0049dde0` (the advance cue; also GoWndText's: call-site replace) / `FUN_0043bd80` (the ripples: the pool 0x55a074 bound; entry hook) — drafted by delegated implementers, reviewed against the asm | `src/rdialog.c`, `src/rparticles.c` — **replace only** | hybrid (2026-10-15) 182 functions → 9/9 = pure: dialog windows 12.4k frames (frameless 2.6k, icon 445, cue 79, choices + cursor 9.5k), the cue from retail's text window 9.7k, ripples 1.4 M (axis-aligned and oriented, fading 0.5 M) |
| `goxx_trail_draw`, `goxx_flare_draw`, `vec3_length`, `vec3_normalize` | `FUN_004a5410` (GoXx state 3's trail) / `FUN_004a5960` (state 5's lens flare; its 19 sprites 0x534ad8 transcribed + checked) — draw callbacks, **entry hooks** / `FUN_00403940` / `FUN_004039a0` (cdecl, st0; dozens of gameplay callers) — the table square root's 1280 dwords 0x535f68 transcribed + checked; drafted by a delegated implementer, reviewed | `src/rgoxx.c` — the draws **replace only**, the vector helpers shadow + replace | hybrid (2026-10-15) 186 functions → 9/9 = pure: trails 16.8k (fading 7.2k), flares 396, `vec3_normalize` 49 M calls and `vec3_length` 4.6 M replacing retail everywhere |
| `ani_get`, `ani_load`, `ani_find`, `ani_frame_index` | `FUN_00401cd0` (cdecl; the table 0x57a1d8 bound; its load through the retail call gate at 0x401d09) / `FUN_00401540` (thiscall, `retn 4`) / `FUN_004010e0` (thiscall; callers keep ECX across it) / `FUN_00401120` (thiscall, `retn 0Ch`) — the archive names 0x557000 transcribed + checked | `src/ani.c` (`docs/formats/aia.md`) — `ani_get` **replace only**; `ani_load` **shadow only** (the port's own unpack into a private scratch block + host heap, the read counter restored); the lookups shadow + replace | verify (2026-10-15, 9 scenarios): `ani_load` 510 loads / 0 diverge, `ani_find` 2.87 M, `ani_frame_index` 2.75 M / 0; host: all 239 names (29 not shipped) load, every frame decodes in both formats |
| `anitex_create`, `anitex_upload`, `img32_clear`, `img16_clear`, `img32_rle`, `img16_rle` | `FUN_004018f0` / `FUN_00401ef0` (thiscall; the texture object) / `FUN_004c24c0` / `FUN_004c4750` (thiscall on an image view) / `FUN_00401960` / `FUN_00401ab0` (thiscall, `retn 8`) | `src/rani.c`, `src/image.c` — the textures and clears **replace only**; the decoders shadow into a copy of the view's rows (+ a sentinel tail) and replace | verify: `img32_rle` 167k frames / 0 diverge (the 16-bit path never runs: every corpus device has 32-bit textures — host-tested only) |
| `wndtext_draw` | `FUN_0049e040` (GoWndText's draw callback, **entry hook**; `0x559fcc` = GoWndDialog's live count bound; its two quads 0x5686f0 / 0x568680 transcribed + checked) | `src/rwndtext.c` | hybrid (2026-10-15) 196 functions → 9/9 = pure: 40k draws, faces with entries in every one (the face-without-entry path never runs), the gated loads included |
| `rd_enum_devices`, `rd_enum_clamp`, `rd_cfg_caps`, `rd_init` | `FUN_004f0500` (thiscall, `retn 4`; the 443,188-byte enumeration object — IDA's stack tracking is 8 bytes off inside it) / `FUN_004efa80` / `FUN_004d6ed0` (thiscall, `retn 0Ch`) / `FUN_004d8800` (Subsys D3D::Initialize, once at boot; the device-type names 0x53a8a8 / 0x53a8a4 bound, the fog factors 0x5697b8 bound, `Direct3DCreate9` and the registry calls through retail's imports: rh_d3d's proxies, the absent registry) | `src/d3denum.c`, `src/rdevice.c` — the enumeration shadows on a copy of the whole object (the port queries the same proxied IDirect3D9 again; every byte compared), the clamp and the capability bytes on copies; the init **replace only** (its enumeration object on the hook stack, as retail's on its own: the out-pointers it hands Direct3D are masked in the stream alike) | verify (2026-10-15, 9 scenarios): the object, the clamp and the caps 9 / 0 diverge each (1 adapter, HAL + REF, 40 modes); hybrid 197 functions → 9/9 = pure, the D3D stream included |
| `frame_pre`, `rs_scene_reset`, `rs_c3_reset`, `rs_lights_reset` | `FUN_004461d0` (cdecl, no frame; its calls 0x4461ed → 0x436900 and 0x446314 → 0x4405c0 through retail call gates at its entry ESP; the flags 0x578bf4, the save block's light terms 0x57a184, 0x578c08, 0x5db114, the credits timer bytes 0x56eed0 / 0x56eed1 bound; `SleepEx` through retail's import) / `FUN_004d9110` / `FUN_004d91e0` / `FUN_004dab30` | `src/gframe.c`, `src/rscene.c` — frame_pre **replace only**; the resets full-state shadows (the layers, the scene, the special block, the render-target state, the triangle lists: retail's outcome saved, the pre-state put back, the port run, compared) + replace | verify (2026-10-15): `rs_scene_reset` 346,859 (every frame through 0x438230), `rs_c3_reset` / `rs_lights_reset` 206 each, 0 diverge; hybrid 201 functions → 9/9 = pure (206 scene changes, 206 continue / loads gated) |
| `pool_alloc`, `pool_free`, `actor_kill`, `objs_sweep`, `objs_reset` | the mempool's alloc / free, 25 byte-identical copies each (`FUN_00435d20`, `FUN_00435c70`, …: thiscall, `retn 4`; one row per copy under one name — a hook spec selects every row of its name) / `FUN_00448ed0` (thiscall) / `FUN_00436500` / `FUN_00436900` (cdecl; the 24 pools 0x559d38, the actor kinds 0x578bf0 and 0x579bfc bound; their 46 virtual deletes `push 1; call [vt+4]` through retail call gates at the entry ESP − 16 (0x436900's last seven, after its `pop ebp` 0x436e65: − 12), each with a scrub-before site of kind 2 (the 7 bytes `mov r,[r+4]; push 1; call r` moved into the stub); objs_reset an **entry hook**: frame_pre's gate enters it) | `src/gobj.c` — alloc / free / kill: full-state shadows (the pool head, live[0..n], slots[n−1..n] / the actor's state, flags, its kind's count, 0x579bfc: retail's outcome saved, the pre-state put back, the port run, compared) + replace; the sweeps **replace only** | verify (2026-10-16, 9 scenarios): `pool_alloc` 201,762, `pool_free` 200,921, `actor_kill` 1,082, 0 diverge; corpus --check PASS with the 46 new scrub sites; hybrid 206 functions → 9/9 = pure: 346,653 sweeps (158,982 gated deletes), 206 resets (3,755), every pool alloc / free replaced (none full) |
| `gload`, `gload_ckpt`, `nnk_encrypt`, `fpu_setup`, `fog_param`, `fog_slot`, `fog_put`, `ani_free` | `FUN_004405c0` (cdecl, the map change: **entry hook** — frame_pre's gate enters it; its unported call sites 0x4406a7 0x4406e7 (→ `0x4d54f0`) 0x4407b0 0x4407ba 0x4407c4 0x440807 (→ `0x4397e0` `0x4391e0` `0x43b290` `0x43aaa0`, ECX) 0x4408a0 (→ `0x4dc250`) through retail call gates at its body ESP, entry − 0x38, each a scrub-before site; the game block 0x579818, the checkpoint 0x578cb8, the visit block 0x5798cc, the .aso table 0x57bfb8 and the managers bound; `_control87` through retail's CRT 0x4f8054) / `FUN_004457f0` (cdecl, the checkpoint) / `FUN_004e5070` (cdecl) / `FUN_00406760` / `FUN_0043b2d0` (thiscall, `retn 10h`) / `FUN_0043b210` / `FUN_0043b340` (thiscall, `retn 4`) / `FUN_004010c0` (thiscall) | `src/gload.c`, `src/nnk.c`, `src/ani.c` — gload and ani_free **replace only**; the checkpoint a full-state shadow (the game block's 0x96c checkpointed bytes and the checkpoint: retail's outcome saved, the pre-state put back, the port run, compared); the cipher as the decipher's; fpu_setup the x87 control word + MXCSR + EAX; the fog zones' parameters (pure), slot and put (n, the 16 zones' on bytes, zone 0's parameters) + replace | verify (2026-10-16, 9 scenarios): `gload_ckpt` 72, `nnk_encrypt` 115, `fpu_setup` 412 (one change per scenario: 037f → 007f, quirk #5), `fog_param` 404, `fog_slot` 206, `fog_put` 386, 0 diverge; corpus --check PASS with the 9 sites; hybrid 214 functions → 9/9 = pure: 206 map changes (14 continue, 5 load, 187 other; never with the player alive, never `timeattack_init`), 1,462 gated calls, 180 retail fog puts (the map's .sfo) replaced |
| `rv_build`, `rv_planes`, `inv_sqrt` | `FUN_004c5dd0` / `FUN_004c5290` (cdecl; the view block 0x5da630 bound; D3DX = the system DLL, the heading through the CRT's x87 `_CIatan2` at its own word 0x133F: `crt_atan2`) / `FUN_004e2e10` (cdecl, st0: **fret**) | `src/rview.c`, `src/gmath.c`, `src/crt.c` — full-state shadows (the whole 0x520-byte view block / its planes: retail's outcome saved, the pre-state put back, the port run, compared) + replace; inv_sqrt pure | verify (2026-10-16, 9 scenarios): `rv_build` 292,331, `rv_planes` 292,331, `inv_sqrt` 2,226,235 (9 callers), 0 diverge; corpus --check PASS (the map change's camera gate and its scrub site gone: gload calls the port); hybrid 217 functions → 9/9 = pure. Never run: atan2's zero / infinite / NaN classes (PORT-DEBT atan2-special) |
| `rv_follow`, `rv_look` | `FUN_00439580` (cdecl, 5 arguments: fovy, the sway angle, base, target, the offset; the world's up 0x569a88 and the visit's offset 0x57996c / its flag 0x579978 bound) / `FUN_004c6150` (cdecl) | `src/rview.c` — full-state shadows (the view block, as rv_build's) + replace | verify (2026-10-16, 9 scenarios): `rv_follow` 292,125, `rv_look` 292,125, 0 diverge; hybrid 219 functions → 9/9 = pure (every rv_build now from the port: rv_follow's 292,125, the map change's 206) |
| `gcams_reset`, `gcams_slot`, `gcams_first`, `fog_reset`, `gentries_reset`, `gcam_reset`, `gzone_reset`, `gentry_reset` | `FUN_004397e0` / `FUN_00439160` / `FUN_004391e0` / `FUN_0043b290` / `FUN_0043aaa0` (thiscall on the managers 0x579708 / 0x5797b8 / 0x57980c; their objects' virtual resets through retail call gates at 0x4397ff (entry − 0x1c), 0x4391f3 (a tail call: entry + 4), 0x43b2a1 / 0x43aab0 (entry − 8) — from a replaced manager's context or the map change's port (body ESP − 4); scrub-before kinds 3 `lea ecx; mov eax,[edx]; call eax` and 4 `…; jmp eax`) / `FUN_00439940` / `FUN_0043b8e0` / `FUN_0043b110` (RegionCamera / RegionFog / RegionEntry's slot 0: **entry hooks**) | `src/gregion.c` — the managers full-state shadows (the manager and its whole object array; the port's run dispatches to the port's class resets — one class per manager — so the class resets are verified there) + replace; the class resets replace only | verify (2026-10-16, 9 scenarios): `gcams_reset` 215, `fog_reset` 215 (+ the 9 boots' builds), `gcams_slot` / `gcams_first` / `gentries_reset` 206, 0 diverge; corpus --check PASS (the 4 E8 sites traded for 4 indirect); hybrid 227 functions → 9/9 = pure: gated virtual resets camera 13,760 (215 × 64), first 206, fog 3,440, entries 6,592, every one into the port |
| `gcams_update`, `gcams_pick`, `gcam_terms_update`, `gcam_spec_eval`, `gshape_xform`, `gcam_subject`, `box_test`, `box_test_rot`, `box_clamp`, `box_clamp_rot`, `ease`, `ease01` | `FUN_0043a240` (thiscall; reached by `0x435a30`'s tail call `jmp` at 0x435a5b: hook flag **`.tail`** redirects E9 jumps too; its call 0x43a8f5 → `0x4d67c0`, the DirectSound listener, through a retail call gate at entry − 0x20, a scrub-before site; the subject 0x578a7c, the player 0x578a80, 0x579c5c, 0x5a0ae4, 0x578c00, 0x5676ab bound) / `FUN_00439e90` / `FUN_00439d80` / `FUN_00439ac0` (stdcall, `retn 18h`) / `FUN_004394c0` / `FUN_00448f30` / `FUN_00495150` / `FUN_004c6d50` / `FUN_004c64d0` / `FUN_004c6e10` / `FUN_004e5650`, `FUN_004393e0` (**fret**) | `src/gregion.c`, `src/gmath.c` — the geometry, the ease and the subject's point pure; the shape transform and the spec on their saved inputs (out may alias in); the region's terms, the pick and the update full-state shadows (the region / the manager + its 64 regions + the out slot / + the view block), the update's listener a recorder in the port's run, checked against the position and cosine-table pair retail's `0x4d67c0` left at 0x569dd4 | verify (2026-10-16, 9 scenarios): `gcams_update` 292,128 (listener 292,125 = retail), `gcams_pick` 292,128, `gcam_terms_update` 304,421, `gcam_spec_eval` 608,842, `gshape_xform` / `box_clamp` / `box_clamp_rot` 278,640, `box_test` 1,262,966, `box_test_rot` 1,247,473, `gcam_subject` 292,128, `ease` 33,130, `ease01` 97,056, 0 diverge (after the orbit's double temporaries: `show.py --raw`); corpus --check PASS; hybrid 239 functions → 9/9 = pure (292,128 updates, 292,125 gated listener calls). Branches not tallied: the bosses other than the first (their overrides) are never fought in the corpus |
| `genv_update`, `gentries_update`, `gentry_exit`, `fog_blend`, `fog_color` | `FUN_00435a30` (reached through `0x448f20`'s table, `jmp edx`: an **entry hook**, replace only; the listener gate accepts its context — its tail call keeps the entry ESP) / `FUN_0043aeb0` (thiscall) / `FUN_0043acd0` (stdcall, an SEH frame: body ESP entry − 0x18; its GoScript calls 0x43ad6e 0x43ad8b 0x43ad94 → `0x490b30` `0x490bc0` `0x491020` through retail call gates, from its own context, the entries' update's (entry − 0x48) or the environment frame's (− 4 − 0x48); 3 scrub-before sites) / `FUN_0043b520` / `FUN_0043b430` (the flags 0x577d07 0x578c01 0x577d05 0x5a1d38 0x5a1d3c 0x579bf0 0x579983 0x5da36a, the fade 0x579628, 0x57969c, the entrance record 0x5796a0 bound) | `src/gregion.c` — the colour, the blend and the exit full-state shadows (the device's fog colour / the fog manager + its zones + the device's fog terms + the VS pair / the next map, fade, exit map, entrance record and the player; the exit not when it would build a GoScript) + replace; the entries' update and the frame replace only (actor kills, the script) | verify (2026-10-16, 9 scenarios): `fog_blend` / `fog_color` 292,128, `gentry_exit` 3,024, 0 diverge; corpus --check PASS; hybrid 244 functions → 9/9 = pure (317,905 environment frames). Never run: a scripted exit (its GoScript gates), the fog's dim colour |
| `gstep_update`, `fade_update`, `fade_done` | `FUN_004390c0` (cdecl; the input slots 0x5db228 / 0x5db224 bound; its call 0x4390d9 → `0x438230`, the game's update, through a retail call gate at entry − 0x44) / `FUN_00443080` (thiscall on the fade 0x579628; the records it queues carry retail's callback addresses 0x442af0 / 0x4429d0 under rhost — per-site callback refs) / `FUN_0043ded0` (cdecl; its call 0x43deda → `0x43dcb0`, the map change's start with Steam's rich presence, through a gate at its entry ESP: from its own context, the fade's (entry − 0x18) or the step's (− 0x48 − 0x18)); 2 scrub-before sites | `src/gframe.c`, `src/gfade.c` — **replace only** (the game's update, the map change and the draw records: hybrid's state hash and D3D stream) | corpus --check PASS; hybrid 247 functions → 9/9 = pure (346,653 steps and gated game updates, 184 fade-completed map changes) |
| `game_update` | `FUN_00438230` (cdecl, **entry hook**: the step's gate enters it; its call sites through retail call gates — the time attack's start 0x438300 at entry − 0x30, the rest at its body ESP entry − 0x3c: `0x4dd770` `0x4362f0` `0x43c1e0` and the 24 virtual updates `call [vt+8]` (scrub-before kind 5: `mov r,[r+8]; (mov ecx,r;) call r`, 5 or 7 bytes); BeginScene through the device proxy; ~30 flags and terms bound, the point lights 0x5e6218 [4] — the lantern's [3]) | `src/gupdate.c` (with `random_f` `FUN_004290a0` in `src/crandom.c`) — **replace only** (the objects' updates: hybrid's state hash and D3D stream) | corpus --check PASS (32 new sites, 102 in all); hybrid 248 functions → 9/9 = pure (346,653 game updates; gated: 11,878,182 virtual updates, 492,510 mesh pre-passes, 333,537 HUD object updates, the time attack's start never). Branches not tallied (the lantern, the scroll, the shake) |
| `pump_frame` | `FUN_0040ae90` (stdcall; its call sites through retail call gates: the device reset, frame_pre and the lag notice at entry − 8, the rest in the sub-step loop at entry − 0x10 — the input poll `0x4d3fe0`, the pause menu `0x446380`, the credits roll's update `0x40bfc0`; the ported step, flush, sweep, credits draw and frame_pre entered through their hooks (now **entry hooks**: the gate calls their VAs); 10 scrub-before sites; the counters 0x56ee98 / 0x578c04, Steam's / Galaxy's pointers 0x56ec5c / 0x56ec38 bound) | `src/gframe.c` — **replace only**; the port's own frame is it (app.c) | corpus --check PASS; hybrid 249 functions → 9/9 = pure (346,653 frames: frame_pre, input polls, steps, flushes, sweeps and credits through gates; 206 lag notices, 15 pause-menu openings, no device reset); `rhost.py port --frames 600`: 600 presents |
| `rs_render_setup`, `rs_clear`, `ripples_update`, `mesh_home`, `mesh_xform` | `FUN_004dd770` / `FUN_004d7bc0` (cdecl; the overlay viewport 0x569e68 bound) / `FUN_0043c1e0` (the ripples' callback 0x43bd80 bound) / `FUN_004362f0` / `FUN_0048efd0` (thiscall; reached by 0x4362f0's tail calls too: **`.tail`**; the identity 0x569ae0 bound) | `src/rscene.c`, `src/rparticles.c`, `src/gupdate.c` — the render setup, the clear and the ripples **replace only** (Direct3D, pool frees, a record); the mesh's homing and transform full-state shadows (the object's first 0x404 bytes) + replace; the game update calls them directly (3 gates and scrub sites gone) | verify (2026-10-16): `mesh_home` 492,510, `mesh_xform` 288, 0 diverge; corpus --check PASS; hybrid 254 functions → 9/9 = pure; `rhost.py port --frames 600`: 600 presents |
| `rs_lights_upload` | `FUN_004daf50` (cdecl; the point lights 0x5e6218 [4], their packed VS block 0x5e6418, c0 0x5697a8 bound) | `src/rscene.c` — **replace only** (Direct3D: VS constants; the texture factor 0x5dd770, the light count); the game update calls it directly (its gate and scrub site 0x438ebb gone) | corpus --check PASS with `--hook replace:rs_lights_upload` (retail's game update calling it): 346,653 uploads, 88,970 with point lights on, state hash + D3D stream = pure; hybrid 255 functions → 9/9 = pure; `rhost.py port --frames 600`: 600 presents |
| `hud_update`, `hud_color` | `FUN_004442c0` / `FUN_00444190` (thiscall; the colour also from 0x444270 and by the update's two tail jumps: **`.tail`**; the player 0x578a80 bound for its sword switch +0x6b4) | `src/rhud.c` — full-state shadows (the object's 0x44 bytes + the ring's globals 0x57a128..0x57a13c) + replace; the game update calls the update directly (its gate and scrub site 0x43864c gone) | verify (2026-10-16): `hud_update` 333,537 (main 293,624; the trail down 1,616, up 83, reaching the HP 332), `hud_color` 27,529, 0 diverge; corpus --check PASS; hybrid 257 functions → 9/9 = pure; `rhost.py port --frames 600`: 600 presents. **Unrun:** the ring's turn and wrap (no sword switch in the corpus) |
| `map_load`, `map_dir`, `flash_reset`, `flash_layout`, `flash_unit`, `rv_clip`, `hud_set`, `ps_item_cap` | `FUN_0043fac0` (cdecl; the map change's port calls it: its unported callees through retail call gates at its body ESP entry − 0x160 (the script start's port at body − 0x10), scrub-before sites; context `GC_MAPLOAD` replaced, or the change's body − 4; the archive load under its `ani_get` at body − 8; names and GoXx's constants checked = retail) / `FUN_0043d020` / `FUN_00442980` / `FUN_00442810` (`.tail`: 0x4429c5) / `FUN_004426d0` (thiscall) / `FUN_004c5100` (cdecl) / `FUN_00444270` (thiscall, `retn 10h`) / `FUN_00445990` (the table 0x530b44 checked) | `src/gload.c`, `src/gfade.c`, `src/rview.c`, `src/rhud.c`, `src/pstats.c` — the map load **replace only**; the rest full-state shadows (the flash + its key 0x573590, the view's clip block 0x5da630 [0x18], the HUD object, the directory's 260-byte buffer) / the cap's result + replace | verify (2026-10-16): `flash_reset` 206, `flash_layout` 215, `flash_unit` 197, `rv_clip` 206, `hud_set` 25,830, `map_dir` 185, `ps_item_cap` 191, 0 diverge; corpus --check PASS; hybrid 265 functions → 9/9 = pure: 206 map loads (13 title, 13 demo windows, 185 region loads — 5 chained), gated 77+ times each: `0x4c03c0` `0x44f1b0` `0x44ea80`, music 63, `0x42ecf0` 206; `rhost.py port --frames 600`: 600 presents. **Unrun:** GoXx's set-up (s_02\\s_020c), the player's placement `0x43f4a0`, `0x4d5d90` (0x5676ac never set) |
| `ps_update` | `FUN_0042ecf0` (cdecl; 18 callers — the game update's and the map load's ports call it directly, their gates and scrub sites 0x43862a / 0x4401b3 gone; its 7 unported callees through retail call gates at its body ESP entry − 0x9c, context `GC_PSUPD` or the port caller's; the status curves 0x578aa0, the swords' levels 0x579cc4, 0x57a020, 0x57a11c, the player bound) | `src/pstats.c` — **replace only** (the level-up's popup, effect, sound) | corpus --check PASS (7 new sites); hybrid 266 functions → 9/9 = pure (33,075 retail-caller calls with work; 6 level-ups with the popup and effect, 5 heals; 62,029 × 0x46c760); `rhost.py port --frames 600`: 600 presents. Not tallied: the swords' attack (0x10) and base-stat (4) branches — every map load sets them (0x75) |
| `script_start` | `FUN_0043e070` (cdecl, `and esp,~7`: its 3 unported callees — GoScript's constructor 0x490b30, set-up 0x490bf0, interpreter 0x491660 — through retail call gates at its body ESP ((entry − 4) & ~7) − 0x9a4, context `GC_SSTART` or the map load's port's body − 0x28; the 31 aliases and the path formats checked = retail at startup) | `src/gscript.c` — **replace only** (a GoScript built and run) | corpus --check PASS (3 new sites, the map load's 0x43fd70 gone); hybrid 267 functions → 9/9 = pure: 368 starts (183 from retail callers, 185 from the map load), each building a script; `rhost.py port --frames 600`: 600 presents. **Unrun:** a running script's name (no start), a missing file (retail throws: PORT-DEBT script-missing — rhost fatal) |
| `pause_toggle`, `bgm_play`, `bgm_find`, `hud_gauge_set` | `FUN_00446380` (cdecl, **entry hook**: the frame's gate enters it; GoWndMain2's constructor 0x49ba10 / opening 0x49bb60 through gates at its body ESP entry − 0x18, context `GC_PAUSE`) / `FUN_0043df10` (cdecl, `and esp,~7`: the music's fade 0x4d4e30 / start 0x4d50a0 through gates at ((entry − 4) & ~7) − 0x540, context `GC_BGM` or the map load's port's body − 0xc; the music records 0x578a94 bound) / `FUN_0043d1d0` (cdecl) / `FUN_0044ea80` (the charge tables 0x567a70 → 0x5310f4, 0x531104 checked = retail) | `src/gframe.c`, `src/gload.c`, `src/rhud.c` — the toggle and the music **replace only**; the lookup its result, the gauge a full-state shadow (objs[1] 0x567744) + replace; the pump and the map load call them directly (gates and scrub sites 0x440185 / 0x44019a gone) | verify (2026-10-16): `bgm_find` 94, `hud_gauge_set` 180, 0 diverge; corpus --check PASS (4 new sites); hybrid 271 functions → 9/9 = pure (72 toggles, 32 main menus opened; 101 music starts: 38 from retail callers, 81 started); `rhost.py port --frames 600`: 600 presents. **Unrun:** an unknown music (retail throws: PORT-DEBT bgm-missing — rhost fatal) |
| `input_poll`, `stick_angle` | `FUN_004d3fe0` (cdecl, **entry hook**: the frame's gate enters it; its device polls `FUN_004d09d0` / `FUN_004d0940` / `FUN_004d08e0` / `FUN_004d0890` and `FUN_004d3e40` / `FUN_004d3e50` called directly — no gates; DirectInput through the device objects' vtables (rhost's fakes); GetCursorPos through retail's import (`g_sys.GetCursorPos`); ~25 globals bound, the binding tables 0x538c40 / 0x538c44 / 0x538c28 checked = retail) / `FUN_004d3f00` (cdecl, also from 0x4352c0) | `src/rinput.c` (a subagent's compile-only draft, reviewed against the asm) — the poll **replace only** (the devices polled once); the stick's angle a shadow over its 3 outputs + replace | hybrid 273 functions → 9/9 = pure (346,653 polls replaced); `rhost.py port --frames 600`: 600 presents (the port's own build polls with no device). **Unrun:** the pad — sticks, dead zone, hat, `stick_angle` (verify: 0 calls) — rhost's DInput has no joystick (rh_dinput.c); the mouse never moves |
| `ps_auras` | `FUN_0044f1b0` (cdecl; the effect 0x429a20 and its transform 0x4283c0 through gates at its body ESP entry − 0x28 — 8 sites —, context `GC_AURA` or the map load's port's body − 4; the status bits 0x57a0f8 bound) | `src/pstats.c` — **replace only** (effects spawned); the map load calls it directly (gate and scrub site 0x44015a gone) | corpus --check PASS (8 new sites); hybrid 274 functions → 9/9 = pure (3 auras spawned and placed); `rhost.py port --frames 600`: 600 presents |
| `sky_update` | `FUN_004981a0` (thiscall, **entry hook**: GoSkyBox's slot 2 — the game update's virtual-update gate enters it; its record keeps retail's callback 0x498010 under rhost) | `src/rfx.c` — **replace only** (a draw record or the draw: hybrid's D3D stream) | hybrid 275 functions → 9/9 = pure (40,508 updates); `rhost.py port --frames 600`: 600 presents |
| `effect_update` | `FUN_004284b0` (thiscall, **entry hook**: GoEffect's slot 2; `and esp,~0Fh`: its one-time check 0x426e10 through a gate at ((entry − 4) & ~0xf) − 0x60, context `GC_EFFECT`; D3DX's matrix multiply; `vec3_normalize`) | `src/rfx.c` — **replace only** | corpus --check PASS (1 new site); hybrid 276 functions → 9/9 = pure (510,478 updates, 5 checks gated); `rhost.py port --frames 600`: 600 presents |
| `popup_update` | `FUN_00490800` (thiscall, **entry hook**: GoPopup's slot 2; its record keeps retail's callback 0x4905b0 under rhost) | `src/rfx.c` — **replace only** | hybrid 282 functions → 9/9 = pure (73,233 updates); `rhost.py port --frames 600`: 600 presents |
| `main2_update`, `shop2_update`, `input_clear` | `FUN_0049c730` / `FUN_0049d620` (thiscall, **entry hooks**: GoWndMain2's / GoWndShop2's slot 2; their steps 0x49bd50 / 0x49d0a0 through gates at entry − 4, context `GC_WND`; their tasks keep retail's callbacks 0x49c450 / 0x49d520; the stats update called directly: its gates from `GC_WND`'s body − 4) / `FUN_004d3bc0` (cdecl; 5 callers) | `src/gwnd.c`, `src/rinput.c` — the updates **replace only**; the input clear a shadow over the current slot + replace | verify (2026-10-16): `input_clear` 64,941, 0 diverge; corpus --check PASS (2 new sites); hybrid 285 functions → 9/9 = pure (27,477 / 5,147 updates; the first run failed 9/9 — a step returning 0 returns before the task, found by replacing each alone on newgame-intro); `rhost.py port --frames 600`: 600 presents |
| `mesh_update`, `obj_dec_counts` | `FUN_0048f8d0` (thiscall, **entry hook**: GoMesh's slot 2, with its tail callees `FUN_0048f800` / `FUN_0048f720` called directly; the animation's step 0x4e8850 (body entry − 0x20), the pose 0x4e8a00 (0x48f800's body: entry − 0x10) and the records' draw 0x48f050 (0x48f720's: entry − 0x14) through gates, context `GC_MESH`; the records keep retail's callback) / `FUN_00448da0` (thiscall; 8 callers) | `src/gupdate.c` — the update **replace only**; the counts a shadow over the object's records + replace | verify (2026-10-16): `obj_dec_counts` 701,945, 0 diverge; corpus --check PASS (3 new sites); hybrid 287 functions → 9/9 = pure (492,497 updates: 446,447 animation steps, 289,883 posed and drawn now, 26,705 direct draws); `rhost.py port --frames 600`: 600 presents |
| `cursor_update`, `cursor_draw`, `cursor_place`, `add_clamp01`, `cursor_stick` | `FUN_004352c0` (thiscall; the game update's port calls it directly — its gate and scrub site 0x438625 gone; no unported callees) / `FUN_00435040` (**entry hook**: its record keeps retail's callback under rhost) / `FUN_00434d00` (thiscall) / `FUN_004c63e0` (cdecl, AL) / `FUN_00434e50` (cdecl); with `FUN_00434be0` / `FUN_00434bd0` (fsin / fcos, unhooked: the fret slot is a qword) | `src/rcursor.c` (a worktree subagent's compile-only draft, reviewed against the asm) — the update and draw **replace only**; the placement a full-state shadow (the 0x9c-byte object), the clamp (its float + AL), the stick write (the input slot) + replace | verify (2026-10-16): `cursor_place` 346,662, 0 diverge; corpus --check PASS; hybrid 281 functions → 9/9 = pure; `rhost.py port --frames 600`: 600 presents. **Unrun:** the fades, the aim, the stick, the draw — rhost's mouse never moves and no scenario holds button 0x1000 |
| `rt_snap`, `rt_draw`, `d3dvbuf_put` | `FUN_004d93c0` (cdecl, in place) / `FUN_004e0720` (thiscall on a text object, pops 28) / `FUN_0042c970` (thiscall on a VB, 28-byte vertices; callers test AL) | `src/rtext.c`, `src/d3dbuf.c` — snap: shadow + replace; the others **replace only** | shadow (2026-10-15): snap 72k calls (720p / 5:4 scaling), 0 diverge; hybrid, 5 scenarios: text quads 15,582 / scenario (field-menus 8,865 incl. the channels'), VB puts ~80k → = pure; only `scaled` text objects run (unscaled path, y fit never) |
| `rs_*` (set_texture, set_tss, set_sampler, bind_shader, invalidate, defaults, select, select_cached, the 5 fixed-VB binders, the 4 SetIndices) | `FUN_00424aa0` `FUN_00442750` `FUN_0043dba0` `FUN_004d9e10` `FUN_004e2cd0` `FUN_004e1220` `FUN_004e1880` `FUN_00424a80` `FUN_004d9600/680/700/780/860` `FUN_004d9980/99a0/99c0/99e0` (cdecl, on retail's state shadow 0x5d9568 + device block 0x5da308) | `src/rstate.c` — **replace only** | hybrid newgame-intro: select 456,463 (+ cached 269,166; the `hook-note` line counts combiners — 0 / 1 / 2 only — and the id bits seen), bind_shader 712,731, set_texture 624,327, binders 255,281, SetIndices 305,801, invalidate + defaults 1 → = pure (0 calls: `0x4d9780`, `0x4d99e0`; set_tss / set_sampler run inside the port's select) |

`rhost.py verify` (2026-10-15, 9 scenarios, 57 shadow hooks): 0 divergences — `vec3_length` 55.1 M and `vec3_normalize`
49.3 M compared (in place included), the 2:1 fits 31,412 each (under retail's title preview), draw_sort_depth 44.8 M,
rs_fit 12.7 M.

`rhost.py verify` over `boss-1` (2026-10-15, 134,239 frames, 55 shadow hooks, the pacer's full-state shadows
every 1000th call — the default since: 162 s instead of ~76 min): 0 divergences, end state = pure; draw_sort_depth
20.9 M, rs_fit 8.4 M, draw_alloc 3.3 M, rs_quad 1.9 M compared.

`rhost.py verify` over `newgame-intro` (2026-10-14, 26,754 frames, all 18 shadow hooks in one run,
~25 min at 18 fps — the pacer's full-state shadows dominate): 0 divergences, and the run ends on the
pure run's state hash and D3D stream (neutral): nnk_hash / nnk_find 5,868, pacer_measure 26,771,
pacer_substep 53,507, random_u32 47,289, draw_alloc 458,641, draw_sort_depth 1,576,856.

`rhost.py hybrid` (2026-10-15, GoXx's trail and flare, the vector helpers): 186 port functions over 9 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the dialog window, the ripples): 182 port functions over 9 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the 2:1 fit, the title preview, the flash, the banner, the sword trail): 179 port functions
over 9 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the pose chain, the actor draw, the particle / popup / standing sprite draws): 172 port
functions over 9 scenarios → PASS; `hybrid --except NAME,..` leaves hooks out (169 without the pose users → PASS).

`rhost.py hybrid` (2026-10-15, the boss / effect / sky draws): 165 port functions over 9 scenarios → PASS.

`rhost.py hybrid` (2026-10-15): 64 port functions replacing retail at once, the draw-list flush
and the mesh material included → PASS (frame, mt=330, state_sem `eb65bdbe082c0627`, d3d `1d5d4865127afef1` — blessed with
data pointers as DATA markers and the uninit-fix sites), ~1,100 fps.

`rhost.py hybrid` (2026-10-15, the HUD overlay): 134 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the pause menu's draw): 127 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the status panel + stat calculation): 126 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the save list): 120 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the flags panel; replace hands back ECX / EDX): 119 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the counted grids): 117 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the item description bar): 113 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the system font): 109 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the town-shop scenarios): 107 port functions over 7 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the menu's leaf drawers): 107 port functions over 5 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the bitmap fonts): 92 port functions over 5 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, the text pass): 88 port functions (the measure pass included) over 5 scenarios → PASS.

`rhost.py hybrid` (2026-10-15, field-menus): 74 port functions (+ the text quads, the snap, the VB put) over 5
scenarios → PASS.

`rhost.py hybrid` (2026-10-15, later): 71 port functions (+ the 2D screen channel, the screen scale, the 4:3 fit)
over 4 scenarios (2 resolution variants) → PASS, profiles included.

**`rhost.py hybrid`** = every scenario with ALL replaceable port functions (`REPLACE_HOOKS`) standing
in for retail; frame, RNG position, state hash and D3D stream must equal `expected.json`.

Hybrid (2026-10-14): `replace:` nnk_find + nnk_decrypt + pacer_init + pacer_measure +
pacer_substep over the boot → `state_sem` identical to pure retail (then `7640eeabe7087a7a`).
Port code reaches OS time through `src/sysapi.h` (`g_sys`), which the hooks rebind to rhost's
virtual clock.

## Windows plumbing (separate from the siblings — all can run at once)

- `ssh win` = Windows OpenSSH (PowerShell). sshd runs in session 0 (no desktop ⇒ no D3D), so
  batches go through **`win/runner.ps1`**, a FIFO queue runner in the interactive logon
  session: scheduled task **`de-rhost-runner`**, queue **`C:\de-rhost\queue`**. The task runs
  it under `conhost.exe --headless` (Windows Terminal ignores `-WindowStyle Hidden` and would
  open a visible tab). One job at a time: a running `record` blocks the queue until its window
  is closed.
- rhost is a GUI-subsystem exe (no console window). Quiet runs are launched hidden; `--show` /
  `record` runs are launched Normal — a hidden launch would also hide the game window's first
  show (STARTUPINFO). `record` takes keyboard focus for the game window (falls back to flashing
  its taskbar button; rhost.log says `CLICK THE GAME WINDOW`) and refuses to save a recording
  with no key presses.
- `C:\de-rhost\{bin,game,runs,queue}`; binary **`de-rhost.exe`** (never a sibling's process name).
- Game data: `C:\de-rhost\game\dx9\` (pristine copy, `win/stage-game.ps1`).

## Not yet

- The movie graph itself still runs (real decode threads; an audio stream, when retail adds one
  — flag `0x5676aa` — goes to DirectShow's own audio renderer, not rhost's fake DirectSound); only
  its clock is gone.
- `--audible` (real DirectSound output) for human recording sessions.
- DirectShow/DirectDraw COM calls still run on retail's stack (only scrubbed after the movie
  class's entry points): wrap their vtables if another uninitialized read ever shows up.
- the port-side runner (port vs rhost by frame number), wine target.
