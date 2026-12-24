# Plan — the standalone: the port running alone, no retail code (owner goal 2026-11-28)

**Goal:** Ys VI played by the C port with **no retail code executed**: the user's own `ys6_win_dx9.exe` supplies DATA only
(its `.rdata` / `.data` / `.rsrc` and the archives), every instruction run is ours. Accurate = the corpus replays with zero
retail code and the same end state as pure retail. Model: OpenSummoners (`../OpenSummoners/docs/standalone.md`: done and
proven for Fortune Summoners), OpenRecet likewise. Also: document as much of the data as possible (`docs/formats/`).

## Why rhost, not `src/app.c`'s own build
The port's own build (`app.c`, `rhost.py port`) boots to the device + VFS but every module defaults its retail globals to
its own private statics (FRONT 2026-11-28: 0x579628 alone has five copies), so it has no shared state. The siblings' answer,
adopted here: the standalone is **rhost in a data-only mode**. The retail image's data sections are copied to their VAs
from the user's exe at run time, so every port module's refs bind to the same retail addresses they bind to under
the hybrid (the existing `*_bind()` tables are the standalone's storage layout, nothing new to invent).

## How (OpenSummoners' recipe, mapped to this repo)
1. `retail_map.h`: copy PE headers + non-code sections to 0x400000+; fill every code section with 0xCC (INT3); note each
   range for the audit. `rhost.c --standalone` (deterministic gate) and a product build `-DRH_PRODUCT` (live platform,
   GUI subsystem, no code path that maps retail code).
2. Install every hook of the hybrid set (`rhost.py` REPLACE_HOOKS) at its entry: any call by address (callbacks, vtables,
   the script tables) lands on a port. Anything else in the code range = INT3 → a vectored handler: "reached retail code
   at VA" (the next thing to port), stop.
3. **Retail call gates must disappear**: today a port function reaches still-retail code through ~1,500 gate sites
   (`rh_scrub` counts them). In the standalone each gate's target must be a port. The worklist = the distinct gate targets
   the corpus reaches + the INT3 hits of `--standalone` runs, biggest first.
4. **The C runtime**: retail is MSVC 2008 (/MT): port the CRT entry points the game calls (`new` / `delete` / `malloc` —
   retail's heap algorithm, so block addresses match; stdio for the File class / ini / saves; `_beginthreadex`; locale /
   mbcs; the math already in `src/crtm.c`), the static initializers (`src/gminit.c` has 30) and `start` (0x4f6…:
   CW 0x27F, `_setmbcp`, argv).
5. **DLLs**: system DLLs (d3d9, d3dx9_43 — imported, not reimplemented, CLAUDE.md —, dinput8, dsound, winmm) are real. The
   game's own DLLs need a decision: `wuvorbis.dll` / `vorbisfile.dll` are third-party Vorbis decoders shipped with the
   game (code, not data). Options: load them as the game does (not retail *game* code, but not ours either) or link
   libvorbis / stb_vorbis into the port (the output must match bit for bit: Vorbis decoding is deterministic per
   decoder, so measure). **Decided (owner, 2026-11-28): load them the way the game does for now** (wuvorbis.dll /
   vorbisfile.dll through the same LoadLibrary / GetProcAddress path, `src/gaudmgr.c`); keep the call boundary narrow
   (the `wu_*` / `ov_*` tables) so swapping in a linked decoder later is one module. Steam / Galaxy: their API DLLs stay external
   (the port calls them through the same imports retail uses; absent → retail's own no-Steam paths).
6. **The proof** (as OpenSummoners): a per-run `standalone_audit.txt` (ranges copied, every code byte INT3 except thunks,
   no 16-byte window of retail `.text` present, executable = the code range only, DEP) and a static
   `tools/standalone/prove_no_retail_code.py`.
7. **Gate**: `rhost.py corpus --check --standalone` — every scenario equal to pure retail with zero retail code. Then the
   product exe, then the nightly release (below).

## Where it stands (2026-11-29: the product exe plays live; release gated on the record — steps 5–6)
- 1,854 port functions replace retail in the hybrid, 42/42 scenarios = pure (the finale, leg-17a / leg-17b, included); survey
  (leg-17a / b): 0 retail functions; `corpus --check --standalone`: see FRONT's **State** line for the current gate record
  (`docs/STATUS.md`: coverage).
- Open: the CRT paths no scenario reaches, the live-only paths (step 5); each new leg reopens the worklist.

## Steps
1. ☑ `--standalone` skeleton (2026-11-28, `tools/rhost/rh_sa.c`, README "Standalone"): data-only image + INT3 + the entry
   thunks of the 1,476 hook rows + the "reached retail code" handler + seal / audit (verdict OK). `corpus --check
   --standalone` = the eventual gate; first hit today (newgame-intro; the entry, so any scenario): `0x4fc75b` (CRT `start`, frame 0). The full list:
   `rhost.py standalone-survey` (hybrid + the standalone's thunks, every other IDA entry traps, counted, re-armed) →
   **worklist `$DIORAMA_EPHE/standalone/worklist.tsv`** (+ `gates.tsv`). Corpus (24): 380 retail functions still run =
   63,389 B (game 178 / 18.7 KB, CRT/library 202 / 44.7 KB); frontier (entered from port code) 63 = 10.9 KB (game 35 /
   7.7 KB, CRT 28 / 3.2 KB); 47 of the 380 (11.8 KB) already cited by `src/` (a port, no hook row: `wndproc_408820`, the
   VFS mounts, `ani_load`, `unpack_load`…); gates: 311 targets, 240 hooked, 48 unhooked entries, 23 jump-table case bodies
   inside `xx_update` 0x4ae610 (`b_xx_state`). The survey runs ended = pure in all 24 (state_sem).
2. ☑ Port down the worklist (the hybrid stays the per-function gate); retire gates as their targets land. Empty for the
   24-scenario corpus since step 4; each new leg reopens it (survey → port → hybrid → standalone). 2026-11-29
   (6ca2900 e80edf0 2bcfdc8): every cited-but-unhooked game function now replaces retail (the VFS mounts on retail's IAT,
   the unpack + its loaders, the profile dirs, the system start-up, the whole boot chain WinMain → app_main → app_init →
   the window / its procedure (retail-exact) → the pump, the sound thread's body, the vorbisfile callbacks, the CPUID
   helper on the reference table in C), the small frontier leaves, GoXx subs 28 / 30, the collision part's file, 67 of the
   CRT's initializer thunks; `xx_update`'s jump-table gate goes to the case targets. Hybrid 1432 → 24/24 = pure. Survey:
   247 retail functions still run = 48,894 B (game 50 / 4.6 KB, CRT 197 / 44.3 KB); frontier 40 = 6.3 KB (game 5:
   0x408180 the Steam / Galaxy start-up, 0x441b40, 0x4c03c0 / 0x4bfc80 Steam's stat / achievements, 0x4fad47; CRT 35);
   cited without a row 3 (all CRT); gates 343 targets: 318 hooked, 25 unhooked, 0 inside a function. The game rest runs
   only under unported retail callers (the CRT start's initializers: the eh-vector-constructor users 0x529900 …, the
   Item56 vector 0x409f00, 0x529c50 / 0x529eb0 / 0x529d80 …; the platform start-up's 0x406670).
3. ☑ The CRT port (2026-11-29; 43fe626 03ff8b2 00a6a60, docs/findings/msvc-crt.md): `src/crt_*.c` (core, heap, mem / str,
   start-up, threads, locale / mbcs, stdio / lowio / printf) + `tools/rhost/rh_msvccrt.inc` / `rh_msvccrt_rows.h` (136 rows,
   batches 1 heap / 2 the rest / 3 the entry; `RHOST_CRT_BATCH`). Retail's heap is the system heap (`__active_heap` = 1:
   HeapAlloc on `_crtheap` = rhost's arena), and the port makes every pre-WinMain allocation in retail's order. The whole
   start-up runs in the port: WinMain through a gate at `__tmainCRTStartup`'s body ESP (E − 0x7c), the 90 `__xc` slots
   through a gate at `_initterm`'s `call eax` (E − 0x98); setlocale keeps `_expandlocale`'s names buffer at retail's address
   (its pointers land in the ptd). g_sys new[] / delete[] / _control87, crtm's errno, mbcs.c's _mbschr / _mbsrchr and the
   vorbisfile callbacks call the ports directly. spdelta now models `__SEH_prolog4` (a94bdff). Hybrid 1568 → 24/24 = pure
   after each batch; `corpus --check` PASS; host tests 64. Survey: 247 → **35 retail functions = 4,231 B (all game; CRT 0)**;
   frontier 40 → 29 (3,663 B); gates 433 targets: 412 hooked, 21 unhooked. New `port` callers: the eh vector iterators'
   ctor / dtor VAs (0x4010a0 ArchiveFile, 0x432cd0, 0x445610 / 0x445650, 0x4d8ec0, 0x4e6170, 0x4e62a0, 0x46f600) — before,
   retail's iterator hid them. `corpus --check --standalone` (newgame-intro): the CRT start-up runs through; **first hit
   `0x5296d0`** (an unported `__xc` static initializer, through the `_initterm` gate, frame 0) — the next work: the 16
   `__xc` initializers on the list (0x5296d0, 0x529720, 0x529760, 0x529900 …, 0x529eb0), then 0x408180 / Steam.
4. ☑ `corpus --check --standalone` green (2026-11-29; fd9ce76 39ca736): **24/24 PASS** — no retail instruction runs (audit
   verdict OK, 1,782 entry thunks), every end state = pure retail. Ported, all entry hooks: the 17 other `__xc` game
   initializers 0x5296d0 … 0x529eb0 + the element constructors they hand the eh vector iterator (`src/gminit.c`, the
   cursor's 0x434f80 body in `src/rcursor.c`); Steam / Galaxy 0x408180 / 0x406670 / 0x4c03c0 / 0x4bfc80 (`src/gplatform.c`:
   the no-DLL paths exact; the DLL-present paths structured, their glue unported — PORT-DEBT platform-glue /
   platform-galaxy-eh); the model / track element destructors 0x4e62a0 / 0x4e6170 + the jmp 0x46f600 (`src/gmodel.c`); the
   time attack's records file 0x441b40 / 0x441e10 / 0x4c7520 (`src/gtarec.c`). Two state fixes (standalone vs hybrid dump
   diff): the skipped patches' stub-page room reserved (GetProcAddress's fixed thunks, kept encoded in `.data`, at the
   hybrid's addresses) and `_exit`'s encoded VA retail's in both (a row). The hook spec now goes by file (`--hook @FILE`:
   past the 32 K command line). Hybrid 1603 → 24/24 = pure; `corpus --check` PASS; host tests 64. Survey (24 scenarios):
   35 → **0** retail functions, frontier 29 → 0, gates 433 targets all hooked. Not reached (still retail VAs in the CRT's
   tables, no gate): float formatting (`_cfltcvt_tab`), the stdio write path (`_flsbuf` / `_write`), operator new's
   bad_alloc throw, the runtime-error message box, doexit's atexit teardowns (0x529ec0 …, PORT-DEBT static-teardown).
   **The leg-12 legs (2026-11-29, e173ea8):** `leg-12a` / `leg-12b` (blessed 768991f) reached 37 more (18,809 B; frontier 9,
   9 unhooked gate targets) — all ported, entry hooks: GoBoss5 = Lanaluna (`src/gboss5.c`: update 0x480af0, AI 0x47f040,
   pick, summons, shell burst, the glob's set-up 0x4a2460, draw, set-up, constructor / destructors, device reset, script
   command), GoActor state 61 0x45ab10 (template form `AS_HUD`), the HP gauge 0x452b00, the resolve pass 0x4f17f0 / 0x4f1330
   (quirk #75). Hybrid 1623 → 26/26 = pure; `corpus --check` PASS; **`corpus --check --standalone` 26/26 PASS** (audit OK,
   1,803 thunks); survey (26): 37 → 0, gates 443 targets all hooked; host tests 64. Each new leg reopens the list.
   **leg-14 (2026-11-29, 13e4121):** Kishgal / Kishcarin stopped the standalone at `0x46b650` (frame 3030): the survey found
   4 game functions (3,655 B) + the CRT's atan2 dispatch under them (already ported, `crt_atan2`). Ported, entry hooks:
   GoActor states 47 `0x46b650` (Kishcarin, template form `AS_SNAP8`: an 8-way yaw snap around the draw, quirk #79) and 37
   `0x467be0` (`AS_CLAMPZ`: z clamp in a boss fight), their AIs `0x46af10` (the falling rocks) / `0x4678b0`. Hybrid 1771 →
   31/31 = pure; survey (31): 0 retail functions, 455 gate targets all hooked; `corpus --check` 31/31; **gate record:
   `corpus --check --standalone` 31/31 PASS + PROVEN (196/196) at 13e4121**.
   **The finale (2026-11-29, f1145cf):** leg-17a / leg-17b (Galba-Roa, Ernst, the Ark, the ending) reached 64 retail functions
   (49,430 B): GoBoss7 and GoBoss8 whole (Ernst = a plain actor and the ending were already covered). Ported, entry hooks, six
   row sets `rh_gb{7u,7s,8a,8m,8u,8s}` (drafted in parallel, each hybrid-pure alone, then merged): GoBoss7 = Galba-Roa
   (`src/gboss7.c`: the update 0x4831c0 — 18.5 KB, the largest single function so far — its pick / leap / shot / melt,
   MatrixRotationAxis 0x4200d0; `src/gboss7s.c`: set-up, lifecycle, draw, command), GoBoss8 = the Ark (`src/gboss8.c` the
   update 0x48ce10 + beams / floor / deaths; `gboss8a.c` the parts' AI 0x48b190; `gboss8m.c` the pose 0x488b30;
   `gboss8s.c` set-up, lifecycle, draw, command). The CRT's `_floor` / acos dispatch and the D3DX thunks dropped out with their
   callers (libm floor; d3dx9 direct). Quirks #81–#84. Hybrid 1812 → 1854, 42/42 = pure; survey 64 → 0, 476 gate targets all
   hooked; gate record: PROGRESS 2026-12-22 (old FRONT).
5. ☑ The product exe (2026-11-29; tools/standalone/README.md): `build/rhost/diorama-standalone.exe` from `tools/rhost/build.sh`
   — every host object again `-DRH_PRODUCT` (+ `rh_product.c`), the hook set built in (`rhost.py standalone-spec` = the
   gate's), GUI; `retail_map.h` forces data-only and has no full-image copy in it. It finds the user's exe (argument /
   `diorama-standalone.ini` `exe=` / beside the product), checks its sha256 (the Steam build `8f759b02…`, else a message box),
   seals + audits, runs on the **live platform** (O.live: real clock / CPUID / DirectInput 8 / DirectSound 8 / files / window
   messages; the sound thread stays a fiber run at each Present — one set of hook frames — with real sleeps and timers;
   retail's D3D parameters as asked). Overrides: DirectInput8Create gets the product's HINSTANCE, MessageBoxA logged,
   steam_api.dll / Galaxy.dll hidden (PORT-DEBT platform-glue: their glue = retail's delay-load thunks). A fatal = one message
   box (re-entry exits; the game window's procedure is DefWindowProc's while it is up). Log + audit:
   `<game>\diorama-standalone\`. **Live on the box** (`rhost.py standalone-play`, `C:\de-rhost\sagame`, UserProfileHere=1, real
   SendInput taps): boot → the Falcom movie → title → Standard Mode → the opening → the beach with Olha, audit OK. Found
   live, fixed: the hook glue's strtok `_token` at the arena's fixed 0x20000028 (`crt_getptd()` now: the first crash);
   **alt-tab** = WM_ACTIVATEAPP(0) → app_pause 0x4cfb70 → the sound pause **0x4d4a60** (+ SoundStream_OggVorbis resume
   0x4ee2f0), never reached under rhost (its window filter never deactivates): trapped, and the fatal box re-entered
   through the box's modal loop (a pile of boxes) — ported (`src/gaudpause.c`, rows ga_snd_pause / ga_ogg_resume) and
   `--blur S:HOLD` (minimize / restore through the runner) added to the live run (rerun: blur at 40 s, restore at 45 s,
   ga_snd_pause ×3, no trap, on to Isha on the beach). **Quitting traps:** WM_CLOSE / the title's Exit reach the shutdown
   **0x40a820** (unported: the ini write-back 0x4084c0 / 0x4086c0, 0x40ad20, 0x4cc4d0, 0x446080, 0x4cfa60, the teardown
   0x433810 1.6 KB, Galaxy's 0x4bef20 — ≈ 3 KB) → one fatal box at every quit; next: a title → Exit scenario (retail runs
   0x40a820 under rhost: hybrid-verifiable), then the port. **Quitting + Print Screen (2026-11-29):** rhost lets retail's own WM_CLOSE through (a run may end in ExitProcess: `status=exit`)
and turns the trace's DIK_SYSRQ into WM_KEYUP VK_SNAPSHOT (config.exe -s emulated); scenarios `quit-title`, `quit-menu`,
`screenshot`; survey 134 retail functions (14.8 KB) → 0: the shutdown 0x40a820 (`src/gquit.c`), the platform teardown 0x4cfa60
(`src/gquitdev.c`), the atexit teardowns (`src/gteardown.c`), the CRT's float conversion + exit flush (`src/crt_fltcvt.c`),
the screenshot 0x430410 (`src/gshot.c`) — 146 rows (row sets `rh_g*_rows.h`); hybrid 1769 → 29/29 = pure; live: title → Exit,
window close and Print Screen (config.exe writes the PNG) run clean. Gate record: `corpus --check --standalone` 29/29 PASS +
PROVEN at a51a04c, `standalone_ready --built` = ready. The proof: `tools/standalone/
   prove_no_retail_code.py` (product PE, image rule, retail bytes in our binary, a run's audit): the code is clean (140
   short convergent spans, ≤ 83 B). Its data check failed on ~70 KB of retail `.rdata` / `.data` transcribed into `src/`
   (348 spans) until 2026-11-29 (3f53a96 8123136): every transcribed table is declared with `src/retail_data.h`
   (`RETAIL_STATIC` / `RETAIL_GLOBAL(va, T, name, dims)`): an absolute symbol at the VA in the rhost builds (rhost.exe, the
   product), the literal in the host builds (checked = the user's exe by `check_retail_tables.py`); the prover's
   low-information / text exclusions made principled. Data spans 0: **PROVEN** (with the 26 audits: 166/166).
6. ☑ (wired; waits on the proof) Releases: `tools/ci/daily_build.py` + `.github/workflows/nightly.yml` build the product in
   `.#ci` (checked from a fresh clone), asset-gate it, run the prover's no-game part, ship it + `diorama-standalone-README.txt`
   (tools/standalone/RELEASE-README.txt: drop it beside your ys6_win_dx9.exe). The gate (`tools/ci/standalone_ready`): the
   product declared + `tools/ci/standalone_gate.json` = PASS + **proof PROVEN** + fresh inputs. `rhost.py corpus --check
   --standalone` writes the record itself after a FULL-corpus PASS on a clean INPUTS tree (it runs the prover with the game
   exe + every run's audit; `--no-record`). Checked against dry-run records in a scratch clone (no record / NOT PROVEN /
   stale → not ready; PROVEN + fresh → ready; `--built` needs the exe).

7. ☑ The user's environment (2026-11-29: the nightly crashed at boot for every existing install). Cause, confirmed: the
   product stopped at frame 0 with "reached retail code at 004fbc08" (CRT atof) — the ini's float getter 0x4c8f80 reads
   `GammaValue` (+ DeadZone / RunWalkThreshold / MouseSensitivity), which retail's shutdown writes back (`%0.8f`) and every
   real `ys6_win.ini` has; every scenario booted from the template ini (no float key), so the gate never reached it. Same
   trap under the gate: `ini-retail` with RHOST_DROP_HOOKS=crt_atof,… → "reached retail code at 004fbc08 … frame 0".
   Ported: VC9's atof whole (`src/crt_fltin.c` + `crt_ctype.c`, rows `crt_atof` (fret) / `crt_atof_l` (fret) / `crt_fltin2` /
   `crt_strgtold12_l` / `crt_mtold12` / `crt_ld12tod`; `crt_ld12.h` shared with printf's), 0 differences vs retail over 2M
   strings (docs/findings/msvc-crt.md "atof", quirk #85); gtables / strutil's atof through it too (crt-atof retired); Steam's
   connection state 0x406210 (`net_state`, gboot.c: a "-R" argument). Found on the way: rhost's entry-stub code page (64 KB)
   held 2,040 hooks — the 2,043rd ran past it (random crashes at setup, the product included): 256 KB + a check.
   New scenarios (all = pure in hybrid and standalone): `ini-retail`, `ini-config`, `ini-alt`, `ini-atof-a`, `ini-atof-b`,
   `long-game-title`, `ta-records`, `cmdline-args` (below).

8. ☑ The audit's gaps (2026-11-30): rhost's virtual game pad (`pad-play`, `pad-play-ini`), a user name / ANSI code page
   (`profile-sjis`, `profile-latin1`, `profile-sjis-1252`; quirk #87), common.ini BaseDir (`basedir`), Catastrophe's record
   files (`ta-records-cata`, `long-game-title-cata`), game overs (`game-over-retry`, `game-over-title`), the CRT's atan2 /
   fmod special classes + _strnicmp from the asm (crtdiff: 0 differences; quirk #86). Each new scenario: det -n 3, blessed,
   hybrid = pure, standalone = pure. The table below says what each covers and what stays open. Gate record:
   `corpus --check --standalone` 61/61 PASS + PROVEN (376/376) at c1536e2.

9. ☑ The paths no scenario reached (2026-11-30): `{"save_patch"}` (a start save's difficulty, tools/formats/nacci.py) →
   `lanaluna-nightmare` (GoBoss5's summoned actors), `galba-roa-hard` (GoBoss7's landing shot, site 112); `ark-core-beam`
   (GoBoss8's core-beam hurt, sites 371 / 372); `ta-game-over`; `newgame-nightmare` (boot → Nightmare: nothing unported);
   `profile-here` / `profile-here-sjis` (rhost `--profile-here`). One port fix (inv_sqrt's errno, docs/findings/msvc-crt.md).
   Gate record: PROGRESS 2026-12-22 (old FRONT).

### The user's environment: what the corpus covers (2026-11-29; gaps closed 2026-11-30)
| input | covered by | not covered / why |
|---|---|---|
| `ys6_win.ini` as retail writes it (the shutdown's write-back) | `ini-retail` (quit-title's written ini), `long-game-title` (leg-17b's, 1280×720), `quit-*` (written at the end) | — |
| every key config_dx9.exe writes, at its untouched values | `ini-config` (profile/ys6_win.ini: [kernel] [game] [renderer] [audio] [input] + 34 quoted `Assign{…}`, the zero DeviceIdentifier) | config_dx9.exe itself could not be driven headlessly (a custom-drawn window, no controls; the desktop was in use): its keys from its strings, its values = the game's defaults (0x406960, 0x4d2c90, the default binds 0x569b98 by name) |
| every switch away from its default, out-of-range / invalid values | `ini-alt` (archives by file, no movies, vorbisfile, software sound buffers, no BGM, reverb, software VP, triple buffer, MSAA 2, 16-bit back buffer, stretch, low-res textures / shadows, no shaders / mipmaps / shadows, gamma on, high-res text, frame clamps, priority / affinity masks, WindowPosX/Y −1 (quirk #77), volumes −5 / 99999, a remapped / empty / unknown / unquoted key, [debug] NoInitializeGameCtrl, a SJIS PlayerName); `ini-atof-b` (strtol junk / hex / overflow in the volumes and clamps); `quit-title-reverb` / `-sstp` / `-fps1` / `-fps2`; `field-combat-720p` / `-5x4` | Windowed=0 (fullscreen on the runner's desktop), a DeviceIdentifier of another GPU (rd_validate's reset → fullscreen defaults), IniVersion ≠ 0x103 (the whole ini ignored → fullscreen), TextFilter_Dictionary naming a file: not run (fullscreen would take the owner's desktop; the dictionary's loader 0x4486f0 + str_subst_* are ported and shadow-verified) |
| the float keys' parse | `ini-atof-a` / `-b` (blanks + sign + exponent + junk, a point first, INF, a denormal, "1e", hex, 25+ digits, "-0"; GammaValue INF written back as `1.#INF0000`); `tools/crtdiff` (2M strings vs retail) | — |
| common.ini | the gate: the pristine one (UserProfileHere=0, BaseDir "": Saved Games); `basedir` (BaseDir "../dx9": app_init's SetCurrentDirectoryA 0x40a521, then everything relative to it); live: `standalone-play` (UserProfileHere=1); `profile-here` / `profile-here-sjis` (2026-11-30: UserProfileHere=1 → rhost `--profile-here` stages the profile at `user\rhost\` / `user\山田ソフト表\` on 932, fetched back from there) | — |
| command-line arguments | the gate: the quoted exe path alone; `cmdline-args` (a quoted path with spaces as Steam's, `-R1 /r0 "-R2"`: 0x406270 → 0x406210) | the product passes the game only its own exe path (rhost.c g_cmdline): the user's arguments go to the product. A bad argument → RuntimeError → app_main's catch: `error-cmdline` |
| a save directory from a long game | `long-game-title` (leg-17b's 38 slots, all 8 Load pages, record.ta2, the clear flag's title); every leg loads a save | — |
| time-attack records | `ta-records` (record.ta with a time, decoded at boot, the ranking), `long-game-title` (record.ta2), `time-attack` (written); `ta-records-cata` / `long-game-title-cata` (recordc.ta / recordc.ta2 present at boot: copies of the Standard files, `{"profile_copy"}` — the loads 0x441130 / 0x441670 check only the deciphered CRC) | recordc.* written (a Catastrophe time attack / clear: not played) |
| the screenshot folder | `screenshot` (the hand-off to `config.exe -s`) | the folder / numbering are config.exe's (Falcom's tool, its own process): no port code reads them |
| DirectInput devices (gamepad) | rhost's virtual pad (2026-11-30, `{"gamepad"}` / `{"pad"}` trace lines, rh_dinput.c): `pad-play` (field-menus' play converted to the left stick at full / 600, the hat, Buttons 1 / 2 / 9 / 10 — title, Load, walking, talk, every menu tab — then a fight in map 23 driven by rd: kills, Adol hit → 3 rumble starts; the six effects made by 0x4edbe0), `pad-play-ini` (DeadZone 0.6, RunWalkThreshold 0.8, PadAnalog 1, ForceFeedback 0, GamePadID 2, DoubleClickFrame 20; two pads, no force feedback: CreateEffect refused → never acquired → input_pad's re-acquire) | a real pad's own quirks (its axis ranges / dead bands, an XInput-only pad DirectInput lists differently); rumble timing is only counted; a pad lost mid-play (DIERR_INPUTLOST) |
| game over | `game-over-retry` / `game-over-title` (rd, 2026-11-30: Canaan Plains 1 from No.09, HP 0 at f1718, the dialog 0x437790 at f1819, Retry 0x437710 → No.09 reloaded / Return to Title 0x436480 → the title); and already `town-shop` (1 Retry, 1 Return to Title) and `boss-1` (12 Retries) — the hybrid's hook counts; the audit's "no scenario dies" was wrong `ta-game-over` (2026-11-30: Demi-Galba's time attack, the box 100 frames after HP 0, Retry restarts the fight, Return to Title → the list); the Daylight Stone's revive: `leg-15` f47784 (HP 29 → 312 in one frame, item 45 → 0) | — |
| CRT special values | atan2 / fmod special classes and _strnicmp ported from the asm (2026-11-30): `tools/crtdiff/run_crt_special_diff.sh` — 1.83M calls each vs retail's own code, 0 differences (80-bit result, errno, CW, sticky flags; CWs 0x7F / 0x27F / 0x37F / 0x47F / 0x87F / 0xC7F), strnicmp 1M pairs × both locale states, 0; quirk #86 | an unmasked exception's `_raise_exc` (crt-fpieee-raise: no word the game sets unmasks one) |
| multiple monitors / window position | WindowPosX/Y = −1 read (`ini-alt`), written back (quirk #77) | a second adapter (Adapter=1): the box has one; an out-of-range Adapter is clamped (rd_enum_clamp, ported) |
| a non-ASCII profile path | `{"user": {"name", "acp"}}` (2026-11-30: rhost --user-hex / --acp, rh_files.c W calls in the code page retail sees): `profile-sjis` (932, 山田ソフト表 — ソ / 表 end in 0x5C — field-menus' play: saves byte-identical), `profile-latin1` (1252, Jörg Ñúñez), `profile-sjis-1252` (the Japanese name on 1252: '?' → ERROR_INVALID_NAME, no profile, fullscreen defaults → headless; quirk #87) | a real Japanese Windows (the emulation: GetACP / GetOEMCP / CP_ACP conversions / the overlay's A→W; GDI and the CRT's locale calls are the box's — their code pages are explicit); UserProfileHere=1 with such a name |
| missing game data → a RuntimeError, the error report | (2026-11-30) `{"missing"}` (rhost --missing) + app_main's catch ported (rterror.h RT_TRY, unwind actions): `error-bgmdef` (release\music\bgmdef.txt: the text, the shutdown, config.exe refused, MessageBoxA — outbox), `error-bgmdef-sstp` (+ SSTPEnable=1 and a virtual SSTP host `{"sstp_host"}`: SSTP's send 0x4ba4f0 / 0x4ba240, the request in outbox sstp.txt; quirk #88), `error-vorbisfile` (UseWuVorbis=0, no vorbisfile.dll: thrown in the sound start-up), `error-cmdline` (a rejected argument: no file / line) | a throw mid-game (every other throw site reads the archives' data: corrupt data only); a std::bad_alloc (out of memory); the config tool's window open (the atom path of 0x407310) |

Static scan (2026-11-29): the literal `gate_call(0x…)` targets in `tools/rhost` that no row hooks — 0x406210 (ported now),
the ini's bad_alloc / throw / erase error paths (0x406550, 0x4f69fe, 0x4f72f8, 0x4093b0), Steam / Galaxy (0x43d080,
0x49ebe0, 0x4c00d0: the product hides both DLLs), NT 5's heap touch 0x4cfc20,
vector-too-long 0x4dc530, and 0x437790 (the game over: a dead gate — its callers call the port `game_over` directly; the
game over itself runs in town-shop / boss-1 / game-over-*: see the table).

## Data documentation (parallel track)
`docs/formats/` has the archive, save and model formats. Next, from the code already ported (each verified against the
exe): maps (`.YCO` collision, `.SOB` objects, `S_BOXn.XSO` chest scripts — the drivers parse these already), the
script bytecode (`src/gscript_vm.c`), the effect / actor tables, `castinfo.dat`, the movie streams (MPEG-1). A format doc
cites the port function that reads each field.

## Felghana (`DE_ED=ysf`; started 2026-12-23)
Tools: `DE_ED=ysf RHOST_TARGET=farm rhost.py standalone-survey PLAYS` → `$DIORAMA_EPHE/standalone/worklist-ysf.tsv`, `gates-ysf.tsv`, `runs-ysf/`;
`farm.py scen --ed ysf PLAY --standalone`. The skeleton (`rh_sa.c`: data-only map, INT3, thunks, seal, audit) needed no change: every row of
`tools/rhost/ysf/ports/*.json` becomes a thunk (`replace:*`).
- ☑ **C runtime** (`ports/crt.json`, 166 rows; `src/crt_*.c` + `rh_msvccrt.inc` shared): `tools/xgame/crtmap.py` maps every address from Ys VI's exe by the
  bodies' bytes and writes `src/crt_va_ysf.h` + the json (without `--write` it checks both). A new literal in the CRT port: `CRT_VA(0x…u)`, rerun it. The entry
  0x5325f4 → `crt_entry`; WinMain and the `__xc` / `__xi` tables are called at retail's ESP (`hooks.c` `gate_call`). `ports/crtx.json`: what
  Ys VI's port has no row for (`src/ysf/crtx.c`; log10 / sin / cos: `src/ysf/crtm_ysf.inc`).
- ☑ **Platform with no DLL** (`ports/platform.json`): start-up and `platform_ach_get` shared (`src/gplatform.c`), 17 achievement functions + Galaxy's listeners in
  `src/ysf/platform.c`: back at the first test, both flags 0. Steam's side = PORT-DEBT(platform-glue). The leaderboards 0x506340 .. 0x506710 have no
  row: they dereference 0x595340, which only Steam makes.
- ☑ **Static objects** (`ports/statics.json`, `src/ysf/statics.c`; pages' constructors `menreset.c`): the 81 entries of `__xc` (0x5513f4 .. 0x551534) and what they
  register with `_atexit` (0x5502b0 .. 0x550730). A row per VA, the constructor and `yst_atexit(callback)` put together in its `call`. IDA made no function of 100 of
  them: the survey does not see such entries (it traps IDA's), the standalone does; `tools/port/static.py` `init_starts` walks the table. 0x4213d0 (`ret`, the save
  dialog's OK) likewise: `gates-ysf.tsv`'s `inside` lines name such targets.
- ☑ **Start-up**: `WinMain`, `app_main`, the crash translator (`ports/appmain.json`). **Throws**: `_CxxThrowException` 0x5337db = `rt_cxx_throw`; string / vector too long,
  bad position 0x52ef07, 0x50ccf0, 0x52ef3f (`ysf/stl.c`); SSTP 0x507190, 0x506ef0 (`gsstp.c`): read against the disassembly, **unexercised** (no play fails).
- ☑ **All plays of `tests/scenarios-ysf` = pure** without retail's code (2026-12-23; `farm.py scen --ed ysf '.*' --standalone --compare`).
- No row, never reached without Steam / Galaxy: the leaderboards 0x506340 .. 0x506710 behind 0x595340 (guards: `ysf/platform.c`), the wrappers 0x5019a0 .. 0x506a80; the
  bad_alloc's teardown 0x550744 (registered when `operator new` fails).
- ☑ **The gate**: `DE_ED=ysf rhost.py corpus --check --standalone --target farm` → `tools/ci/standalone_gate_ysf.json` (`standalone_ready --ed ysf`); Ys VI's record, inputs and answer untouched.
- ☑ **The proof**: `prove_no_retail_code.py --ed ysf`. Found at first: 47 spans, 1,843 B of retail `.rdata` in ours (`src/ysf/`'s tables, `gbolt.c`'s): read at their VAs since
  (`YSF_TABLE`, `src/retail_data.h`).
- ☑ **The product**: `build/rhost-ysf/diorama-standalone-felghana.exe`; how it differs, how it gets into the nightly (owner, 2026-12-23: on its own record only): `tools/standalone/README.md` §Felghana.
- ☑ **Live** (2026-12-23, `tools/standalone/live.py`: wine on the farm, real clock, key presses, null-sink sound): logo movie, title, New Game, first fights, the opening movie, Redmont (11.6 min, closed by
  Alt+F4); a second start with leg-03's saves: load, save to No.06 / No.62, focus lost and back (device reset), menus; a third: No.06 loaded; title → Exit. No trap, no fatal.
- **Ys VI's live findings, one by one:** strtok's token (`crt_getptd()`: shared row) ✓ live; alt-tab ✓ live + `focus-lost`; quitting ✓ live (Alt+F4, title) + `quit-*`; Print Screen: `screenshot`, live it
  waits for `config_dx9.exe` (retail's own endless loop when the tool is missing; not in the farm's copy); the ini a shutdown wrote (atof): ✓ live + `ini-retail`; the entry-stub page: Felghana's hooks take
  their own allocation; full screen (no ini) + Alt+Enter ✓ live, which Ys VI's table lists as never run.
- ☑ **Beside the originals** (2026-12-23, `live.py --original`: both original exes start live under wine without Steam; same folder, settings, keys, pictures compared):
  equal in both games: F1..F12, Print Screen (`screenshot\imgNN.png` by the settings tool), Pause, Windows key, numpad, a German layout, keys held at start, Alt+Enter (also in the logo movie), minimise, drag; the maximise button does nothing; Alt+F4 / the close button in play and
  menus (Felghana: also title, logo movie, dialogue), the ini written at the end byte for byte; full-screen start without an ini; saves loaded crosswise (Felghana);
  the settings tool's file taken over and written back the same; folder with blanks, read-only folder, full path, `UserProfileHere=0`; no `release\`: the same box.
  40 minutes live, 162 map loads, a minimise every tenth: private memory 245 -> 366 MB / 247 -> 362 (Felghana, original / product), 231 -> 292 / 235 -> 405 (Ys VI); handles, threads flat. Ys VI's
  is one step of 107 MB, not growth: a minimise makes it in the original as well (239 -> 349 in the first, then flat over 30 of them; product 243 -> 354).
  **Found and fixed:** no `d3dx9_43.dll` = the product ended without a word (`need_d3dx`, `rh_product.c`); the DLL beside the game not found when the product lies elsewhere;
  a folder name outside the ANSI code page = `???` without a reason; the profile folder is Saved Games, not AppData (READMEs, `gpath.c`'s literal).
  **The originals' own, kept:** a second start while the game runs ends in a null read (both games, quirk 114; Felghana 0x415419: `yapp_init`'s refusal is not looked at, the pools are not there); Alt+Enter from a window
  size without a full-screen mode, then a menu or a message: a RuntimeError ends either game (quirk 115; the plays `alt-enter*`); a folder name outside the code page: no start, no word; an error's box appears only when the settings tool is not there.
- ☑ **Beside the originals, second part** (2026-12-23). Headless, standalone = pure retail to the last hash: Alt+Enter every 173 frames (60, 233, ..) over whole plays from a listed size, so in dialogues, menus, shops, loads, saves (Felghana `newgame-boot`
  `shop` `save-load` `menus` `ta-ligaty`; Ys VI `newgame-intro` `town-shop` `shop-mouse` `save-delete` `mouse-menus` `time-attack` `dialog-mash`); the close button in the frames around a save (Felghana `save-load` 1046..1056, 1225..1235;
  Ys VI `leg-04a` 59912..60000): the save is written whole within one frame, the file is the old one or the new one, never half. Live: Alt+F4 with the save's key still down (Ys VI: saved, ended, both programs); that save loaded crosswise both ways (Ys VI);
  another window over the game: it waits, goes on afterwards (both games). Memory, headless, sampled every 5 s: `boss-1` `boss-rush` `leg-12a`, Felghana `ta-bosses` `leg-01` `leg-06`: private memory along the same curve as pure retail's (ends 291 / 291, 367 / 364, 281 / 287 MB;
  Felghana 248 / 247; the last seconds' step in `leg-01` is the end-state dump, in both), 2 threads, 28..30 descriptors, Felghana's game heap line (allocations, frees, peak) the same to the number.
- **The user's environment** = Ys VI's table, its twins in `tests/scenarios-ysf/`: `ini-retail` `ini-config` `ini-alt` `ini-atof-a/b` `cmdline-args` `basedir` `profile-here` `profile-sjis` `profile-latin1`
  `profile-sjis-1252` `error-bgmdef` `error-bgmdef-sstp` (SSTP's send, so far unrun) `error-vorbisfile` `error-cmdline` `quit-title-sstp` `quit-title-reverb` `pad-play` `pad-play-ini` `screenshot`: standalone = pure on
  the first run, 20/20. No twin yet: the saves and records of a finished game (no play reaches the ending).
- Quirk, retail's too: a boot error's message box under the mouse → `WM_SETCURSOR` with no device yet → a null read (0x4092f9); logged as an exception, the box stays, OK ends the game.
- ☑ **On real Windows** (2026-12-24, Windows 11 26200, RTX 5060, `tools/standalone/winlive.py`: both exes, the same keys, pictures of the screen side by side): logo movie (Microsoft's MPEG-1 decoder: `xvid.ax` answers
  80040111), title, difficulty, the first scene, fight and dialogues, options, leg-43's save loaded, saved over No.01, second start loading it, minimise / restore in the movie, 1920x1080 full screen → window → full screen,
  close button: the same in both, exit code 0, the ini written the same; sound runs (mixer peak alike). Private memory +30 MB over the original (the host), handles −3. Ys VI's product: start, movie, title.
  **Found and fixed:** no manifest = Windows redirects writes into a protected game folder to VirtualStore; the originals carry `asInvoker`, now ours too (`tools/standalone/product.manifest`).
- ☐ **Open:** a real pad; hours on real Windows; Steam's side (PORT-DEBT platform-glue).
- The CRT's rows run under shadow too (`pb shadow crt`): 149 of 169; not the locks, threads, exits, the control word, `HeapCreate` (the next heap's handle): `crtmap.py` `ONCE`.
- Traps: `job ls` shows few lines: keep the id; the hook glue gives the caller's x87 state back — a port that sets the control word needs it stored in `f->in.fpu` (`rep_msvccrt` does);
  Felghana's `__xi` table is in another order than Ys VI's (pair by bytes, never by position); DSOUND is imported by ordinal: `init` lines read the slots 0x551020 / 0x55101c.
