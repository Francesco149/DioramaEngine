# Status

> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from
> `docs/FRONT.md`. Do not edit.

- Port: **2159 game functions** cited (851,173 of 958,891 game bytes, 88.77%) + 309 library (CRT) functions (67,742 B), 1616 with an rhost hook — `docs/port-ledger.md`.
- PORT-DEBT: **94** open — `docs/port-debt.md`.

## Current front

**Methodology:** in-process retail host (rhost), sibling-proven
(`docs/plans/phase0-foundation.md`). Project started 2026-10-14. **Since 2026-11-18: agents drive retail (`rd`,
`docs/plans/rd-agent-play.md`)** — the siblings' autonomous-play method; agent-authored traces through the whole game
become the corpus the hybrid (and later the standalone) is gated on.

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

### Coverage gaps: post-game / side content / host events (2026-12-07)
- Ledger fix (41de579): coverage counts game functions only — **88.77%** of game bytes (2159 fns), not 95.83% (309 CRT fns were
  counted in). Unported + reachable = Steam / Galaxy glue only (owner policy) + inlined forwarders / STL helpers.
- `rhost.py coverage` over the corpus: **177 ported game fns (30.8 KB) never ran** → after this pass **143 (19.4 KB)**. New:
  `ta-catastrophe` (recordc.ta), `majunun-ta` (Majunun killed; TIMEATTACK / CHECKKILLMANJU), `nightmare-extras` (difficulty-only
  spawns, funcid 270), `catastrophe-field` (Catastrophe grids, shop sell grid, heals on pickup), `save-delete` (0x43c2c0); rhost
  trace lines `device_lost` / `blur` / `mouse` (README) → `device-lost` ×5, `focus-lost`, `mouse-menus` (the reset 0x40ae30 /
  0x4d8560, 0x408720, the cursor's draw / hit tests). All: det ×3 --d3d, hybrid = pure, standalone PASS.
- What is left and why (`/tmp`-free list: rerun the coverage, intersect with the ledger): **unreachable in retail** — actor
  states 5 / 50 (CAST_M120 placed nowhere; CAST_M570 only in the dev "Enemy Test" maps 207–225), 53 / 54 / 56–58 (no kind), the
  transition tint 0x442af0 (funcid 225: only `S_9000` "NPC Test"), `S_HIDDEN0` talks (a test room, no warp), ~25 funcids no
  script uses (`xso.py`); **reachable, not yet run** — the Moon Beach reward `BIKINI.XSO` (Olha state 73 0x44e520, funcid 278
  0x42e600): only after **finishing Boss Rush** (funcid 277 → WARPn → MANJU_WARPCOMMON needs TA stage 0 and ≥ 20 hits —
  not the story kill: `leg-19`, a crafted Lv60 start (owner, option b; nacci.py level / exp / sword fields), kills Majunun
  in the story and nothing follows);
  Hard / Nightmare field spawns in ~14 other maps (same code paths as nightmare-extras); the numpad NumLock path 0x407690;
  Catastrophe buy / sell confirms (shop sold out at Lv3); 16-bit textures 0x401ab0; the render-state restore 0x4e29a0.
- ◐ Boss Rush (`tools/drive/tasks/boss-rush.md`): agent driving.

### rd — agents drive retail (active, `docs/plans/rd-agent-play.md`)
- **Owner policy (2026-11-18):** agents progress through the whole game autonomously by default — the route, levels,
  sword upgrades and gear from `docs/game/` (wikis / walkthroughs: make reasonable upgrade choices as a player would),
  each leg chosen to exercise as much as possible (`docs/game/exercise-checklist.md`, FRONT's "never run" lists,
  `rhost.py coverage`). Human recordings: later, low volume, never a blocker.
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

### Human queue
- (empty) **Owner policy 2026-11-18: gameplay is the agents' job** — no human recording is a prerequisite any more; human
  play comes later, in low volume, as a cross-check. The former `shop-upgrade` recording: done by leg-03-rimorge (the quantity box: dead in retail, quirk #68).
