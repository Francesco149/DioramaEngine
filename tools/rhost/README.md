# tools/rhost — in-process retail host (Ys VI and Felghana)

> Checked 2026-12-23: the farm commands below run once (`boot`, `det`, `run`, `verify`, `hybrid`, `corpus`, `coverage`, `--ed ysf`); open: what needs
> the Windows desktop (`setup`, `record`, `port`, `standalone-play`, `glyphs`), not run.

Runs the user's own `ys6_win_dx9.exe` (or `ysf_win_dx9.exe`) **inside our process**, deterministically: the retail side of every comparison
is a reproducible function of (save, input trace). Ported from OpenSummoners' / openrecet's `tools/rhost`.

| about to | read |
|---|---|
| write or read a trace, a start profile, the virtual pad, a variant | `SCENARIOS.md` |
| add a hook, a call gate; altered calls (`perturb.py`); runs without retail code | `HOOKS.md` |
| change the host, find why two runs differ, read a D3D9 call log | `INTERNALS.md` |
| see what a function's port was checked with | `docs/findings/rhost-hook-evidence.md` |
| what retail does at start-up; the farm's pinned host values | `docs/findings/in-process-retail-host.md`, `headless-devices.md` §5 |
| Felghana's facts, addresses, porting | `docs/findings/ysf-boot.md`, `docs/ysf-port/` |

## Everyday

Runs go to the **farm** (`tools/farm/farm.py`: ampere, wine, always `--headless`). Windows only when asked for (`--target win` or
`RHOST_TARGET=win`), and by itself for `record`, `port`, `standalone-play` and `glyphs`, which need its desktop or fonts.

```sh
python3 tools/farm/farm.py build                         # after a change in tools/rhost or src: build there (maximus builds nothing)
python3 tools/rhost/rhost.py boot --frames 600           # smoke: boot → logo → title, no input
python3 tools/rhost/rhost.py run SCEN                    # replay tests/scenarios/SCEN/trace.jsonl
python3 tools/rhost/rhost.py det SCEN -n 3               # determinism gate (`det boot --frames 600`)
python3 tools/rhost/rhost.py corpus --check [--only RE]  # retail = expected.json
python3 tools/rhost/rhost.py hybrid [--only RE]          # ALL port functions instead of retail = expected.json
python3 tools/rhost/rhost.py corpus --check --standalone [--only RE --no-record]   # no retail code at all: the release gate
python3 tools/rhost/rhost.py verify [--only RE]          # every shadow hook beside retail (pacer: every 1000th call; --pacer-every 1 = all)
python3 tools/rhost/rhost.py boot --hook replace:nnk_find     # one port function instead of retail
python3 tools/rhost/rhost.py coverage [--only RE]        # first-hit coverage of every IDA function
python3 tools/rhost/rhost.py crtcheck                    # the port's CRT math against retail's
python3 tools/rhost/rhost.py boot --extra "--watch-write 5da35c@0"   # who writes this address? (@0 = from entry)
python3 tools/rhost/rhost.py boot --extra "--trap 4d8710"            # registers at an instruction
                                     # (both perturb retail: never compare state from these runs)
python3 tools/rhost/apicmp.py run [--ed ysf] [--only RE]              # the calls into Windows (USER32, GDI32, DSound, DInput, movies, IDirect3D9) and their arguments, retail against the port
python3 tools/farm/farm.py scen SCEN --real --shot-at 300,599        # pictures (--shot-every N; --draw-near: §Editions)
```
`-j N` = runs at once (default 8 on the farm; it is shared). Every subcommand has `--help`. Results land in
`$DIORAMA_EPHE/rhost-runs/<batch>/<run>/` (`rhost.log`, last line `RESULT key=value…`; shots `shot_fNNNNNN.png`; dumps
`state_*.rhs`). The driver rebuilds when `tools/rhost/*.c|h|sh` or `src/*.c|h` changed.

**File a scenario:** a directory under `tests/scenarios/` with its `trace.jsonl` (from `./rd`, `tools/drive/README.md`; format:
`SCENARIOS.md`), `det NAME -n 3`, `corpus --bless --only '^NAME$'`, `hybrid --only '^NAME$'`, commit trace and `expected.json`.

On the Windows desktop:
```sh
python3 tools/rhost/rhost.py setup                       # one-time: build, stage, runner task, game copy
python3 tools/rhost/rhost.py record NAME [--from SCEN]   # HUMAN PLAY → trace (--from: with the saves SCEN ends with, Load Game)
python3 tools/rhost/rhost.py port --frames 300           # the PORT (own dir, UserProfileHere=1)
python3 tools/rhost/rhost.py run SCEN --target win --shot-every 60   # a real device (--shot-from F: only from frame F on)
```

## Target `farm` — the corpus on wine

The same batch as on Windows through `tools/farm/farm.py` (always `--headless`, 10 global slots on the host), the results read back the
same way. The gate is the same `expected.json`; the Windows box (a real device) is the reference.

Headless equals the real device's `expected.json` (device loss and window modes included): a farm-only difference is a
host property to pin, never a second expectation. `corpus --bless` works there too (refused when a
glyph is missing). The farm's game copies are locked
(`chattr +i`, by `farm.py game ED`): every run shares them. What it needs, none of it
committed (`$DIORAMA_EPHE/`):
- `exe/d3dx9_43.dll`, `exe/msvcrt.dll`: the box's `C:\Windows\SysWOW64` copies (sha256 pinned in `farm.py`);
- `glyphs/dx9.glyphs`: `rhost.py glyphs` (one boot on Windows, ~4 min, 395 MB): every character × every `<scale:>`
  transform of the game's font for the cells 20, 30, 42, 45:18 (`--fonts H:W,..` more; `[kernel] HighResoText`: height =
  20 × backbuffer height / 480 — 720, 1024, 1080 lines; the other modes' sizes: `GLYPH_FONTS`, `rhost.py`). A run that asks for anything else reports `glyph_miss=N` and fails `corpus --check`.

- `glyphs/ysf.glyphs`: Felghana's (§Editions).

The X screen is the box's desktop (Xvfb `:91`, 1920×1080, own wine prefix `prefix-1080`; `remote.sh`).

Pinned host values (`rh_recip_ref.h`, `rh_locale_ref.h`, `rhost.c`) and why: `docs/findings/headless-devices.md` §5.
Re-record when the box's Windows changes them: `boot --extra=--cpu-probe --fetch cpu_probe.txt --fetch recip_ref.h`,
`boot --extra=--log-locale --fetch locale_ref.h`.

## Editions — Ys VI and Felghana

One source, two builds (`ed.h`): the default (`ed_ys6.h`, tag `dx9`) → `build/rhost/`; `ED=ysf bash tools/rhost/build.sh`
(`-DDE_GAME_YSF`, `ed_ysf.h`, tag `ysf`) → `build/rhost-ysf/`: `rhost.exe` = the core, `ysf/hooks.c` and the port modules its registry names
(`ysf/ports/*.json`, `ysf/portreg.py`), and the product `diorama-standalone-felghana.exe`; no `--crtcheck`. Everything in the core that names a retail address, file or
folder goes through an `ED_*` name defined in both headers; the uninit-fix sites and the movie reference have a table each.
`DE_ED=ysf` (or `--edition ysf`) turns `rhost.py` to Felghana: `ysf_win.ini`, `volatile.ysf.txt`, `tests/scenarios-ysf/`, `profiles-ysf/`.

```sh
DE_ED=ysf python3 tools/farm/farm.py build                          # on the farm; the exe comes back to build/rhost-ysf/
python3 tools/farm/farm.py scen --ed ysf boot --repeat 3            # 3 headless boots to frame 3000, one hash (boot = no input)
python3 tools/farm/farm.py scen --ed ysf newgame-boot --repeat 3    # tests/scenarios-ysf/newgame-boot
python3 tools/farm/farm.py scen --ed ysf newgame-boot --real --shot-every 60   # pictures: wine's d3d9 on llvmpipe (--fake-movie)
python3 tools/farm/farm.py scen --ed ysf leg-04 --real --shot-at 13000 "--extra=--draw-near 120"   # one late picture: only the 120 frames before it are drawn (186 s -> 38 s)
```
**The reference is the Windows box**, as for Ys VI: the farm must equal its `expected.json`. Run `DE_ED=ysf farm.py build` first: a stale exe
would otherwise be built on maximus.

```sh
ssh win 'powershell -ExecutionPolicy Bypass -File C:\de-rhost\stage-game.ps1 -Edition ysf'   # once: C:\de-rhost\game\ysf (`stage` copies the script)
DE_ED=ysf python3 tools/rhost/rhost.py glyphs                                          # → $DIORAMA_EPHE/glyphs/ysf.glyphs, 165 MB, ~1 min
DE_ED=ysf python3 tools/rhost/rhost.py corpus --bless --only '^newgame-boot$' --target win   # the box: expected.json
DE_ED=ysf python3 tools/rhost/rhost.py corpus --check --only '^newgame-boot$'
```

**After a pin changes** (rhost's host values, glyphs, device / movie reference): `DE_ED=ysf farm.py build`, `corpus --bless --target win`,
then `corpus --check` must PASS; a scenario whose inputs no longer get where they did is re-authored first.

Facts, hashes and addresses: `docs/findings/ysf-boot.md`.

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

## Disk guard

No Windows work starts with less than 30 GB free on C: (`RHOST_WIN_MIN_FREE_GB`, 0 = off): a full C: wedges the box's sshd.
A refusal means stop and have space freed, not retry or switch hosts. ssh / scp clients are never killed or timed out
(`SSH_OPTS` in `rhost.py`).
