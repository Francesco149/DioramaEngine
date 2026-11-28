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

## Where it stands (2026-11-28)
- 1,811 retail functions cited, 76.65% of the game's code bytes (`docs/STATUS.md`); 1,363 replace retail in the hybrid,
  24/24 scenarios = pure.
- The corpus still reaches ~60 unported game functions (10 KB; the last coverage pass, legs 1–9) plus the CRT and every
  retail call gate's target. `--standalone` + the survey: step 1.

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
2. ◐ Port down the worklist (the hybrid stays the per-function gate); retire gates as their targets land. 2026-11-29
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
3. ☐ The CRT port (heap first: its block placement is visible in the state hash).
4. ☐ `corpus --check --standalone` green on the boot scenarios, then all.
5. ☐ The product exe + `install-play` for the Windows box; audit + proof tool.
6. ☐ Releases: `tools/ci/daily_build.py` + `.github/workflows/nightly.yml` (in place, disabled until the gate in
   `tools/ci/standalone_ready` passes): a rolling `nightly` pre-release whenever master changed and the last build is
   older than 24 h (owner rule 2026-11-28).

## Data documentation (parallel track)
`docs/formats/` has the archive, save and model formats. Next, from the code already ported (each verified against the
exe): maps (`.YCO` collision, `.SOB` objects, `S_BOXn.XSO` chest scripts — the drivers parse these already), the
script bytecode (`src/gscript_vm.c`), the effect / actor tables, `castinfo.dat`, the movie streams (MPEG-1). A format doc
cites the port function that reads each field.
