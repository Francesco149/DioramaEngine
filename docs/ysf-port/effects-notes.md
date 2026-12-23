# Effects: xx1, xx2, xx5, subs, behaviours

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- **The effects**: GoEffect is 0x1D8 bytes (`rfx.h`): the id at +0x198 is a word, the mode +0x19A, from +0x19C on Ys VI's + 4. A particle definition is 0x924 bytes (Ys VI 0x91C): the child's id
  +2 a word, the count +4, the speed +0xC, **everything from Ys VI's +0x20 on 8 bytes later** (`geffect.c` `DO()`); templates (0xF0) and GoParticle's system as in Ys VI. 0x40dae0 and Ys VI's
  `particle_step` (0x42a760) are about the same size: look at them side by side before writing anew.
- A pool's row takes the block's *base*: `pool_alloc`'s code names base + 4 (free list), + 8 (live), + 0xC (n). Wrong by 4: allocations fail, a crash after the first one, and the shadow run hangs
  instead of ending: read `rhost.log` in the farm's run directory.
- A maker inlined with `[+0x19B] = 2, [+0x196] = 0xFF`, then 0x411890, 0x4117d0, 0x42ba40 and the rush's - 5 is `fx_spawn` inlined: call it, no code of its own.
- `xx_dust` (Ys VI's C, image 458) is `yxx_dust`; 0x4e9d40 is `gxx17.c` `xx_scorch` and 0x4e95f0 `xx_floor_setup` (equal code).
- **Sub 17's set-up (`ysf/xx2.c`)**: the block is Ys VI's `gxx_proj` and five dwords (`yxx_proj`: the side, the homing's target, the start height, the light). GoXx past its volume lies 8 bytes
  later than Ys VI's (`hit_next` +0x138, `atk_add` +0x13C; DEF +0xE8). Boss parts by pool: BOSS1 +0x2D8 x 4, BOSS2 +0x31C x 2, BOSS3 +0x554 x 6, BOSS4 +0x2D4 x 4,
  BOSS5 +0x360 x 4, BOSS7 +0x830 x 35, BOSS8 +0x2D0.
- **xx1, first batch** (`ports/xx1.json`): the ground decals and their triangles, blood, drip, footprint, scorch, splash, the dropped items, the sparkle, `mat_axis_angle`: the bodies are `gxxnew.c`'s, `gxx17.c`'s,
  `gscr_xx.c`'s, opened by moving the `#ifndef` pairs; what has fewer arguments in Felghana goes through `ysf/xx1.c`. `g_gxx` (`gxx.c`'s inputs) is bound.
- **GoXx's subs have Ys VI's numbers up to 28** (the dispatcher 0x4f2c70; Ys VI's table `gdispatch.c` `s_xx_subs`): look a "none" up by its sub, not by the matcher (0x4e2b80 is `xx_drift_update`, not the puff's; the puff's is
  0x4edb80). 0x21 = `xx_aura_update` (29 there), 0x23 = the plunge (31). Felghana's own: 6 (0x4eb0e0, the marker), 0x1d .. 0x20, 0x22, 0x24, 0x25. `tools/port/sigdiff.py FVA:VIVA ..` prints what constants, offsets, globals and callees
  only one of the two has: empty = the C is Ys VI's as it is (24 functions so, no divergence at the first build). `sigdiff` equal still is no proof: read every call site's
  *missing* moves too (0x4f5810 is Ys VI's `xx_aim_update` but for one copy: the mark does not follow its object; the shadow of leg-03, the first boss's lightning, named it).
- **xx1 / xx2, third batch** (`ysf/xx3.c` = Felghana's own: marker 6, spring 18, mists 29 .. 32, the pictures' set-up; the rest opened in `gxx2.c`, `gxx21.c`, `gbolt.c`, `glocus.c`, `gmisc.c`, `gscr_xx.c`, `gxx.c`).
  `gxx.h`'s fields from the DEF on now have Felghana's offsets. Its sub 30 (Ys VI) is 34, 31 is 35, 29 is 33. The rest of xx1 is in the fourth batch below.
- **A GoXx sub no play has is proven by poking a live one** (`probe.py cast NAME leg-08 5100 F:VA=V ..`): leg-08's spring 0x302b1740 and light 0x302b19a0 live from before frame 3000 to its end; write the sub's fields
  (+0x160 ..), the position, then the dword +0x10 = `sub << 16 | 0x13`. An owner = the player 0x300030e0, a channel = his + 0x8b0, a quad = the object's own +0x1f0. Thirteen subs in one play of 25 seconds, then `pb perturb` over it.
- **xx1 whole, the dispatcher (fourth batch, `ysf/xx4.c`)**: the items' update is `gxx.c`'s with a pickup of its own; the homing shots `gxx2.c`'s with a second kind (`aimed`, +0x1C0: the third boss's; the dword
  `unk_494` of GoBoss3 is its tally), the maker `yxx_homing_shots`; subs 36 (floes), 37 (`yxx_cue_update`: 17 timed commands of the scripts), the picture's draw, the destructor, subs 14 .. 16's updates.
  The projectile and the banner: the next entry. The spinning shot's set-up 0x501170 came with the seventh boss.
  `symdis.py` lists a switch's *sound or colour* only in the `phi` behind it: read that line for each case (the boosts' sounds 7, 13, 14 were missed so; the end state named it: two 3D voices, `4e6e6b28` = their default range).
- **The projectile whole (`ysf/xx5.c`, `ports/xx5.json`)**: 40 behaviours (`gxx_proj.b`), Ys VI's 23 under other numbers (`xx5.h` has the table). What the two share is `gxx17.c`'s: its statics are `G17`
  (`static` in Ys VI, a `g17_` name here through `ysf/proj17.h`, which only those two files include), the differing constants `G17_*` macros. Three of those constants the reading missed, the plays named: the dust's image
  (458, `yxx_dust`'s: a texture pointer in the new GoXx's +0x160), the behaviour of the burst's sixteen shots (22), the ripples' height (4.8). Look at every literal of a body you open, ids of images and of behaviours too.
- **Every behaviour of the projectile in 25 seconds** (as the subs above): leg-08's spring 0x302b1740 made a sub-17 at frame 3000 (all fields, then + 0x10 = 0x110013), its effect one of the looping 0x300a9b60 + 0x1e0 i
  (+0x194 := 0x1ff0000), its owner the townsman 0x30003aa0. One behaviour a play, 300 frames: an effect that has ended frees the object, and what is made next in its place takes the pokes.
  With the seventh boss alive (34 .. 37): `ta-bosses`, frame 55002, his live shots 0x302b52a0, 0x302bc240, 0x302be5e0, 0x302b4200 (keep their effects), the ball's owner his part 0x302c1a20, homing (f18 = 6.28, i17 = 1).
  Dumps of the pure plays show the ball struck by the player, by the boss, and the tenth stroke's blow. Altered calls do not get there: their sampled calls lie before his fight, and 36 without him faults in retail.
