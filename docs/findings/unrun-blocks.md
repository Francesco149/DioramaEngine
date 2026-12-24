# Basic blocks no recorded run has executed (Ys VI)

2026-12-22. One level below [`unreached.md`](unreached.md) (functions). Pure retail with a breakpoint on every block, over every filed scenario
+ ~250 one-time sweeps. `python3 tools/rhost/blocks.py` prints the current numbers; the rules are its docstring, verdicts by reading
`tools/rhost/blocks_verdicts.tsv`.

**State 2026-12-24 evening: not finished.** 223 blocks (3.2 KB) are `open` (§Seventh part; 693 / 9.0 KB before it): neither run, compared nor explained
(2,578 before the altered calls below, 1,668 before §Second part, 1,056 before §Third part). The table is the state of 2026-12-22; `blocks.py` prints today's.

| class | before | after | meaning |
|---|---|---|---|
| open | 2,905 | 2,578 | no rule, no verdict: candidates |
| steam | 302 | 302 | Steam / Galaxy objects that are null here (not ported, owner policy) |
| data | 260 | 260 | a VM case or text tag no shipped data asks for |
| twin | 244 | 235 | same C function, same condition, run in another of the exe's copies |
| idiom | 242 | 242 | signed `%` of a negative, unsigned → float: the compiler's, in C the operator itself |
| hardware / system | 199 / 70 | 199 / 70 | another CPU, card, Windows / a failed API or device call |
| throw / crtcheck / alloc / unwind | 149 / 120 / 27 / 0 | same | on the way to an exception, the CRT's report, out of memory |
| library | 120 | 120 | zlib |
| pool | 105 | 85 | a fixed object pool is full |
| dead / pad | 66 / 12 | 66 / 12 | the exe's own code never lets it happen |
| null | 63 | 63 | a NULL check that was never NULL so far: **not a proof** |
| zerolen / rng | 50 / 30 | 50 / 29 | a vector of length 0 / the inlined generator's table end |
| file | 41 | 41 | a missing or corrupt file or save |
| read | 28 | 28 | compared with the port by reading (the script name aliases) |
| all | 5,033 | 4,676 | + 690 in the functions of `unreached.md` = the 5,723 counted there |

"Before" = the same rules on the hits of 2026-12-22 17:23. 28 verdicts of the rules were read against the disassembly: 27 right, one mislabelled
(0x4d303a: `null`, really a failed CreateFile).

## The frame rate: what no scenario had varied

rhost's clock gave exactly 60 Presents a second, so the pacer (0x4dd060) dealt one step of 1.0 per Present, always. With another display
rate or a slower machine it deals partial steps (above 60: 60 / fps; actors think only when `0x578c01` is set, every 60th) or several per
Present (only the last one draws, `0x578c00`). The trace line `{"frame": N, "fps": F}` does that now (`tools/rhost/SCENARIOS.md`). Compared pure vs hybrid,
end state and D3D stream: 46 plays (legs, bosses, towns up to frame 32,000 of the original) at 144 or 50 fps, 4 more at 144 / 45: **all equal**.
Filed: `fps50-leg-15`, `fps144-leg-16b`, `fps45-ta-h15`, `fps144-ta-n17`; `pools-full-leg-15` mixes 144, 40, 240, 25, 75.

## Pools

The pools (0x559d38 + 0x24·k, capacity +0x14: actors 80, effects 256, emotions 32, loci 8, meshes 512, popups 32, Xx 512) are built with flags 0:
a full one answers 0, it does not throw. Whether a play can fill one is **not measured** (peak use unknown). Forced with `{"poke"}` on the
capacity: 9 of 12 plays run on, pure = hybrid. In the other 3 retail itself crashes — 0x4b761b writes to 0 + 0x12, a boss's attack without
its Xx object — and the port faults in the same frame at the same address (frames 2757, 5254, 1217).
Filed: `pools-full-ta`, `pools-full-leg-15`. Actor and script pools were not forced.

## Scenarios (blocks each brought, greedy order)

`menus-mouse-catastrophe` 102, `shop-mouse` 47, `field-menus-mouse` 30, `fps50-leg-15` 26, `pools-full-ta` 22, `title-mouse` 18, `menus-mouse-late` 14,
`fps45-ta-h15` 11, `menus-mouse-catastrophe-2` 8, `pools-full-leg-15` 8, `fps144-ta-n17` 6, `fps144-leg-16b` 3. The remaining ~60 hits come from
one-time sweeps. The mouse ones are seeded random clicks over a play's start.

## Open, by weight (`blocks.py`; edges with `--src FILE`)

| VA | function | blocks | bytes | what is seen in front of it |
|---|---|---|---|---|
| `0x47ac50` | `boss4_update` | 34 | 1678 | states +0x958 / +0x364, the rest unread |
| `0x419b20` | `rm_cgrid24_update` | 69 | 1549 | Catastrophe item grid: two more VM-like cases 0x41a48e, 0x41a659 and five more hit rectangles |
| `0x4a0ad0` | `wndzzz_update` | 29 | 456 | time attack records window, the parts not Steam's |
| `0x4b2150` | `xx_proj_update` | 24 | 1251 | +0x1c4, +0x124, kind 0x16 |
| `0x4e1880` | `rs_select` | 46 | 1160 | a render state already set as wanted (`ne` on the cached value) |
| `0x4486f0` | `text_subst_load` | 55 | 1136 | `TextFilter_Dictionary` set (`ini-dictionary`) |
| `0x4ab970` | `xx_puffs` | 19 | 1025 | its count argument 0 / 1 |
| `0x4a5f50` | `pic_draw` | 25 | 871 | a name whose 4th byte is not `3`; flag 1 |
| `0x411910` | `rm_flags_update` | 33 | 834 | the warp page by mouse |
| `0x46b910` | `enemy_ai49` | 44 | 810 | distances; 0x579c2c > 0 (a harder difficulty) |
| `0x42a760` | `particle_step` | 33 | 798 | curve kinds 1..5 at +0x408 … +0x5a8 |
| `0x4ce4d0` | `sweep_slide` | 15 | 792 | the collision flags +0x2c / +0x44 clear |

By file: gmlist 144, ginifile 129, strutil 109, gobj 89, rfont 66, genemy_f 61, gmotion 60, rsprite 59, gtables 59, gshopp 56, gboot 55, gboss4 55, …
`ginifile` / `strutil` / `gobj` are mostly parsers of the ini and containers: a list of odd ini files, or host tests, reach them cheaper
than plays.

## Altered calls (2026-12-23): `perturbed`, 1,043 blocks

Retail and the port on a play's state with a few fields changed (`tools/rhost/HOOKS.md` §Perturbed calls; `perturb.py --run`, `--open`, `--show`, `--add`).
**Compared, but on states no play reached**: a class of its own, never counted as run.

- 13 plays that end as the pure run (state + D3D stream): galba-roa-hard, leg-07a, leg-12b, leg-15, leg-19, menus-mouse-catastrophe, nightmare-extras,
  shop-mouse, ta-monkey-n17, time-attack, title-mouse, ini-dictionary, town-shop (field-combat too, with an older build).
- **Without that proof:** `boss-rush` (stopped by hand at frame 100,243 of 102,075) and `nightmare-leg-17a` (died in `rs_flush`'s attempts at frame 1,000; probably
  what broke Felghana's leg-13: below; not run again): their comparisons are counted (each is made on a state put back and checked by itself), their ends are not known.
- 9 plays with all functions: 1,214 tried, 1.01 M attempts, 900 K compared (44 a second with four runs at once; 200-400 for a small function).
- **Port bugs:** an unsigned dword went into x87 exactly, retail's `fild` + `fadd` 2^32 rounds at 24 bits (`src/fild.h`; swept through both games); the pacer's
  quantum loop and the submesh alpha kept in a register (0x4dd060, 0x4e4baf); Felghana's `str_subst_apply` with no room (0x42cab0). None occurs in a play.
- Everything else read so far is retail outside its own data: `perturb_verdicts.tsv`. `anim_ctl_init` 0x4e8b10 (+0x54 = 8 for 1): §Third part.
- Not coverable: what reaches the host before it returns (start-up, windows, files written, threads, movies: ~40 functions), functions whose state no play enters.

**Felghana (2026-12-23), the walk over every compared constant** (`tools/rhost/HOOKS.md` §Perturbed calls): 774 of 1,193 ported functions tried on 20 plays, 1,050 K comparisons,
10,091 blocks entered and equal. The known hole (act_tick 0x430339 without f461168) is found in every play tried, at attempt 80-85, a 20 s run.
- **Port bugs:** `enemy_stats` 0x414842: in the boss rush kinds 76 and 77 get 75's resistance 0 = -0.5 (1.5 times the damage of that element; the port left the
  record's value); `gini_get_str` 0x50be0c: no room asked for is no error in Felghana (no caller does). Everything else: `perturb_verdicts.tsv`.
- **Proven beyond the plays:** the motion scripts' interpreter 0x403180: 170 of its 197 blocks, the opcodes' operands taken from other opcodes.
- **Not tried:** functions no play tried calls (the summary's `never called:`; pools' constructors, `scrcmd` / `scrcmd2`, start-up), `no_shadow` ones. The script
  interpreter 0x4b63c0: `ysf-script-funcs.md` instead (129 of 145 script functions run, 16 never).
- **Thin:** what depends on geometry (0x431600), on a chain of pointers (0x41bf70, 0x41bb70), on several fields at once with no block between them.
- **Trap:** an altered draw record made `rs_flush` call data; it reached a system DLL and the play broke frames later (45 in leg-13). Its two fields stay (`KEEP`).

**Odd ini files** (one-time, 120 seeded `ys6_win.ini` on `quit-title`: long and empty names, open quotes, lone lead bytes, GUIDs; pure vs hybrid, the written ini too):
33 blocks run for the first time. LF / CRLF files, 111: 109 end equal, 2 die in both (0x4d408f, a division by a zero from the ini). CR-only files, 9: one line
to retail, a token past 1,024 bytes runs over the tokenizer's stack buffer (0x4c7ac9) and retail dies every time; the port cuts it and starts.

## Second part (2026-12-23 evening): nets, then reading — no port error found

- **Constants** (`tools/port/consts.py --ed dx9 [--cls CLASS,..] [--off]`): the immediates, floats, strings and callees of the open blocks against the build. No wrong literal:
  about 25 lines checked in the disassembly or the C, the rest (CRT / pool callees, `crandom_reload`) taken for inlined callees by their pattern. 13 functions have no code of their name in the build: not looked at. (Felghana's same net had found a wrong texture pair.)
- **Twins** (`tools/rhost/ysftwin.py BATCH..`): open blocks whose Felghana counterpart ran from the same C without a `DE_GAME_YSF` in it: class `ysf-twin`, weaker than run.
- **Resolutions no play had**: 16:10 (aspect factor 1.2, below retail's 1.21: other side strips and pictures), 21:9, more menus at 5:4. 36 one-time plays, pure = hybrid, state and D3D
  stream. **A full bag** (one of every item 0..72, 999,999 gold: `save_patch` item0..item72, gold): 9 plays, all equal.
  Filed: `res16x10-shop-mouse`, `res16x10-newgame-intro`, `res21x9-ark-core-beam`, `bag-leg-15`, `bag-shop-mouse`.
- **Altered calls again, with the walk over compared constants** (the first part ran before it existed): 18 plays, `--open --k 6 --states 1`, all end as the pure run
  (window-close, catastrophe-field, ark-core-beam, save-delete, time-attack, title-modes, ericcil-lightning, lanaluna-nightmare, bikini-hard, shop-mouse;
  leg-10, leg-15, leg-17a, leg-04b, nightmare-leg-05b, -02-mythos, -18, -12a): 209 K comparisons (`ini-keys`' included), no port bug, two verdicts. A first run of three of them without the glyphs is in `perturbed.tsv` too. `ini-keys` left the game at frame 0: not counted, cause not looked for.
  `perturb.py` had lost the reference glyphs (`--glyphs`), so every play ended with another hash: fixed.
- **Read against the disassembly** (class `read`, one line each in `blocks_verdicts.tsv`): boss 4's left arm and both-arms cases, the bosses' marks without a mirror target, the healer
  (0x46b910), an actor thrown back at an edge (0x44add0), the slide along parallel planes (0x4ce4d0), both big item grids, wading ripples, an old or corrupt save, the ending's difficulties, item 64
  in the shop. Dead: the shop's "how many" box (no function of the port's shop writes state 5; the exe was not searched).
- **Corrected:** 0x4486f0's open part is not a second load: it is `TextFilter_Dictionary` (`ini-dictionary` runs it).

| class | before | after |
|---|---|---|
| perturbed | 1043 | 1254 |
| open | 1668 | 1056 |
| steam | 294 | 340 |
| read | 28 | 282 |
| idiom | 180 | 176 |
| data | 257 | 153 |
| dead | 66 | 74 |
| ysf-twin | 0 | 66 |
| null | 48 | 47 |
| rng | 29 | 28 |

Open: 1668 blocks (31193 bytes) → **1056 (16552 bytes)**. The largest left: 0x4f1bd0 `sub_4F1BD0` 644 B, 0x4b0680 `xx_aim_setup` 621 B, 0x4e3250 `anim_track_sample_4E3250` 475 B, 0x4ca790 `sub_4CA790` 439 B, 0x4e1880 `rs_select` 436 B, 0x4a20d0 `xx_mirror_update` 379 B, 0x4cbab0 `sub_4CBAB0` 361 B, 0x4b2150 `xx_proj_update` 284 B, 0x40e250 `sh_upgrade_update` 246 B, 0x47f040 `boss5_think` 228 B, 0x4ee320 `ga_ogg_refill` 206 B, 0x487e70 `sub_487E70` 203 B, 0x40a320 `app_init` 197 B, 0x49d960 `str_escapes` 190 B.

## Third part (2026-12-23 night): read by what a player can meet — no port error found

Reading only (disassembly against the C line, one line per function in `blocks_verdicts.tsv`): **no block of this part was run or compared by a machine**, no play was filed, `src/` is unchanged.
1,056 blocks (16,552 B) → **697 (9,135 B)**; `read` 282 → 638, `dead` 74 → 96, `ysf-twin` 66 → 43, `null` 47 → 51; the other classes as before.

- **What a player meets there:** the chain lightning on bosses 1, 2 and 5 (`xx_aim_setup`), boss 8's bomb thrown back (`xx_proj_update`), the upgrade shop's "max" notice, bosses 3, 5, 7 and 8 in rare
  states, 23 enemies' far / near / stunned branches, the big hits' rounding, item 22's price on Hard and Nightmare (table equal), the warp page, the shop's arrows and the volume knob **by mouse**,
  the music's loop past its end, moving textures on meshes of 4 or more materials.
- **The four without a name:** 0x4f1bd0 = `mdl_dds_texture` (a DDS to a texture; open: 24-bit pictures with 16-bit textures set, a locked pitch other than the row: reachable by the config tool or a driver); 0x4e3250 =
  `anim_track_sample` (matrix keys; no search for a shipped model that has them); 0x4ca790 / 0x4cbab0 = the ini vectors' `_Insert_n`: one caller chain each, one element at the end of a full
  vector, so the branch with room is dead. What is still open in them are the handlers after a throw.
- **`anim_ctl_init` 0x4e8b10 closed:** one attempt of 2,697 differs (leg-07a), a material count of 8 over an array of 1. Both copy past the array into the block they are writing; retail's `memcpy`
  (0x4f6600) copies overlapping blocks backwards, the port's forwards. The count and the array come from the same field (0x4e7910). `perturb_verdicts.tsv`.
- **Weakest lines:** 0x46af10, 0x48b190, 0x4d7570, 0x4dfcd0, 0x4df680, 0x4e3e80, 0x4a5f50, 0x49dbc0 were seen in the disassembly but not compared: still open.
- **Not looked at:** nine of the 11 functions `consts.py` now lists without code of their name (0x4ca790 and 0x4cbab0 are done; left: `wndproc`, `app_winmain`, `credits_tick`, `ds_enum_dev`, 0x4ef610 and the ini containers);
  `rs_select`, `particle_step`, 0x4a89f0, 0x4de6e0, `col_load`, the pools' and tables' one-block rows, start-up, devices, files.
- **Better than reading, not done:** a mouse play that drags a volume knob, takes a warp target and uses the shop's arrows; the chain lightning on bosses 1, 2, 5 in a time attack (as `ta-lightning-*`).

## Fourth part (2026-12-23 late): settings and plays nobody had run — one port error (Felghana), none in Ys VI

One-time plays = a filed play's input under other settings; pure retail against hybrid and the standalone, state and D3D stream.

**The error (fixed, `port:` commit):** `yboss7_setup` said boss 7's arena line `vo_11007_c` with the voices off. YSF_004a7940 inlines `yvoice_say`
(VoiceVolume 0x57c7d0 not 0 and PlayVoice 0x57d4c0 set); the port called `yvoice_play` without the tests. With `PlayVoice=0` a player heard
the line. Filed: `settings-voice-off`. No Ys VI twin (no voices there).

| Ys VI: value no filed play had | runs |
|---|---|
| 16-bit textures (fullscreen, `BackBufferFormat32=0`), compressed / uncompressed | 4 / 3 |
| `CompressedTexture=0` at 32 bits; `LowResoTexture=1`; `LowResoShadow=1`, each alone | 3; 2; 2 |
| `PlayBgm=0` + `PlayEffect=0`; `UseWuVorbis=0`; `ForceSoftwareSoundBuffer=1` + `Reverb=1` | 3; 3; 2 |
| `ForceSoftwareVP=1`; `MultiSampleType(dx9)=8`; `HighResoText=1` | 2; 2; 3 |
| `GamePad=0`; `NoInitializeGameCtrl=1` (pad-play); `DisableMovies=1` (newgame-intro) | 1; 1; 1 |
| `ClampInternalFrameRate` 30..120 at 144 / 20 fps, 5..60 at 144 | 3 |
| three mixed combinations (most settings at once), six plays each | 18 |

| Felghana | runs |
|---|---|
| everything low / everything high (no filed play had either) | 6 / 6 |
| 16-bit compressed textures; 32-bit uncompressed; `ForceSoftwareVP=1` | 4; 2; 2 |
| `BGMPack=1` / `2` | 4 / 3 |
| `PlayBgm=0` + `PlayEffect=0`; soft buffers + reverb + `VoiceVolume=0`; `UseWuVorbis=0` | 3; 2; 2 |
| `DashControl=0`, `AtkBtnMagic=1`, `AlwaysDashOK=1`, `GamePad=0` | 5 |
| a mixed set; `PlayVoice=0`; all three of `PlayBgm` / `PlayEffect` / `PlayVoice` off | 4; 3; 3 |

All equal (after the fix) but `UseWuVorbis=0`: end `state_sem` differs — **between two pure runs too**: vorbisfile.dll's own heap pointers sit in
retail's state. Frame, mt, D3D stream equal; the dumps differ in `ext-ptr(both)` dwords only. Such a play cannot be filed.
The voice-off plays ran hybrid; the standalone only `novoice-ta-bosses`.

- **Filed (Ys VI, 9):** `ta-lightning-01` / `-03` / `-09` (chain lightning on bosses 1, 2, 5: the stage's loadout has none, poked in),
  `mouse-options` / `-warp` / `-equip`, `settings-silent`, `settings-lowres`, `fps20-clamped`. 49 blocks ran for the first time.
- **Models:** matrix keys: 0 of 3,638 tracks in the 424 models. Separate keys: 11 models (boss 1's and 2's effects, one of Adol's); boss 1's part
  draws them (blend 0.0); a separate track with scale: only `BOS_X\BS02\BS02_00` / `_01`, which no play samples.
- **Not reached:** boss 8's bomb thrown back (four seeded plays on Time Attack row 16 never had the bomb), `BS02_00`.

| class | before | after |
|---|---|---|
| open | 697 | 693 |
| read | 638 | 607 |

## Fifth part (2026-12-23 night): every row of the developers' event menu — no port error

`tools/drive/evmenu.py --ed dx9 run` (flag 87 held in a new game; Z at a beat, walks; 9,000 frames, the endings 45,000): **all 139 rows hybrid = pure = standalone**. `blocks.py --run '^tmp-ev-v-' --add`: 9 blocks no
run had reached (`script_start` 0x43e1b1 / 0x43e204, `player_die` 0x44ecfd, `script_dtor` 0x4915b2 ..c5, `rect_clip` 0x4c2154 / 0x4c216b, `rt_draw` 0x4e0752); greedy rows: 07-00 (7), 02-00, 01-00. None filed:
a new Ys VI play stales its standalone record, and these are one-time. `open` 697 → 693.

| page | frames | rows (number name) |
|---|---|---|
| (top menu) | 10,200 | 00 Start from the beginning |
| 01 Main 1 | 7,761 .. 10,518 | 00 *Adol awakens; 01 *Olha explains the situation; 02 *Isha flees 1; 03 *Ord at the broken bridge; 04 *Olha at the Fountain of Prayer; 05 *Talking with Ord after he returns; 06 *Isha flees 2 **(the game quits, pure too)**; 07 *Demi-Galba battle; 08 *Demi-Galba battle aftermath; 09 *Receiving blue emelas sword; 10 *Bidding farewell to Olha; 11 *Receiving Isha's bracelet; 12 *Talking to Isha after she returns |
| 02 Main 2 | 10,364 .. 10,654 | 00 *Geis' first appearance and duel; 01 *Leaving Ruins exit; 02 *Reunion with Raba; 03 *Saving Ur Event; 04 *Battle with mid-boss Zonplas; 05 *Zonplas battle aftermath; 06-00 *Guided by Ur to meet Raba > Met Raba; 06-01 *Guided by Ur to meet Raba > Didn't meet Raba; 07 *Olha after defeating Zonplas; 08-00 *Isha stands at the shore > Gave Olha the Mirror Fragment; 08-01 *Isha stands at the shore > Didn't give Olha the Mirror Fragment; 09 *Olha talks of Isha; 10-00 *Reporting about the mirror to Ord > Gave Olha the Mirror Fragment; 10-01 *Reporting about the mirror to Ord > Didn't give Olha the Mirror Fragment |
| 03 Main 3 | 10,378 .. 10,668 | 00 *Battle with Ud-Meiyu; 01 *Finding Alma statue; 02 *Obtaining gold sword Ericcil; 03 *Second encounter with Geis; 04 *Geis attaches talismans to pedestals; 05-00 *Sound of flute on Windseeker Heights > Met Isha in town; 05-01 *Sound of flute on Windseeker Heights > Didn't meet Isha in town; 06 *Isha arrives in town; 07-00 *Talking to Baslam > Initial condition; 07-01 *Talking to Baslam > After beating Zonplas; 07-02 *Talking to Baslam > After meeting Alma; 07-03 *Talking to Baslam > After obtaining Ericcil; 07-04 *Talking to Baslam > After obtaining Ericcil after talking twice; 08 *Encountering Geis in depths of Limewater Cave; 09 *Message when you try to enter the lake; 10 *Battle with Orjugan; 11 *Dogi's first appearance; 12 *Reunion with Terra; 13 *Talking to the pirates; 14 *Boarding boat to Rimorge |
| 04 Main 4 | 10,392 .. 10,598 | 00 *Arrive in Rimorge; 01 *Receive gift of thanks from Terra; 02-00 *Encountering Geis in living room > No Mirror Fragments given to Olha; 02-01 *Encountering Geis in living room > One fragment given to Olha; 02-02 *Encountering Geis in living room > Two fragments given to Olha; 02-03 *Encountering Geis in living room > All fragments given to Olha; 03 *Restoring the Mirror of Zeme; 04 *Vision shown by the Mirror; 05 *After seeing the Mirror's vision; 06 *Ur after restoring the mirror; 07 *Event where the Great Vortex is removed; 08 *Find Ord in near death state; 09 *Talking to Romun soldier in front of fleet; 10 *Terra proposes a plan |
| 05 Main 5 | 10,406 .. 46,504 | 00 *Beginning plan to rescue Rehda; 01 *Terra acts separately; 02 *Releasing Ur and the other captured Rehda; 03 *Releasing the Rehda; 04 *Terra on the flagship's bridge; 05 *Battle with Lanaluna; 06 *Escaping the Romun ship; 07 *Napishtim is revived |
| 06 Main 6 | 10,420 .. 46,602 | 00 *Raba returns to town; 01 *Talking to Chief Ord; 02 *Olha and Ur are waiting; 03 *Opening the entrance to Kishgal; 04 *Seeing the Wyvern Corridor; 05 *Wyvern Corridor loop scene; 06 *Battle with Galba-Roa; 07 *Talking to wounded Geis; 08 *Confrontation with Ernst; 09 *The spiral staircase appears; 10 *Battle with Napishtim; 11 *Ending Pirate Ship Part; 12 *Ending Grave Part; 13 *Ending Moonset Shore Part |
| 07 Quatera Sub | 10,434 .. 10,630 | 00 After Adol wakes up; 01 After meeting Ord in front of the suspension bridge; 02 After meeting Olha at the Fountain of Prayer; 03 After meeting Isha at the Moonset Shore; 04 After defeating Demi-Galba; 05 After receiving Livart; 06 Arrived in Rimorge; 07 Defeated Zonplas; 08 Found Alma statue; 09 Returned to Rimorge with pirates; 10 Saw vision of Zemeth in mirror; 11 The Romun Fleet approaches; 12 Left Ord to Raba; 13 Raba returned to Rimorge; 14 Received Wyvern Medaille |
| 08 Rimorge Sub | 10,448 .. 10,560 | 00 Arrived in Rimorge; 01 Defeated Zonplas; 02 Found Alma statue; 03 Returned to Rimorge with pirates; 04 Saw vision of Zemeth in mirror; 05 The Romun Fleet approaches; 06 Left Ord to Raba; 07 Raba returned to Rimorge; 08 Received Wyvern Medaille |
| 09 Tres Mares Sub | 10,462 .. 10,518 | 00 Reunited with pirates; 01 Returned to Rimorge with pirates; 02 Saw vision of Zemeth in mirror; 03 Raba returned to Rimorge; 04 Received Wyvern Medaille |
| 10 Enemy Balance | 10,476 .. 10,616 | 00 Quatera Woods; 01 Mythos Path; 02 Canaan Plains First Half; 03 Canaan Plains Second Half; 04 Grana-Vallis; 05 Ruins of Lost Time; 06 Quatera Woods West; 07 Limewater Cave First Half; 08 Limewater Cave Second Half; 09 Romun Fleet; 10 Alma's Tomb |
| 11 Boss Balance | 10,490 .. 46,686 | 00 Demi-Galba; 01 Zonplas; 02 Ud-Meiyu; 03 Flower; 04 Bee; 05 Slime Boss; 06 Orjugan; 07 Lanaluna; 08 Flower 2; 09 Slime Boss 2; 10 Bee 2; 11 Door; 12 Galba-Roa; 13 Ernst; 14 Napishtim |

## Sixth part (2026-12-24): long fights — no port error

`tools/drive/longfight.py --ed dx9`, 310 fights (`docs/ysf-port/probes.md`: what was poked): all hybrid = pure, standalone every third. 134 blocks no run had
reached, 53 of them in one (`z217-d1-s1`, filed as `long-monsters-9010`); filed with it `long-orjugan`, `long-zonplas`, `long-monsters-9006`, `-9009`.

## Seventh part (2026-12-24 evening): what was left, by its reason — no port error, one test that did not test

Measured again with the 22 plays since: 653 to 674 open. Then **223 blocks (3,175 B)**. Never run: 4,506 → 4,264.

- **The error was in a test:** `res21x9-ark-core-beam` asked for 2560x1080. `rd_validate` 0x4d8100 looks for a display mode at least that large, finds none on the reference desktop (1920x1080)
  and takes the defaults: the play ran at **640x480, fullscreen**, in every build alike. §Second part's 21:9 plays asked for the same kind of size: do not count them. Now 1680x720; the log line
  `d3d: CreateDevice WxH` says what a play really had. The other filed sizes were looked up there: as asked.
- **Run now** (pure = hybrid, state and D3D stream, 19 one-time plays): 21:9 (1680x720) on eight plays, a screen higher than wide (600x800) on five, both endings with the difficulty poked in, a name
  with control characters, "??", gamma 0.1 and 9, a pad number above the pads there are, no `common.ini`. 29 blocks for the first time.
  Filed (standalone too): `res21x9-shop-mouse`, `res3x4-shop-mouse`, `ending-hard`, `ending-nightmare`, `ini-names`, `no-common-ini`; `res21x9-ark-core-beam` recorded again.
- **Altered calls** (`--open --k 15 --states 1`; nightmare-leg-17a, alt-enter-odd-size, mouse-warp, res16x10-shop-mouse, ini-keys, pad-play): 83 functions, 61 K comparisons, 8 divergences, each with an older verdict.
  **`nightmare-leg-17a`'s death in `rs_flush` was the bench:** an altered draw record made retail call data (0x4dda23, 0x4dda7c, not changed any more: `KEEP`); the play now ends as the pure run.
- **Read** against the disassembly (`blocks_verdicts.tsv`, the lines from "2026-12-24"):

| reason | what |
|---|---|
| hardware | Windows before Vista / 2000, an EAX card, a card without vs_1_1, A1R5G5B5 targets or anisotropic magnifying, no performance counter |
| system | a lost sound buffer, a DLL or an export missing, a DirectShow or start-up call that fails, a full disk |
| steam | a store client is up |
| library / alloc / throw | std::string and std::vector's insides; no memory for the 25 pools; a vector too long |
| data | more exits, fog zones or cameras than a map has; a collision file not packed |
| dead | GoXx sub 32, a fifth archive, `ptcurve_at` past its last key, the rumble's second kind, the ini reader's bracket (held against 0x5d22) |
| read | the time attack's two ends, windows alive at a map's change, flares and numbers that follow an object, the message of a failed device |

**Open, not looked at closely:** `rs_mesh_material` with a pair of textures (138 B), `sub_4DE6E0` (92), the font's `<` markup (0x42d990, 92), the bosses' textures after a reset (231), `rs_flush` (65),
`script_run` (73), `rf_build` / `rf_sys_draw` / `cursor_set_pos` at an aspect that is not 1.0 (140; neither 21:9 nor 600x800 gets there), catch handlers without an edge (250).

## Go on

0. `perturb.py --open --run PLAY..` on plays that call the functions left (201 of them were called by none of the nine).
1. `blocks.py --src gboss4.c` (…); find what sets the state; a play or one verdict line in `blocks_verdicts.tsv` (a line that fits no
   edge any more is reported).
2. `blocks.py --run NAME --add`: coverage on the farm; `--add` keeps the hits in `$DIORAMA_EPHE/gaps/hitblocks.txt` (not in git; from zero:
   `--hits EMPTYFILE --run . --add`, without the sweeps' share).
