# rd — agents drive retail (Ys VI)

> **Status:** active plan  \
> **Adopted:** 2026-11-18 (owner: "apply the autonomous play methodology of openrecet / OpenSummoners / OpenLords2")  \
> **Owner tier:** R3 design + gates; R2 slices as noted  \
> **References:** `../openrecet/tools/drive/README.md` (the method, measured), `../OpenSummoners/tools/drive/` +
> `docs/findings/headless-devices.md` (the same stack on a second engine in one day, 2026-11-13)

## Why

The corpus is 9 human recordings (346k frames) ending at the first boss; 4,175 non-library functions, 1,477 run by
it. Every port function the corpus never reaches is unverified, and the owner cannot record the rest of the game.
Siblings: agent drivers turned "port ahead of a recording" into verified traces at ~$0.5–3 a probe (openrecet: 35
probes in a day, 9 port divergences found, 5 fixed the same day). The end goal stays the standalone port, behaviourally
1:1 with retail; rd traces are what proves it over the whole game.

Method = the Kirby playbook as openrecet runs it: a trace is a program; a goal is ordered state predicates; the model
names state and designs the search, a local search in the process finds inputs; done = checked on a fresh replay +
looked at; then file → bless → hybrid (→ standalone, once it exists).

## What differs from the siblings (design, R3)

| topic | siblings | Ys VI |
|---|---|---|
| device | D3D8 (openrecet) / DirectDraw 2-D (SotES) | D3D9 behind **fixed-address proxies already** (`rh_d3dpx.c`): retail never sees a d3d9.dll pointer, so the headless fakes sit under the proxies and change no retail-visible value |
| frame boundary | tick hook / 50 Flip sites | one: `IDirect3DDevice9::Present` (device proxy slot 17), called by the pump `0x40ae90` (the port's under hybrid) |
| threads | none | the sound thread as a Win32 **fiber** (`rh_thread.c`): its stack + context are OS-owned → savestates need its committed stack + FIBER block copied, or our own coroutine with emulated FLS |
| async IO | none | `ReadFileEx` + alertable `SleepEx(INFINITE)` (archive reads): kernel writes into retail memory → touch-before for snapshots |
| movies | DirectShow BGM / none | `logo.avi`, `opening.avi` through IAMMultiMediaStream + the xvid filter, one frame per game frame (`rh_movie.c`): headless needs a fake stream whose length = the AVI's frame count |
| D3DX | static in the exe (openrecet) | `d3dx9_43.dll` (system DLL, delay-loaded): the texture loaders run on the fake device; under wine the native DLL, never wine's builtin |
| pictures | SotES: from memory (2-D) | 3-D: no pixels headless → `rd look` / `strip` replay on the real device (Windows queue, ~1,000 fps), as openrecet |
| on-screen text | GDI TextOut / glyphs | the text layout `0x4dfcd0` (ported) and the system / bitmap fonts: capture strings at their entries |

## Deliverables

| ID | deliverable | acceptance | status |
|---|---|---|---|
| R0 | interpreter `0x491660` WIP (uncommitted since 2026-10-17) landed or parked | hybrid 9/9 PASS | ✅ 2026-11-18: hybrid = pure on 9/9 (state, D3D stream: see commit) |
| R1 | device census: per-slot counts of every IAT import + D3D9 proxy slot + COM (DSound, DInput, DirectShow, DirectDraw) over the corpus | `docs/findings/headless-devices.md` §census | ✅ 2026-11-18 |
| R2 | `--headless` (`rh_dev.c`): fake IDirect3D9 / device / resources in a fixed DEV region (resources = real memory; draws no-ops; setters store; caps / modes / formats = the reference machine's, probed); fake movie stream; message-only window, pinned metrics | Windows `corpus --check --headless`: frame, RNG, `state_sem` = real-device expected on 9/9; D3D stream equal outside movie uploads | ✅ 2026-11-18: Windows 9/9 = real (incl. D3D stream) |
| R3 | Present coroutine: the device proxy's Present swaps to a host stack; boundary work + the serve loop off the game stack | real-device `corpus --check` PASS 9/9, `hybrid` PASS (retail-neutral) | ✅ 2026-11-18: hybrid 9/9, corpus re-blessed under it |
| R4 | `rh_snap.c` savestates (openrecet tracker): .data/.bss, arena, DEV, DSound pool, fixed host pages, game stack, the sound fiber, host blocks | `--snap-test A:B:2` PASS on every scenario (`rhost.py snap-check`) | ✅ 2026-11-18: `snap-check` 9/9 (Windows) |
| R5 | `rh_serve.c` command server (sibling protocol: run / prog / eval / r / w / snap / restore / diff / text / movie / explore); input = a 32-bit mask over the game's keys | `rd verify` MATCH after search + undo + restores | ✅ 2026-11-18 |
| R6 | `./rd` (`tools/drive/drive.py`), `DRIVER.md`, `README.md`, `vars.json`, `tasks/`, `docs/game/` | a first probe filed by a subagent driver: check PASS, verify MATCH, `verify --real` MATCH | ✅ 2026-11-18: probe `time-attack` (check PASS, verify MATCH) |
| R7 | sessions natively on the Windows box (WMI, session 0: headless needs no desktop), then wine on maximus (native d3dx9_43) | `headless-check`: wine = Windows in frame / RNG on the corpus | ☐ |
| R8 | accept pipeline: `rd accept` = check → verify --real → file → det --calibrate → bless → hybrid | a probe end to end; a hybrid split handed to the porting loop | ◐ manual (file → det → bless → hybrid → headless); `rd accept` not ported |
| R9 | campaign: agents play the whole game, leg by leg, chained by saves (owner 2026-11-18: autonomous by default, human play later and rare); each leg's task = the route step + what it can exercise (FRONT "never run", PORT-DEBT unverified, coverage, `docs/game/exercise-checklist.md`) | probes accepted; splits ported | ☐ |

Standalone (data-only exe, no retail code — OpenSummoners `docs/standalone.md`) is a later plan: rd traces through the
whole game are its gate.

## Campaign (R9) — owner policy 2026-11-18

Agents progress through the game on their own; no leg waits for a human recording. Per leg:
- **Route + choices from the guides** (`docs/game/walkthrough.md`, `bosses.md`, `mechanics.md`; the web guides they cite
  when a step is unclear): grind to the recommended level, upgrade swords at Leav, buy / equip gear, take the optional
  loot that's on the way — reasonable player choices, not speedruns. Confirm each guide fact in state, tag it `[RD]`.
- **Coverage first:** a leg also takes the side trips that run unverified port code (shop quantity box, sword upgrade
  window, item use, sword switch, magic, status ailments, game over → retry, menus in new states). `rhost.py coverage`
  on the filed scenario says what it added.
- **Chain:** each leg ends saved (`rd endsave`) and the next starts `--from save:DIGEST` / `end:SCENARIO`; legs short
  enough to verify (~≤ 60k frames) so a hybrid split bisects fast.
- **Accept:** check → verify → file → det → bless → hybrid; a split goes to the porting loop before the next leg builds
  on it (or in parallel when it doesn't touch the leg's path).

## Order and gates

R0 → R1 → R2 (gate before anything else is built on it) → R3 → R4 → R5 → R6 (Windows sessions) → R8 → R9; R7's wine host
when Windows capacity is the limit. Each step commits with its evidence line.
