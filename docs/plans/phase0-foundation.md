# Phase 0 — foundation

> **Status:** active plan  \
> **Adopted:** 2026-10-14 (project start)  \
> **Owner tier:** R3 (orchestrator) for design; R2/R1 slices as noted  \
> **Supersedes:** nothing — the method is the one openrecet adopted on 2026-10-13
> (`../openrecet/docs/audits/2026-10-13-methodology-reset.md`) and OpenSummoners on
> 2026-10-14; the archived `../ys6-decomp` byte-exact loop is not continued here.

## Why this shape

Byte-exact decomp (ys6-decomp, ~1,900 sessions) produced names and structure but no
runnable replacement; Frida-era cross-process tracing (siblings, mid-2026) could not hold
port and retail in lockstep. What works in both siblings now: **retail running inside our
own process, deterministically** (rhost), with port functions shadowed / substituted
against it on identical state. DioramaEngine starts from that method instead of growing
into it.

## Deliverables

| ID | deliverable | acceptance | status |
|---|---|---|---|
| P0-1 | repo, devshell, hooks, docs skeleton | `nix develop` works; hooks installed | ✅ 2026-10-14 |
| P0-2 | reference-binary identity | `docs/reference/vendor-exe.md`; sha256 checked by `tools/ida/ida.py` | ✅ 2026-10-14 |
| P0-3 | headless IDA export (dx9 + dx8) | `tools/ida/ida.py export` → 0 decompile failures; RTTI table | ✅ 2026-10-14 |
| P0-4 | archive format (`.ni`/`.na`) verified against the exe | spec in `docs/formats/` citing VAs; host-tested C decoder; every `data*.ni` entry extracts | ✅ 2026-10-14 |
| P0-5 | port skeleton | `build/diorama.exe` opens the window + D3D9 device the way retail does (`FUN_` cited); mounts the archives | ☐ |
| P0-6 | rhost for ys6 | retail boots to the title inside `de-rhost.exe` on `ssh win`; `det` gate: 3 runs, identical state hash apart from calibrated pointer slots | ✅ 2026-10-14 |
| P0-7 | scenario corpus + record | `rhost.py record` by the owner; replays deterministically | ✅ 2026-10-15: `newgame-intro` (`det --d3d` PASS 2026-10-14), `field-combat` (replay = the recording's save bytes); saves chain between scenarios (`@scenario:NAME`, `record --from`) |
| P0-8 | first hybrid proof | ≥1 port function shadowed over a scenario with 0 divergences; and `replace:` keeps the end state identical | ✅ 2026-10-14 (boot; archive VFS) |
| P0-9 | CI | GitHub Actions: build + host suite + asset gate in the `.#ci` shell | ✅ 2026-10-14 |

## rhost for ys6 — what differs from the siblings (design notes, R3)

Measured/expected sources of run-to-run difference and the planned layer:

| source | ys6 specifics | layer |
|---|---|---|
| clocks | `timeGetTime`, `QueryPerformanceCounter/Frequency`, `GetTickCount`, `GetLocalTime`/`GetSystemTime*` | one virtual clock advanced per Present (step = the engine's frame slice, to measure) |
| timer thread | `timeSetEvent` callback (multimedia timer thread) | fake: the callback runs on the main thread at virtual-time boundaries — find what it does first |
| worker threads | `CreateThread` + `Suspend/ResumeThread`, critical sections | identify each thread's job (loader? sound streaming?); run deterministically at frame boundaries (openrecet's DEFER pattern) |
| frame boundary | `IDirect3DDevice9::Present` (vtable slot 17) | hook the device vtable after `CreateDevice` |
| FPU | D3D9 `CreateDevice` may drop the CW to 24-bit | measure; log `cw` per frame |
| input | DirectInput8 keyboard/joystick; also `GetAsyncKeyState`/`GetKeyboardState` | fake DInput8 fed by the trace; fake key-state APIs |
| audio | DirectSound (ordinals 2/11) + Ogg Vorbis streaming DLLs + EAX | silent fake DSound with a virtual play cursor unless `--audible` |
| movies | DirectShow (`CoCreateInstance`) + xvid for `logo.avi` / `opening.avi` | virtual graph clock, or skip with an exact retail-equivalent end event — decide after reading the player |
| platform SDKs | delay-loaded `steam_api.dll`, `Galaxy.dll` | in-process fakes: Init succeeds/fails as configured, callbacks never fire unless scripted |
| files | archives read-only; config `ys6_win.ini`, saves under the profile dir | overlay: game dir read-only, writes copy-on-write into the run dir; profile dir redirected |
| heap / handles / stacks | MSVC 2008 CRT heap (`HeapCreate`), kernel handles | fixed-address arena, sequence-numbered handles, fixed stacks (siblings' `rh_heap`/`rh_handles`) |
| registry | `Software\Microsoft\Direct3D\` probe, others | fake registry view with fixed values |
| network | WSOCK32 by ordinal | identify; stub |

Each layer gets a row in the rhost README's determinism table once measured (done 2026-10-14:
`tools/rhost/README.md`; movies still run on the real DirectShow graph).

## Order

P0-4 and P0-5 are host-side and need no Windows desktop; P0-6 needs the queue runner on
`ssh win`. Do P0-4 → P0-5 (port can then load real data) → P0-6 → P0-7 (needs the owner) →
P0-8. P0-9 any time.
