# DioramaEngine — progress log

Reverse-chronological, dated narrative. Append-only; never source current status from it
(that is `FRONT.md` and the derived status files).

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
