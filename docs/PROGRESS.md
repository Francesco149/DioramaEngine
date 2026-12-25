# DioramaEngine — progress log

Reverse-chronological, dated narrative. Append-only; never source current status from it
(that is `FRONT.md` and the derived status files).

## 2026-12-25 — the calls into Windows compared: three wrong constants
- A window capture (PrintWindow) during a movie was black in ours only. Not the exe's name (the original renamed captures fine), windows and modules equal: the class background was BLACK_BRUSH (4), both originals
  pass 5 = NULL_BRUSH. Fixed, tried on Windows 11 beside the originals in both games. The earlier note "black on the screen until the movie ends" was wrong: only the captured picture was.
- No play could see it: the state hash and the D3D stream say nothing about what the game asks Windows for. New: `rhost --api-log` (`rh_api.c`: every distinct call through the import table, the fake DirectSound / DirectInput /
  movie objects and IDirect3D9, with arguments) and `apicmp.py`. All 172 + 128 plays (imports, sound, input), 38 + 22 with movies and IDirect3D9: two more of the kind, both without effect in play:
  the mouse's DIPROPAXISMODE_ABS (retail 1 = REL; the game never reads the deltas) and the movie's CLSCTX_ALL (retail 3 = CLSCTX_INPROC).

## 2026-12-24 — Felghana played to its end; the long fights, real Windows
- Story: legs 39..43 (Chester 2, Dularn, the Dark Shrine, Garland = boss 14 of 15; save No.54, Lv 48), leg-44 (Lv 51), **leg-45: Galbalan beaten and the ending**, leg-46 (New Game on Inferno from the
  cleared files); each hybrid = standalone = pure. Two players had lost the last fight by hand (5 h); `tools/drive/beam.py`, a beam search over savestates, won it in 70 min at a cost of 22 HP.
- `rd`: a run's movie now carries its start scenario's pokes (the event menu's switch): before, a rebuilt session and a filed copy silently played something else.
  `tools/port/blocks.py` keeps what altered calls compared (`xgame/blocks-ysf-compared.txt`): the batches it counted are scratch.
- 736 long fights (`tools/drive/longfight.py`: every boss and monster room of both games, every difficulty): no port error; then bosses held near defeat, a sky room, a whole Boss Rush with Berhardt
  (`tools/drive/bossrush.py`): eight plays filed, hybrid = standalone = pure.
- The product on Windows 11 beside the original (`tools/standalone/winlive.py`; `plans/standalone.md` "On real Windows"): the same. Fixed: no manifest = writes redirected to VirtualStore; both products
  now carry the originals' `asInvoker` (f378991).
- Release check: the record was refused twice. (1) It wanted `complete=1`: seven plays end by retail's own exit (585690d). (2) NOT PROVEN: FOLDERID_SavedGames, 16 bytes, stood in both products since 473027d
  (f3babb1: read from the exe). A rehearsal with `--no-record` shows neither.
- 09:50: the machine (maximus) ran out of memory through other projects' jobs; the session and the player were killed, nothing lost (a run is its movie: `g2` replayed to the same state).

## 2026-12-23 — `tools/rhost/README.md` split
- By task: `README.md` (use), `SCENARIOS.md`, `HOOKS.md`, `INTERNALS.md`; the per-function table → `docs/findings/rhost-hook-evidence.md`. The dated
  results that stood between them, as written then (2026-10-14/15; the standalone failed at once on 2026-11-28, `0x4fc75b`, and passed 24/24
  on 2026-11-29):

**Measured 2026-10-14 (Windows 11, en-US):** boot → Falcom logo movie → title, 600 frames:
one semantic hash across runs and rebuilds (`5d89abd26e867a7a`; `7640eeab…` before the
EncodePointer thunks moved to fixed addresses); `det` PASS with 0 non-pointer differing dwords.

**Measured 2026-10-14, `newgame-intro` (26,754 frames):** `det -n 2 --d3d` PASS — one semantic
hash (`c7fd890b69980627`) and the whole D3D9 call stream identical frame by frame
(`d3d=b59a23a9872a0316`).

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

## 2026-12-23 — two finished plans closed
- **Phase 0** (adopted 2026-10-14): identity, IDA export, archives, rhost, the first shadow / replace proof, CI done 2026-10-14; first
  recorded scenarios 2026-10-15. Its port skeleton (`build/diorama.exe`, P0-5) was overtaken by the retail-exact boot chain
  (`src/gapp.c`) in the product. Dropped with it: the list of expected nondeterminism sources (measured since: `tools/rhost/README.md`).
- **rd** (adopted 2026-11-18): R0–R6 done that day (census, headless devices, Present coroutine, savestates, command server, `./rd`);
  R7's wine host became the farm (hashes = the box, 2026-12-22); R8 `rd accept` never ported, the steps are run by hand; R9:
  Ys VI played to its ending (legs 1–19), then Felghana by the same rules.

## 2026-12-23 — Felghana: the rest of the functions, the standalone's start, legs 29 .. 31

- Bosses: the fifth (4a1648b, f470ebf) and seventh (aa6b63a, c18ffe0) whole; the fourth earlier (33d0a75, 3586d7d).
- Effects: xx1 whole (c1dddb8), the projectile's 40 behaviours, ripples, banner (b512935, b45ae73), the view shake (fde0165). Enemies: states 64, 67 .. 70,
  all 84 shadowed (977b576, b7aa851, 705b581).
- Start-up and library: 166 CRT functions by Ys VI's ports (4de9898), the platform without its DLLs (f04e052), 153 rows of static objects (ac9e854),
  WinMain / app_main (826bbc2), 43 gates → direct binds, SSTP's send (ae5a3d2).
- Proof of the unplayed: `blocks.py`, `consts.py`, `twindiff.py` (aa1e27d); second reading, three errors where no play goes (8dd0901).
- Plays: leg-29 (72b9493), leg-30 (96cffe1), leg-31: Death Faleon beaten, save No.42 (7a5c196). `ysf.sh` helpers (3499957, f360dc1, 8bf6147).
- Docs: what of the exe is not ours (aadc580); the porting manual split (`docs/ysf-port/`).
- F4, F5 done: 2021 / 2103 game functions cited (98.45 % of bytes).
- From FRONT: one cause of Ys VI d3d-only flakes gone since 39d3404 (a buffer offset equal to the run's window handle hashed as "HWND": `boss-rush`,
  `galba-roa-hard-death` on the farm; perhaps the leg-06-quatera one).

## 2026-12-23 — altered calls on Felghana's fresh port: the walk (`docs/findings/unrun-blocks.md`)

- Every constant a field, a bit field or an entry register is compared with is tried first, each under the state that reaches the comparison; 3 times faster
  (the savestates' copies stay read-only). The hole one play in 26 showed (Adol's dash, 0x430339) is now found in leg-12, -15 and -16 within 100 attempts each.
- 774 functions, 1,050 K comparisons: two port bugs (`enemy_stats` in the boss rush, `gini_get_str`). Script functions never run: 16, `ysf-script-funcs.md`.

## 2026-12-23 — altered calls: the port against retail on states no play reaches (`rh_perturb.c`, `perturb.py`)

- At a hook's entry in a running play: savestate, a few fields changed, retail's body, the same change, the port, every dword compared, all put back.
  The play must end as the pure run. Ys VI: open blocks 2,578 → 1,668, 1,043 compared this way. Felghana: `pb perturb MODULE..`.
- Port bugs: unsigned → x87 conversions exact where retail rounds (both games), two values kept in a register, `str_subst_apply` with no room.
- **Mistake 1:** an attempt opened `common.ini` with flags ~0 (FILE_FLAG_DELETE_ON_CLOSE) and deleted the farm's shared Felghana copy: every Felghana run there
  between 23:50 and 00:53 differs from `expected.json` for that reason. Only plain reads pass now; `perturb.py` lists the game directories around each batch.
- **Mistake 2:** 5ec9985 took Felghana's `str_subst_apply` (cap 0 empties the string) for Ys VI's too, whose copy returns first (0x4472a2). Found by the
  next Ys VI batch, put right the same night. No play passes 0.

## 2026-12-22 — Ys VI: basic blocks no run has executed, first part (`docs/findings/unrun-blocks.md`)

- `tools/rhost/blocks.py`: control flow graph of every ported game function, never-run blocks classed by the edge in front of them. 5,033 → 4,676
  never run; open 2,905 → 2,578. Not finished.
- rhost `{"fps"}` trace lines: until now every run had exactly 60 Presents a second, one step of 1.0 each. 50 one-time plays at 144 / 50 / 45 fps: pure = hybrid.
- 12 scenarios (mouse in the menus, shop and title, Catastrophe's grids, other frame rates, full object pools). No divergence; no port change.
- Full Xx pool: retail crashes (0x4b761b, a write to 0x12) and the port faults in the same frame.

## 2026-12-22 — Ys VI: every recording under a normal installation's settings

- `tools/rhost/ys6_win.ini` = the config tool's untouched file (`ini-config`'s profile), windowed 640×480. That alone reached almost nothing: a start
  profile's own ini replaced the template whole (the tracked plays' `_saves` hold 7 lines, and so every chain end). `stage_run_dir` now adds the
  keys such an ini does not name.
- Re-blessed on the farm in the chain's order. 130 kept scenarios, old vs new: frame and mt equal everywhere, outbox / screenshot hashes equal;
  1,705 of 1,730 saves identical, 20 differ in the cloud scroll, 5 (Limewater) in the lantern's strength `0x57999c` — the second
  settings-dependent save field (`docs/formats/save.md`). State / d3d hashes: 127 / 125 new. Seen at frame 1 (`leg-04b`'s, against the sweep's
  `default-leg-04b`): `HighResoText=0` (the config tool's; absent = 1) makes the text atlas 512 × 32 for 2048 × 64, and another ini moves
  the heap (out-pointers in `CreateVertexBuffer` / `CreateIndexBuffer`, part of the stream's hash).
- `default-*` removed (new expectations identical to `boss-rush`, `leg-04b` / `-08` / `-09b` / `-19`). `noshader-leg-08` / `-17b`: the options off,
  chosen by the blocks behind the four tests in 0x437f50 / 0x438230 / 0x43b520 / 0x4e3e80 (options on, 35 legs: the pair reaches 64 of the 65 any
  leg does); their frame, mt and saves = the old `leg-08` / `-17b`.
- `corpus --check` 132/132 PASS; `--standalone` 132/132 PASS (`--no-record`: the release gate wants a recorded pass). Windows box, real device:
  `field-menus`, `leg-02-mythos`, `leg-08`, `boss-rush-lost`, `save-delete` = expected.

## 2026-12-22 — Ys VI coverage gaps, third part: no row open (`docs/findings/unreached.md`)

- 121 → 114 never-run game functions, each with a proof. Three run now (0x427600, 0x4da0c0, 0x48d730), four always did (no IDA function there, so
  no breakpoint: 0x499a80, 0x4ee040, 0x4f8be1, 0x521850). `tools/formats/reach.py --check` re-derives the data side (maps, .XSO, .ASO, .SCT, .SEN, tags).
- **Every play had run with WindVS / WaterVS / CloudVS / PointLightVS off:** the staged ini names Device=0 without those keys, so 0x4d8100 keeps the zeros of
  0x4d2c90; a real installation has them on (0x4d7df0, config tool), with 32-bit and compressed textures. All 66 plays swept once with them on:
  hybrid = pure (state, d3d, rng), 137 new blocks. Filed: `default-boss-rush-lost`, `-leg-04b`, `-leg-08`, `-leg-09b`, `-leg-19`.
- `dialog-mash`: a line clicked away at 7.5 presses a second → an emotion over the last one.
- Script branches on the difficulty: 26 .XSO on 16 reachable maps read var 0x59 (`BIKINI` and `TIMEATTACK` rows had runs). The 12 story maps not run above Normal:
  `nightmare-leg-02-mythos`, `-04b`, `-05b`, `-08`, `-09b`, `-12a`, `-14`, `-17a`, `-17b`, `-18` (the difficulty poked before the map).
- Settings: `ini-device` (the card's own DeviceIdentifier), `ini-device-changed` (another card's, adapter and device type gone), `ini-keys` (all 34
  assignments at another value: keys, pad, mouse). `GameFirstPlay=1`: `long-game-title` already starts with it. The config tool writes neither
  `NoInitializeGameCtrl` nor `Don'tUseMutex` (not in its strings).
- Ericcil's Lightning had been cast since `ericcil-lightning`; `ta-lightning-08`, `-11`, `-13`, `-15` cast it at bosses and their parts (76 new blocks,
  its gauge poked full: it fills by hits, and by itself on that save).
- FRONT's "unverified ports": Majunun `majunun-ta` / `boss-rush` / `leg-18` / `leg-19`; Olha 73 `bikini-hard` / `boss-rush`; sub 24 `leg-17b`; sub 29
  `majunun-ta` / `leg-18`; funcid 278 `bikini-hard` / `-nightmare`; the credits' start / end `leg-17b`; the re-hooks `device-lost-*`; sub 32 and the
  transition draw never run (dead / test map).
- Movies: im01 / im02 / im03a / im03b.dt's derived rows (`rh_movie_ref.h`) equal the real device's (`--d3d-probe`, leg-11 / -12b / -17b, state = expected).

## 2026-12-22 — Ys VI coverage gaps, second part (`docs/findings/unreached.md`)

- New scenarios: nightmare-bridge, enemy-rare-moth (kind 61, "never placed" by the static walk), ini-first-run, device-lost-mirror,
  ini-dictionary, ini-title-rows, settings-high / -low / -low-2 / -names, six ta-monkey-* (Time Attack rows on Hard / Nightmare, random play).
- The text dictionary 0x4486f0 exact under rhost (vector growth past 1,024 pairs, `_mbstok` with its place in the ptd).
- That pointer into retail's stack showed gates at a wrong depth: the section selector 0x4cc2f0 ends in a tail jump, which
  `tools/ida/spdelta.py` counted as popping nothing. 32 depths corrected in rh_gapp / rh_gshop / rh_gmisc.inc, 4 in rh_gtables.inc, the two config tables
  + 7 gates in rh_ginifile.inc;
  `tools/ida/gate_depth.py` compares all 511 gates that name their site. `__NLG_Destination`'s frame (+ 0x10 "measured") had hidden one of them.
- The config tool's settings, high and low, over 14 plays each + 34 Time Attack monkeys: hybrid = pure (farm, once).
- Ini keys so far run with one value only: renderer Device / Adapter / DeviceIdentifier, NoInitializeGameCtrl, and the key assignments of
  menu directions, sword change and most mouse / pad buttons; GameFirstPlay, Don'tUseMutex: never set.

## 2026-12-22 — constant folding closed: gcc's folds vs the 24-bit x87 (`docs/findings/constant-folding.md`)

FRONT's ★ NEXT since the boss-rush split (2a6b362: Ernst's 9-ring). Complete by construction: `tools/ci/x87_fold_check.py` compiles
every port file as built and "strict" (`-frounding-math` + an `LD_PRELOAD` that makes cc1 refuse every fold not exact in 24 bits) and
compares the code per function. `-frounding-math` alone is not enough: it still folds what is exact in 64 bits (`180 * DEG`, one of
2a6b362's three). 11 of 3060 functions differed; one real defect: `hurt_actor` 0046db80's guard arc `150 * 0.5 * DEG > ad`
(`0x1.4f1a6c38p+0` for retail's `0x1.4f1a6cp+0`), the other ten equal for every reachable operand. All kept at run time now (`x87_rt`,
`src/gmath.h`): 0 of 3060. The flag is in the build (code identical with and without it), the check in `build_all.sh`. Farm:
boss-rush, leg-05a, leg-14, ark-core-beam, field-combat, leg-17b `--standalone --compare`: SAME.

## 2026-12-22 — moved from FRONT.md (verbatim): finished stories + the long form of condensed items

Text as it stood in FRONT.md; not current status. Open work: `FRONT.md`.

### Box flakes (RAM cleared 2026-11-30)

- ☐ Two one-off flakes on 2026-11-29 under heavy box load (rd search + corpus batches). Neither recurred, and neither has a
  known cause (RAM suspected, not shown; they ran at the earlier memory settings — since 2026-11-30 the box runs 3200 / 1.2 V,
  memslammer clean, so a recurrence now points at the host): (1) standalone menus-wide, state only (sem c52b712f → 1ad43078; frame, rng and d3d
  equal; 20261129-100944, no dump), 0 in 48 reruns; (2) hybrid leg-06-quatera, d3d only (two isolated frames 47292 and 47731,
  same call counts, state equal; 20261129-121809, parked), PASS on rerun. Since 9e87090 a state flake keeps its own
  evidence (STATE-BLOCKS lines + `state_mismatch.rhs`, `tools/rhost/README.md`). A d3d flake keeps nothing yet: the next
  tool step is per-call hashes for a frame that differs from a reference stream.

### Standalone — the port alone (`docs/plans/standalone.md`)

- ✅ Step 4 (2026-11-29): **`corpus --check --standalone` 26/26 PASS** — retail's data only, no retail instruction runs,
  every end state = pure retail; hybrid 1623 → 26/26 = pure. The leg-12 legs' 37 functions ported (e173ea8: GoBoss5 =
  Lanaluna `src/gboss5.c`, actor state 61, the HP gauge, the resolve pass — quirks #75 / #76). Survey (26): 0 retail
  functions left, 443 gate targets hooked. Each new leg: `standalone-survey` → port → hybrid → standalone.

- ✅ Step 5 (2026-11-29): the product `build/rhost/diorama-standalone.exe` plays live on the box (`rhost.py standalone-play
  [--blur S:HOLD]`: title → new game → the beach; alt-tab → the sound pause 0x4d4a60 ported). Steam / Galaxy DLLs: hidden
  by the product (PORT-DEBT platform-glue). Release wiring done (step 6): `standalone_ready` = PASS + PROVEN + fresh.

- ✅ The proof's data check (2026-11-29, 3f53a96 8123136): the port's retail tables (149, 59.7 KB) are read at their VAs in
  the rhost builds (`src/retail_data.h` RETAIL_STATIC / RETAIL_GLOBAL; the host builds keep the literal, checked by
  `tools/standalone/check_retail_tables.py`); the prover's window exclusions made principled (boring / texty). Product:
  data spans 348 / 70,299 B → 0; `prove_no_retail_code.py` + the 26 audits: PROVEN 166/166. hybrid 29/29 = pure;
  `corpus --check` 29/29; `corpus --check --standalone` 26/26 (`--only` the pre-quit set). Gate record then (a51a04c): 29/29 PASS + PROVEN
  (superseded: see leg-14 below).

- ✅ leg-14 (2026-11-29, 13e4121): Kishcarin's GoActor state 47 `0x46b650` + AI `0x46af10` and state 37 `0x467be0` + AI
  `0x4678b0` ported (template forms `AS_SNAP8` / `AS_CLAMPZ`; quirk #79). Hybrid 1771 → 31/31 = pure; survey (31) 0 retail
  functions. **Gate record: `corpus --check --standalone` 31/31 PASS + PROVEN
  (196/196) at 13e4121 → `standalone_ready` = ready**; `corpus --check` 31/31; host tests 64.

- ✅ PORT-DEBT triage + the class-(a) retirements (2026-11-29): every open row classed in `docs/port-debt.md`
  (`docs/port-debt-triage.tsv`; decisions: the SEH rows, Steam / Galaxy, app.c — `docs/port-debt-notes.md`): 120 → 100 rows,
  a 8 / b 53 / c 39. Ported (+41 rows, 1771 → 1812): GoActor states 46 (Majunun, AI 0x469bb0) / 73 (Olha on Moon Beach), state
  61's AI 0x458ab0 (Ernst?) + the homing shots 0x4a96e0 / 0x4a89f0, GoXx subs 11 / 13 (Ericcil's Lightning) + 0x4afb30 /
  0x4aed90, 24 / 29 / 32 + sub 2's trail draw 0x4a4dd0, the transition draw 0x442af0, the FPS readout 0x437440, the mirror
  re-hooks on a device reset, funcid 278 0x42e600, the credits' start / end 0x40c0c0 / 0x40bda0 (+ record.ta2), the EAX
  listener 0x4eee40.. (ini Reverb), the title's Catastrophe / Cancel picks, the pad's force-feedback effects 0x4edbe0 (any
  gamepad), SSTP's detection 0x4ba200 / 0x406150 and the crash reporter 0x407310; the plain build's vtables / scene calls
  wired to the ports. New scenarios (hybrid = pure on each): `title-modes`, `quit-title-reverb`, `quit-title-sstp`,
  `quit-title-fps1` / `-fps2`, `ericcil-lightning` (sub 11 128 / sub 13 504 updates, 488 bolt draws), `leg-15`.
  Gates (d09b731): `corpus --check` 38/38, hybrid 1812 → 38/38 = pure, **gate record `corpus --check --standalone` 38/38
  PASS + PROVEN (238/238)** → `standalone_ready` = ready; host tests 64; build_all green.

- ✅ The finale (2026-11-29; f1145cf d15cce0): leg-17a / leg-17b reached 64 retail functions (49,430 B) — GoBoss7 = Galba-Roa
  and GoBoss8 = the Ark, whole (Ernst = a plain actor, the ending: already ported). Ported in six row sets
  `rh_gb{7u,7s,8a,8m,8u,8s}` (parallel drafts, each hybrid-pure alone, merged): `src/gboss7.c` (the update 0x4831c0, 18.5 KB, +
  pick / leap / shot / melt, MatrixRotationAxis 0x4200d0), `gboss7s.c` (set-up, lifecycle, draw, command), `gboss8.c` (update
  0x48ce10, beams, floor, deaths), `gboss8a.c` (the parts' AI 0x48b190), `gboss8m.c` (the pose 0x488b30), `gboss8s.c` (set-up,
  lifecycle, draw, command); 42 rows; the mirror 0x481dd0 / 0x482090 renamed GoBoss7's. Quirks #81–#84 (leaf thunks keep EAX;
  the Ark's leak / over-read / turret aim; its hits' attacker; Galba-Roa's camera). Ernst's AI 0x458ab0 now exercised (3,085
  calls, leg-17a). Gates: hybrid 1812 → 1854, 42/42 = pure; survey (leg-17a/b) 64 → 0, 476 gate targets all hooked;
  `corpus --check` 42/42; **gate record `corpus --check --standalone` 42/42 PASS + PROVEN (262/262)** at d15cce0 → `standalone_ready` = ready
  (the first full run: NOT PROVEN, 208 B of GoBoss7's tables transcribed → RETAIL_STATIC, rerun).

- ✅ The user's environment (2026-11-29): the nightly crashed at frame 0 on any existing install (`GammaValue` → atof
  0x4fbc08, unported; the corpus only booted from the template ini). VC9's atof ported (`src/crt_fltin.c`, 0 differences vs
  retail over 2M strings; quirk #85), Steam's -R state 0x406210, rhost's hook stub page (overflowed at 2,041 hooks) fixed;
  8 scenarios (`ini-retail`, `ini-config`, `ini-alt`, `ini-atof-a/-b`, `long-game-title`, `ta-records`, `cmdline-args`) +
  `leg-18`; the coverage table: docs/plans/standalone.md step 7. Not covered then: a gamepad, fullscreen / another GPU, a
  non-ASCII profile path, a game over (all but fullscreen / another GPU closed 2026-11-30, below). **Gate record: `corpus --check --standalone` 51/51 PASS + PROVEN** (leg-18 included); `corpus
  --check` 51/51; hybrid 1860 → 51/51 = pure; host tests 66; build_all green. Live (product, own dir, not --fresh): the
  retail-written ini and the config_dx9-style ini each boot → title → New Game → the opening / the beach, audit OK.

- ✅ The audit's gaps (2026-11-30; docs/plans/standalone.md step 7 table): **a virtual game pad** in rhost (`{"gamepad"}` /
  `{"pad"}` trace lines, rh_dinput.c: enumeration through retail's callback, axes / POV / buttons by level, ranges,
  acquire state, counted rumble effects; no pad line = byte-identical runs) → `pad-play` (stick + hat + buttons: title,
  Load, menus, talk, a fight in map 23 with 3 rumble starts) and `pad-play-ini` (DeadZone / RunWalkThreshold / PadAnalog /
  ForceFeedback / GamePadID / DoubleClickFrame changed; two pads, no FF → input_pad's re-acquire); **a user name / ANSI
  code page** (`{"user": {"name", "acp"}}`: GetACP / CP_ACP conversions / GetUserNameA / the overlay's A→W in that code
  page; quirk #87) → `profile-sjis` (932, 山田ソフト表), `profile-latin1`, `profile-sjis-1252` (the name lost to '?': no
  profile, fullscreen defaults, `{"headless"}`); `basedir` (common.ini BaseDir); `ta-records-cata` /
  `long-game-title-cata` (Catastrophe's record files at boot, `{"profile_copy"}`); **game overs** `game-over-retry` /
  `game-over-title` (rd; town-shop and boss-1 already died: 1 + 12 Retries, 1 Return to Title — the audit was wrong);
  **the CRT's special values** ported from the asm (atan2 / fmod class tables, _strnicmp; `tools/crtdiff/
  run_crt_special_diff.sh`: 0 differences vs retail; quirk #86; crt-fpieee-raise (class c) left). **Gate record:
  `corpus --check --standalone` 61/61 PASS + PROVEN (376/376) at c1536e2** (the first full run: NOT PROVEN — the new
  tables' bytes, 114 B → RETAIL_STATIC / retail VAs); `corpus --check` 61/61; hybrid 1860 → 61/61 = pure; host tests 67.

- ✅ The unreached boss paths + the profile in the game dir (2026-11-30): a start save's fields patched (`{"save_patch"}`,
  `rd new --save-patch ys6_NN.nacci:difficulty=N`, tools/formats/nacci.py: the difficulty is picked only at New Game) →
  `lanaluna-nightmare` (the summons' actor branch: 8 actors, sites 79 / 80), `galba-roa-hard` (the landing shot, act 22 sub 1
  on Hard: site 112 ×2); `ark-core-beam` (Normal: Adol on the beam's line at core level 4, sites 371 / 372 ×2); `ta-game-over`
  (Retry restarts the fight, Return to Title → the list); `newgame-nightmare` (boot → Nightmare → the first kills: nothing
  unported); `profile-here` / `profile-here-sjis` (UserProfileHere=1: rhost `--profile-here` stages the profile at
  `user\<name>\`). The Daylight Stone's revive was already in `leg-15` (f47784). Port fix: inv_sqrt 0x4e2e10's errno (EDOM on a
  negative / NaN input, as __CIsqrt's _87except; galba-roa-hard). Gates: see the gate record.

- ✅ The error paths (2026-11-30): app_main's catch (RuntimeError / std::bad_alloc, 0x40aa50) ported — `src/rterror.h`
  RT_TRY: a real SEH frame in retail's own slot of 0x40aa50's frame, rt_throw = retail's `_CxxThrowException` 0x4f69fe
  (RuntimeError's throw info 0x54dbc0), RtlUnwind for retail's frames, port unwind actions (app_init's two inis, the music
  table's File), the host's nesting put back, `__NLG_Destination` as retail's catch leaves it; SSTP's send 0x4ba4f0 / 0x4ba240
  (quirk #88). rhost: `{"missing"}`, a virtual SSTP host `{"sstp_host"}`, the outbox (MessageBoxA / refused CreateProcessA /
  the SSTP request → expected.json `"outbox"`). Scenarios `error-bgmdef`, `error-bgmdef-sstp`, `error-vorbisfile`,
  `error-cmdline`: hybrid = pure, standalone PASS. PORT-DEBT rterror-report / sstp-send retired; scr-obj-calls 0x46fb10
  re-classed b (its bosses are all ported since the finale: the plain build's defaults only) — class (a) is empty. Not
  reached: a throw mid-game (the other throw sites read archive data: only corrupt data), a std::bad_alloc, the config
  tool's open window (0x407310's atom path), a rethrow through retail's STL catch (...) blocks (rterror.c rt_cxx_kind).

- ✅ The last unreached boss paths (2026-11-30, rd): `lanaluna-hard` (Hard, under ½ HP: the summons' `max_hp > 2 hp` side,
  kind 71 ×7 at f27234), `galba-roa-hard-death` (GoBoss7 killed on Hard: phase 1's Hard stats, the death / melt), and
  `ark-core-beam-l2` (the core beam at level 2 hits Adol on the lower ring ×2). Hybrid = pure, standalone PASS (3/3).
  docs/game/bosses.md; "Normal and up" comments corrected (`difficulty > 0` = Hard and up).

- ☐ Unverified ports (review only): Majunun / Olha 73, subs 24 / 29 / 32, the transition draw, the re-hooks, funcid 278, the
  credits' start / end.

- ✅ Quitting + Print Screen (2026-11-29): scenarios `quit-title` (title → Exit), `quit-menu` (camp menu → Quit Game),
  `screenshot` (Print Screen ×2 in the field) — rhost now lets retail's own WM_CLOSE through (the run ends in ExitProcess:
  `status=exit`, the shutdown's ini in the profile) and posts WM_KEYUP VK_SNAPSHOT for the trace's DIK_SYSRQ (config.exe -s
  emulated; `screenshots` in expected.json). Ported (146 rows): the shutdown 0x40a820 + ini write-back + teardown
  (`src/gquit.c`), the platform teardown 0x4cfa60 + sound destructors (`src/gquitdev.c`), the 59 atexit teardowns
  (`src/gteardown.c`), the CRT's float formatting + exit flush (`src/crt_fltcvt.c`, crt_stdio / crt_lowio), the screenshot
  0x430410 (`src/gshot.c`). hybrid 1769 → 29/29 = pure; standalone on the 3 PASS. Live product: title → Exit = clean exit
  (ini written), Print Screen at the title and on the beach → config.exe wrote img00 / img01 (real pictures), window close
  = clean exit.

- ☐ Live-only: D3D device loss under fullscreen alt-tab is untested. One live run (80 s / 86 s snaps) wrote no screenshot,
  unreproduced (the next two runs did); the port's own `app.c` shell still skips the shutdown (PORT-DEBT shutdown).

### Coverage gaps: post-game / side content / host events (2026-12-07/08)

- Ledger (41de579): coverage counts game functions only — **88.77%** of game bytes (2159 fns). Unported + reachable = Steam /
  Galaxy glue (owner policy) + inlined forwarders / STL helpers.

- Never-run ported game fns (`rhost.py coverage` ∩ ledger): **177 (30.8 KB) → 135 (18.2 KB)**. 15 new scenarios (PROGRESS
  2026-12-08); rhost trace lines `device_lost` / `blur` / `mouse`; nacci.py `level` / `exp` / `sword1..3`. **3 port bugs** found by
  `boss-rush` / `boss-rush-lost` and fixed (2a6b362). Gate record: hybrid 90/90 = pure; **standalone 90/90 PASS + PROVEN** (13af2b3).

- Left, unreachable in retail: actor states 5 / 50 / 53 / 54 / 56–58 (placed nowhere / only in dev "Enemy Test" maps 207–225), the
  transition tint 0x442af0 (funcid 225: `S_9000` "NPC Test" only), `S_HIDDEN0`, ~25 funcids no script uses (`xso.py`).

- ☐ Left, reachable: funcid 278 0x42e600 (BIKINI's ini write: a **Hard / Nightmare** Boss Rush — `boss-rush` is Normal); Hard /
  Nightmare spawns in ~14 more maps; numpad NumLock 0x407690 (rhost drops WM_KEYDOWN); Catastrophe buy / sell confirms; 16-bit
  textures 0x401ab0; the render-state restore 0x4e29a0.

- ☐ Systemic: gcc folds constant FP ops in full precision where retail runs them under cw 007f (the 2π/9 bug). Audit candidates:
  divisions / products of a `fild`ed count that inlining or a branch can make constant (or build with `-frounding-math`).

### rd — agents drive retail (`docs/plans/rd-agent-play.md`)

- ✅ Host pinned (2026-11-18, `docs/findings/headless-devices.md` §1): CPUID answers, `GetProcAddress` thunks, the TLS index
  masked, `wuvorbis.dll` mapped on rhost's platform (`rh_dll.c`) — pure retail had drifted from the October corpus on the
  same box (BIOS update, reboots). Corpus re-blessed.

- ✅ Census + reference probe (`--dev-census`, `--d3d-probe`): D3D9 surface, refcount model, pitches, movie streams.

- ✅ `--headless` (`rh_dev.c`, `rh_dev_movie.c`): fake D3D9 under the proxies + fake movie stream; wine boots deterministic.

- ✅ Present coroutine, savestates (`rh_snap.c`), command server (`rh_serve.c`). **Windows gates (2026-11-18):** headless =
  real device on 9/9 (state, frame, RNG, saves, the whole D3D stream — movie uploads hashed as a marker); `snap-check` 9/9;
  hybrid 9/9 (856 port fns). Content-addressed staging (`bin\<sha12>\`).

- ✅ `./rd` (`tools/drive/`: drive.py, DRIVER.md, README, vars.json, tasks/): Windows sessions in session 0 (~3 s up,
  ~730–1,300 search ticks/s), wine for exploration; `rd new --ini` for crafted starts.

- ✅ First probe `time-attack` (agent driver, task `tools/drive/tasks/time-attack.md`; crafted start: boss-1's end + ini
  `game.GameClearFlag=1` — the title offers Time Attack only after a clear, `0x42e760`): title → pickers → list → Demi-Galba
  → kill → list. det -n 3 PASS, blessed, headless = real. **Hybrid FAILS on state_sem** (frame, D3D equal).

- ✅ Time-attack hybrid split (2026-11-18): not a port bug — quirk #65, `0x498940` copies a mostly uninitialized stack record
  into the entrance record `0x5796a0` (garbage = whatever ran at that depth): uninit-fix site, corpus re-blessed (state_sem
  only), **hybrid 10/10 PASS**.

- ✅ The time attack's menu + stage advance ported (`src/gwndzzz.c`, 2026-11-18): GoWndZzz's update `0x4a0ad0` (draft
  reviewed against the asm) + `0x49eeb0`, `0x4a0a20` + its end `0x4a0980` — entry hooks; gated: the demo window's map
  `0x498440`, the time attack's begin `0x4989e0`, the records `0x49eef0` / `0x49efa0`, `0x440b30`, `0x43dcb0`, the records'
  file `0x441b40` / `0x441e10`; Steam's paths fatal under rhost (never reached). time-attack hybrid: 319 menu updates, 1
  advance (single boss → the end, one records file) → = pure. Unrun: the leaderboards (Steam), the boss rush's advance.

- ✅ The time attack's draws and title bits ported (2026-11-19, `src/rtitle.c`, `src/gwndzzz.c`): the overlay `0x49f300`
  (records table + Steam leaderboard paths; quirk #67) with the records' time format `0x49ee00`, GoWndZzz's cursor bar
  `0x49f0b0`, its constructor / opening / deleting destructor `0x49ead0` / `0x49ebb0` / `0x49f040`, the records' updates
  `0x49eef0` / `0x49efa0`, the title's mode picker `0x499bb0` — entry hooks. time-attack hybrid: 514 overlays, 317 cursor bars,
  1 stage record, 2 pickers → = pure. Still retail: the records' file `0x441b40` / `0x441e10` (Steam Cloud + the File class),
  `0x4989e0` / `0x498440` (behind gates), `0x4984b0`. Unrun: the leaderboards (Steam), the boss rush's record `0x49efa0`.

- ✅ Campaign legs 2–3 (2026-11-19, agent drivers): `leg-02-mythos` (31,770 f: boss-1 → Livart → Mythos Path → Geis won →
  Coastal Road, slot 8), `leg-03-rimorge` (18,151 f: Rimorge, Leav Livart → Lv2 + the "Insufficient emel." path, Croix /
  Rose buys and a sale, Raba's Map of Canaan, Baslam, Maelstrom, slot 9). det ×3, blessed, hybrid = pure. Coverage: leg 2
  adds 1 function beyond the human corpus — new code starts past Rimorge.

- ✅ What legs 3–4a newly run, ported (2026-11-19, `src/gaim.c` + others): the vector turn `0x41f8a0` and the throw's aim
  `0x41fdc0` (the enemy routines' gates now call them), the atan2 wrapper `0x434ba0`, GoActor state 27 `0x4656f0` (a new
  template form AS_DIE1) with its AI `0x465160`, GoParticle's sweep `0x48fe50` with col_c's sweep `0x437220` / `0x48ed80`,
  the lantern's draw `0x437f50` (`0x435920` inline), the channel setters `0x424670` / `0x4246e0` / `0x424740` / `0x424800`, the
  shop's channel resets `0x40d600` / `0x416c70`. Quirk #69. Still retail: the upgrade window's
  animation `0x40c7f0` (texture streaming) `0x40caa0` `0x40caf0` `0x40cff0` `0x40d780` `0x40dcd0` `0x40e250` (behind retail
  0x49d0a0 / 0x49ca70; `0x40caa0` frees through the unported resource cache `0x4dc450`).

- ✅ GoXx sub 17 ported (2026-11-19, `src/gxx17.c`): the projectile `0x4b2150` (20 KB, 22 behaviours: falling / bouncing,
  corkscrews, weaves, the lob home, the floor-hugger, the bombs that hatch actors, the heal pickups, the grab) with the
  water line's ripples `0x4b1ea0`, the scorch decal `0x4aa610`, sub 30's set-up `0x4a2650`, the y rotation `0x420050`; entry
  hook, every callee ported (contexts only, `tools/rhost/rh_gxx17.inc`). leg-04a hybrid: 6,814 updates (b 5 6,089, b 6 725),
  24 landing bursts, 1,408 trail effects → = pure. leg-04b (2026-11-20, Zonplas): b 0 1,040, b 6 336, b 8 2,520, b 9 31,200,
  b 10 10,350 → = pure after two x87 fixes (the bounce dot's grouping `(n.x v.x + n.y v.y) + n.z v.z`, b 4's sine stored a
  float) and quirk #71 (a NaN world's lights from stack garbage: uninit-fix `0x4da029`, corpus re-blessed). Unrun: b 1–4, 7,
  11–22 (the bombs, the heals, b 21's grab). Quirk #70.

- ✅ leg-05a (2026-11-20, agent driver, 47,647 frames from leg-04b's slot 13): Brillante Lv2 → Lv4 at Leav, Olha's Seed of
  Defense, Wing warps, the Ruins of Lost Time (Wooden Bracelet, Herb, Heavy Belt, Galba Hand), Explosion cast (motion 268),
  Croix's shop, slot 16 at the Ruins Depths monument, Lv19. rd check PASS, verify MATCH; det -n 3 --d3d PASS; blessed;
  hybrid = pure (sub 17 b 1 21,621 / b 6 7,091 / b 17 9,060 updates newly run).

- ✅ The pause menu's logic ported (2026-11-24, `src/gmenu.c` + `gmgrid.c` / `gmpanel.c` / `gmlist.c` / `gmitem.c`; subagent
  drafts reviewed): GoWndMain2's step `0x49bd50` and every panel update it runs (the slot grids, tab bar, save list, status
  panel + sliders + pickers, info bar, the action dispatcher `0x40b1f0`, load / save / delete panels, the Wing's flags panel, the
  counted grids), with the channel step `0x424ee0` (quirk #72) / flash / hit test (`src/rsprite.c`). 25 retail call gates (save
  files, cursor warp, volumes, texture cache) at ESPs from the new `tools/ida/spdelta.py`; `rh_gmenu.inc`. corpus --check PASS;
  hybrid 941 fns → 15/15 = pure. Never run: Catastrophe's grids, the delete panel's file call, cursor warps, the Wing map.

- ✅ The shop window's logic ported (2026-11-24, `src/gshop.c` / `gshopp.c` / `gshopu.c`; subagent drafts reviewed): the toggle
  `0x446490`, GoWndShop2's constructor / open / step `0x49c8d0` / `0x49ca70` / `0x49d0a0`, the item shop's panels, the cSprite
  loaders, the sword-upgrade window and its result animation (38 fns, 23 gates, `rh_gshop.inc`). corpus --check PASS; hybrid
  979 fns → 15/15 = pure. Never run: Catastrophe's held grid. Hybrid split found by `--except` bisection on the D3D stream (a
  pool live array read one dereference short).

- ✅ The first two bosses' logic ported (2026-11-24, `src/gboss1.c` / `src/gboss2.c`; subagent drafts reviewed): GoBoss1's update
  `0x4700a0` + AI, GoBoss2's update `0x473600` / target pick / set-up, the shared stats-by-kind `0x446af0`, award `0x46c9e0`,
  mirror pass `0x4ba010`. hybrid 997 fns → 15/15 = pure (GoBoss1 42k updates, GoBoss2 9k). GoBoss3 (Ud-Meiyu) too
  (`src/gboss3.c`, leg-05b = pure). 2026-11-28: GoBoss1's constructor / set-up `0x472170` / destructors and GoBoss2's
  constructor / destructors too (hybrid = pure: 14 GoBoss1 built, set up, deleted). Next bosses when their legs are filed.

- ✅ The save files ported (2026-11-24, `src/gsave.c`, format `docs/formats/save.md`): save / load / summary / delete, the new
  game's reset, CRC-32, the seed draw. Quirk #73 (the load's entrance record from stack garbage: uninit-fix; the stub page's
  own area — a new stub on the shared cursor had moved every pure hash). hybrid 1006 fns → 15/15 = pure (written files equal).

- ✅ The title / demo windows ported (2026-11-24, `src/gwnddemo.c`): GoWndDemo's constructor / states / start / end, the title's
  start `0x499520`, GoMesh's set-up `0x48f1c0`; 31 gates (`rh_gwnddemo.inc`). hybrid 1016 fns → 15/15 = pure. Two splits on the
  way: the port's scratch block (system.c) and file_exists (unpack.c) are not retail's under rhost — routed to retail's.

- ✅ The app init's game tables ported (2026-11-24, `src/gtables.c`): `0x445db0` + the effect table, text substitutions, bitmap
  fonts, region managers' set-ups, image / model name tables. hybrid 1027 fns → 15/15 = pure (a stale strtok pointer retail's
  CRT keeps into an `_alloca` buffer: reproduced exactly).

- ✅ The resource cache + texture loader and the model (.ymo) loader + DDS decoder ported (2026-11-24, `src/gcache.c` /
  `src/gmodel.c`; `docs/findings/resource-cache.md`, `docs/formats/ymo.md`). hybrid 1036 fns → 16/16 = pure.

- ✅ leg-05b (2026-11-24, agent driver, 64,018 frames from leg-05a's slot 16): grind on the 68 Fall 3 Mark loop to Lv22, Brillante
  and Livart Lv5 at Leav, ⚔ Ud-Meiyu beaten (down-thrusts only; flag 212 `udmeiyu_done`), Zemeth's statue scene, the
  Ericcil Sword, saved No.17 (Ruins - Depths, Lv23). rd check PASS 6/6, verify MATCH; det -n 3 --d3d PASS; blessed; hybrid
  1027 fns = pure. Not done: the Accessory Slot (Bloody Nail owned, unworn), Capla Water, poison, Ericcil's magic, Geis
  (only a voice in 193). rd gaps reported: `ck drop` doesn't free server slots, `walk` has no waypoint list, no screen text,
  `ram define` needs `--shared`, the Wing list isn't a dialog.

- ✅ GoWndMain2's ctor / open, GoScript's ctor / set-up, the boss script queue, the map change's start, GoXx sub 31 / dtor
  (`src/gmisc.c`) and the boot data loaders (`src/gdata.c`) (2026-11-28, the 2026-11-24 WIP: one missing context edge
  `GC_MSRESET ← GC_WGOPEN`). hybrid 1067 fns → 16/16 = pure.

- ✅ leg-06-quatera filed (2026-11-28): det -n 3 --d3d PASS, blessed, hybrid = pure.

- ✅ leg-07a / leg-07b (2026-11-28, agent driver, 57,909 + 53,341 frames from leg-06's save): map 27's maze to Gaposdhala (a
  plain actor, kind 70 — not GoBoss4; flag 257), Windseeker Heights, Olha's Seed of Power (used), Brillante Lv7 at Leav,
  Lv27, saved No.20 (end save `eae64ebb79b5`). rd check / verify PASS. Filed: det -n 3 --d3d PASS ×2, blessed, hybrid 19/19 = pure. Driver's tool
  gaps: `rd search -j 2` replays from boot per extra session (slow on long movies: fork from a savestate), `--time-limit`
  isn't a wall-clock cap, no walk map (`rd map R floor` from the .YCO floor mesh wanted), `--avoid` without `--hold` ends
  on a map change's arrival (hits after), `rd tap --until` re-triggers short talks, no status-ailment name.

- ✅ leg-08 (2026-11-28, agent driver, 66,371 frames from leg-07's save): Limewater Cave (Wild Fowl Meat, Herbs, the Galba
  Armor (167, East Lake) + Shield — equipped; self-poison cured once by a Limurian Shroom), ⚔ Piana-Pius (a plain actor,
  kind 39, 723 HP; flag 260 `piana_done`), the Bell of Silence, Lv29, saved No.21 (end save `5bf2cf29293f`). rd check PASS,
  verify MATCH (sem; the live `full` hash differed from the replay's — rd-side, not a corpus input). det -n 3 --d3d PASS,
  blessed, hybrid = pure. Coverage: 156 game fns (33 KB) still retail in it — zlib inflate (archive), the INI class, the
  device post-init / reset 0x40ad10 / 0x40ae30 (drafting), Object_425A10 (drafting), Galaxy stats 0x4bfc80…

- ✅ leg-09a / leg-09b (2026-11-28, agent driver, 50,363 + 50,402 frames from leg-08's save): Limewater's Midpoint, the Bell
  vs the shelled bats, the Gold Tabula, Lv29 → 35, the 2nd Accessory Slot, ⚔ Noodollon (plain actor, kind 52), Cave Lake,
  saved No.24 (end save `551c4eff2841`). det ×2 PASS, blessed. Driver's tool gaps: `snap` anchor failure after ~24
  checkpoints (needs `rd stop` + replay), no map-layout / objects command (scratch .YCO / .SOB parsers again), `play --watch`
  has no `--changes`, `rd walk` ignores enemies. Ericcil's Lightning still never cast (gauge 50 / 3000).

- ✅ leg-10 (47,483 f): Brillante Lv8, ⚔ Orjugan = **GoBoss4** (pool 5; its port's first run: = pure after two context
  fixes), the pirate ship, the Firewater, Rimorge; saved No.25. leg-11 (60,470 f): Terra's Seed, the Gold Locket, the
  Black Tabula (Ericcil's lightning dash, motion 274), the Zemeth Sanctum + im01.dt, the Lucky Silver Coin; saved No.26
  (end save `56eae79c215f`). Both det / blessed / hybrid = pure. Showcase page (clips + notes):
  https://claude.ai/artifact/B2F5T2fEG7m6FqUptBAoLH (media in `$DIORAMA_EPHE/showcase/`, not in git).

- ◐ **★ NEXT:** leg 12 (§12.10's Terra → §13 the Romun Fleet: Lanaluna #9), task `tools/drive/tasks/leg-12-romun-fleet.md`,
  driving since 2026-11-29. The drivers' tool asks landed first (e906885): `rd map` = the walk map from the room's
  `__S.YCO` + its .SOB objects' collision, exits / chests / actors overlaid; `rd search --settle N`. Still open: Ericcil's C
  magic never cast (its gauge fills only from its hits); a server-side settle (tools/drive README request 5).

- ☐ The headless movie rows for im02 / im03a / im03b.dt are DERIVED (pictures + 1): confirm each by a real-device
  `--d3d-probe` when a leg reaches it (im01 held for leg-11).

- ✅ Boot-time leftovers ported (2026-11-28, subagent drafts + integrations): the movie player Object_425A10 (`gmovie.c`,
  27 fns), retail's zlib 1.1.4 + the unpacker 0x4c1df0 (`zinflate.c`, 22), the CPU detection 0x4ed790 (`gcpu.c`, quirk #74),
  the audio manager's init 0x4d5b90 + wuvorbis' load (`gaudmgr.c`); spdelta.py's register-save / cdecl rules fixed.
  hybrid 1325 fns → 20/20 = pure. The CIniFile class on retail's std layouts (`ginifile`, 84 fns) → 0x407c70 / 0x406960 hooked: hybrid 1341 → 22/22.
  Next integrations (drafts in `$DIORAMA_EPHE/drafts/`): GoActor state 41 (Noodollon; a new form AS_LIGHT; its AI =
  the summoner 68's body), GoXx sub 21 (the sword ribbon 0x4abff0 + 0x4040d0 + its draw 0x4a7860), the File class 0x4c18xx.

- ⚠ rhost flake (2026-11-28): "sound pool reservation failed" on a first launch after a rebuild — apphelp.dll mapped at
  0x61980000 inside the pool; a rerun passes. Fix: reserve the pool earlier or move it.

- ✅ The device post-init / reset and the engine config + start-up ported (2026-11-28, `src/gdevice.c`, `src/gengine.c`;
  subagent drafts reviewed): 0x40ad10 / 0x40ae30 with the renderer's buffers / targets 0x4da4b0 / 0x4daa60, the cache's
  default-pool textures, the mirrors' lost targets, the mode switch 0x4cfb10 + Reset 0x4d8560, the screen scales 0x4d9210,
  the viewport matrix 0x4c5140; the subsystem start-up 0x4cff00 (flags 0xE018B1: AudioMgr 0x4d5b90 runs), the collision
  tables 0x4cd460 (gcast's static scaffolds retired), DirectSound 0x4d6570 / 0x4d5d00, 0x4d0470 / 0x4d0a30 / 0x4c3680.
  hybrid 1266 fns → 20/20 = pure. Not hooked: the engine config 0x406960 (its ~60 ini reads at a depth each; as 0x407c70).
  Never run: the reset path. rhost had to move (links at 0x100000: its .rdata had grown into retail's image base).

- ☐ **Standalone (`app.c`)**: boots in 0x40a320's order through engine_config / the clear / game_config / the IME, then
  faults in game_tables_init 0x445db0. Root cause, not a bug there: **every module defaults its retail globals to its own
  private static** (0x579628 alone has copies in gacttick / gplitem / gtables / gboss4 / gscript_vm), so the own build has
  no shared state. Proposal (owner's call before a refactor touching every module): link the port away from 0x400000,
  reserve retail's .data / .bss range at its VAs at start-up, fill it from the user's exe at run time (their file, read
  like data.na), and bind every ref through the same address tables rhost uses (moved from tools/rhost into src/).

- ✅ Real-device D3D stream flake (2026-11-19): the real driver's X8R8G8B8 mode count doubled (140 → 280) on some runs
  (monitor state; leg-02 det r0), so retail's enumeration `0x4f0500` moved frame 0 of the stream. The real-device proxy now
  answers GetAdapterModeCount / EnumAdapterModes / GetAdapterDisplayMode from the reference table (`rh_dev_ref.h`), as
  headless does (not under `--d3d-probe`). det leg-02 -n 3 --d3d PASS on a fresh binary; corpus --check 11/11.

- ☐ wine sessions on maximus: the glyphs (`GetGlyphOutlineA`, the game's own font) and D3DX's CPU dispatch differ from Windows
  — a recorded-glyph layer + native `d3dx9_43` before wine replays can equal Windows'.

### Phase 0 — foundation (in progress)

- ✅ repo, devshell, hooks, docs; reference binary pinned (`docs/reference/vendor-exe.md`).

- ✅ headless IDA export, dx9 + dx8 (`tools/ida/ida.py`), RTTI classes, ys6-decomp names
  as leads (`--kb`).

- ✅ P0-4 archive VFS: `docs/formats/archive.md` (verified vs the exe + every shipped entry),
  `src/{nnk,unpack,inflate,mbcs}.c`, host suite incl. a real-data sweep.

- ✅ P0-6 rhost (`tools/rhost/`, README): boot → logo → title deterministic (7 runs, one
  semantic hash at f600); `det boot` PASS.

- ✅ P0-8 first hybrid proof: `nnk_hash`/`nnk_decrypt`/`nnk_find` shadow 0 divergences over boot;
  `replace:` keeps the end state identical.

- ✅ P0-5 port skeleton: `src/app.c` boots like retail to a windowed D3D9 device and runs the
  paced pump (`rhost.py port`); the pacer (`src/pacer.c`) and the ini reader (`src/ini.c`) are
  verified in-game (0 divergences); the game itself is PORT-DEBT (`docs/port-debt.md`).

- ✅ `newgame-intro` deterministic (2026-10-14): `det newgame-intro -n 2 --d3d` PASS — one state
  hash and the whole D3D9 call stream identical over 26,754 frames (D3D COM proxies at fixed
  addresses, D3D/movie garbage off retail's stack); corpus blessed (`expected.json` incl. `d3d`).

- ✅ Gates for Phase 1 (2026-10-14): `--d3d` call-stream capture (rendering ground truth); hooks
  are stack-neutral; movies play without a clock (replays independent of wall-clock speed, quirk
  #11); `rhost.py hybrid` = every scenario with all replaceable port functions standing in for
  retail must reproduce `expected.json` (state hash AND D3D stream).

- ✅ Corpus = `newgame-intro` + `field-combat` (2026-10-15; fresh start → prologue → Quatera Woods
  combat, title options menus, saved slot 1) + its resolution variants `field-combat-720p` /
  `-5x4` (same input, other ini) + `field-menus` (from field-combat's save: the field pause menu,
  every tab with empty item slots, shift-walk, saved slot 2; +9 functions, all menu channels) + `town-shop`
  (from field-menus: dialogue, enemies, a game over; saved slot 3) + `town-shop-2` (from town-shop: grinding
  to 100 gold, a chest, healing items, the shop — leather armor bought and equipped; saved slots 4–5, the
  next chain's start; +86 functions between the two: the shop window `0x49c8d0`.., its panels
  `0x4201c0`..`0x424460`, the system font `0x42c9d0`) + `menus-wide` (from town-shop-2 at 1280×720: every pause
  menu tab, items sold, NPC talk; saved slot 6; +1 function `0x41f5e0`, but runs the price box, the system
  font's x fit, the stat preview's `0x42eca0`) + `boss-1` (from menus-wide: to the first boss and its defeat after
several game overs, poison cured; saved slot 7; 134,239 frames; +75 functions = 28,938 bytes: the boss `GoBoss1`, the
sky box, the effect draws `0x4b7b10` / `0x4bb280`, the HUD's gauge `0x444c10` + bar `0x444d60` — ported, now = pure). Saves chain between scenarios: `"savefile": "@scenario:NAME"` /
  `record --from NAME`; variants: `"inputs"` + `"ini"` (`tools/rhost/README.md` § Variants, Profiles).

- ☐ Phase 1 — the title screen, then the field. Port what runs between boot and the idle title,
  in retail order, each piece verified in rhost before the next. Done: CRandom, the draw-list
  allocators + sorts, the dynamic VB/IB wrappers (`src/d3dbuf.c`), the D3D state shadow setters,
  the render-mode select `0x4e1880` + defaults `0x4e1220` (`src/rstate.c`, device block
  `src/rdevice.h`; combiner 6 first runs in field-combat — 389 calls = pure; 3, 4, 5, 7 never run),
  the vertex-shader loader / release (`src/rshader.c`; release unexercised: no reset in the corpus),
  the per-draw VS constants + material shader choice (`src/rxform.c`; only the `_lN` + additive paths
  run in the corpus, always 0 lights), **the draw-list flush `0x4dd9b0`** (`src/rflush.c`; retail callees through rhost's
  retail call gates; radial blur unexercised), the mesh material `0x4e3e80` (`src/rmesh.c`; flat and
  skinned paths unexercised by the corpus), the model trees `0x4e4e70` / `0x4e4ee0` and their
  renderers + the frustum test (`src/rmesh.c`; skinned / culled paths unexercised), the 2D screen
  channel `0x425500` + the screen scale `0x4d9460` + the 4:3 fit `0x4d71e0` (`src/rsprite.c`; x
  fit verified at 720p; y-anchored channels — quirk #16 — and the fit's `cover` never run), the text
  quads `0x4e0720` + the pixel snap `0x4d93c0` + the VB put `0x42c970` (`src/rtext.c`; only `scaled` text
  objects run — unscaled path and y fit never; quirk #17), **the text layout `0x4dfcd0`** with its glyph
  cache `0x4ecc90` (+ lookup / slot / compact, MSVC qsort `0x4fbff0` in `src/crt.c`), blitter `0x4df2f0`,
  fonts, the markup parser (`src/strutil.c`) and the clip (`src/image.c`) — quirks #18, #19; the corpus
  uses the tags y / color / scale / count / nocount only), the measure pass `0x4df680`, the bitmap fonts
  `0x42dae0` / `0x42e200` / `0x42e360` (`src/rfont.c`: `#>` `#<` `#$` codes, two triangles a glyph), the system
  font `0x42c860` / `0x42c9d0` (`src/rfont.c`; quirk #21; anchored fits never run), the item description bar
  `0x417200` with the colour multiply `0x416da0` (quirk #22) and the text substitutions `0x447270` / `0x446f50`
  (table never loaded; the bar's price texts never set — a recording that sells an item runs them), the counted
  grids `0x4142b0` / `0x418f60` / `0x41a7d0` (the last never runs) + the channel placer `0x424630`, the flags
  panel `0x410980` + its group test `0x4107e0` (the panel's body never runs), the save list `0x41d700`, the status
  panel `0x41c330` with its previews `0x41cea0` / `0x41d080` and the stat calculation `0x42eca0` / `0x42e870`
  (`src/pstats.c`, the player block 0x5799d0), and the pause menu's draw itself `0x49c450` (a render task:
  rhost entry hook) — the whole pause menu; the HUD overlay `0x4450b0` (`src/rhud.c`) with the quad builder
  `0x4e5480` and the channel reset / setters (the active-item icon and time-attack timers never run); **the shop
  window** `0x49d520` (`src/rshop.c`, entry hook) with its panels, the item price `0x445960` and the channel text
  setter `0x4248c0` (the quantity box's inner panel is dead in retail — quirk #68; the sword-upgrade layout verified by
  leg-03-rimorge: 408 frames = pure); **the HUD's render task**
  `0x437d30` with its quad builders `0x4444e0` / `0x444c10` / `0x444d60` (`src/rhud.c`; the ring, the second object's
  gauge and the third object's bar never run) and the credits roll's draw `0x40bd20` (`src/rcredits.c`; body never runs);
  the event-script picture `0x4a5f50` (`src/rpicture.c`; widescreen pillar-box panels — the 16:10 ones never run); the
  title screen's task `0x498a20` with the ranking `0x4a0590`, `fmt_time` `0x4459a0`, `approach` `0x4c6460` (`src/rtitle.c`,
  `src/gmath.c`; its second overlay — the time attack's records / leaderboards — `0x49f300` ported 2026-11-19 with the
  time-attack scenario, below).
  With these every caller of the screen channel the corpus runs is ported.
  All 24 draw callbacks the corpus runs are ported (`rhost.py hybrid`'s `hook-note rs_flush callbacks` line): the actor draw
  `0x429a00` → `0x428790` with the pose chain `0x4e3b80` / `0x4e3250` / `0x4e31c0` (`src/ranim.c`), the boss's models
  `0x46f900` + glow `0x4d8fc0` and part `0x46fa20`, the effects' spin quad `0x4b7b10`, ribbon `0x4bb280`, particle
  `0x4a47c0`, GoPopup's band `0x4905b0`, the standing sprite + shadow `0x4a4a00` / `0x4a4c20`, the sky box `0x498010`, the
  flash `0x4429d0`, the banner `0x4b7780`, the sword trail `0x48de70` / `0x4ba860`, the title preview `0x499010` with the
  2:1 fit `0x4d7570`, the dialog window `0x49a9f0` + cue `0x49dde0`, the ripples `0x43bd80`, GoXx's trail `0x4a5410` and
  lens flare `0x4a5960` with the vector helpers `0x403940` / `0x4039a0`, **GoWndText's draw `0x49e040`** with the
  sprite-animation layer (`src/ani.c`, `docs/formats/aia.md`: the table `0x401cd0`, its lookups `0x4010e0` / `0x401120`; the
  texture object `0x4018f0` / `0x401ef0` and the RLE decoders `0x401960` / `0x401ab0` + clears `0x4c24c0` / `0x4c4750`;
  the load `0x401540` is ported and shadow-verified but stays retail under rhost behind a call gate — its file layer, the
  zlib statics and the CRT heap, is retail's) (`src/ractor.c`, `src/rfx.c`, `src/rlocus.c`, `src/rdialog.c`,
  `src/rparticles.c`, `src/rgoxx.c`, `src/rwndtext.c`, `src/rani.c`).
  The device init is ported (`src/rdevice.c`, `src/d3denum.c`): `0x4d8800` with the enumeration `0x4f0500` (+ `0x4efb50`,
  `0x4efad0`, `0x4efa80`, `0x4efa50`, `0x4f0ed0`), the config validation `0x4d8100` (quirk #4) and reset `0x4d7df0` /
  `0x4d2c90` / `0x4d6ed0`, `0x4d8710`, `0x4d78d0`, the gamma ramp `0x4d7c40` (its pow: PORT-DEBT gamma-pow), and the port's
  own boot goes through it (`app.c` reads the `[renderer]` block of `0x406960`; `ini_get_guid` `0x4c9060`).
  The frame-pre hook `0x4461d0` is ported (`src/gframe.c`; the scene resets `0x4d9110` / `0x4d91e0` / `0x4dab30` in
  `src/rscene.c`).
  The object pools are ported (`src/gobj.c`): the mempool's alloc / free (25 copies each), the actor kill `0x448ed0`, the
  dead-object sweep `0x436500` and the reset `0x436900` (quirk #27); the 23 GoBase classes' virtual deletes stay retail behind
  gates. The map change `0x4405c0` is ported (`src/gload.c`): a continue's checkpoint restore, the visit's resets, the
  archive tables' sweep, the checkpoint `0x4457f0` + its cipher `0x4e5070`, the FPU set-up `0x406760` (quirk #5), the fog
  zone's parameters / slot / put `0x43b2d0` / `0x43b210` / `0x43b340`, the archive free `0x4010c0`; behind gates (PORT-DEBT
  gload-calls): the sounds' fade `0x4d54f0` and the texture sweep `0x4dc250`. The regions'
  resets are ported (`src/gregion.c`: the managers `0x4397e0` / `0x4391e0` / `0x439160`, `0x43b290`, `0x43aaa0` and the
  classes' virtual resets RegionCamera `0x439940`, RegionFog `0x43b8e0`, RegionEntry `0x43b110`, through gates). The camera
  transforms `0x4c5dd0` are ported (`src/rview.c`: D3DX, the CRT's x87 atan2 `0x4fb33a`, the frustum planes `0x4c5290`, the
  inverse square root `0x4e2e10`), with the camera update `0x439580` and the look-at setter `0x4c6150` (every caller of
  the transforms is the port's), and the camera regions' update `0x43a240` (`src/gregion.c`: the pick `0x439e90` with
  the bosses' overrides, the terms `0x439d80` / `0x439ac0` / `0x4394c0`, the subject's point `0x448f30`; the boxes, the
  ease `src/gmath.c`; the DirectSound listener `0x4d67c0` behind a gate: PORT-DEBT listener), and the whole environment
  frame `0x435a30`: the entries' update `0x43aeb0` (exits `0x43acd0` — a scripted exit's GoScript behind gates, PORT-DEBT
  exit-script —, kill zones) and the fog blend `0x43b520` with its colour `0x43b430`. The per-step update `0x4390c0` is
  ported (`src/gframe.c`; the port's frame calls it) with the transition's fade `0x443080` / `0x43ded0` (`src/gfade.c`;
  its draw records keep retail's callback addresses under rhost; the map change's start `0x43dcb0` — Steam's rich presence
  — behind a gate: PORT-DEBT map-change-start), and the game's update `0x438230` (`src/gupdate.c`: the pause / follow flags,
  BeginScene, the time attack's clock, the screen effects, the shake, the wind's wave, the HUD overlay's fade, the
  catastrophe lantern, the scene lights from the save block, every pool's objects' virtual update through 24 per-site gates;
  its eight unported callees behind gates: PORT-DEBT update-calls), and the frame `0x40ae90` itself (`src/gframe.c`
  `pump_frame`: the port's own frame is it; the input poll, the pause menu's opening, the credits roll's update, the lag
  notice and the device reset behind gates: PORT-DEBT frame-calls); with the frame's render setup `0x4dd770` / `0x4d7bc0`,
  the ripples' ageing `0x43c1e0`, the meshes' homing `0x4362f0` / `0x48efd0` and the light constants `0x4daf50`
  (`src/rscene.c`: the point lights 0x5e6218 [4] packed into VS c8..), the HUD objects' update `0x4442c0` / `0x444190`
  (`src/rhud.c`; the ring's turn unrun: no sword switch in the corpus), and the map load `0x43fac0` (`src/gload.c`: the
  title / demo windows, the map's script and its chain, the HUD's setter `0x444270`, the flash's reset `0x442980` / `0x442810` /
  `0x4426d0`, the clip range `0x4c5100`, the item cap `0x445990`, the directory `0x43d020`; 14 callees behind gates:
  PORT-DEBT mapload-calls; unrun: GoXx's set-up on s_020c, the player's placement, `0x4d5d90`), and the stats update
  `0x42ecf0` (`src/pstats.c`: the swords' attack, the level-ups with their popup, the base stats, the equipment, the
  player's copy; PORT-DEBT psupdate-calls), and the script start `0x43e070` (`src/gscript.c`: the player's aliases, the
  running check, the .xso path through the VFS; GoScript's constructor / set-up / interpreter `0x491660` behind gates:
  PORT-DEBT script-calls), the main menu's toggle `0x446380`, the music's start `0x43df10` / `0x43d1d0`, the sword
  gauge `0x44ea80`, and the input poll `0x4d3fe0` (`src/rinput.c`: the devices `0x4d09d0`.., the cursor, the
  direction, the buttons' edges, the repeat; the stick's angle `0x4d3f00`; quirk #28), the player's status auras
  `0x44f1b0`, the cursor `0x4352c0` (`src/rcursor.c`, + `0x434d00` `0x434e50` `0x4c63e0`, its draw `0x435040`;
  quirk #29; its fades / aim / draw unrun: rhost's mouse never moves). **★ NEXT:** the objects' virtual updates (the game update's 24
  gates; a ported class update sits behind an entry hook — GoSkyBox's `0x4981a0`, GoEffect's `0x4284b0`, GoPopup's
  `0x490800`, GoWndMain2's `0x49c730` / GoWndShop2's `0x49d620`, GoMesh's `0x48f8d0`, GoParticle's `0x48ff70` (its step `0x42a760`, 8 KB, gated), the dispatchers GoScript's `0x494700` /
  GoWndDemo's `0x49a050` / GoActor's `0x448f20` / GoXx's `0x4ae610`, GoEmotion's `0x48d800`, GoWndText's `0x49e700`, GoWndDialog's
  `0x49b390` done. GoActor's per-frame chain (2026-10-17): the template states (63 of 74) and states 1 / 0, the motion
  step, push-apart, draw step, upkeep, the attack hit test + start, the damage chain (`src/gdamage.c`), the AI helpers
  and walk chain, the AI pre-step / hit reaction / death (`src/gaistep.c`), the motion select + idle, the AniScript
  (`src/gmotion.c`), the collision rays + sweep (`src/gcast.c`), all 55 per-enemy AI routines (`src/genemy_a.c` …
  `genemy_f.c`); the sound effects (`src/gsound.c`) and the effect spawner (`src/geffect.c`), with their ported callers
  calling the ports; GoXx subs 0 1 3 4 5 8 14 15 16 18 19 20 22 23 26 (`src/gxx.c`); the template's callees all direct
  (the view cone `src/rview.c`, the player's death / life `src/gactpl.c`, the footstep, the enemy AI by VA `src/genemy.c`;
  0x44d0e0 too); GoXx creation (`src/gxxnew.c`, no retail gate left) with the ported callers calling it, the ground shadows
  (`src/gshadow.c`), the player controller (`src/gplstate.c`), statuses / items / the game over and popups' / dialogs'
  creation (`src/gplitem.c`, `src/gpopup.c`, `src/gwnddialognew.c`), actor creation and placement (`src/gactnew.c`),
  GoParticle's step (`src/gparticle.c`), the AniScript's object handlers and GoMesh's skeletal animation (`src/gmotobj.c`,
  `src/ranimstep.c`), MSVC's SSE2 math (`src/crtm.c`, `rhost.py crtcheck`). Next (drafts in progress): the script
  interpreter `0x491660` (its body, and its ~140 callees in two halves), GoLocusSword's update `0x48dfd0` with GoXx sub 11's
  set-up `0x4b0680`.

- ☐ The port's own build (`rhost.py port` is its only check: rhost rebinds every pointer). Wired 2026-10-17: every
  `*_calls` default whose callee is ported, the GoActor-state / GoXx-sub dispatchers, the virtual update. It still runs
  no game. The pools are built since 2026-11-28 (`pools_build` `0x4347d0`, = pure under rhost); the rest of the app init
  `0x40a320` is PORT-DEBT app-init (the command line, 0x406840, Steam / Galaxy); the static channel objects' constructors
  (`src/gminit.c`, 30, = pure) are ported but the port's own boot does not run them yet. The GoBase classes' destructors /
  deleting destructors are the port's too (`src/gdtor.c`, 2026-11-28, = pure). So are the motion controller's set-up / reset, the mirror target, the
  ribbons' init, the collision-tree frees / load, the text object's set-up (`src/gres.c`) and the title's picks, the dialog's
  pick / message, the .sl2 loads, the cache purge, a particle's hit start (`src/gmisc2.c`, the sky box's set-up
  `0x497bd0` included). hybrid 1168 fns → 17/17 = pure. The sound layer too (`src/gaudio.c`: banks, channels, commands, fades, the music start, the
  Ogg stream class; still retail: the thread body `0x4d59b0`). `spdelta.py` now handles COM / import calls. The boot path's
  pieces too (`src/gboot.c`: command line, IME, DirectInput's devices, the renderer's layers, the glyph cache, …; not hooked:
  the game config `0x407c70`); next for the standalone: call them from `app.c` in retail's order (the draft's report lists it). Unported callees its defaults
  still stub (the gap): the interpreter `0x491660` and GoScript's `0x490b30` / `0x490bf0` / `0x490bc0` / `0x491020`;
  GoWndDemo's states `0x499cb0` / `0x499a80`; GoActor states 2 20 37 41 46 47 61 73; GoXx subs 2 7 9–13 17 21 24 25
  27–32; the map load's demo / title windows `0x498350` / `0x498da0` / `0x499520`, the sound fades `0x4d54f0` /
  `0x4d4e30` / `0x4d50a0`, the texture sweep `0x4dc250`; the windows' steps `0x49bd50` / `0x49d0a0`, the dialog pick
  `0x49a750`, the text object `0x4df590`; the frame's `0x40ae30` / `0x4d3bf0` / `0x40bfc0`, the pause `0x49ba10` /
  `0x49bb60`, the fade `0x43dcb0`; the map lookup `0x440b30`; `0x4ba010` (the
  mirror), `0x4de640` (a banner's texture), `0x4eee90` (the sound environment), `0x4f17f0` (the resolve pass).
  Unrun in the corpus (drafts in `$DIORAMA_EPHE/drafts/`, not in the tree): GoXx sub 30 `0x4a7a90`. Skip for now: `0x4c03c0` (Steam / Galaxy stats: whited out under rhost,
  never runs).

- ☐ rhost: a scripted joystick in `rh_dinput.c` (none today: the input poll's pad path — sticks, dead zone, hat,
  `stick_angle` — never runs; adding a device changes pure retail: re-bless the corpus).
  Then the text objects' setup / release `0x4df590` /
  `0x4df270` and the glyph cache's `0x4ec970` (init code: port with their callers). Not exercised by the corpus (port when a scenario runs
  them): the resolve pass `0x4f17f0` (`0x5e634c` never set), the credits roll's update `0x40bfc0` (+ `0x40bda0`,
  `0x4dcfc0`), the title's second overlay `0x49f300` (gated). Gate = `rhost.py hybrid`.
  Then the update `0x4390c0`, the rest of the frame `0x40ae90` (`0x40bfc0`), the title scene; the pools' build `0x4347d0`
  with the app init.
  Work list: `rhost.py coverage` (2026-10-15, corpus: 1,477 of 4,175 non-library functions =
  526,610 of 938,608 game bytes; field-combat alone adds 109 = 50,785, field-menus 9, town-shop +
  town-shop-2 86 = 34,515, boss-1 75 = 28,938; `coverage_union.tsv` in the run dir).

- ☐ rhost: log the x87 CW at hooks (quirk #5: which precision each function really runs under); a port-side
  determinism mode so port and rhost runs align by frame number (siblings' Phase 0 item).

- ✅ P0-9 CI: `.github/workflows/ci.yml` = `tools/ci/build_all.sh` in the `.#ci` shell (port, rhost,
  asset gate, host suite, derived-status freshness).

## 2026-12-08 — coverage gaps: post-game, side content, host events; three boss-rush bugs
- Ledger: 309 cited CRT / FLIRT functions had been counted as game bytes (95.83% → **88.77%**); a kind column.
- Coverage-driven: never-run ported game functions 177 / 30.8 KB → 135 / 18.2 KB. Scenarios (rd drivers): `ta-catastrophe`
  (recordc.ta), `majunun-ta`, `nightmare-extras` (difficulty-only Simi at Undersea Exit, funcid 270), `catastrophe-field`
  (Catastrophe grids, heals on pickup), `save-delete` (0x43c2c0), `leg-19` (Majunun in the story from a crafted Lv60 start:
  owner decision; nothing follows the kill), `boss-rush` (17 stages, the record 0x49efa0, then the arena's warp point → Moon
  Beach: BIKINI.XSO, Olha state 73 — funcid 277 needs TA stage 0 and ≥ 20 hits); rhost's new trace lines → `device-lost` ×5,
  `focus-lost`, `mouse-menus`, `boss-rush-lost`. A variant now takes its base's save_patch / profile_copy / ini.
- Bugs (hybrid / standalone split, `--except` bisection + state dumps): Ernst's state-61 clamp on z, not y (gactor.c); his
  ring's 2π/n · 180° folded by gcc in full precision where retail runs fild + fdivr / fmul under cw 007f (genemy_h.c); GoBoss4's
  device-lost hook through a stale gate (rh_gboss.inc).
- Evidence: every new scenario det -n 3 --d3d PASS; hybrid 90/90 = pure; corpus --check --standalone 90/90 PASS + PROVEN.

## 2026-11-30 — the Windows box's RAM cleared; the deferred checks; headless caps keyed by vertex processing
- Owner: cutestation's DDR4 at 3200 / 1.2 V, ~5 h memslammer (320k % coverage), 0 errors (the 2026-11-25 failure: a
  byte-wide error after 178 s).
- `rd search -j 4` (the 2026-11-20 `c0000005 at eip 75eb78b9` in a system DLL at f45367): 6 runs from leg-05a @44531 ×5
  (seeds 1–5) and @45200, 4 sessions each, ~3.1 M ticks, up to ~1000 frames deep (past f45367): 0 crashes ⇒ the
  "`-j 2` at most" rule dropped (leg-05b / leg-06 task files). The original search's goal is lost (job logs pruned).
- D3D stream flake (mode count 140 → 280, 2026-11-18/19): `boot --extra=--d3d-probe` ×4, the real driver's X8R8G8B8
  count 140 each, the four probe logs byte-identical. Masked by the pinned mode list in any case.
- Sweep: `corpus --check` 75/75; hybrid (1862 port functions) 75/75 = pure; `det -n 3 --d3d` leg-05a / leg-06-quatera /
  title-modes PASS (d3d streams identical); snap-check 70/75 → two tool fixes, then 71/71 + 4 skipped:
  the error-* scenarios end at frame 0 / 1 (nothing to snapshot: now skipped); `ini-alt` headless ≠ real device (the
  software-VP caps: `docs/findings/headless-devices.md` §3; `gen_dev_ref.py --base`, +2 rows).
- The wired link to the box (`win`, 10.0.10.157) was down this session; `RHOST_WIN=win-wifi` throughout.

## 2026-11-29 — the product carries no retail data: retail tables read at their VAs
- `src/retail_data.h`: `RETAIL_STATIC` / `RETAIL_GLOBAL(va, T, name, dims) = { … }` (+ `_PART`, `_PTRS`, `_DECL`). Under
  DIORAMA_RHOST the name is an absolute symbol at the VA (statics `__rva_<va>`, `build.sh` writes `rva.s`), the
  transcription a dead static gcc drops; host builds keep the literal + a `.rtab` registry → `check_retail_tables.py`
  (build_all). 149 tables (crtm 37 KB, zinflate, declarations, boss / HUD / dialog tables, GUIDs, Shift-JIS messages,
  modules' .data defaults). Re-shaped, not retail objects: `gm_atexit_off`, gregion's `K`, the title panels' quad.
  Host: retail-identical GUIDs read at their VAs; rh_d3dpx's INITGUID scoped (libuuid's dxva-uuid.o is every SDK GUID).
- Prover: `boring()` = ≤ 3 bytes, ≤ 2 steps, a 16- / 32-bit progression slice, one ≤ 64-bit scalar among zeros; `texty()`
  + dense ASCII without the 4-letter rule (format strings); Shift-JIS = data; retail .text matched by our code = code.
  On the new product the old rules flag 43 spans / 966 B (text 27, code 5, scalars 8, progressions 3).
- Evidence: data spans 348 / 70,299 B → 0, PROVEN 166/166 (26 audits); hybrid 29/29 = pure; corpus --check 29/29;
  corpus --check --standalone 26/26 (pre-quit set); host 64; build_all green; live: --fresh → title, audit OK.

## 2026-11-28 — overnight: legs 6–7 filed; pools, bosses 1/2/4, destructors, resources, sound, boot path
- Tooling: `tools/job.py` (detached commands under a 240 s call budget — a subagent's prompt cache lives ~5 min; `rd` runs
  every command through it, `rd wait JOB`); `spdelta.py` handles COM / import calls (callee-clean) and data function pointers
  (cdecl); the owner's dash-jump tip in `docs/game/mechanics.md` §1b / DRIVER.md.
- The owner's manual Steam / `C:\de-rhost` runs changed nothing (retail regenerates `im04.fot` every boot); corpus --check
  PASS before anything else.
- Port (subagent drafts reviewed against the asm; wiring by hand): gmisc / gdata (the parked WIP: one missing context edge),
  the object pools' build `0x4347d0` (+ the port's own boot builds them), GoBoss1's ctor / set-up / dtors and GoBoss2's ctor /
  dtors, the 30 static channel constructors (`src/gminit.c`), the 13 GoBase classes' destructors (`src/gdtor.c`), the gated
  resource helpers (`src/gres.c`: motion controllers, the mirror target, ribbons, the collision octree, the text object), the
  title's picks / dialog pick / .sl2 loads / cache purge / sky box (`src/gmisc2.c`), the sound layer (`src/gaudio.c`: banks,
  channels, commands, fades, the music start, the Ogg stream class — finding: no retail gates from code on the sound fiber),
  the boot path's pieces (`src/gboot.c`), GoBoss4 (never run yet), GoActor state 20 (form AS_TURN0) and its AI.
- Campaign: leg-06-quatera filed / blessed; leg-07a / leg-07b by an agent driver (Gaposdhala, Windseeker Heights, Lv27).
- Evidence: corpus --check PASS 19/19; hybrid 1239 fns → 19/19 = pure (from 1027 at the session's start).

## 2026-10-17 — GoXx subs 2 7 9 10 12 25 27 28
- `src/gxx2.c` (a worktree subagent's draft, `rh_gxx3.inc`): eight GoXx sub updates and sub 25's draw callback, wired into the
  port's own dispatcher table; entry rows under rhost. None runs in the corpus (hybrid shows no regression only); three of
  their set-ups (0x4a89f0, 0x4a18b0, 0x4a2460 / 0x4a2600) and sub 2's ribbon draw (PORT-DEBT xx2-ribbon) remain. The
  dispatcher debt's list had paired three VAs with the wrong sub numbers: corrected from the jump table. Quirk #64.
- Evidence: corpus --check PASS (fx_owner_set's shadow unreached); hybrid PASS (855 port fns, 9/9; no regression — none of the eight subs runs in the corpus).

## 2026-10-17 — the script interpreter's callees, half A
- `src/gscr_act.c`, `gscr_obj.c`, `gscr_sys.c`, `gscr_wnd.c`, `src/rterror.c` (a worktree subagent's draft, merged with
  master and deduplicated against half B by the same subagent: one GoScript struct): the interpreter's other ~70 callees and
  their helpers (95 hook rows); the music fade, the busy lock, the effect spawner's sub-9 call and the `rterror-report`
  stubs (now `rt_format`) call the ports. Quirk #63.
- Evidence: corpus --check PASS (47 new scrub sites, 1 retired) with 54 shadows, 0 divergences (str_escapes 907 calls, rd_aspect_w 554, gcam_spawn 472, rd_aspect0 472, sa_near_cyl 343, dialog_entry / wnd_choice 208, wnd_drop 181, sa_look_obj 125, scr_lock 116, …; 21 unreached); hybrid PASS (845 port fns, 9/9; the retail interpreter's calls reach the 95 rows).

## 2026-10-17 — the script interpreter's callees, half B
- `src/gscr_flow.c` … `gscr_win.c` (a worktree subagent's draft, `rh_gscrb.inc`): 67 of the interpreter's callees and 22
  helpers — GoScript's methods, camera / lights / sound fade, actor / mesh handlers, the map's object / effect / exit loaders,
  the warp, GoXx set-ups, pictures, windows; 89 hook rows the retail interpreter's calls reach (the interpreter's own port
  lands after both halves). gacttick's map lookup and the map load's sub-22 set-up call the ports (PORT-DEBT act-tick-calls
  retired). 0x42e600 (an ini write) stays gated. Quirk #62.
- Evidence: corpus --check PASS (26 new scrub sites, 2 retired) with 20 shadows: model_node 274,288 calls, scr_var 38,908, actor_by_sid 24,655, box_order 17,582, scr_actor_in_box 15,493, xso_ptr 14,163, scr_name_free 10,600, scr_actor_walking 6,601, path_dir / path_slashes 1,420, flash_at_target 1,323, map_find 742, deg_wrap_rad 655, boss_idle 458, pic_find 117, 0 divergences; hybrid PASS (750 port fns, 9/9; the retail interpreter's calls reach the 89 rows).

## 2026-10-17 — GoLocusSword's update; GoXx sub 11's set-up
- `src/glocus.c` (a worktree subagent's draft): GoLocusSword's update `FUN_0048dfd0` (the sword trail and its hit volume)
  with its leaves, GoXx sub 11's set-up `FUN_004b0680` with its ground ray and target ranking (PORT-DEBT locus-update /
  motobj-subs retired; sub 13's set-up 0x4afb30 gated: aim-bolts; sub 11's step 0x4b1350 unported). Quirk #61.
- Evidence: corpus --check PASS (2 new scrub sites, 1 retired) with shadows: locus_key 29,467 calls, rand_chord 384, 0 divergences (aim_ground unreached); hybrid PASS (661 port fns, 9/9; boss-1: 20,182 sword-trail updates with 16,986 hit tests).

## 2026-10-17 — the port's own build: stub defaults wired to the ports
- A worktree subagent's sweep of every `*_calls` initializer against the callee its header names: the damage chain's six
  effect pointers (`fx_spawn`), the map load's sound environment (`snd_env_set`), the GoActor-state and GoXx-sub
  dispatchers (tables of the ported states / subs; the template states checked against retail's 74-entry table) and the
  game update's virtual update now call the ports in the port's own build; the remaining stubs (callees unported) are
  FRONT's port-build list. rhost rebinds every pointer: unchanged.
- Evidence: hybrid PASS (654 port fns, 9/9: rhost unaffected); `rhost.py port --frames 900` boots and pumps as before
  (the pools are still never built).

## 2026-10-17 — the AniScript's object handlers; skeletal animation; the listener
- `src/gmotobj.c`, `src/ranimstep.c` (a worktree subagent's draft): the AniScript's object / locus / effect / projectile
  handlers with GoLocusSword's constructor and set-up (PORT-DEBT motion-calls retired; GoXx sub 11's set-up 0x4b0680 and
  GoLocusSword's update 0x48dfd0 remain), GoMesh's skeletal animation step / pose and their leaves, the mesh's direct draw
  (PORT-DEBT mesh-calls retired), the sound listener (PORT-DEBT listener retired). Quirk #60.
- Evidence: corpus --check PASS (1 new scrub site, 8 retired) with shadows: anim_step 484,792 calls, anim_ctl_pose 355,994, snd_listener 292,125, anim_points 78,236, anim_points_out 39,118, locus_new / locus_setup 2,172, anim_set 877, anim_snap_blend 6, 0 divergences (anim_copy unreached); hybrid PASS (654 port fns, 9/9).

## 2026-10-17 — statuses, items, the game over; actor creation
- `src/gplitem.c`, `src/gpopup.c`, `src/gwnddialognew.c` (a worktree subagent's draft): the player's statuses, cure,
  revival, an item's use, the game over with its banner, GoWndDialog's and GoPopup's creation; the player controller, the
  damage chain, the deaths, GoXx subs 1 / 18 and the stats update call them (PORT-DEBT actpl-calls / aistep-calls /
  psupdate-calls / xx-calls retired). Quirk #58.
- `src/gactnew.c` (a worktree subagent's draft): GoActor's creation and placement — constructor, init, channel / animation
  set-up, spawns, the player's and the map's placement, preloads, patrol points, destructor — and, for the port's own build,
  the .aso / scene loaders; the enemy spawns and the map load's placement call it (PORT-DEBT enemy-e-calls retired). The
  port's own build still has no pools to place into (PORT-DEBT app-init). Quirk #59.
- Evidence: corpus --check PASS (6 new scrub sites, 31 retired); hybrid PASS (639 port fns, 9/9; boss-1 hooked: 77 map placements, 100 actor inits, 85 constructions, 534 actor deletes, 12 game-over retries, 18 banners, 14 dialogs); the first run stopped at the start-up check: the draft's 1.3f (.rdata 0x52f81c) one ulp high, fixed.

## 2026-10-17 — GoXx's projectiles and floor decals; GoParticle's step
- `src/gxxnew.c` (a worktree subagent's draft): the projectile set-up `FUN_004b1a10` with sub 16's set-up and the aim
  matrix, the floor decal's triangle clip `FUN_004a2dd0` (its query now gshadow's `mesh_decal`), sub 12's set-up
  `FUN_004ae810` — GoXx creation has no retail gate left (PORT-DEBT xxnew-calls / xxnew-tris retired).
- `src/gparticle.c` (a worktree subagent's draft): GoParticle's step `FUN_0042a760` and its curve / colour leaves, called by
  the ported update (its gate was the corpus' busiest: 1.8M calls in boss-1). Quirk #57.
- Evidence: corpus --check PASS with the leaves' shadows: ptcurve_at 52,436,927 calls, curve_scale 14,042,896, rgba_alpha_mul 82,617, 0 divergences; hybrid PASS (604 port fns, 9/9; boss-1: 1,804,280 particle steps as port with 46k child effects and 43.6k decals; 3,361 floor-decal queries through mesh_decal).

## 2026-10-17 — the shadows, the player controller; the callers call GoXx creation
- `src/gshadow.c` (a worktree subagent's draft, `rh_gshadow.inc`): the ground shadows `FUN_00426b50` — the decal
  `FUN_00431990` with its mesh query, octree walk, box test and the leaves' triangle clip `FUN_00430bc0`, the blob
  `FUN_004307e0`; the actor draw step and GoXx sub 26 call it (PORT-DEBT actor-shadow retired). Quirk #55.
- `src/gplstate.c` (a worktree subagent's draft, `rh_gplstate.inc`): the player controller `FUN_00450ad0` — movement, jumps,
  dashes, the attack chain `FUN_004501a0`, statuses `FUN_004506b0`, talking `FUN_0044dea0`, the sword pick, the skin —
  called by gactpl's live steps; an item's use, statuses, the revival, the sound environment's set and the .aso load stay
  gated (PORT-DEBT plstate-calls). Quirk #56.
- The ported callers' 43 gates into GoXx creation call the ports (a subagent's mechanical edit): blood, drips, footprints,
  pickups, puffs, bursts, dust, projectiles, the blow, the constructor now run as port from the ported code.
- Evidence: corpus --check PASS (6 new scrub sites, 43 retired); hybrid PASS (595 port fns, 9/9; boss-1: 733,802 shadows from the draw step, 369,651 decal leaf clips; the player controller 126,133 steps, 1,366 attacks, 1,770 talk checks; the makers' decals 1,720 blood / 342 drip / 1,301 footprint from the ported callers).

## 2026-10-17 — the C runtime's math; state 1's death
- `src/crtm.c` (a worktree subagent's transcription with its self-test `tools/rhost/rh_crt.c`, `rhost.py crtcheck`): MSVC
  2008's SSE2 `__CIacos` / `__CIasin` / `__CIatan` / `__CIpow` / `__CIlog`, bit-exact with errno (quirk #54). The damage
  rolls and enemy stats (PORT-DEBT ci-pow), the view cone (ci-acos) and the gamma ramp (gamma-pow) call it; 13 gates and
  their scrub sites retired; rhost binds retail's `_errno` so the error paths write what retail's do. The x87 fallback
  (`__powhlp`) is unreachable in-game: PORT-DEBT crtm-x87.
- `FUN_0044d0e0` (gactpl.c `actor_die1`): state 1's death — the template's last gate.
- Evidence: crtcheck PASS: 238,639,608 inputs (the drafting run, CWs 0x007F / 0x027F / 0x037F) and 60,889,608 on this build, 0 mismatches, errno included; view_sees / view_cone shadows (the cone's acos / atan the port's) 663,971 calls, 0 divergences; hybrid PASS (577 port fns, 9/9).

## 2026-10-17 — GoXx creation
- `src/gxxnew.c` (a worktree subagent's draft with its gates as `tools/rhost/rh_gxxnew.inc`): GoXx's constructor
  `FUN_004a12e0`, the subs' set-ups, the random helpers, and the makers — dust, sparkles, bounce bursts, the splash, blood,
  drips, footprints, item drops, puffs, sub 10's blow, projectiles (23 functions); the projectile's set-up 0x4b1a10 and the
  decal's mesh query 0x48ece0 stay gated (PORT-DEBT xxnew-calls; the query's triangle callback 0x4a2dd0: xxnew-tris). The
  ported callers' gates still run retail's makers (a gate calls the retail body; the call-site hooks don't see it): the
  makers only those callers reach (blood, drips, footprints, pickups, puffs, projectiles, the blow) wait for that switch.
  Quirk #53.
- Evidence: corpus --check PASS (2 new scrub sites); hybrid PASS (576 port fns, 9/9; boss-1 hooked from retail callers: 25,450 constructions, 18,811 drift / 3,363 decal / 756 puff / 86 trail set-ups, 811 splashes, 49 item drops).

## 2026-10-17 — the template's callees run their ports
- The actor template's callees (`gactor.c` g_gactor_calls) now call the ports directly, in the port's own build too (it ran
  no actor AI before: every pointer was a stub): the death `ai_die`, the sprite step, the AI pre-step / move / idle, the 55
  enemy routines by their retail VA (`src/genemy.c`; rhost dispatches through each routine's hook row), and new ports — the
  view cone `FUN_00456380` / `FUN_00456210` (`src/rview.c`, quirk #52; __CIacos / __CIatan gated: PORT-DEBT ci-acos), the
  player's death `FUN_0044ecf0`, life `FUN_00452550` and state 1's `FUN_00452680` (`src/gactpl.c`; the player state
  0x450ad0 and the game over 0x437790 gated), the footstep `FUN_0044b710` (`src/gacttick.c`, also the AniScript's and the
  upkeep's). The motion step's triangle test `FUN_004e8140` (`src/gcast.c` `ray_tri`). Only state 1's death 0x44d0e0 stays
  a gate. rhost: `as_port` pushes each port's context at the entry a retail call gives it; `gate_ci1` for one-argument
  intrinsics.
- 17 pointers whose callee had since been ported (fx_attach, the ripples, hp_add, hp_hud, gold / Emel, fx_end_owned) now
  call it (a worktree subagent's mechanical edit, reviewed here); 17 scrub sites retired.
- Evidence: corpus --check PASS (5 new scrub sites, 19 retired); shadows 0 divergences (ray_tri 1,829,053 calls, view_sees / view_cone 663,971 each); hybrid PASS (553 port fns, 9/9; boss-1: the template's direct calls — 341k view cones (331k acos / atan gates), 149k enemy AI, 126k player live steps, 1,914 player deaths with 12 game overs gated).

## 2026-10-17 — GoXx subs 1, 23, 26
- `src/gxx.c` (a worktree subagent's draft with its gates as `tools/rhost/rh_gxx2.inc`): the dropped items / Emel (sub 1, the
  corpus' most-dispatched GoXx sub), the river's wakes (23), the mirror (26), the ripples `FUN_0043bbc0` / `FUN_0043bcf0`,
  the colour pack, the mesh find, the mirror's render-target leaves. Quirk #51.
- Evidence: corpus --check PASS (10 new scrub sites); hybrid PASS (546 port fns, 9/9).

## 2026-10-17 — the combat damage chain
- Then the hit test's gates into it run the port (the hurts, boosts, damage roll, CRITICAL text, number, particle's hit at
  their retail entry — the gate's sp − 4 × arguments − 4; the rumble directly; 9 scrub sites retired; hybrid PASS, 546
  port fns, 9/9).
- `src/gdamage.c` (a worktree subagent's draft with its gates as `tools/rhost/rh_gdamage.inc`): the damage rolls, the player /
  actor hurts, the boost gauge, the damage popups, the rumble, the particle's hit, the experience, the HP and its HUD, the
  hit stop; ghit_src / ghit_tgt / gplayer / pstate / pcurve gain their fields. Quirk #50.
- Evidence: corpus --check PASS (16 new scrub sites); hybrid PASS (541 port fns, 9/9; 657 damage rolls, 170 player hits, 705 boosts, 886 numbers, 202 rumbles, 110 experience awards hooked).

## 2026-10-17 — the effect spawner
- `src/geffect.c` (a worktree subagent's draft with its gates as `tools/rhost/rh_geffect.inc`): the effect spawner
  `FUN_00429a20` and 22 functions under it (constructors, placement, the table's children, particle systems, vector
  helpers); a call-site hook (its subtree runs as port), and its inner functions as replace rows of their own. The first
  hybrid diverged after frame 21000 (heap floats off in the 4th digit); state dumps (`--dump-at`) and replacing the inner
  functions one at a time on field-combat isolated `FUN_00429440`: the draft had transcribed .rdata 0x52f8e0
  ((double)(float)(1/32767)) as 0x1.00002p-15 instead of 0x1.0002p-15. Quirk #49.
- Its 31 port-side gates (gaistep, gacttick, ghit, gactor, genemy_d / e / f, gxx, pstats) now call the port: rhost's
  `fx_spawn_at(sp, args)` pushes `GC_FXNEW` at the entry a retail call would have (sp − 0x34), the modules' defaults are
  `fx_spawn`; 34 scrub sites retired (a worktree subagent's mechanical edit, reviewed here).
- Evidence: corpus --check PASS (6 new scrub sites, 34 retired); hybrid PASS (528 port fns, 9/9; the spawner hooked from retail callers plus the ported callers' 31 sites through fx_spawn_at).

## 2026-10-17 — the ported callers play sounds through the port
- The actors' upkeep casts its water probe with the port's ray_cast_b (its gate and scrub site retired; hybrid PASS, 516 port
  fns, 9/9).
- The 29 call pointers into the sound effects (0x4432a0 / 0x4432f0) — in gaistep, gacttick, ghit, gxx, gmotion,
  genemy_d / e / f, gwndtext, gwnddialog, pstats — default to `gs_play` / `gs_play_at` and rhost binds them to the port
  (their gate wrappers and 29 scrub sites retired; GoWndText has no gate left). A worktree subagent made the mechanical
  edit; reviewed here.
- Evidence: corpus --check PASS (29 scrub sites retired); hybrid PASS (516 port fns, 9/9).

## 2026-10-17 — the last 10 enemy AI routines; the sound-effect playback
- `src/genemy_f.c` (batch C2, a worktree subagent's draft with its gates as `tools/rhost/rh_enemy_f.inc`): spinner bosses,
  summoner, wardens, homing bomb, thrower, stand-ins, healer — all 55 per-enemy AI routines are now ported; gai gains
  timer2 / timer3 / alpha_n (a union with cnt3) / vel / child.
- `src/gsound.c` (a subagent's draft): the sound-effect playback `FUN_004432a0` / `FUN_004432f0` and its load / queue /
  bank / voice / wave chain (16 functions, DirectSound COM calls through retail's interfaces). Quirk #48.
- Evidence: corpus --check PASS (26 new scrub sites); hybrid PASS (516 port fns, 9/9; sounds: 903 plays + 14.3k at a point hooked, 964 loads, 3.9k queued, 91 banks loaded; none of the batch's 10 kinds appear in the corpus).

## 2026-10-17 — 10 more per-enemy AI routines (batch C1)
- `src/genemy_e.c` (a worktree subagent's draft with its gates as `tools/rhost/rh_enemy_e.inc`): bomb, spinner, two thieves,
  hopper, two casters, the three heads; 29 gates; gai gains cnt3 / def_keep, gchan cue. Quirk #47.
- Evidence: corpus --check PASS (29 new scrub sites); hybrid PASS (491 port fns, 9/9; kinds 23 / 64 run 66k / 1 calls — the other 8 never appear in the corpus).

## 2026-10-17 — the enemies' AI pre-step, hit reaction and death
- `src/gaistep.c` (a worktree subagent's draft with its rhost gates as `tools/rhost/rh_gaistep.inc`): the pre-step
  `FUN_00454f10` the template runs for every enemy each frame, its event dispatch `FUN_00454e90`, the hit reaction
  `FUN_00454a00`, the death `FUN_004556d0` (its tail jmp gated at entry + 4), the all-fall `FUN_0042e590`; gai gains
  prev_state, unk_69c, spawn_d, gold, emel, dead_t, clock; gplayer death_t, unk_5bc. Quirk #46.
- Evidence: corpus --check PASS (16 new scrub sites); hybrid PASS (481 port fns, 9/9; the pre-step 271k and the death 263k hooked calls, the hit reaction through the pre-step's pointer).

## 2026-10-17 — 19 more per-enemy AI routines; the enemy stats; the third ray cast
- `src/genemy_c.c` (batch B1: 10 routines + helpers — the enemy stats `FUN_0042f5e0` with its `__CIpow` gates, the take-off,
  the children count, the script angle, the purse, the effects' end, the xz unit, the placement `FUN_0044a590`; the third ray
  cast `FUN_00437970` in gcast.c) and `src/genemy_d.c` (batch B2: 9 routines with 12 gates — effects, objects, sounds — plus
  the effect attach `FUN_004283c0`; its rhost gates written by the subagent as `tools/rhost/rh_enemy_d.inc`). gai gains
  stance / hits / hits6, stun, turn0 / def0, fx_on; gplayer unk_4d0, spawn_yaw. Quirk #45.
- Evidence: corpus --check PASS (18 new scrub sites); shadows 0 divergences: ray_cast_b 1.04M, mesh_ray_b 1.03M calls; hybrid PASS (476 port fns, 9/9; kinds 3 / 7 run 59k / 1.6k calls, the enemy stats 662 (pow gates 3,972), children 29k, script angles 3.9k, placements 1.2k, effect attaches 2.4k — the other 17 kinds never appear in the corpus).

## 2026-10-17 — 16 per-enemy AI routines
- `src/genemy_a.c` / `src/genemy_b.c` (two worktree subagents' compile-only drafts, merged): the AI states of 16 enemy kinds
  (watchers, chargers, hoverers, riders, a boss) on the ported AI helpers, the AniScript's motion select, the sight /
  chase helpers; entry hooks (the template's port calls them through its gate). gai gains aim, phase, timer, parent,
  frames, bar_hp; gai_move turn. Quirk #44.
- Evidence: shadows (boss-1, field-combat, town-shop-2) 0 divergences: enemy11 39.7k, enemy_ai16 43.7k, enemy_ai32 34.5k, enemy_ai44 216, enemy_ai17 1 calls; hybrid PASS (445 port fns, 9/9; kinds 11 / 16 / 32 / 44 / 17 run 50k / 53k / 41k / 216 / 1 calls — the other 11 never appear in the corpus).

## 2026-10-17 — the AI's sight / chase / step helpers; the AniScript's callers direct
- `src/gai.c`: the sight check `FUN_004541c0`, the chase's breadcrumbs `FUN_00454310` (gai's at / unk_704 renamed crumb[4] /
  ncrumb), the step ahead `FUN_00454570` — all on the ported ray cast; the walk chain's port-to-port pointers and their
  rhost contexts removed (no gate left under them). Quirk #43.
- The motion select's and the motion step's calls into the AniScript (the dry run, the start, the step) run the port: the
  dry run directly, the start / step through their pointers with the callee's entry context (7 gates, 7 scrub sites
  retired).
- Evidence: shadows (boss-1, field-combat, town-shop-2) 0 divergences: ai_chase 121.5k, ai_sees 104.5k calls (ai_step_ahead never reached); hybrid PASS (429 port fns, 9/9).

## 2026-10-17 — the AniScript; the collision sweep
- `src/gmotion.c` (a worktree subagent's compile-only draft): the motion channel's AniScript — the step `FUN_00404790` (its
  opcodes; funcids for the frame, take-off, push, colour blend, attack, effects, sounds, objects; the register / local /
  flag arithmetic), the start `FUN_00405d30`, the dry run `FUN_00402980`, their leaves; throws through rt_throw. 9 gates
  (objects, locus, effect, footstep, spawn, the point effects, sounds). gchan / gmot_tab gain the script state (pc, wait,
  reg, mark, stop, locals) and the entries' records. Quirk #41.
- `src/gcast.c` + the sweep (a subagent's draft): `FUN_00437020` and 25 leaves (the slide in the unit sphere's space, the
  contacts, the segment / plane / triangle helpers); the motion step calls it directly (2 gates retired). Quirk #42.
- Evidence: corpus --check PASS (9 new scrub sites, 2 retired); AniScript shadows 0 divergences: mot_entry 432k, mot_flag 2.3k, mot_attack 2.1k, mot_frames 1.1k, act_blend 563, mot_take_off 483, mot_push 203, chan_clear 126 calls (mot_cmp, mot_dust, mot_shift, ps_equipped never reached); sweep shadows 0 divergences: cbox_ends_in_r 58M, plane_dist 9.6M, sweep_meshes 1.29M, seg_ud 1.09M, seg_plane_dist 810k, seg_within 277k calls; hybrid PASS (426 port fns, 9/9; AniScript steps 297k hooked + the motion step's direct calls, starts 7.1k, entries 511k; the sweep through the motion step's port).

## 2026-10-17 — the ray casts; the motion select and idle
- `src/gcast.c` (a worktree subagent's compile-only draft, reviewed against the asm — the segment / box test line by line):
  the ray casts `FUN_00437aa0` / `FUN_00437bd0` over the live meshes, the local-space transforms, the octree walk, the pair
  list (new[] / delete[] through g_sys), the box / segment tests, the triangle cast, the plane / triangle builders. gray,
  gmeshobj (collides, cast flags, col_a / b / c) gain their fields. Quirk #39.
- `src/gactidle.c` (a subagent's draft, merged onto the AI layout): the motion select `FUN_0044d380` (walk / walk3 targets,
  the moving mode's motion, the jump, the velocity, the yaw), the idle `FUN_0044e4c0`, the AI's move `FUN_00453b60`, the
  wander `FUN_0044e320`, the hover `FUN_0044cfd0`, the near-ground test, the yaw's turn `FUN_004e5f10`, the rotation
  `FUN_0044ec80`; chan_motion / ang_norm called directly; the channel's 0x402980 / 0x405d30 / 0x404790 gated. gplayer /
  gchan gain their fields (gchan's can_jump: GoXx sub 22's +0x925). Quirk #40.
- rhost: d3d9.dll delay-loaded (its ASLR base had moved into the sound pool).
- Then the ported callers cast directly: the motion step's fall / head / floor rays, GoXx subs 3 / 5, the AI's ground probe
  (6 gates and scrub sites retired). Evidence: hybrid PASS (382 port fns, 9/9).
- Evidence: corpus --check PASS (4 new scrub sites); cast shadows (boss-1, field-combat, town-shop-2) 0 divergences: cbox_seg 108M, cbox_ends_in / cnode_ray 104M, plane_ray 38M, tri_has_point 23M, tri_center 19M, cpairs_ray / ray_set 3.8M, ray_cast_a 1.41M, ray_cast_c 1.39M, plane_set 242k calls (ray_to_local / ray_hit_to_world / tri_finish never reached); motion shadows 0 divergences: act_rot_y 1.08M, act_wander 677k, ang_toward 150k, act_hover 146k, act_near_ground 30k calls; hybrid PASS (382 port fns, 9/9; idle 1.0M, AI move 271k, channel step gate 1.27M calls; the jump's gates never reached).

## 2026-10-17 — the attack start 0x44c3c0
- `src/ghit.c` `FUN_0044c3c0` `hit_start`: arms the attacker's hit volume (side 0: flags 0x82 / mask 0x38, else 0x90 /
  0x07), radius, position, contact key, attack terms, the orbit, the tests left; GoXx sub 16 and the AI's attack call it
  directly (2 gates, 2 scrub sites retired). ghit_src gains pos and the fields it sets.
- Evidence: shadow (boss-1, field-combat, town-shop-2) 9,430 calls, 0 divergences; hybrid PASS (356 port fns, 9/9).

## 2026-10-17 — the AI helpers, the walk chain, the motion select, the turn
- `src/gai.c` (a worktree subagent's compile-only draft, reviewed against the asm): the AI state's resets / init / stop, its
  records' walk and hover parameters, the turn toward a direction, the hover and float with their bob, the direction picks,
  the attack (`FUN_00453a50`, gated start 0x44c3c0), the walk chain (`FUN_00454700` ground probe → `FUN_00454830` walk →
  `FUN_004554b0` wander → `FUN_00455c10` idle; the probe's cast 0x437aa0 gated, the port-to-port calls through pointers
  rhost binds to context-pushing wrappers), the channel's motion set / select `FUN_00402930` / `FUN_00403b10` (the motion
  step's port now calls it directly). gplayer gains the enemy's AI state (`gai` union at +0x670 over the player's fields),
  the wander (+0x4E8), the spawn point, `speed`, `atk_id`, the orbit / `hit_left`. `random_range` `FUN_00429130` in
  crandom.c; the turn `FUN_004e5c00` and normalizer `FUN_0046f570` in gmath.c. Quirk #38.
- Evidence: corpus --check PASS (2 new scrub sites, 3 retired); shadows (boss-1, field-combat, town-shop-2) 0 divergences: ang_norm 459k, ai_face 128k, ai_aim 122k, ang_turn 120k, ai_hover 86k, random_range 41k, chan_motion 13.5k, chan_set 12.7k, the resets / stop / init / params / float 81–1.7k calls; hybrid PASS (355 port fns, 9/9; ai_face 160k, ai_aim 151k, walk 112k, idle 67k, hover 64k, wander 1.6k hooked + 15k through the idle, attack 150 calls; the probe's cast never reached).

## 2026-10-17 — the attack hit test; GoXx subs 3, 5, 8, 22
- `src/ghit.c` `FUN_0046f0a0` + its sub-tests `FUN_0046ee90` / `FUN_0046efb0` / `FUN_0046d370` (a worktree subagent's
  compile-only draft, reviewed against the asm): the orbit placement, the players / actors / records / weak spots / meshes,
  the critical roll, the bosses' flashes and bleeding, the fifth boss's guard; 18 gates (the damage, effects, sounds, …;
  PORT-DEBT ghit-calls), one of them a usercall (`gate_call_esi`). GoXx's / state 0's callers call the port in its context.
  The angle helpers `FUN_004e5b30` / `FUN_004e5b90` (`src/gmath.c`) on `__CIfmod` `FUN_004fbd4a` (`crt_fmod`, the fprem
  loop; PORT-DEBT fmod-special). gplayer: `mot_class` +0x4C8, the player's `no_hit` +0x6B0; gchan `nohit` +0xBB. GoXx subs
  3 / 5 / 8 / 22 (`src/gxx.c`, a subagent's draft rebased): the trail, the lens flare, the picture, the climbing rail. Quirk #37.
- Evidence: corpus --check PASS (16 new scrub sites); hybrid PASS (335 port fns, 9/9; hit tests 27.5k, sub-tests 1.11M; GoXx trail 17.3k, flare 400, pic 16.3k, climb 9.2k calls); shadow ang_wrap 48,528 / ang_delta 24,264 calls (boss-1, town-shop-2), 0 divergences.

## 2026-10-17 — the actors' upkeep 0x44b810; GoXx sub 18
- `src/gacttick.c` `FUN_0044b810` (a worktree subagent's compile-only draft, reviewed against the asm — its non-water half line by
  line): the contacts' ages, the water probe (wading / under, splash, bubbles, ripples, wake), footsteps, footprints, the alpha's
  fade, the nudge, a landing's dust, the tint's countdown; the template's port calls it directly. gplayer gains its fields
  (water_y, wading / under, prints, last_pos, …); gxx.h's 0x579984 / 0x579988 renamed (the footprints'). GoXx sub 18
  `FUN_004a19d0` (the healing spring) in gxx.c. Quirk #36.
- Evidence: corpus --check PASS (21 new scrub sites); hybrid 325 port functions → 9/9 = pure (1,829,412 upkeeps: 1,454,001 water casts, 30 splashes, 8,594 footsteps, 2,850 footprints, 6,038 dusts; 93,739 spring updates, 9 heals).

## 2026-10-17 — GoActor's motion step, push-apart, draw step; state 0
- Three worktree subagents' compile-only drafts, reviewed against the asm (the push-apart and the draw step line by line, the
  motion step's ramps / velocity / move in detail): `src/gactmove.c` `FUN_0044a810` (the ramps, the fall's curve, the plain
  move or the collision pass — ground ray, head ray, sphere sweep, edge guard, floor colour —, gravity, the landing), with
  the ray / sweep constructors `0x429160` / `0x4497c0` ported here (no port-side buffers handed to retail initializers);
  `src/gactpush.c` `FUN_0044c4b0` (+ the overlap test `0x46c450`, the contact list `0x46ca80`); `src/gactdraw.c` `FUN_00452c10`
  (+ the channel's `0x4023c0` / `0x4024a0` / `0x4025b0` / `0x403a70`, the unscale `0x4d9300`). GoActor's layout merged from the
  three (`gregion.h` gplayer: 0x980 bytes, its sprite / motion channel `gchan` at +0x870, the collision volume `gcoll`).
  State 0 (the player) `FUN_00452730` in `src/gactor.c`. The template's port calls the three steps directly. Quirks #33–#35.
- Evidence: corpus --check PASS; hybrid 323 port functions → 9/9 = pure (1,829,412 motion steps and push-aparts, 1,838,004 draw steps — 1,680,462 shadows —, 317,905 state-0 updates; the edge guard's bounce and two landing motions never run); shadows: boss-1 + town-shop-2 + field-combat: ray_init 3,835,281, sweep_init 1,294,190, coll_test 11,718,366, contact_seen 15,148, chan_bias 1,300,330, chan_quad 517,270, chan_face 92,461, rs_screen_unscale 188,132, actor_fall_curve 46,272, actor_sqrt 287,896, mot_value 45,809 — 0 divergences (actor_vec3_eq never runs).

## 2026-10-17 — GoActor's template states
- 63 of GoActor's 74 states are one form (an enemy's update) differing only in the AI routine they call: `src/gactor.c`
  `actor_shell` with the table `g_actor_shells` (generated from the IDA listing; rhost checks every state's bytes against its
  form's reference at start-up), plus state 1 `FUN_0044e870` (the NPC / player form). Their callees all gated (PORT-DEBT
  actor-calls). rhost: ~750 scrub-before sites at the template's fixed call offsets; the scrub stubs left the 64 KB stub page
  for their own fixed range.
- Evidence: corpus --check PASS; hybrid 306 port functions → 9/9 = pure (1,340,136 template updates, 371,029 state-1 updates, 49,602 hand-overs; gates: 1,537,284 motion / push-apart / 0x44b810, 1,544,351 draws, 1,182,418 hit tests, 663,971 view cones, 271,027 AI calls, 1,003,093 idles, 263,164 deaths).

## 2026-10-17 — the IDA states split; GoXx's subs 0, 4, 14, 15, 16, 19, 20
- `tools/ida/de_ida_export.py`: a dispatcher's tail-chunk states (GoActor's 74 through .data 0x567848, GoXx's loc_ subs)
  become functions (`state<N>_of_<disp>_<VA>`): per-state pseudocode, sizes in the ledger (game total 958,891 bytes).
- `src/gxx.c` (`gxx`: GoXx with a per-sub union at +0x160): the drift particle (sub 0), the floor pattern that flashes the
  players standing on it (4), the banner (14), the spinning billboard with its growing hit sphere (15), the attack area
  (16), the puff (19), the keyframed point light (20); with the depth test `0x4c5720` (`rv_depth_in`) and the point-light
  setter `0x436240` (`rs_light_set`). Gated: the hit test 0x46f0a0, the attack's start 0x44c3c0 (PORT-DEBT xx-calls).
  Quirk #32.
- Evidence: corpus --check PASS (3 new scrub sites); hybrid 304 port functions → 9/9 = pure (2.26M floor updates, 1.01M
  drift, 527k attack, 157k spin).

## 2026-10-17 — GoWndDialog's update; the per-state work list
- `src/gwnddialog.c` (a worktree subagent's compile-only draft, reviewed against the asm): `FUN_0049b390` (the dialog's
  fade, input while focused with the mouse's line, the reveal and its tick, the pick / cancel through 0x49a750, the
  selection's wrap and the moved mouse's line, the closing fade; the input cleared each sub-step it runs). `rdialog`'s
  fields named; gupdate.c uses them. Sounds and picks gated (PORT-DEBT dialog-calls). Quirk #31.
- rhost: the hybrid's notes tally GoActor's states and GoXx's subs by index (FRONT's work list). Two drafts stay out of
  the tree because their functions never run in the corpus (GoWndZzz's update — the title's time-attack menu —, GoXx
  sub 31): `$DIORAMA_EPHE/drafts/`.
- Evidence: corpus --check PASS; hybrid 295 port functions → 9/9 = pure (14,040 dialog updates, 84 picks, 4 cancels); the
  standalone port presents 600 frames.

## 2026-10-17 — GoEmotion's and GoWndText's updates
- `src/gemotion.c` / `src/gwndtext.c` (drafted compile-only by two worktree subagents in parallel, reviewed here against
  the asm): `FUN_0048d800` (the balloon follows its owner, walks its kind's cells, fades in over 15 / out over 25 after the
  kind's life, its quad billboarded by the view's yaw as a type-2 record) and `FUN_0049e700` (the text window's fade, the
  reveal with its tick sound, the hide toggle, the end on the script's let-go or a button, the fade-out; the HUD dim).
  Sounds gated (PORT-DEBT wndtext-calls); a kind past the emotion tables PORT-DEBT emotion-kind-range. Quirk #30.
- Evidence: corpus --check PASS; hybrid 294 port functions → 9/9 = pure; the standalone port presents 600 frames.

## 2026-10-17 — the state dispatchers
- `src/gdispatch.c`: GoScript's `FUN_00494700` (the interpreter while unfrozen on a whole sub-step), GoWndDemo's
  `FUN_0049a050` (by +0x2C0: 0 / 1), GoActor's `FUN_00448f20` (by +0x160 through the table .data 0x567848), GoXx's
  `FUN_004ae610` (by +0x12 ≤ 0x20 through the jump table .text 0x4ae6c8) — their targets tail-called through gates
  (PORT-DEBT dispatch-calls). rhost: tail gates at the entry ESP + 4 keep the return slot; scrub-before kinds 6–8.
- Evidence: corpus --check PASS; hybrid 292 port functions → 9/9 = pure; the standalone port presents 600 frames. The
  first two hybrids crashed every scenario around frame 3600 — the gate's return address over the hook's return slot,
  then GoActor's index read from gobj.kind (+0x164) instead of +0x160; found by replacing each alone.

## 2026-10-16 — GoParticle's update
- `src/gupdate.c`: `FUN_0048ff70` (its system stepped — `0x42a760`, gated —; none left: dead; unless held or frozen:
  the transform from the local one, 0x48fe50, and with an attack on: the hit sphere — the position raised, the radius the
  mean of the system's scale × extent × its owner's — and the hit test 0x46f0a0, gated; PORT-DEBT particle-calls).
- Evidence: corpus --check PASS; hybrid 288 port functions → 9/9 = pure (3,999,904 updates); the standalone port
  presents 600 frames.

## 2026-10-16 — GoMesh's update
- `src/gupdate.c`: `FUN_0048f8d0` (on: unfrozen — the animation stepped; a whole sub-step with flag 0x80: the hit sphere's
  centre and `FUN_00448da0` (the records' counts down); +0x390 follows +0xD8; +0x384 approaches +0x388 —; drawing: culled
  to the frustum, then by kind `FUN_0048f800` (opaque: posed and its tree drawn now, else a record on layer 6) /
  `FUN_0048f720` (direct and opaque without the overlay: drawn now, else a record on its layer)). Animation step / pose
  and the records' draw gated (PORT-DEBT mesh-calls).
- Evidence: corpus --check PASS; verify 0 divergences (obj_dec_counts 701,945); hybrid 287 port functions → 9/9 = pure
  (492,497 updates); the standalone port presents 600 frames.

## 2026-10-16 — the main menu's and the shop's window updates, the input clear
- `src/gwnd.c`: `FUN_0049c730` / `FUN_0049d620` (asked to close: dead; a whole sub-step steps the window — 0: nothing
  more this sub-step, else the stats recomputed 0x75 and the input cleared —; drawing, the render task on layer 13; the
  shop on a wide screen draws its two channels now). `src/rinput.c`: `FUN_004d3bc0` (the current slot's direction,
  magnitude, buttons, repeat cleared). Steps gated (PORT-DEBT wnd-calls).
- Evidence: corpus --check PASS; verify 0 divergences (input_clear 64,941); hybrid 285 port functions → 9/9 = pure (the
  first try failed every scenario: the step's 0 skips the task — bisected by replacing each alone); the standalone port
  presents 600 frames.

## 2026-10-16 — GoPopup's update
- `src/rfx.c`: `FUN_00490800` (unfrozen: on its owner 0.75 above; a whole sub-step ages it — alpha in over 14, held to
  n + 35, out over 8, dead at n + 43 —; the phase by the step; drawing: its record on layer 13 by the squared distance).
- Evidence: hybrid 282 port functions → 9/9 = pure (73,233 updates); the standalone port presents 600 frames.

## 2026-10-16 — the cursor
- `src/rcursor.c` (drafted compile-only by a worktree subagent from the asm, reviewed here against it): `FUN_004352c0`
  (the menu / busy flags, the mouse placed `FUN_00434d00`, the move / idle / aim timers, the two fades `FUN_004c63e0`,
  the angles about the screen centre / the player's screen point / the player's projection, the stick from the cursor
  while button 0x1000 holds → the input slot `FUN_00434e50`, its record), its draw `FUN_00435040` (the quad turned to the
  player or upright, the wide-screen squaring), fsin / fcos `FUN_00434be0` / `FUN_00434bd0`. The game update calls it.
  Quirk #29.
- Evidence: corpus --check PASS; verify 0 divergences (cursor_place 346,662); hybrid 281 port functions → 9/9 = pure;
  the standalone port presents 600 frames. Unrun: the fades, aim, stick and draw (the mouse never moves under rhost).

## 2026-10-16 — GoEffect's update
- `src/rfx.c`: `FUN_004284b0` (dead unless alive; attached: the transform from the local one × the parent, + the parent's
  translation, or + the player's position; moving: t += rate × step to 1 (dies), the position lerped a → b; the one-time
  check 0x426e10 gated, PORT-DEBT effect-calls; with a speed, the direction from the eye scaled). `geffect` named.
- Evidence: corpus --check PASS; hybrid 276 port functions → 9/9 = pure (510,478 updates); the standalone port presents
  600 frames.

## 2026-10-16 — the sky box's update
- `src/rfx.c`: `FUN_004981a0` (GoSkyBox's virtual update: following the camera, the box moves to the camera's subject;
  with the layer-12 overlay its draw is queued on layer 5 — the sequence key, 10000 × its squared distance to the eye —,
  else drawn now). The first class update behind an entry hook (the game update's virtual-update gate enters it).
- Evidence: hybrid 275 port functions → 9/9 = pure (40,508 updates); the standalone port presents 600 frames.

## 2026-10-16 — the player's status auras
- `src/pstats.c`: `FUN_0044f1b0` (with a player, each status bit 1 / 8 / 0x10 / 0x20 of 0x57a0f8 without its aura spawns
  effect 137 / 140 / 138 / 139 on the player's stats into `gplayer.aura[]`, placed on its transform; effect and transform
  gated, PORT-DEBT aura-calls). The map load calls it.
- Evidence: corpus --check PASS; hybrid 274 port functions → 9/9 = pure (3 auras); the standalone port presents 600
  frames.

## 2026-10-16 — the input poll
- `src/rinput.c` (drafted compile-only by a worktree subagent from the asm, reviewed here against it): `FUN_004d3fe0`
  (the double-buffered slot; the devices `FUN_004d09d0` → pad `FUN_004d0940`, keyboard `FUN_004d08e0`, mouse
  `FUN_004d0890` through DirectInput's vtables; the cursor scaled to 640×480; the direction from the bound bytes and the
  arrows, opposites to the newer; the pad's stick / hat with the dead zone and `FUN_004d3f00`'s angle; the 8-direction
  table; the three binding sets, the mouse's fixed buttons, the double tap, button 0x1000, Escape; the presses' time
  stamps; the key repeat), `FUN_004d3e40` / `FUN_004d3e50` (x87 fsin / fcos). `ginput`'s fields named;
  `g_sys.GetCursorPos`; the pump calls it; the port's own build polls (no devices: PORT-DEBT input-setup). Quirk #28.
- Evidence: hybrid 273 port functions → 9/9 = pure (346,653 polls); the standalone port presents 600 frames. The pad
  path never runs (rhost has no joystick: a FRONT item).

## 2026-10-16 — the main menu's toggle, the music's start, the sword gauge
- `src/gframe.c`: `FUN_00446380` (open: close the main menu; closed with it still up: ask it to close; alive: the shop
  window asked to close, GoWndMain2 built and opened — gated, PORT-DEBT pause-calls). `src/gload.c`: `FUN_0043df10` (−1
  the map's music; the current one faded, the record `FUN_0043d1d0` started; music fade / start gated, PORT-DEBT
  bgm-calls; an unknown id throws in retail, PORT-DEBT bgm-missing). `src/rhud.c`: `FUN_0044ea80` (objs[1] ← the worn
  sword's charge of its last level + 1). The pump and the map load call them.
- Evidence: corpus --check PASS; verify 0 divergences (bgm_find 94, hud_gauge_set 180); hybrid 271 port functions →
  9/9 = pure; the standalone port presents 600 frames.

## 2026-10-16 — the script start
- `src/gscript.c`: `FUN_0043e070` (.\game\g_scene.cpp's StartScript — what the FRONT called the region load: the 31
  player aliases "\x1…" → "Adol…" in retail's order (one checked twice), no start while a GoScript runs by either name,
  "data\map\<the map's directory><name>" + ".xso" unless the path has a '.' (_mbsrchr: `mbcs_rchr`), or the raw path;
  found packed through the VFS (`path_z`, `nnk_find`); a GoScript allocated, constructed, set up, run — those three
  gated, PORT-DEBT script-calls; a missing file throws in retail, PORT-DEBT script-missing). The map load calls it.
- Evidence: corpus --check PASS; hybrid 267 port functions → 9/9 = pure (368 starts); the standalone port presents 600
  frames. Unrun: the running-name return, the missing file.

## 2026-10-16 — the stats update
- `src/pstats.c`: `FUN_0042ecf0` (pstate's dirty bits: 0x10 the swords' attack from the status curves 0x578aa0 by level;
  1 the level from the Exp — the next level's Exp and the current one's start summed from the curve, a level-up (to 60)
  queues the "Level Up" popup with its effect over the player and a sound —; 4 the base stats lerped by (level − 1) / 59,
  floored, plus the bonuses (max HP keeps the HP's distance); 0x20 the stats = base + equipment (0x42e870 on the equip
  block's first 0x40 bytes), a level-up heals; 0x40 the player's copy). The game update and the map load call it
  directly. Named: pstate.bonus / unk_e8 / dirty, `pcurve`, `gplayer.stats` / kind / unk_46e / unk_8e8; the field the
  fade and the game update called map_ready is the player's HP.
- Evidence: corpus --check PASS; hybrid 266 port functions → 9/9 = pure (6 level-ups, 5 heals); the standalone port
  presents 600 frames.

## 2026-10-16 — the map load
- `src/gload.c`: `FUN_0043fac0` (the flash reset after the first change; the map's state reset — the light set, the music,
  the wind's phases, the bounds, the boss / time-attack flags, the actor kinds' counts, the clip range 1 / 500 —; the
  title / demo windows instead of a map; else the sounds' fade, the region load and its chain, the HUD overlay, the time
  attack's sword, GoXx on s_020c, the player's placement, the items capped by difficulty, the player's HUD; then the
  music, the clip range, the LOD bias, the light set's sound environment, the field's archives) and `FUN_0043d020` (the
  path's last directory). Its small callees: `src/gfade.c` `FUN_00442980` / `FUN_00442810` / `FUN_004426d0` (the flash's
  reset, its strip over the back buffer, unit), `src/rview.c` `FUN_004c5100` (the clip ranges), `src/rhud.c`
  `FUN_00444270` (a HUD object's owner / HP / max), `src/pstats.c` `FUN_00445990` (the cap). 14 callees gated (PORT-DEBT
  mapload-calls); retail's EH unwind of a throwing constructor not modelled (PORT-DEBT ctor-unwind).
- Evidence: corpus --check PASS (20 new scrub sites); verify 0 divergences (flash_reset 206, flash_layout 215, flash_unit
  197, rv_clip 206, hud_set 25,830, map_dir 185, ps_item_cap 191); hybrid 265 port functions → 9/9 = pure (206 map loads);
  the standalone port presents 600 frames. Unrun: GoXx's set-up, the player's placement, 0x4d5d90.

## 2026-10-16 — the HUD objects' update
- `src/rhud.c`: `FUN_004442c0` (the main object sets the sword ring's angles from the swords held, turns the ring by 12 ×
  the player's switch direction toward the worn sword's angle, wraps it, pulses while no text window is open; every
  object's trailing HP steps toward its HP by rate × max_hp) and `FUN_00444190` (the bar's colour: the low three bytes
  lerped by HP / max with truncating fistp, carries into the byte above). `rhud` fields named; `gplayer.sw_dir` +0x6B4.
  The game update calls it directly.
- Evidence: corpus --check PASS; verify 0 divergences (hud_update 333,537, hud_color 27,529); hybrid 257 port functions →
  9/9 = pure; the standalone port presents 600 frames. The ring's turn / wrap never runs in the corpus.

## 2026-10-16 — the light constants
- `src/rscene.c`: `FUN_004daf50` (VS c4..c7 the projection's transpose, c1 the fog pair, c0; the ambient light term as the
  texture factor — 1 + x's float bits, clamped, `>> 15` unmasked, the three OR'd with retail's shifts —; c20 / c21 / c18;
  the point lights with a range term set packed into the block at 0x5e6418: their terms, the view-space position
  through D3DX, the colour; their count the scene's light count). The lantern's light 0x5e6278 is point light [3] of
  four at 0x5e6218 (`rplight` generalised). The game update calls it directly.
- Evidence: corpus --check PASS replacing only it under retail's game update (346,653 uploads, 88,970 with point lights;
  state hash + D3D stream = pure); hybrid 255 port functions → 9/9 = pure; the standalone port presents 600 frames.

## 2026-10-16 — the frame's render setup, the ripples, the meshes' homing
- `src/rscene.c`: `FUN_004dd770` (the frame's render target, depth and viewport — the special targets with the layer-12
  overlay, else the overlay targets and the view's viewport; the batches' target state) and `FUN_004d7bc0` (the clear);
  `src/rparticles.c`: `FUN_0043c1e0` (the ripples age and are freed at 50; their draw record); `src/gupdate.c`:
  `FUN_004362f0` (a mesh homes toward its target at its speed) and `FUN_0048efd0` (its world, identity flag, inverse:
  D3DX). The game update calls them directly.
- Evidence: corpus --check PASS; verify 0 divergences (mesh_home 492,510, mesh_xform 288); hybrid 254 port functions →
  9/9 = pure; the standalone port presents 600 frames.

## 2026-10-16 — the frame
- `src/gframe.c`: `FUN_0040ae90` `pump_frame` (the device's cooperative level, frame_pre, the pacer's measure — a lag
  notice —, every 16th frame an alertable sleep; each sub-step: the accumulator (a whole step runs the environment; the
  frame's first polls the input: the pause key opens the pause menu outside boss fights and transitions, or is held while
  the HUD hides; later ones clear the poll's edge words), the step's update, Steam's and Galaxy's callbacks, and when it
  draws the flush, the sweep, the credits roll, EndScene, Present). app.c's skeleton frame now calls it (its device-lost,
  lag, input-poll and render debts become PORT-DEBT frame-calls); the port's own pools get an empty live list so its
  update and sweeps see them empty (the standalone port: 600 presents).
- rhost: frame_pre, the step, the flush, the sweep and the credits draw are entry hooks (the frame's gates enter them).
- Evidence: corpus --check PASS (10 new sites); hybrid 249 port functions → 9/9 = pure; `rhost.py port --frames 600`.

## 2026-10-16 — the game's update
- `src/gupdate.c`: `FUN_00438230` — every sub-step: the pause / follow / active flags (the pacer's sub-step count), the
  frame's BeginScene and scene reset, the time attack's clock; the scripts' updates; unless frozen the radial blur and the
  fade toward their targets, the camera shake (`random_f` `FUN_004290a0`: the RNG's float draw), the clocks; the frame's
  render state, `0x4352c0`, `0x42ecf0`, the HUD objects; the windows (the dialogs ordered by how long they've been open,
  the first marked top); the HUD overlay's alpha and colour; the meshes' pre-pass; the camera's subject; following the
  camera: the catastrophe lantern (a point light at the player, flickering), the scroll's VS terms, the scene lights back
  from the save block (the fifth normalized by D3DX); then every pool's objects' virtual update (`call [vt+8]`: 24 sites
  behind gates), `0x4daf50`, `0x43c1e0`, the HUD's two draw records. The port's step calls it. Named: the visit block's
  shake / wave / lantern / scroll terms, the scene's lantern light block 0x5e6278, the triangle lists' range terms.
- rhost: scrub-before kind 5 (a virtual update `mov r,[r+8]; (mov ecx,r;) call r`).
- Evidence: corpus --check PASS (32 new sites); hybrid 248 port functions → 9/9 = pure (11,878,182 gated virtual
  updates).

## 2026-10-16 — the step update, the transition's fade
- `src/gframe.c`: `FUN_004390c0` (the current input state kept across the game's update `0x438230` — a gate —, then the
  fade, then put back; `FUN_0040ad60` / `FUN_00436200`); the port's frame calls it (PORT-DEBT update → game-update).
  `src/gfade.c`: the fade `FUN_00443080` (Obj442980 at 0x579628 = rfx.h's rflash: value, target, speed, the pending map
  and its entrance record — an exit sets them; arrived: `FUN_0043ded0` starts the change through `0x43dcb0`, a gate:
  Steam's rich presence; the transition's and the flash's records queued on layer 13 with retail's callback addresses
  under rhost).
- Evidence: corpus --check PASS (2 new sites); hybrid 247 port functions → 9/9 = pure (346,653 steps, 184 map changes
  from the fade).

## 2026-10-16 — the environment frame
- `src/gregion.c`: `FUN_00435a30` (unless paused: the entries and the fog, then the camera regions), the entries' update
  `FUN_0043aeb0` (the player inside an exit fires `FUN_0043acd0` — the next map and the entrance record taken, the player
  walks 100 along its heading, or a GoScript is built: its constructor / init / start behind gates —; a kill zone kills
  the actors inside through the ported `actor_kill` and marks GoXx of sub 1 dead), the fog blend `FUN_0043b520` (the zone
  pick as the camera's, a blend at the mean of the two zones' rates per frame, the eased lerp; the device's fog start /
  end and the VS pair) and its colour `FUN_0043b430`. Layouts: the zone's shape and terms (colour, start, end, rate), the
  entry's (kill, next map, kind, entrance record), GoBase's sub and position, the player's exit fields. Retail's 0.1225
  is `0x3dfae147` (not the nearest float); its 0.65 the double of 0.65f.
- Evidence: corpus --check PASS (3 new sites); verify 0 divergences (fog_blend / fog_color 292,128, gentry_exit 3,024);
  hybrid 244 port functions → 9/9 = pure (317,905 environment frames).

## 2026-10-16 — the camera regions' update
- `src/gregion.c`: `FUN_0043a240` (every frame: the subject's camera point `FUN_00448f30`; the region — the boss's
  override `FUN_00439e90` (a weight eased toward its target, the first boss's arena by distance and height, the fifth's by
  height, the second's / seventh's terms into the region), else the first region whose shape holds the subject
  (`FUN_004c6d50`); a switch snapshots the terms and starts a blend at the regions' larger rate; both regions' terms
  `FUN_00439d80` → `FUN_00439ac0` (fixed / the subject's point / an orbit via the CRT atan2, fsin / fcos) clamped into a
  shape `FUN_004394c0` → `FUN_004c6e10` → `FUN_004c64d0`; the eased blend `FUN_004e5650` / `FUN_004393e0`; then the view
  and the listener `0x4d67c0` (a gate)). The region record's layout: its shape, two 468-byte term specs, the eased look-at.
- The orbit keeps the pitch's cosine and the centre as doubles (`fstp qword`): IDA's listing names those stack slots
  without a size and the first port took them for floats — 4,641 one-ULP divergences in the prologue's scenarios, found
  by brute force over the candidate roundings. `tools/ida/show.py --raw` (objdump of the exe's bytes) shows the sizes;
  CLAUDE.md's x87 rule points at it.
- rhost: hook flag `.tail` (E9 tail calls redirected like E8 calls; 0x435a5b → 0x43a240).
- Evidence: verify 0 divergences (gcams_update 292,128 with the listener's arguments = retail's, gcam_spec_eval 608,842,
  box tests 2.5 M, …); corpus --check PASS; hybrid 239 port functions → 9/9 = pure.

## 2026-10-16 — the regions' resets
- `src/gregion.c` (RTTI RegionBase → RegionCamera / RegionFog / RegionEntry; one class per manager): the camera regions'
  reset `FUN_004397e0` (64 virtual resets, the camera's terms from region 0), `FUN_00439160` / `FUN_004391e0` (region 0
  taken, then reset — a tail call), the fog zones' `FUN_0043b290` (moved here with `fog_param` / `fog_slot` / `fog_put`),
  the entries' `FUN_0043aaa0`, and the classes' resets `FUN_00439940` / `FUN_0043b8e0` / `FUN_0043b110`. The map change
  calls them (its four region gates gone); the virtual calls go through gates (`g_gregion_calls`). The region's terms named
  from `0x43a240`'s use: look-at, eye (0, 15, −30), offset, fovy (π/10), sway, blend rate.
- rhost: scrub-before kinds 3 (an in-loop virtual call `lea ecx,[r+r]; mov eax,[edx]; call eax`) and 4 (the tail call).
- Evidence: corpus --check PASS; verify 0 divergences (gcams_reset 215, fog_reset 215, gcams_slot / gcams_first /
  gentries_reset 206; the class resets inside them); hybrid 227 port functions → 9/9 = pure (23,998 gated virtual resets).

## 2026-10-16 — the camera update
- `src/rview.c`: `FUN_00439580` (the camera from a base toward a target: forward, right = up × forward, up' = forward ×
  right, each stored; the offset (+ the visit's 0x57996c while 0x579978) turned into that frame, added to both ends;
  fovy, fovy · 0.7778, 0.4 · fsin — `FUN_00439140`, a twin of the x87 wrappers) and `FUN_004c6150` (eye / at / up, the
  translation, dir and dist). `rview` fields named (dist, dir, unk_664 / unk_668), `gvisit.unk_96c`.
- Evidence: verify 0 divergences (rv_follow 292,125, rv_look 292,125); hybrid 219 port functions → 9/9 = pure.

## 2026-10-16 — the camera transforms
- `src/rview.c`: `FUN_004c5dd0` (view = LookAtLH, its transpose / inverse, the eye in view space, the heading from
  view_t through the CRT's `_CIatan2` + π/2 wrapped — the constants are the doubles of the float values, retail's float
  stores forced —, its Y rotation, the billboard and the unit quad's corners, both projections, their products and
  transposes, m880) and the frustum planes `FUN_004c5290`; `inv_sqrt` `FUN_004e2e10` (`src/gmath.c`); `crt_atan2`
  `FUN_004fb33a` (`src/crt.c`: `__trandisp2` loads the word 0x133F, fpatan on |y|, |x|, then π − r / −r at 64-bit;
  PORT-DEBT atan2-special for the other argument classes). The map change calls the port (its gate gone).
- Evidence: verify 0 divergences (rv_build 292,331, rv_planes 292,331, inv_sqrt 2,226,235); corpus --check PASS; hybrid
  217 port functions → 9/9 = pure.

## 2026-10-16 — the map change
- `src/gload.c`: `FUN_004405c0` (frame_pre's bit 0, 206 times in the corpus: every map change; a `"continue"` deciphers the
  checkpoint 0x578cb8 over the game block 0x579818 and resumes where it was taken, `"load"` fades the sounds and checkpoints
  at the end, `"timeattack_init"` clears the run's times; then the map index advances, the visit block 0x5798cc resets, the
  default special textures, the managers, every .aso freed and every animation archive unmarked around the map load, the
  unmarked ones freed after it), the checkpoint `FUN_004457f0` (the player's position less +0x4d8 + +0x408, the block
  copied and enciphered by `FUN_004e5070`, `src/nnk.c`), `FUN_00406760` (`_control87` → 24-bit precision; through
  `g_sys.control87`, rhost: retail's CRT), the fog zones `FUN_0043b2d0` / `FUN_0043b210` / `FUN_0043b340`, `FUN_004010c0`
  (`src/ani.c`), `_stricmp` `FUN_004f8ded` (`src/crt.c`: CP932's tolower = ASCII's). Retires PORT-DEBT frame-pre-calls (the
  port's frame_pre calls gload); its eight unported callees are PORT-DEBT gload-calls behind gates (9 scrub-before sites).
- Quirk #5 measured: the logo movie leaves the x87 word at 037f; the first map change's `0x406760` sets 007f.
- Evidence: corpus --check PASS with the 9 sites; verify 0 divergences (gload_ckpt 72, nnk_encrypt 115, fpu_setup 412,
  fog_param 404, fog_slot 206, fog_put 386); hybrid 214 port
  functions → 9/9 = pure (206 map changes: 14 continue, 5 load, 187 other; 1,462 gated calls).

## 2026-10-16 — the object pools
- `src/gobj.c`: the yeti mempool (`yeti/core/mempool.h`; head 0x24 bytes: base, slots, live, n, low, cap, flags, align,
  block) — its alloc (`FUN_00435d20` + 24 byte-identical copies) and free (`FUN_00435c70` + 24); the 23 GoBase classes'
  pools and the ripples' in one .data run at 0x559d38 (class ↔ pool from each deleting destructor's free); the actor kill
  `FUN_00448ed0`; the dead-object sweep `FUN_00436500` (after the render: dead and unheld deleted) and the reset
  `FUN_00436900` (every object killed and deleted, the ripples freed; quirk #27: GoWndZzz's window left to the next sweep).
  frame_pre now calls the port's reset (PORT-DEBT frame-pre-calls keeps only `0x4405c0`); `rparticle_pool` folded into
  `gpool`. Host tests: `tests/test_gobj.c`.
- rhost: a hook spec selects every row of its name (the template copies); scrub-before kind 2 (a virtual delete
  `mov r,[r+4]; push 1; call r`, 46 sites); the stub page checks its bound.
- Evidence: verify 0 divergences (alloc 201,762, free 200,921, actor_kill 1,082); corpus --check PASS; hybrid 206 port
  functions → 9/9 = pure (346,653 sweeps, 206 resets, 162,737 gated virtual deletes).

## 2026-10-15 — the frame-pre hook, the scene resets
- `src/gframe.c`: `FUN_004461d0` (before each frame's update: a new scene → the object pools' reset, the renderer's scene
  reset, c3, the default lights, their copy into the save block, one forced lag step; a continue / load → around it the
  credits timer held (`FUN_0040bce0` / `FUN_0040bd00`) and the yield flag off). `src/rscene.c`: `FUN_004d9110`,
  `FUN_004d91e0`, `FUN_004dab30`. The port's frame calls it (retires PORT-DEBT frame-pre); its callees `0x436900` /
  `0x4405c0` stay retail behind gates (2 scrub-before sites; corpus --check PASS). `g_sys.SleepEx` (rhost: retail's import).
- Evidence: verify 0 divergences (`rs_scene_reset` 346,859 calls, `rs_c3_reset` / `rs_lights_reset` 206); hybrid 201
  port functions → 9/9 = pure.

## 2026-10-15 — the Direct3D device init
- `src/d3denum.c`: the DirectX-SDK-style enumeration `FUN_004f0500` (adapters × HAL / REF × display sizes: depth formats
  `FUN_004efb50` / `0x4efb10`, multisampling, texture formats, vertex processing, refresh rates; sizes sorted by
  `FUN_004efad0` through the ported MSVC qsort; the refresh rates are distinct, so the std::sort `0x4f0410` is any
  ascending sort), its ctor / clamp / wrapper `FUN_004efa50` / `FUN_004efa80` / `FUN_004f0ed0`. IDA's stack tracking is 8
  bytes off inside `0x4f0500` (its labels alias different slots) — read from the raw displacements. Quirk #26: it never
  picks a device (0x82000004 every boot, ignored).
- `src/rdevice.c`: `FUN_004d8800` (Subsys D3D::Initialize), `FUN_004d8710`, the validation `FUN_004d8100` (quirk #4's full
  rule), the reset `FUN_004d7df0`, `FUN_004d2c90`, the capability bytes `FUN_004d6ed0`, `FUN_004d78d0`, the gamma ramp
  `FUN_004d7c40`, the registry key helpers. The device block's bytes got names (`tex32`, `listed22`, `dp3`, …). `src/app.c`
  now boots through it (the `[renderer]` block of `0x406960`; `ini_get_guid` `FUN_004c9060`): retires PORT-DEBT
  d3d-config. The standalone port on the desktop: 640×480 windowed, X8R8G8B8 + D24S8, behavior 0x50, x87 CW 027f → 007f.
- Evidence: verify — the whole 443,188-byte enumeration object byte for byte, the clamp, the capability bytes (9 / 0 each);
  hybrid 197 port functions → 9/9 = pure, the boot's D3D stream included (the port's enumeration object lives on the
  stack like retail's: its out-pointers to Direct3D are masked alike).

## 2026-10-15 — GoWndText's draw, the sprite-animation layer
- `src/rwndtext.c`: GoWndText's draw `FUN_0049e040` (the talk window: the band, the advance cue while no GoWndDialog is
  up, the speaker's face, the text) — the last of the 24 draw callbacks the corpus runs. Its face is decoded inside the
  draw from the sprite-animation archives: `src/ani.c` (`docs/formats/aia.md`) the table `FUN_00401cd0`, the load
  `FUN_00401540`, the lookups `FUN_004010e0` / `FUN_00401120`; `src/rani.c` the texture object `FUN_004018f0` /
  `FUN_00401ef0`; `src/image.c` the RLE decoders `FUN_00401960` / `FUN_00401ab0` and the clears `FUN_004c24c0` /
  `FUN_004c4750`; `src/unpack.c` `FUN_004c36d0`, `FUN_004c1cf0`. Quirk #25: LowResoTexture's `ANI\L\` archives are
  never loaded (the probe asks the OS file system).
- Under rhost the load stays retail behind a call gate (0x401d09, a new scrub-before site; corpus --check PASS): its file
  layer keeps retail's zlib statics and heap. The gate's ESP comes through two port frames (the draw → `ani_get`).
- rhost: the shadow post-stub now hands back retail's ECX — `0x401120` keeps ECX across `0x4010e0` (LTCG), so a shadow on
  it crashed the replay.
- Evidence: hybrid 196 port functions → 9/9 = pure (state + D3D stream; 40k GoWndText draws, 2.9 M `ani_get`); verify:
  `ani_load` 510 loads, `ani_find` 2.87 M, `ani_frame_index` 2.75 M, `img32_rle` 167k frames, 0 divergences; host: all
  239 names (29 not shipped) load, every frame of the 210 archives decodes in both pixel formats under ASan.

## 2026-10-15 — GoXx's trail and lens flare, the vector helpers
- `src/rgoxx.c`: GoXx state 3's trail `FUN_004a5410` (a strip of three vertex pairs along the position history, widened
  across the camera's forward), state 5's lens flare `FUN_004a5960` (the light projected through m880; 19 sprites along
  the line through the screen centre, faded by the distance), `vec3_length` `FUN_00403940` and `vec3_normalize`
  `FUN_004039a0`. Retail's square root here is a table lookup on the float's bits (`0x403960`, inlined ~135 times):
  not IEEE (sqrt 0 = the denormal 0x003504f6). Its 1280 dwords: bound under rhost at first; embedded 2026-10-15 (owner decision; checked = retail at rhost startup).
  Drafted by a delegated implementer, reviewed against the asm.
- Evidence: hybrid 186 port functions → 9/9 = pure; the vector helpers replace retail at every call site (49 M + 4.6 M
  calls, gameplay included).

## 2026-10-15 — the dialog window, the ripples
- `src/rdialog.c`: GoWndDialog's draw `FUN_0049a9f0` — a 9-slice frame (4×4 vertices, 18 triangles through IB 0), an
  item icon, the advance cue `FUN_0049dde0` (also called by GoWndText's draw), one text object per line (choices dimmed
  unless selected), the cursor. `src/rparticles.c`: the ripples `FUN_0043bd80` (flat quads in the XZ plane, axis-aligned
  or turned by a direction; the alpha from the age through a chopped 64-bit `fistp`). Both drafted by delegated
  implementers from the asm (compile-only), reviewed here; the dialog's transcribed frame indices and cue template
  checked = retail at rhost startup.
- Evidence: hybrid 182 port functions → 9/9 = pure.

## 2026-10-15 — the 2:1 fit, the title preview, the flash, the banner, the sword trail
- `src/rsprite.c`: `FUN_004d7570`, the fit for a 2:1 content area (2H × H; with cover W × W/2; the wide aspect factors;
  vertical reference 320; no StretchAspect early-out) and its y dispatcher `FUN_004d7850`. `src/rtitle.c`: the load
  window's preview `FUN_00499010` (IDA's pseudocode mislabels the fill; traced from the fst / fxch chain). `src/rfx.c`:
  the screen flash `FUN_004429d0` (the fixed-function path, FVF 0xC4). `src/rhud.c`: the area banner `FUN_004b7780`
  (fades over a 150-frame countdown; with the y aspect ≠ 1 it swaps vertices 1 and 2 like the channels — quirk #16).
  `src/rlocus.c`: GoLocusSword's trail `FUN_0048de70` → `FUN_004ba860` (key frames blended by the fraction; drafted by a
  delegated implementer, reviewed against the asm).
- Evidence: hybrid 179 port functions → 9/9 = pure.

## 2026-10-15 — the actor draw and the pose chain; particles, popups, standing sprites
- `src/ranim.c`: the model pose `FUN_004e3b80` → per track `FUN_004e3250` (combined keys, whole-matrix keys — the
  nearer one past fraction 0.5 —, or separate scale / rotation / translation keys; blended toward the node's blend
  pose; an extra rotation slerped from identity) → the node tree's world matrices `FUN_004e31c0`. Drafted by a delegated
  implementer from the asm (compile-only, worktree), reviewed here against it: every D3DX call runs on an empty x87
  stack in retail too (the stack-resident `fldz` / blend are consumed first), unordered compares take retail's branch.
- `src/ractor.c`: the actor draw `FUN_00429a00` → `FUN_00428790` — a model (uv scroll into its materials' c2, the
  frame's texture over material 0, alpha from the colour byte, posed, a morphed tree; model 0xAB re-aims light 4) or a
  textured strip / camera-facing quad / world quad; the boss's part `FUN_0046fa20`. `src/rfx.c`: the particle
  `FUN_004a47c0` (+ its quad `FUN_004a2c90`), GoPopup's band `FUN_004905b0`, a standing sprite and its ground shadow
  `FUN_004a4a00` / `FUN_004a4c20`.
- rhost: `hybrid --except NAME,..` (leave hooks out: test around an unfinished dependency, bisect a divergence).
- Evidence: hybrid 172 port functions → 9/9 = pure; the actor draw 2,841,440 records (= the flush's tally for it).

## 2026-10-15 — the boss's, the effects' and the sky box's draw callbacks
- `src/ractor.c`: `FUN_0046f900`, the first boss's two models (morphed trees at its alpha; c23 = its glow through
  `FUN_004d8fc0` and / or a flat glow, reset after). `src/rfx.c`: `FUN_004b7b10`, a spinning camera-facing quad (the
  billboard matrix's translation = the effect's position; `fsin` / `fcos` as inline x87 — retail's wrappers return st0
  unrounded into a 24-bit multiply; the fst / fxch corner chain traced by hand), `FUN_004bb280`, a ribbon (3n + 2
  vertices, 12n indices through VB 1 / IB 0), `FUN_00498010`, the sky box (6 strips, image textures 41..46).
  `src/rstate.c`: the VB-1 binder `FUN_004dad00` (shader pair 17).
- Found with the new per-callback tally: the flush's still-retail callbacks are the render work list (FRONT).
- Evidence: hybrid 165 port functions → 9/9 = pure (boss-1: models 39,315, spin quads 155,289, ribbons 12,366, sky
  36,631). The HUD ring now runs too (boss-1: 1,680 frames).

## 2026-10-15 — `boss-1` (human recording)
- From menus-wide's slot 6: to the first boss (GoBoss1) and its defeat after several game overs, poison cured;
  134,119 input frames → 134,239 Presents; saved slot 7.
- `det boss-1 -n 2 --d3d` PASS (one semantic hash, D3D stream identical); blessed. Hybrid 159 port functions →
  9/9 = pure. Verify (55 shadow hooks; the pacer's full-state shadows sampled, now `verify`'s default) → 0 diverge.
- Newly run ported paths: the HUD's second-object gauge `0x444c10` (1,853 frames) and the boss's bar `0x444d60`
  (38,720), skinned morphed trees (124,359 models). Poison and its cure touch no ported code.
- Coverage: +75 functions = 28,938 bytes (the boss's update `0x4700a0`, the sky box, the effect draws, the event
  script's boss opcodes) → 1,477 of 4,175.
- Tools: `hook-note rs_flush callbacks` (type-0 records per callback: the render work list), `tools/ida/peek.py`
  (typed values at a VA of the exe: the constants IDA only names).

## 2026-10-15 — the title screen's draw
- `src/rtitle.c`: `FUN_00498a20`, the title's render task: the background picture (fitted to the 4:3 area on wide
  screens, with the window's side channels; 640×480 or, 4:3 only, 1024×768 in its power-of-two texture), then two
  overlays' fades stepped by `FUN_004c6460` (`src/gmath.c`, approach incl. its NaN paths) — the ranking `FUN_004a0590`
  (a function-static gradient quad whose right edge's alpha comes from the float bits of 1 + fade, "* RANKING *",
  record times by difficulty and in Catastrophe mode via `FUN_004459a0`) and `0x49f300` (4.7 KB, never run): kept
  retail through a retail call gate (`GC_TITLE`, body ESP entry − 0x8C) + a scrub-before site at 0x498d75.
  IDA's pseudocode drops the fit results and scrambles the vertex fill (an fst / fxch chain): traced by hand.
- Evidence: shadow approach 4,947 calls → 0 diverge; hybrid 159 port functions → 8/8 = pure; pure corpus check PASS
  with the new scrub site; boot `det` PASS. Every screen-channel caller the corpus runs is now ported.

## 2026-10-15 — the event-script picture
- `src/rpicture.c`: `FUN_004a5f50`, the picture an event script shows (opcode 90 → GoXx state 8, `data\image\<name>.dds`;
  its state-8 update `0x4ab220` queues the draw): one textured strip, bottom-left at the script's position, vertex
  colours with the fade's alpha; on a backbuffer not 4:3 the quad's x is fitted by the picture's name and some "v"
  pictures get pillar-box side panels (cSprite textures 30..53, 16:9 from aspect 1.21, else 16:10). Quirk #23: "t230b"
  is fitted on both axes with the x fit. `src/rsprite.c`: the channel texture-by-id `FUN_00424880` (table 0x573388).
- Drafted by a delegated implementer (worktree, compile-only) from the asm; verified here: the shared fit tail only
  serves mode 2 (all five jumps), the t230b block read.
- Evidence: shadow texture-by-id 4,128 calls → 0 diverge; hybrid 155 port functions → 8/8 = pure (720p: 3,748
  fitted frames incl. Vis1 / Vis2 / plain panels). Never run: the 16:10 panels, several name branches (README).

## 2026-10-15 — the HUD's render task, the credits roll's draw
- `src/rhud.c`: `FUN_00437d30`, the HUD's render task (entry hook): texture 0 off, a degenerate strip through shader
  pair 3 (`FUN_004dad80`, `FUN_00428720` = 0x42c970; quirk #10's upload — the port zeroes all four vertices as
  rhost's uninit-fix makes retail do), then in VB 5: the second HUD object's gauge `FUN_00444c10` (render mode 0xC1
  when the worn sword is charged: a cos-table alpha pulse), the player's quads `FUN_004444e0` (four fixed quads, the
  HP bar + trailing quad, the Exp bar, the ring of up to three 20×20 quads on a radius-30 circle, the worn sword's
  icon, gold and Emel as icon + ≤ 6 digits), the overlay `0x4450b0`, the third object's bar `FUN_00444d60` ("hp/max",
  frame, 204-wide bar + trail). The x87 stack is empty at every call (traced): straight C in retail's operand order.
  Sword id −1 reads one table entry before (retail's word before the counts, the rect as uv): tables transcribed
  with that neighbour. `src/rcredits.c`: `FUN_0040bd20`, the credits' 94 channels while the roll is on.
- Evidence: hybrid 153 port functions → 8/8 = pure (task 212,414 frames); the builders alone (task retail) → 5
  scenarios = pure (`hud_quads` 104,639 frames, HP trail 265). Never run: the ring, the gauge, the bar (no boss),
  the credits' body.

## 2026-10-15 — the shop window
- `src/rshop.c`: `FUN_0049d520`, the shop's render task (GoWndShop2's update queues it): camera constants, the
  back channel, the status panel previewing the selected entry; the item shop — the held-items grid `FUN_004230e0`
  (Catastrophe: `FUN_00423b70`, same body on the 4-slot table), the item list `FUN_00421ef0` (names as channel
  texts, prices tinted 0xFFD0D000 + system-font "G", "---Sold Out---"), a panel `FUN_004243f0`, the description
  bar, a two-row panel `FUN_004210b0`, the quantity box `FUN_00420da0`; the sword-upgrade layout — `FUN_0040e9b0`
  (level / STR / next cost; floor → float → truncation), `FUN_0040d570`, the result `FUN_0040cc20`. `0x4210b0` and
  `0x40d570` are byte-identical to the menus' `0x40ee70`. The shop's statics follow the menu's (0x5b5310) and share
  its bar, status panel and top channel. `src/pstats.c`: the item price `FUN_00445960` (item 22: 80,000 / 200,000
  on Hard / Nightmare); `src/rsprite.c`: the channel text setter `FUN_004248c0`.
- Not transcribed (game text): the sword records 0x558280 and the result texts 0x52d568 — bound by rhost,
  PORT-DEBT stubs in the port (`sword-table`, `upgrade-texts`), as the held grids (`shop-grids`).
- Evidence: shadow price 22,994 calls, channel text 34,047 → 0 diverge; hybrid 146 port functions → 8/8 = pure;
  the panels alone (task retail) → town-shop-2 + menus-wide = pure (21,345 list rows, 3,764 sold out). Never run:
  the quantity box's inner panel, the Catastrophe grid, the upgrade window, item 22's Hard / Nightmare prices.

## 2026-10-15 — `menus-wide` (human recording)
- From town-shop-2's slot 5 at 1280×720 (`record --ini`): every pause-menu tab, items sold at the shop, NPC
  talk; 13,434 input frames → 13,554 Presents; saved slot 6. No accessory owned yet (accessory effects in the
  stat calculation still never run).
- `det menus-wide -n 2 --d3d` PASS (one semantic hash, D3D stream identical); blessed. Hybrid 134 port
  functions → = pure. Verify (all 49 shadow hooks) → 0 diverge; `ps_stats_with` first compared (389 calls).
- Newly run ported paths (traps + hook notes): the description bar's price box (1,631 frames: "Sell Price",
  the price, the system-font "G"), the system font's anchored x fit (`0x42cbef`), x-fitted channels 99,070.
  Still never run: the price box's top / bottom texts, every y fit (no tall screen in the recording).
- Coverage: +1 function (`0x41f5e0`, the status tab's logic) → 1,402 of 4,175.

## 2026-10-15 — the HUD overlay
- `src/rhud.c`: `FUN_004450b0` (the sword frame quad, the active item's icon + count, the HP numbers, the
  time-attack timers) with `FUN_00444040` / `FUN_00444090` (timer text; returns its x in st0 — the decompile
  shows a constant); `src/rsprite.c`: the screen quad `FUN_004e5480` (scaled first, then put back unscaled for
  fit mode 573 or fitted per axis), the channel reset `FUN_004245d0` and setters `FUN_004248a0` / `FUN_004248b0`.
- Evidence: shadow quad 2.0 M calls (720p 236k fitted), reset / setters 21k → 0 diverge; hybrid 134 port
  functions → 7/7 = pure. Never run: the item icon (no active item), time attack, Catastrophe.

## 2026-10-15 — the pause menu's draw; rhost entry hooks, D3DX delay-loaded
- `src/rmenu.c`: `FUN_0049c450`, the pause menu's render task (GoWndMain2 registers it): camera constants, tab
  bar, item description, the open tab's panels (items, flags, load / save, status; Catastrophe-mode variants),
  the top channel (retail's tail 0x40b1c0). The menu's statics bound as one block (`g_rm_menu`, 0x5a1db0).
  With it the whole pause menu draws through the port.
- rhost: `.entry` hooks — replace-only hooks for functions reached through pointers patch a jmp at the entry
  (retail's flush calls render tasks by register: no call sites). `d3dx9_43.dll` is delay-loaded: its ASLR
  base (0x66cb0000, kept while another process maps it) sat in the sound pool, killing every run at frame 0.
- Evidence: hybrid 127 port functions → 7/7 = pure; menu frames 14,882, every tab value 0–6 drawn.

## 2026-10-15 — the status panel, the stat calculation
- `src/rmenu.c`: the status panel `FUN_0041c330` (Lv, HP, STR, DEF, Exp / Next, difficulty, gold, Emel; a
  preview's changed max HP / STR / DEF get an up / down arrow and the new value — max HP compares floats, STR
  floored ints, DEF the new float with the floored current one) and its preview builders `FUN_0041cea0` (sword /
  shield / armor / accessory slot) / `FUN_0041d080`; `src/pstats.c`: the player block (0x5799d0, `pstate`) and the
  stat calculation `FUN_0042e870` / `FUN_0042eca0` (equipment effects, max HP ≤ 999); `src/rsprite.c`: the UV
  setter `FUN_00424860`.
- Evidence: shadow stat calc 20,560 calls (armor 1,292: town-shop-2's leather armor), wrapper 715, UV 126k → 0
  diverge; hybrid 126 port functions → 7/7 = pure (panel 7,876 draws).
- rhost: two batches failed to reserve the sound pool (`0x60000000`, likely an ASLR'd DLL); the fatal now
  names what is in the way.

## 2026-10-15 — the save list
- `src/rmenu.c`: `FUN_0041d700`, the load / save slot list: per slot "No.NN" (tinted from the channel's blue
  byte, truncating x87 conversions), level, difficulty (Normal / Hard / Nightmare, 0x530b30 transcribed),
  date, time, a system-font "Catastrophe", the place through the menus' text object at whole pixels
  (CRT floor); "No Data" / "Broken Data". Save summaries 0x572e48 bound (`rm_saveinfo`).
  PORT-DEBT(save-difficulty-range): a difficulty past 2 reads unrelated .rdata in retail.
- Evidence: hybrid 120 port functions → 7/7 = pure (4,335 lists). Never run: broken saves, mode 3, Catastrophe.

## 2026-10-15 — the flags panel; replace mode keeps ECX / EDX
- `src/rmenu.c`: the tab-1 flags panel `FUN_00410980` and the flag-group test `FUN_004107e0` (15 flag bytes at
  0x57a16c in 7 groups; the dimmed second pass restores each row's FIRST channel's colour onto all).
- rhost: replacing `0x4107e0` broke town-shop-2's state although every return value matched — its caller
  `0x41172b` keeps a value in EDX across the call (LTCG). Replace mode now hands back the caller's ECX / EDX.
- Evidence: shadow group test 528 calls → 0 diverge; hybrid 119 port functions → 7/7 = pure. The panel's
  body (states 3–4) never runs in the corpus.

## 2026-10-15 — the counted grids
- `src/rmenu.c`: the pause menu's counted item grids `FUN_004142b0` (12 slots, the active id's frame placed
  on its cell), `FUN_00418f60` (32), `FUN_0041a7d0` (24) — counts in the system font, red at 0; `src/rsprite.c`:
  the channel placer `FUN_00424630`. Grid tables 0x558a58 / 0x5590c8 / 0x559548 bound (initial `.data`:
  PORT-DEBT menu-grids).
- Evidence: shadow placer 18,754 calls → 0 diverge; hybrid 117 port functions → 7/7 = pure (12-grid 655,
  32-grid 1,980 draws; the 24-grid never runs).

## 2026-10-15 — the item description bar
- `src/rmenu.c`: `FUN_00417200` — the pause menu's / shop's description line (text object `0x57db48`) and
  price box (`rm_infobar`, retail 0x5b4730 layout); `src/rsprite.c`: the colour multiply `FUN_00416da0` + the
  unit table `0x5373d0` (6-decimal literals, checked); `src/strutil.c`: the text substitutions `FUN_00447270` /
  `FUN_00446f50` (table `0x5a0890` bound). Quirk #22: the colour pack ORs 0x7F into the next channel.
  PORT-DEBT(subst-lone-lead): retail runs past a string ending in a lone lead byte.
- Evidence: shadow colour 2,990 / substitutions 1,054 → 0 diverge; hybrid 113 port functions → 7/7 = pure
  (the bar: 17,474 draws, box shown 2,357). Unexercised: the substitution table (never loaded), the bar's
  price / top / bottom texts (never set in the corpus).

## 2026-10-15 — the system font
- `src/rfont.c`: `FUN_0042c860` / `FUN_0042c9d0` — the 8×12-cell system font (the menus' item counts, the
  shop's price mark): measure and draw (VB 5, render mode 0x41, the texture slot `0x578074`); the 320-byte
  width table `0x52f968` transcribed (rhost checks it = retail at startup). Quirk #21: a line break widens
  instead of heightening; a glyph-less string leaks its vertex block.
- Evidence: shadow measure 38,796 calls → 0 diverge; hybrid 109 port functions → 7/7 = pure (town-shop-2:
  8,663 draws through the port).

## 2026-10-15 — the town-shop scenarios
- Owner recordings: `town-shop` (38,123 input frames, `--from field-menus`: Load Game slot 2; dialogue,
  enemies, a game over; saved slot 3) and `town-shop-2` (44,443, `--from town-shop`: grinding to 100 gold,
  exploring, a chest, healing items used, leather armor bought at the shop and equipped; saved slots 4–5 —
  the start of the next chain). Both replays write the recordings' saves byte-identically.
- Quirk #15 extended: the resource cache record's tail `+0x60..+0x87` is stack garbage too (in town-shop-2
  a system-DLL pointer → 2 state hashes); rhost widens the name memset (`0x4dcdf0`), the corpus re-blessed
  (state_sem only).
- Evidence: `det town-shop -n 2 --d3d` / `det town-shop-2 -n 2 --d3d` PASS (`state_sem 78af29384f9ef15e` /
  `67e844a14ad94960`, d3d `24e6bbc11aac0cb5` / `4c9e3799f1f01e6a`); hybrid 107 port functions → 7/7 = pure.
  Coverage +86 functions = 34,515 bytes (town-shop 9 alone, town-shop-2 52, both 25): the shop window
  `GoWndShop2` (`0x49c8d0`, `0x49ca70`, `0x49d0a0`), its panels (`0x4201c0`..`0x424460`), the system font
  `0x42c9d0`, the colour multiply `0x416da0`, the item description's helpers.

## 2026-10-15 — the pause menu's leaf drawers
- `src/rmenu.c`: GoWndMain2's panel / slot-grid / status / tab-bar drawers and icon getters (13 functions,
  retail's menu objects at fixed channel offsets; the four slot grids bound as state); `src/rsprite.c`:
  the channel colour snap / fade setters `FUN_004247c0` / `FUN_004247e0` (rchannel +0x30..0x38 named).
  The grids' initial `.data` is PORT-DEBT(menu-grids) until the menu logic is ported.
- Evidence: hybrid, 107 port functions → 5/5 = pure (field-menus: tab bar 5,602 draws, status 1,596).

## 2026-10-15 — why the resolution variants play differently (quirk #20)
- field-combat's RNG drift between 640×480 and 1280×720 (FRONT since the variants) attributed: actors
  animate only inside the view frustum (`0x452c10` → `0x427720`) and footsteps (an RNG draw each,
  `0x44b710`) need the actor visible; the wider 16:9 frustum wakes an enemy at f6356 that 4:3 sees only at
  f6588. Tools: `--watch-write` on the RNG index → first extra draw at f6551 from `0x44b7ef`; `--trap
  0x44b7ea` → the actor; `--dump-at 6545` + `rhs.py` → its differing fields; `--watch-write` on them →
  first divergence f6356.

## 2026-10-15 — the bitmap fonts
- `src/rfont.c`: the glyph-quad builder `FUN_0042dae0` (screen or 24-byte vertices; advances (w − 2)·scale;
  inline `#>D` `#<D` `#$AARRGGBB` `#$-` via `FUN_0042d990`), the measure `FUN_0042e200`, the draw
  `FUN_0042e360` (VB 5, render mode 0x41); `str_hexdigit` `FUN_004c35b0`. Fonts: 99 glyph records + line
  height, space, texture (0x7CC bytes).
- rhost: hooks capture 16 stack arguments (were 8; the builder takes 12 — its first shadow run compared
  against garbage scale / anchors).
- Evidence: shadow — builder 174k calls (1.45 M glyphs; 720p anchored fits), measure 36k, hex digit 54k →
  0 diverge; hybrid, 92 port functions → 5/5 = pure.

## 2026-10-15 — the text measure pass
- `src/rtext.c`: `FUN_004df680`, the layout without a texture or reveal stop (size + glyph count << 16;
  `scaled` objects widen advances and `<x>` / `<ruby>` offsets by the aspect factor in x87, advances
  truncated to 16 bits; `<color>` skipped unparsed). Evidence: replace → corpus state + D3D = pure (10–212
  calls / scenario, 720p with aspect ≠ 1); hybrid, 88 port functions → 5/5 = pure.

## 2026-10-15 — the text layout and the glyph cache
- `src/rtext.c`: the text layout `FUN_004dfcd0` (markup tags, reveal count + fade, ruby, the per-object
  layout cache; traced from the asm), the glyph-bitmap cache `FUN_004ecc90` / `_4ecab0` / `_4ecbb0` /
  `_4ecc10` / hash `_4ec920`, the A4R4G4B4 blitter `FUN_004df2f0`, fonts / space metrics `FUN_004df550` /
  `_4df1b0`, the tag reader `FUN_004df470`, MAT2 `FUN_004df100` / `_4df190`. `src/strutil.c`: prefix test,
  blanks, the value parser `FUN_004c37a0`; `src/image.c`: retail's image view + `FUN_004c2120` clip;
  `src/crt.c`: libcmt's `_qsort` (VS2005+ algorithm, from the asm). GDI through a call table (rhost:
  retail's import slots = rh_gdi). Transcribed: the 11 tag names, the 256-entry cosine table (a literal
  table, 13 entries off cos in the 6th decimal; rhost checks both); the char-class tables as predicates.
- The channel calls the port's layout: no retail call gate left in it.
- Quirks #18 (the parser zero-fills with stride 2), #19 (compaction makes glyph records share a slot).
- Evidence: shadow over 5 scenarios — qsort 386 (incl. the archive merge: 13,457 records, 1,495 tied
  neighbours, byte-identical), prefix 336k, parser 104k, tag reader 105k, clip 145k, glyph lookup 415k →
  0 diverge; replace (the whole pass) → state + D3D stream (texel bytes included) = pure; hybrid, 87 port
  functions → 5/5 = pure. Host suite +6 tests (40). Never run: unscaled objects, uncachable glyphs, the
  tags x / rot / stpos / ldpos / code / font / ruby / endruby.

## 2026-10-15 — the text quads
- `src/rtext.c`: the text quads `FUN_004e0720` (the laid-out text texture drawn as shadow + text, 12
  vertices in VB 5 under render mode 0x4041; traced from the asm — the decompiler drops the fits' st0
  returns), the pixel snap `FUN_004d93c0`; `src/d3dbuf.c`: the 28-byte VB put `FUN_0042c970` (15 callers).
  The channel calls the port's text quads directly; only its glyph pass `0x4dfcd0` is still gated.
  Quirk #17: the shadow's bottom edge adds scale.x; a scaled object's anchored corner comes from the
  shadow's position.
- Evidence: shadow — snap 72k calls (720p / 5:4 scaling), 0 diverge; `corpus --check --d3d` with
  `replace:rt_draw` (15,582 calls / scenario incl. 720p x-fitted) and with `replace:d3dvbuf_put` → PASS;
  hybrid, 74 port functions → 5/5 = pure (field-menus: 1,514 channel text draws through the port).

## 2026-10-15 — the field-menus scenario
- Owner recording `field-menus` (9,485 input frames, `--from field-combat`: Load Game slot 1 → Quatera
  Woods; the field pause menu with every tab — item slots all empty, nothing to equip or use; shift-walk
  for the first time; saved slot 2 → profile `ys6_01.nacci`).
- Evidence: `det field-menus -n 2 --d3d` PASS (`state_sem 61aa5b2e8c60b2cc`, d3d `c490628959bcbc3f`, f9605);
  hybrid 71 port functions → 5/5 scenarios = pure. Coverage +9 functions (the menu channel objects
  `0x412b90` `0x412c90` `0x4137c0` `0x4142b0` `0x4144b0` `0x415da0`, `0x4248c0`, `0x42eca0`, `0x43ca80`):
  the title options menus already ran most of the menu code; shift-walk runs no new function.

## 2026-10-15 — the 2D screen channel; resolution variants; x87-returning hooks
- `src/rsprite.c`: the channel draw `FUN_00425500` (4-vertex strip in VB 6, or the text line through
  retail call gates to `0x4dfcd0` / `0x4e0720`), the virtual-640×480 screen scale `FUN_004d9460`, the
  4:3 fit `FUN_004d71e0` + wrappers / aspect getters (from the asm: the decompiler drops the x87
  returns and reassociates `v17 + (H − sh)`). Quirk #16: a y-anchored channel on a taller-than-4:3
  backbuffer gets vertices 1 and 2's y swapped (read in the exe). `rcfg.aspect[4]` named (0x5da370).
- rhost: `fret` hooks (st0 returns: retail's st0 popped before host code, reloaded on return; the
  port's double loaded in replace mode); scrub-before + gates at the channel's two text call sites
  (pure corpus unchanged).
- Variants: `"inputs": "@scenario:NAME"` + `"ini"` overrides; `field-combat-720p` / `-5x4` (det PASS,
  blessed). Retail's RNG drifts with the resolution (FRONT).
- Evidence: shadow — screen scale 2.39 M, fit 1.37 M (720p x, modes 1–3) + 1,344, 0 diverge, runs end =
  pure; hybrid — 71 port functions, 4/4 scenarios = pure (209,786 channel quads, 54,793 x-fitted).

## 2026-10-15 — the field-combat scenario; saves chain between scenarios
- Owner recording `field-combat` (26,445 frames: fresh start, the prologue again, Quatera Woods
  combat, the title options menus, saved slot 1). The previous recording's save never reached it:
  each run's AppData lived only in that run's dir on the desktop.
- `rhost.py` profiles: every run fetches retail's end AppData; `expected.json` pins it by hash;
  bytes in `$DIORAMA_EPHE/profiles/<scenario>/`, regenerated by replaying the parent;
  `"savefile": "@scenario:NAME"` / `record --from NAME`. The replay writes `ys6_00.nacci`
  byte-identical to the recording's; a trace from it loads slot 1 into Quatera Woods.
- Corpus blessed (2 scenarios; newgame-intro unchanged + its profile); two pure field-combat replays
  agree (`state_sem e93a349ee870ca5f`, `d3d 35bfe527ec285708`). Hybrid: 64 port functions → 2/2 =
  pure, profiles included; field-combat runs `rs_select` combiner 6 (389) for the first time.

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
