# DioramaEngine — progress log

Reverse-chronological, dated narrative. Append-only; never source current status from it
(that is `FRONT.md` and the derived status files).

## 2026-10-15 — the render-mode select, the device defaults, the device block
- `src/rdevice.h`: retail's renderer device block `0x5da308..0x5da51c` as one struct (fog range /
  colours, capability flags, device, IDirect3D9, the 0x88-byte config decoded from the ini reader
  `0x406960`, D3DCAPS9, present parameters, current PS); the separate device / PS / swvp pointers
  folded into it. The finding had the IDirect3D9 at `0x5da31c` — it is `0x5da324`.
- `src/rstate.c`: the 4 KB render-mode select `FUN_004e1880` (8 combiner layouts + addressing,
  filtering, cull, MSAA, depth, blend, alpha test, fog from one packed id), its cached wrapper
  `FUN_00424a80`, the cached sampler setter `FUN_0043dba0`, the post-create/reset defaults
  `FUN_004e1220`. Tables `0x5392d0..0x539360` as one block; enum values checked against retail's
  numbers with a mingw probe. Quirks #12 (mode 5 writes stage 4 through the 4-stage cache → slot
  `rs[1]`), #13 (TextureFilter is an unchecked row).
- `rhost.py hybrid`: 41 port functions replacing retail → state hash + D3D stream = pure
  (rs_select 456,463 calls; combiners 0 / 1 / 2 only — 3–7 and id bits 2, 3, 13, 15, 19, 24–31
  never occur in newgame-intro).
- `src/rshader.c`: the vertex-shader loader `FUN_004ef700` (15 declarations, 221 `.vso` through
  the VFS, 96 zeroed constants) and release `FUN_004ef650`; tables transcribed from the exe and
  checked against retail's at every rhost start. Port-owned heap blocks retail sees now come from
  `g_sys.new_arr` (retail's CRT `new[]` under rhost — the arena sequence stays retail's); the VFS
  pointer and read counter (`0x5db118`, `0x5db110`) are pointer-bound, so `nnk_open` / `nnk_read`
  joined the hybrid.
- The D3D stream hashed input-pointer values: a port passing its own tables could never match.
  Content-hashed input pointers are DATA markers now; expected.json re-blessed (det PASS). Hybrid:
  45 port functions → = pure. All 241 shipped `.vso` are whole dwords (new real-data test).
- `src/rmesh.c`: the model trees (`FUN_004e4e70` / `FUN_004e4ee0` and their walks), the model
  renderers `FUN_004e4b10` (draw now, or records for the flush: per-triangle sorted alpha keyed
  by eye distance) and `FUN_004e4800` (frustum test `FUN_00427720`, bone palettes), the record
  fillers, the DIP wrapper, the world-space light `FUN_004da0c0`; context / node / model /
  submesh / index structs from the asm (the context's `+0x1b4` is its material array). Hybrid: 64
  port functions → = pure (22,716 tree draws; no skinned or culled model in newgame-intro).
- `src/rmesh.c`: the mesh material `FUN_004e3e80` (flat pass; skinned / morph / kind 26 / 73
  families over the 145-entry shader block; wind / water constants bound at `0x56a090`; alpha as
  texture factor), the cached stream setter `FUN_004d8e40`; the flush now calls it directly (its
  two gates removed). Hybrid: 55 port functions → = pure (kinds 26 / 73, wind, water, alpha run;
  flat and skinned never in newgame-intro).
- `src/rflush.c`: the draw-list flush `FUN_004dd9b0` and the submesh record `FUN_004e4aa0` (the
  x87 radial-blur maths runs under the in-game 24-bit precision control, so float C matches).
  Its first hybrid ran the draw callbacks on the hook stack and broke three ways, each now fixed
  in rhost for good: nested hooks clobbered the live port frames (trampoline nests, movable
  hook-stack top); retail copied stale stack bytes into state (uninit-fix sites: quirk #10's
  vertex, zlib 1.1 `huft_build`'s pad — quirk #14 —, a resource record's padding — #15); the
  movie's DirectShow behaved by its stack (retail call gates: retail callees run at retail's own
  ESP over a zeroed dead stack, zeroed at the same retail call sites in every run). Hybrid: 53
  port functions incl. the flush → = pure (records: 15.4 M mesh triangles, 331 k callbacks, 83 k
  quads, 44 k submeshes; radial blur never runs in newgame-intro).
- `src/rxform.c` / `src/rmesh.c`: the per-draw VS constants (`FUN_004d9e80`, `FUN_004da020`,
  `FUN_0043bb30`, `FUN_004a2990`), the material shader choice by light count (`FUN_004dae80`),
  the mesh end (`FUN_004e3e10`); retail-layout camera block (`src/rview.h`, `0x5da630`, decoded
  from `0x4c5dd0`) and scene state (`src/rscene.h`, `0x5e6298`, + special textures `0x5e2780`).
  Hybrid: 51 port functions → = pure (world uploads 533,506; material shader only on the `_lN`
  path with 0–1 lights in newgame-intro).

## 2026-10-14 (night) — newgame-intro deterministic; D3D stream; neutral hooks; first Phase 1 ports
- The replay's 31-dword diff was retail's draw list: `FUN_004dd4d0` sorts by (distance, texture
  POINTER) — quirk #9. `rh_d3dpx.c`: every D3D9 object retail sees is a proxy at a fixed address
  (creation order). The RNG position matched the recording session (mt=201 at f26634).
- `--d3d` call-stream capture (per-frame hash of every call, args, pointed-to data, unlocked
  bytes). It exposed retail reading uninitialized stack (quirk #10: `FUN_00437d30` uploads a 4th
  vertex from a 3-vertex local), carrying d3d9/DirectShow garbage: D3D calls now switch to the
  system stack, the movie class's entry points scrub retail's dead stack on return. det PASS:
  state + stream identical over 26,754 frames.
- Hooks were not neutral (18 shadows drifted to mt=143; watchpoints drift too): rewritten onto a
  stack-neutral trampoline (retail entered at the caller's ESP; host work on a hook stack). 15
  shadows and a 15-function hybrid now reproduce the pure run's state hash and D3D stream.
- Port: `src/crandom.c` (MT11213B, 6 functions) and `src/drawlist.c` (layer allocators + record
  sorts, wrapping-difference compares): shadow 0 divergences (draw_sort_depth 1.58 M calls);
  `src/d3dbuf.c` (dynamic VB/IB wrappers) and the first `src/rstate.c` setters: replace-only
  (they call D3D), gated by the new `rhost.py hybrid` (state + stream = pure).
- Slow runs still drifted: the movies (`logo.avi`, `opening.avi`) ran on a reference clock and
  dropped late frames (quirk #11). `rh_movie.c` opens them with `AMMSF_NOCLOCK`: a 24 fps replay
  now ends exactly like a 1,300 fps one, D3D stream included.

## 2026-10-14 (evening) — first owner recording; record fixes
- `record` showed no window (hidden launch → hidden first show) and the runner kept a Windows
  Terminal tab: visible runs launch Normal, rhost is a GUI exe that takes focus, the runner runs
  under `conhost --headless`. A hash leak surfaced and was fixed (CRT-cached EncodePointer
  addresses now fixed-address thunks; stable under a 4 KB host layout shift).
- The owner recorded `newgame-intro` (26,634 frames: intro → first save, NPCs, menus, houses).
  Replays reach the same RNG position but differ in 31 dwords (an arena-pointer table in a
  different order + one counter) — next session's first task.

## 2026-10-14 — first port modules verified in-game; the port boots; CI
- `src/pacer.c` (the frame pacer, 5 functions) from the asm with the x87 store points kept;
  retail-layout state behind pointers + `src/sysapi.h` so rhost binds it to retail's globals and
  virtual clock. Full-state shadow over the boot: 603 / 1,199 / 1 calls, 0 divergences.
- `src/ini.c` (retail's ini reader): differential hooks agree with retail on 120 queries and on
  an ini built to hit quirks #6–#8. Found a status-code slip (0x80FF00xx, not 0x8107xxxx).
- Hybrid: archive lookup/cipher + the pacer substituted for retail → end state identical.
- `src/app.c`: WinMain → system startup (OS index as retail computes it) → app init → the
  "Falcom" window → archives + D3D9 (flags 0x50; x87 027f → 007f like retail) → the paced pump;
  runs on the Windows desktop (`rhost.py port`). The game proper is PORT-DEBT.
- Derived status pages (`tools/gen_port_ledger.py`), CI (`tools/ci/build_all.sh` in `.#ci`).

## 2026-10-14 — rhost: retail Ys VI deterministic inside our process (P0-6, P0-8)
- `tools/rhost/` re-targeted from the siblings to ys6 (D3D9 / DInput8 / DSound8 / one sound thread
  / QPC pacing). New for ys6: the virtual clock steps exactly 1/60 s per Present so the pacer
  (`FUN_004dd060`) sees 1.0 frame; the sound thread runs as a Win32 fiber once per Present; fixed
  thread ids + EncodePointer key + /GS cookie (the VC9 CRT mixes per-run values into .data);
  AppData / Steam / Galaxy whited out; an ini template (`Device`/`Adapter` needed for a real
  window — quirk #4).
- Evidence: boot → Falcom logo → title, 600 frames: 7 runs, one semantic hash; `det boot` PASS.
  First hybrid proof: the port's archive lookup / cipher / hash shadow retail with 0 divergences
  (4,444 lookups over boot) and `replace:` leaves the end state identical.
- Findings: `docs/findings/in-process-retail-host.md` (boot path, pacing, threads, config, x87
  CW); quirks #4 (windowed needs `Device`) and #5 (D3D drops the x87 to 24-bit).

## 2026-10-14 — archive VFS verified + ported (P0-4)
- `docs/formats/archive.md` from the exe (`FUN_004cff00` mount order, `FUN_004d2d80` index,
  `FUN_004d3850` overlay merge, `FUN_004d36e0` lookup, `FUN_004d3240` read, `FUN_004c1f00` `.Z`).
  ys-rendering's spec confirmed; new: the hash (`FUN_004d2d30`), 4 overlay slots with the slot
  in offset bits 30–31, `.Z` header = {CRC-32 (unread), usize}, base `data.na` always mapped
  (map flag = `names_size`), `.nu` never opened, 2 MiB read throttle, one global unpack block.
- Engine quirks #1–#3: lookups depend on the Windows code page (VC9 libcmt probe on the Windows
  box: `setlocale(LC_ALL,"jpn")` leaves the multibyte code page alone — 8 SJIS-named test
  textures unreachable on en-US); one zero-filled entry; the read throttle.
- Port: `src/nnk.c`, `src/unpack.c`, `src/inflate.c`, `src/mbcs.c` (VC9 `_mbsupr`/`_mbsrchr`
  semantics rebuilt from the same OS calls). Host suite 15/15; `DIORAMA_SLOW=1` sweep: all
  12,656 `.Z` entries of the merged table unpack with CRC-32 = header except the zero-filled one,
  and every stream ends exactly at its entry's end.

## 2026-10-14 — project start
- Repo created in the openrecet / OpenSummoners mould: MIT, flake devshell (openrecet's
  nixpkgs pin), commit-msg / pre-commit hooks, docs skeleton, `CLAUDE.md`.
- Target pinned: `ys6_win_dx9.exe` sha256 `8f759b02…16b7ef` (Steam 312540 build 2683341;
  MSVC 2008, D3D9, RTTI, no SteamStub). `ys6_win.exe` (dx8) kept as a cross-reference.
- Headless IDA 9.4 export on `ssh win` (`tools/ida/`): dx9 4,858 functions / 0 decompile
  failures / 86 RTTI vtables in ~2 min; dx8 3,390 / 0 / 80. Knowledge pack: 2,963 names
  from the archived ys6-decomp as leads.
