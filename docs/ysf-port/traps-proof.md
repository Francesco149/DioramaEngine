# Traps: proving it (divergences, x87, dead stack, the bench, the tools)

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- `fninit`-free code: a function may leave a value on the x87 stack (`st0`) with no C type saying so.
- `expected.json` belongs to the reference host: neither compared nor edited here. `P` compares with a pure run of the same exe (`build/rhost-ysf/pure.json`).
- `replaying leg-01 no longer ends with its blessed profile`: another agent re-recorded a leg and the shared store (`EPHE/profiles-ysf`) moved. Give your tree its own
  (`RHOST_PROFILES=…`) or leave out the scenario that starts from it (`--only`), and say so; never `--bless` from here.
- `tools/job run` puts the cap on itself: no `tools/cap` inside it (`Unit … already loaded`).
- A function that makes a GDI object (`CreateCompatibleDC`) diverges in `gdi_real` only: the host's real handle. `no_shadow`, the hybrid proves it.
- Shadow samples (~1,400 of 138,014 flushes): a branch that runs in 30 frames is seen by the hybrid's D3D hash only. To find it: `farm.py scen NAME --ed ysf
  "--extra=--hook replace:* --d3d-stream" --fetch d3d_stream.txt`, the same without the hook, diff the frames, then `--d3d-log F-F` on both (stack addresses differ, the
  `arg[…]` / `data[…]` lines count). `farm.py scen --ed ysf --hybrid` replaces nothing: it is a pure run.
- Several `--hook` arguments: only the last counts. One, comma-separated: `--hook replace:model.*,replace:mdl_dds_free` (`module.*` or a bare function name).
- **The x87 control word is a result no row names:** the stub puts back the entry's (fnsave / frstor). A function that changes it for good (`vorbis_load`: wuvorbis; what
  calls it) gives floats one ulp off in *later, retail* code: shadow clean, hybrid different in `state_sem` only. Hand it back in the `call`: `ogg.json`, `vorbis_load`.
- The sound thread's functions ran under shadow without trouble (`yogg_refill`, 1.2 M calls): only loaders, thread ends and device makers are `no_shadow`.
- `mt=` / `rng` differing with everything else running = a wrong argument or field, bisect by function (`farm.py scen
  game-over --ed ysf "--extra=--hook replace:NAME"`, 20 s each), then shadow that scenario.
- `P rows` takes ~20 s per function: not in a loop over an area. Write the rows from the disassembly, let `P check` correct them (pipe its errors through `| head`).
- An address in retail's own frame that outlives the call (strtok's position in the CRT's per-thread data, +0x18, pointing into the `_alloca`): the row hands the entry's ESP over
  (`"call": "({ g_ysound_esp = f->in.esp; … })"`), the port computes retail's address (`ysf/sound.c` `token_out`). A ported *caller* (0x42a870, `ysf/gtabs.c`) sets it before
  each such call: a direct C call passes no stub (`g_ytextsub_esp` stayed 0 there: one dword of state, only with `TextFilter_Dictionary` set).
- A function that calls the x87-word changers (`yaudio_init`) needs the `fnstcw` hand-back in its own row too, up the whole chain.
- The x87 word again: `frame_pre` (its gate, the map change 0x4220d0, loads music) was clean under shadow and different in **every** hybrid. Any row on the way to
  `vorbis_load` hands the word back, through gates too (`gstate.json`). A new function that calls a gate which may load music: put it in from the start.
- A window's constructor makes a DC: `gdi_real`, `no_shadow` (`ypause_toggle`, `yshop_toggle`).
- `git commit -- <paths>` leaves the hook's regenerated ledgers out: name `docs/STATUS.md docs/port-*.md` too.
- A flag of the host's display (`0x59613c`, the 32-bit back buffer) can differ between two farm runs with the same pure hash: a branch on it may be proven by luck. Read both arms.
- Git's pre-commit runs the host suite when C changed (1–2 min): give the tool call a longer timeout.
- **The movie runs under the bench** (`rh_dev_movie.c`: a fake multimedia stream, `logo.avi` at every start): its COM code is proven like any other. A row whose C locks the
  movie's texture raises `rh_movie_lock` around the call (`movie.json`), else the D3D hash of frame 1 differs with equal bytes.
- `SteamAPI_RunCallbacks` is no import of the exe (`iat:` → `FATAL bind`, every run dead at frame 0): a pointer in .data, 0x59276c, as Galaxy's getter 0x592740.
- `tools/job ls` lists every agent's jobs: give yours a `--label`.
- A shadow divergence of code that runs in the window procedure (focus, device reset): its locals are on the system stack (0x5801.... - 0x586f....), which the
  savestate does not restore: the port sees what retail's run left there (`nnk.json`, `nnk_read`). Log the arguments at the port's entry (`rh_log`) before looking for a cause.
- **A crash in the port** ends a run a minute later (`status=stalled`, the `exception … at eip` line in the report; the address: `rhost.map` beside the exe). A shadow over all
  scenarios costs that minute in each: `P hybrid --only` on two or three first. The first cause to look for: a refs member still `own` (NULL here) in *another* module's JSON
  (`g_fxnew.xx_live`).
- `P rows VA VA …` loads the facts once: a whole area in one call into a file (103 functions: under a minute), then `grep`.
- The map loaders (`scene.json`) read the archives and are shadowed all the same; only what opens a window (a script, the game over's dialog) differs, in `gdi_real`.
- `gobj.c` is in the host suite: no header with Direct3D in it.
- `P build` syncs the tree the farm's hybrid reads: no build while one runs. A `no_shadow` for `gdi_real` hides the rest: shadow it once without, see that nothing else differs, then mark it.
- **A function static's first use is invisible to a shadow sample** (its guard is set by then): the effects' points were (0, -0.5, 0) in the C, (0, 0, -0.5) in retail: read
  the three stores' addresses. The first look at a hybrid that differs in `state_sem` alone: `rhost.py diff` of the two logs, a block 0x606000 = the statics.
- Equal rng, equal D3D, one heap block: not always stale stack. Two *constants* that differ (`00000000` / `ffffffff`) are an argument swap: `fx_spawn`'s last three are +0x19B, +0x180, +0x196.
- `rh_movie_lock` flags *every* texture locked while it is raised: only around `mv_open` / `mv_upload` (`g_ysky.movie_lock`, set by `skybox.json`'s `init`). Raised by a row around a whole
  update or map load: shadow clean, D3D hash different in all 25 hybrids.
- **A scenario runs at 640 x 480 unless it says else** (the `wide-*` ones do): every branch behind `rs_aspect_x(0) != 1.0` is unseen in the rest, also with the hybrid SAME on all. Twenty seconds: a `tmp-` scenario = `quit-title`'s trace + a line
  `{"ini": {"renderer": {"BackBufferWidth": "1280", "BackBufferHeight": "720"}}}` (800: the narrow strips). It found the title's side sprites at Ys VI's indices (0x26 / 0x27; Felghana 0x38 / 0x39).
- **rhost.exe ends below 0x400000**, else `build.sh` refuses it: `.text` + `.data` of host and port. A big zeroed array in `.data` is the first thing to look for (`rhost.map`), it belongs in `.bss`.
- A Python script beside `capstone` must not be called `dis.py`; `tools/cap` expands `$1` in an awk program (systemd-run): put it in a file.
- A `.rdata` row read as bytes: start at its address, not at the line's (0x55c798 begins in the middle of `objdump`'s row): the one fault in 18 KB.
- **A play that differs only in one build, its functions' shadows clean**: the port reads its own uninitialized stack where retail reads its (quirk 107: a ray that hit nothing, its `kind`). Find
  it: `tools/port/hookbisect.py PLAY FRAMES [NAMES]` (which function), `tools/port/firstdiff.py PLAY LAST NAME` (which frame), then `--dump-at` both + `rhost.py diff`, `--watch-write ADDR@FRAME-1` → the port's `eip`
  → `build/rhost-ysf/rhost.map`. Give the field a fixed value; never move locals about until it passes.
