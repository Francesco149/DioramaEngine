# rhost on a fake Direct3D 9, and the host properties retail reads (2026-11-18)

> Checked 2026-12-23: addresses and movie files; open: every measured count (census, probes: runs not repeated).

How Ys VI becomes an rd target (step + snapshot + search) — the sibling method (`../OpenSummoners/docs/findings/headless-devices.md`,
`../openrecet/docs/findings/headless-savestates.md`) on a D3D9 engine.

## 1. Host properties in retail state (found 2026-11-18)

A month after the corpus was blessed (2026-10-17), pure retail no longer reproduced `expected.json` on the same box:
`state_sem` differed on 9/9 (frame, RNG and the D3D stream did not). A boot to f1500 against an October dump: 35
dwords, 29 already masked, the rest three host properties:

| retail | what | was | fix (rhost) |
|---|---|---|---|
| `0x5e6be6` .. `0x5e6c1c` | CPUID results of `0x4ece20` (leaves 0, 1, 2, 0x80000000..6 via `0x4ed790` / `0x4ecea0` / `0x4ed520`): max leaf, brand string, cache words; leaf 1 EBX = the APIC id of the core the thread is on | 13 → 16 (a BIOS / microcode update of the box) | the helper's `mov eax,[ebp+0Ch]; cpuid` → a register-only table lookup on the stub page (`rh_cpuid_ref.h`: the box's Ryzen 9 5900X, measured by `--d3d-probe`); misses run the real cpuid, counted |
| `0x5e7084` .. `0x5e7090` | the CRT's `EncodePointer`ed `FlsAlloc` / `FlsGetValue` / `FlsSetValue` / `FlsFree` (fetched by `GetProcAddress`) | kernel32 moves at every reboot: the corpus was blessed within one boot | every by-name `GetProcAddress` returns a `jmp [slot]` thunk on the fixed stub page (also Ogg Vorbis' 20 `wu_ov_*` entries, `IsProcessorFeaturePresent`) |
| `0x56c514` | the CRT's TLS index (`TlsAlloc`) | 14 → 15 (one more slot taken by a DLL) | masked (`volatile.dx9.txt`): an OS handle |

The CRT's own SSE2 test (`0x5019ec`, `cpuid` inline) reads one bit every SSE2 CPU sets: left alone. Corpus re-blessed
2026-11-18 under the pinned host.

## 2. Device census (`--dev-census`, `--d3d-probe`; Windows real device, the 9-scenario corpus, 346,653 frames)

**Direct3D 9** (the proxy layer's per-slot counts): a forward renderer on vertex shaders only.
- Device: `SetVertexShaderConstantF` 82.5M, `SetRenderState` 56M, `SetIndices` 28M, `SetTexture` 21.6M, `DrawIndexedPrimitive`
  18.4M, `SetVertexShader` 13.6M, `SetVertexDeclaration` 12.2M, `SetSamplerState` 11.2M, `DrawPrimitive` 7.6M,
  `SetStreamSource` 5.8M, `SetTextureStageState` 1.5M, `SetFVF` 1.4M; per frame `BeginScene` / `EndScene` / `Present`,
  `Clear` ×~1.1, `SetViewport`, `SetRenderTarget` + `SetDepthStencilSurface` ×1.2, `TestCooperativeLevel` ×2.
- Created: 13,419 textures (≤ 768 live), 1,438 VB, 1,090 IB, 1,989 vertex shaders, 135 declarations, 18 depth surfaces.
  No pixel shaders, state blocks, queries, cube / volume textures, render-target textures, `StretchRect`, readbacks.
- Getters: `GetRenderTarget`, `GetDepthStencilSurface`, `GetDeviceCaps` (once each), texture `GetLevelCount` /
  `GetLevelDesc` / `GetSurfaceLevel`. Locks: textures 304k (`LockRect`), VB 10M, IB 9.7M.
- **D3DX texture loaders: never** (`d3dx mem=0 file=0`): D3DX is math only (`D3DXMatrixMultiply` 77M, …, below).
- Adapter: `GetAdapterIdentifier`, `GetAdapterModeCount` / `EnumAdapterModes` (140 modes of X8R8G8B8), `CheckDeviceFormat`
  (284), `CheckDeviceMultiSampleType` (1,152), `CheckDepthStencilMatch`, `GetDeviceCaps` (HAL + REF) — the enumeration
  `0x4f0500`.

**Reference counting, measured** (`ref.*` probe lines): no binding call (`SetTexture`, `SetStreamSource`, `SetIndices`,
`SetRenderTarget`, `SetDepthStencilSurface`, `SetVertexDeclaration`, `SetVertexShader`) changes the bound object's public
count; a texture level surface counts through its texture (`GetSurfaceLevel`: texture 1 → 2, the surface's AddRef 3,
Release 2). The implicit back buffer / depth-stencil count 0 while retail holds none (§5). Lock pitch = round_up(width × bytes per pixel, 4) on all 118 distinct locks (`DEV_PITCH_ALIGN`).

**Imports** (per-slot counters on the IAT scrub thunks): D3DX math ~250M (`D3DXMatrixMultiply` 77M,
`…MultiplyTranspose` 35M, `D3DXVec4Normalize` / `Vec4Transform` 22M each, `MatrixTranspose` 18M, scaling /
translation / inverse / quaternion 11–14M each) — CPU-dispatched in a system DLL (CLAUDE.md: never re-implemented);
`TlsGetValue` / `Get`/`SetLastError` 9M; heap 6M; `PeekMessageA` / `GetCursorPos` per frame; **GDI glyph rasterization**
`GetGlyphOutlineA` 120k + `GetTextMetricsA`, `CreateFontA`, `AddFontResourceA` (the game's own font file);
`ReadFileEx` 378 / `WriteFileEx` 15 (async file IO, APCs in alertable `SleepEx`), `CreateFileMappingA` /
`MapViewOfFile` 36 (the archives), `ReadFile` 33k; `CoCreateInstance` 26 (the movie's AMMultiMediaStream + filter
graph), `LoadLibraryA` 810 (Ogg Vorbis + the movie's `xvid.ax`).

Consequences for hosts: Windows-native sessions see the same D3DX and GDI as the corpus; under wine both differ (wine's
font rasterizer; D3DX's CPU dispatch on another CPU — openrecet's D3DX8 measurement): wine needs native `d3dx9_43` and a
recorded-glyph layer before its replays can equal Windows'.

## 3. Headless Direct3D 9 (`rh_dev.c`, `--headless`)

Every D3D9 object retail holds is a proxy at a fixed VA (`rh_d3dpx.c`); headless, the proxies forward to fakes in the DEV
region `0xD0000000..0xF4000000` (576 MB since 2026-11-19: 192 MB ran out at a sword upgrade; deterministic allocator, metadata in-band) instead of d3d9.dll — no retail-visible value
changes if every answer equals the real device's:
- adapter and device queries from `rh_dev_ref.h` (`gen_dev_ref.py` over the corpus' `d3d_probe.txt`: 323 answers; +2
  on 2026-11-30 via `--base`, below); a query outside it is logged (`dev: ref miss`) — the reference must be re-probed;
- **a device's answers depend on its creation flags, not only the call's arguments**: `dev.GetDeviceCaps` (and the probe's
  `dev.GetCreationParameters`) are keyed by `BehaviorFlags & 0xE0`. Found 2026-11-30: `ini-alt`
  (SoftwareVertexProcessing=1 → CreateDevice flags 0x24, the rest of the corpus 0x50) ended headless at sem 088fd732…
  vs real 428a7f77…: 13 dwords at 0x5da450.. (retail's copy of the caps: MaxActiveLights, MaxUserClipPlanes, the vertex
  blend limits, …) took the hardware-VP caps — `dev: ref misses 0`, since the old key had no arguments. Re-probe ⇒ row
  `{0x20}`; the old keyless rows read as `{0x40}`;
- **the reference is frozen**: the probe logs behind the 2026-11-19 table are gone, so additions merge into it
  (`gen_dev_ref.py --base rh_dev_ref.h NEW…`): a base row a new log answers differently stays (warned) — re-probed
  2026-11-30, the box's desktop now reports 144 Hz (table 60) and 140 R5G6B5 modes (table 0): host state, pinned as the
  reference; enumeration rows past the table's own mode count are dropped;
- resources are memory (textures with their level surfaces, VB / IB, depth / render-target surfaces); setters store,
  getters return what was set; draws / Clear / Present do nothing; reference counts as measured (§2);
- `CreateDevice` without `D3DCREATE_FPU_PRESERVE` sets the x87 word to 0x007F (engine quirk #5);
- method tables: hand-written methods over generated counting stubs (`dev: defaulted` at exit lists stubs that ran).

Gate: `corpus --check --headless` against the real-device expectations (frame, RNG, `state_sem`, the D3D stream).

**The movies** (`rh_dev_movie.c`): `logo.avi` / `opening.avi` are MPEG-1 system streams (not AVIs; `xvid.ax` is loaded
and added to the graph but never decodes them). Headless, `CoCreateInstance(AMMultiMediaStream / FilterGraph)` answers
fakes in DEV with the reference's shape (`rh_movie_ref.h`, `gen_movie_ref.py` over `--d3d-probe` runs — `probe: movie`
lines): GetFormat's two descs (640×320, 24-bpp RGB), 333,333 per frame, `MS_S_ENDOFSTREAM` on Update #421 (logo) /
#3049 (opening) on the Windows box (wine's amstream: #419 for the logo). Frames are black: the D3D stream hashes the
movie texture's uploads as a marker, not their bytes (`PXF_MOVIE`: the texture `0x426000` creates), in both modes. No
DirectShow call changes the x87 word on the Windows box (probe: every scrub-after entry of the movie class).

## 4. Present coroutine, savestates, the command server (2026-11-18)

- **Coroutine** (rhost.c `rh_boundary`): the device proxy's Present reaches `my_Present` on the system stack; it swaps to a
  host stack (callee-saved registers + EFLAGS on the game side, TIB stack bounds / SEH head swapped), the boundary work and
  the serve loop run there, `rh_step()` resumes. Under wine: the same hashes as before (`--no-coro` = the old path).
- **Savestates** (`rh_snap.c`, openrecet's tracker): tracked = retail `.data/.bss`, the arena (+ VREG), the sound pool, the
  fixed object page, the proxy region, DEV, `wuvorbis`' writable sections; stacks (retail, hook, system, the sound fiber's)
  copied from their tops down to 8 all-zero pages; the fiber's FIBER block copied whole. Host state as blocks / modules:
  clock + frame, the proxies' allocator and stream accumulators (incl. the Present caller's saved ESP), DirectInput, the
  trace cursor, handles (with every disk file's position), GDI numbering, threads + timers, hook frames, heap metadata.
  What a restore must undo that is not memory, found the hard way under `--snap-test`:
  - pages committed after the savestate: the arena, the sound pool and DEV report commits to the tracker (dirty from birth,
    decommitted by a restore) and their commit marks are restored with the savestate (else the next allocation lands in a
    decommitted page: an AV in the CRT's memset, retail's crash handler at f441);
  - real handles: disk files are closed for real, and a restore REOPENS the ones the savestate holds (path, access, share,
    flags recorded at open; positions restored) and closes the ones opened after it. Two wrong policies first: (a) never
    closing read handles — retail's load screen reads `ys6_06.nacci` with FILE_SHARE_READ, the leftover real handle made the
    later save of slot 7 fail with a sharing violation (boss-1 headless: same frame and RNG, the slot summary at 0x572e48 +
    6·168 still Lv 3, the save file not written); (b) leaving write handles open across a restore — retail's crash handler
    opens its own exe's minidump path exclusively. Mappings, events, thread handles and GDI objects stay open (leak to exit).
  Evidence (wine, boot): `--snap-test` 50:500:2, 300:880:3, 430:600:2 — every pass equal at B, every run ending on the plain
  run's hash.
- **Command server** (`rh_serve.c`, `--serve PORT`): OpenSummoners' protocol; the key mask = 32 keys (rh_serve.c KEYMAP:
  the default bindings + every key the human recordings pressed); `rng` = CRandom's index ⊕ the state word it points at.
  Under wine: run 300 → snap → run 320 → restore → the same 320 → the same FULL hash.

## 5. The farm = the Windows box (`--target farm`, 2026-12-22)

wine on another CPU answers these otherwise; each reaches retail state or the D3D stream, so each is the box's:

| what | retail reads it through | pin |
|---|---|---|
| `RSQRTSS` / `RCPSS` / `RCPPS` (26 sites of `d3dx9_43.dll`): AMD ≠ Intel low bits | D3DX math | `rh_cpu.c` + `rh_recip_ref.h` (the 5900X's tables; emulation = instruction on all 2^32 inputs); 80-bit `FSINCOS` / `FPATAN` / … differ too, seen nowhere in state |
| `d3dx9_43.dll`, its 11 `msvcrt` `_CI*` imports | `D3DXQuaternionSlerp`, … | Microsoft's DLLs staged by `farm.py` (`msvcrt_ref.dll`; wine's: 1–2 ulp) |
| the CRT's FLS index | `__flsindex` | slots held: 6 |
| `GetTextMetricsA`, `GetGlyphOutlineA` | the glyph textures | `--glyphs` (`rhost.py glyphs`, recorded on the box); `glyph_miss=N` fails `--check` |
| `GetLocaleInfoA` | the CRT's locale strings | `rh_locale_ref.h` |
| desktop 1920×1080, work area 1920×1040, frame 3 px / caption 23 px | cursor scale `0x434e80`, window origin | `GetSystemMetrics`, `SystemParametersInfoA`, `AdjustWindowRectEx`, `GetClientRect`, `GetWindowRect` (rhost.c) |
| the X screen | wine's max track size | Xvfb 1920×1080 (`remote.sh`): on 1280×1024 the 1280×1024 window got a 1007-high client — `field-combat-5x4`, `0x578c68` (cursor scale y) 1.01688, not 1.0 |
| processor count 24; `SpinCount` `0x020007d0`; `DeleteCriticalSection` zeroes | `0x5e6bfe`; `0x5dd700` + a heap CS | `rhost.c` |

**Framed or not is the client rectangle's say** (`window-modes`, block `0x578000`): `SetWindowLongA(WS_POPUP)` recalculates
no frame, so a box's `GetClientRect` still answers 640×480 inside the 646×509 window. The pinned one first derived the
frame from the style: cursor scale 640/646, 480/509 on Windows and farm alike — the expectation (blessed before the pin)
caught it. It now replaces the host's frame only where the host's client rectangle is framed.

**The device-loss family was not a driver property** (`device-lost`, `-ark`, `-galba`, `-lanaluna`, `-ta`,
`boss-rush-lost`, `focus-lost`: headless ≠ real device in `state_sem` and the D3D stream, Windows and farm alike). The
device's implicit surfaces have public count 0: retail's `0x4daa60` releases what `GetRenderTarget` /
`GetDepthStencilSurface` handed it, a real device answers 0 (the proxy is freed, the next resource takes its slot), the
fake answered 1 — from the reset on, every new resource sat at another proxy address (the draw-list sort keys on them).
Implicit objects now start at 0, 0 does not end them, `Reset` drops them. No second expectation: `expected.json` (real
device) holds headless. The two headless-only scenarios that reset (`window-modes`, `window-close`: `{"headless": true}`)
had been blessed with the old fake: re-blessed; without that line on the real device, `window-close` = the new state and
D3D stream, `window-modes` = the new ones up to f2500 (3 resets; state at f2400 too — past it a real `Reset` under the
simulated loss answers `0x88760868`, so it stays headless). Method: `rhost.py diff` (only `det-ptr` words) → `--d3d-log` of both (same serials, another
`sp[1]`) → a log line per proxy release / free.

**A d3d-only flake under load** (`galba-roa-hard-death`, `boss-rush`; state equal, a few frames): the stream masked every
argument equal to the run's window handle — wine's handles are small numbers that move with the load (`0x00010110` = a
`Lock` offset at f2809). Only the window arguments are masked now. Method: keep the `--d3d-log` of the frames whose hash
differs from a reference stream (temporary patch) over 20 loaded runs.

