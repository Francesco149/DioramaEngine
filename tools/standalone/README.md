# tools/standalone — the product exe and its proof

> Checked 2026-12-23: the prover's `--no-game` half (5/5), the options and files named, both gates' readers; open: the full proof (runs with the
> gate), the counts of tables and spans, anything on the Windows desktop, `live.py` (help only).

The standalone (docs/plans/standalone.md) is rhost in a data-only mode: the user's `ys6_win_dx9.exe` supplies its data
sections, its code range is INT3 except a 5-byte `jmp` into the port at every hooked entry. Two binaries, one host:

| binary | what | use |
|---|---|---|
| `build/rhost/diorama-standalone.exe` | **the product**: every host object compiled `-DRH_PRODUCT` (`tools/rhost/rh_product.c` + `#ifdef`s in `rhost.c`, `retail_map.h`); always standalone, on the live platform; the hook set built in (`rhost.py standalone-spec` → `g_sa_spec`, = the gate's set); GUI subsystem | play it; the nightly ships it |
| `build/rhost/rhost.exe --standalone` | the same port on rhost's **deterministic** platform (virtual clock, scripted input, fake DirectSound, heap arena, file overlay) | the gate: `rhost.py corpus --check --standalone` |

Both from `tools/rhost/build.sh`.

## The product (`rh_product.c`, `rhost.c` `#ifdef RH_PRODUCT`)
- **Finds the exe**: a path argument (the exe or its folder; `--exe F` / `--game D`), else `exe=` / `game=` in
  `diorama-standalone.ini` beside the product, else `ys6_win_dx9.exe` beside the product. Missing → a message box saying
  where to put it.
- **Verifies it**: sha256 of the whole file = `8f759b02…` (docs/reference/vendor-exe.md, Steam build 2683341); anything else →
  a message box with what was found and what is supported, no run. Then `retail_map` copies headers + `.rdata` `.data`
  `.rsrc` (the full-image copy is not compiled into the product), the thunks go in, the image is sealed (data RW, the
  code range RX, DEP asked) and audited before the first instruction.
- **Live platform**: none of rhost's determinism layers is installed (no virtual clock, scripted input, fake DirectSound,
  heap arena, file overlay, handle / GDI numbering, window filter, stack scrubbing, D3D proxies, CPUID table). What it keeps:
  the module handle 0x400000 / module file name / retail's own command line for the game; the sound thread as a fiber run at
  each Present (the hook frames are one set per process — a second real thread entering port code through a thunk would
  share them; its timers and the main thread's sleeps are real); retail's D3D parameters as asked (vsync / fullscreen).
  Three overrides: `DirectInput8Create` gets the product's own HINSTANCE (the hand-mapped image is no module to the
  loader), `MessageBoxA` is mirrored into the log, and `steam_api.dll` / `Galaxy.dll` are hidden from the game's fopen probe
  (with them retail takes the Steam / GOG paths, whose glue is not ported: PORT-DEBT platform-glue).
- **Log + audit**: `<game>\diorama-standalone\` (`rhost.log`, `standalone_audit.txt`, `gates.txt`), or
  `%LOCALAPPDATA%\DioramaEngine\standalone` when the game folder is not writable (`--run DIR`). A retail-code hit or any
  fatal = a message box + `FATAL` in the log. Test options: `--frames N` (stop), `--shot-at F,..` / `--shot-every N`
  (back-buffer PNGs), `--log-every N`.

## Running it on the Windows box
`RHOST_WIN=win-wifi python3 tools/rhost/rhost.py standalone-play [--fresh] [--keys 0x2c@6-75/1.5] [--frames N]
[--shot-every N] [--timeout S]` — through the `de-rhost-runner` queue (D3D needs the logon session): `win/standalone-play.ps1`
stages `C:\de-rhost\sagame\` (ys6_win_dx9.exe + `release\` junction from the pristine staged copy, `common.ini`
UserProfileHere=1, the rhost ini template; never the Steam folder or the user's profile), launches the product, taps one key
by real SendInput scancodes after focusing its window (`--keys SCAN@FROM-TO/EVERY` seconds), stops it at `--timeout` by
its own process object. Results: `$DIORAMA_EPHE/rhost-runs/<stamp>-standalone-play/run/`.

Retail's ini template asks D3DPRESENT_INTERVAL_IMMEDIATE: the product presents as fast as the GPU goes (2,300 fps on the box,
60,000 frames in 26 s) while the game's pacer keeps the logic at 60 Hz, as retail does. Use `--shot-every` in thousands.

## Live on the Windows desktop, both games, ours beside the original — `winlive.py`
`DE_ED=ysf tools/standalone/winlive.py run [--original] [--fresh] [--ini K=V] [--saves DIR] "SCRIPT"` (win/live.ps1; the docstring lists the script's tokens): the product or the original exe
in a folder of its own (`C:\de-rhost\live\<ed>[-orig]\`: hard links to the staged copy), muted in the Windows mixer, real key presses, pictures of its own window only. The owner sits at that desktop:
only with his word. Pictures: `scr` (the screen inside its window). `pic` (PrintWindow) misleads during a movie: ours comes out black and stays black on the screen until the movie ends, the original does not
(cause unknown; neither manifest nor header versions; minimise / restore and full screen are fine in both). It shows what no farm run can (real D3D9, codecs, DirectSound); `standalone-play` above is Ys VI's older script.

## The proof — `prove_no_retail_code.py`
`nix develop --command python3 tools/standalone/prove_no_retail_code.py [--audit RUN/standalone_audit.txt ..] [--no-game]`
1. **product** (no game needed): GUI PE at 0x100000, fixed base; executable sections only ours, below 0x400000; retail's
   range 0x400000..0x5ed000 = our `.bss` hole (no file bytes, not executable); the built-in spec = `standalone_hooks()`;
   build.sh compiles the host `-DRH_PRODUCT` and `retail_map.h` compiles its full-image copy out under it.
2. **image** (game exe): the copy rule takes no code (copied sections non-executable, no IDA function in one).
3. **bytes** (game exe): our binary holds no 16-byte window of retail `.text` / `.rdata` / `.data`. Windows with no
   information of their own are not compared (`boring()`: ≤ 3 distinct bytes; ≤ 2 distinct steps between neighbours; a
   slice of a 16- / 32-bit integer progression; one ≤ 64-bit scalar among zeros), nor ASCII text (`texty()`: the names and
   format strings the code has to spell; Shift-JIS is data). Code (retail `.text` in an IDA function, or matched by our
   executable bytes): shared spans must stay < 128 B and cover no whole function (the same C, the same encoding — listed).
   Data: none at all — every span listed by our symbol, the retail object it equals, library (only FLIRT-library code
   reads it: MSVC CRT, zlib) or game; `--spans F` writes them all.
4. **audit** (`--audit`, repeatable): verdict OK, only data copied, the code range INT3 but the thunks, no retail `.text`
   window in memory, nothing executable outside the code range, the thunks = the gate's set.

Wiring: `tools/ci/build_all.sh` and the nightly run `--no-game` (CI has no game). The full proof runs inside the gate:
`rhost.py corpus --check --standalone`, after a full-corpus PASS on a clean INPUTS tree, runs the prover with the game exe
and every run's audit and writes `tools/ci/standalone_gate.json` (`proof`: PROVEN / NOT PROVEN). `tools/ci/standalone_ready`
(the nightly's guard, daily_build.py's precondition) is ready only on PASS + PROVEN + fresh inputs.

**The port's retail tables** (2026-11-29): every table the port transcribed from retail's `.rdata` / `.data` (the MSVC CRT
math blocks, zlib's tables, `g_sqrt_tab`, `g_cos256`, the vertex declarations, the boss tables, GUIDs, Shift-JIS messages,
modules' default statics …: 149 tables, 59.7 KB) is declared with `src/retail_data.h` — `RETAIL_STATIC` / `RETAIL_GLOBAL
(va, T, name, dims) = { … }`. Under `DIORAMA_RHOST` (every port object of build.sh: rhost.exe and the product) the name is an
absolute symbol at the VA (`build.sh` generates `rva.s` for the statics' `__rva_<va>`), so the code reads retail's own
bytes from the user's exe and the dead transcription is dropped by the compiler; the host builds (`build/diorama.exe`,
`tests/`) keep the literal, and `check_retail_tables.py` checks every one against the user's exe (registry: section `.rtab`
of the host exe). Host-only (rhost) code reads its few retail-identical GUIDs at their VAs too. Result: **check 3's data
half passes** (0 spans; before: 348 spans, 70,299 B).

## Felghana (`ED=ysf` / `DE_ED=ysf` / `--ed ysf`)
| | Ys VI | Felghana |
|---|---|---|
| product | `build/rhost/diorama-standalone.exe` | `build/rhost-ysf/diorama-standalone-felghana.exe` (`ED=ysf build.sh`; on the farm `DE_ED=ysf farm.py build`) |
| beside | `ys6_win_dx9.exe`, `diorama-standalone.ini` | `ysf_win_dx9.exe`, `diorama-standalone-felghana.ini` |
| what differs in `rh_product.c` | `ed_ys6.h` | `ed_ysf.h`: name, sha256, size, title, folder. No other branch |
| hook spec | the list of `standalone_hooks()` | `replace:*` = every row of `tools/rhost/ysf/ports/*.json`; the prover looks for each name in the exe and in every audit |
| gate | `rhost.py corpus --check --standalone` | the same with `DE_ED=ysf` |
| record | `tools/ci/standalone_gate.json` over `tests/scenarios/` | `tools/ci/standalone_gate_ysf.json` over `tests/scenarios-ysf/`; `standalone_ready --ed ysf` |
| reader's text | `RELEASE-README.txt` | `RELEASE-README-felghana.txt` |

- The two records never look at each other: `standalone_ready` without `--ed` (daily_build.py, nightly.yml) = Ys VI alone.
- **Felghana's own tables** (`src/ysf/`): `YSF_TABLE(va, T, name, dims) = { … };` (`src/retail_data.h`), file or block scope: retail's bytes at the VA, the literal dropped.
  Checked by `check_retail_tables.py --ed ysf` (compiles them with `-DRD_KEEP_LITERALS`; its docstring has the farm's command). A new table of 16 bytes or more with
  retail's bytes = a red proof: declare it so from the start. A string in Shift-JIS counts as data.
- A pooled pair of constants can equal retail's pool by itself (a float 48.0 before a double 21.8, `boss4.c`): one of them read at its VA.
- gdtoa's `fivesbits[]` (in our exe through mingw's `strtod`) holds 35, 38, 40, 42 as retail's achievement table does: the prover computes that table and sets it aside by content.
- **Live** (`live.py`, Ys VI too): the product on the farm under wine, a folder and a prefix of its own, `UserProfileHere=1`, real key presses, a null-sink sound server, pictures.
  `setup`, `start --fresh`, `keys "z Up:1500"`, `shot NAME`, `log`, `stop`, `clean`.
  `--original` = the user's own exe the same way, beside the product (folder, prefix, display, units of its own): the comparison for whatever a play cannot show. `wm`, `sh -`.

**In the nightly** (owner, 2026-12-23): further assets of the same `nightly` release, only on Felghana's own record. `tools/ci/nightly_felghana.sh` (a step of `nightly.yml` that never fails) =
`standalone_ready --ed ysf`, the build, `prove_no_retail_code.py --ed ysf --no-game`, the asset scan; any "no": `ship=false`, Ys VI goes out alone, `nightly_notes.sh` says so in a line, the
asset clean-up removes an older Felghana build. Ys VI's record stale = no nightly at all, as before. `daily_build.py` logs which go out. Both records go stale with every change of
`src/`, `tools/rhost/`, `tools/standalone/`: two corpus runs (22 min + 11 min at -j 4).
- The wrong product in a folder, or given the other game's exe: a message naming the right one (`rh_product.c` `other_game`).
