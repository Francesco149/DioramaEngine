# Felghana: what no scenario has entered

Blocks of the ported functions. Measure: `tools/port/blocks.py` (docstring: `list`, a coverage run over the plays, `map BATCH ..`, `areas`, `top`, `show VA`);
coverage run = `python3 tools/farm/farm.py scen . --ed ysf -j 5 --coverage $DIORAMA_EPHE/xgame/blocks-ysf.in`. Whole functions only: `tools/xgame/unrun.py`.

## Measured 2026-12-24, 17:22 (122 plays; 1,814 functions, 1,177,143 bytes)

| | never entered | left after altered calls (batches on disk) |
|---|---|---|
| filed plays at 13:20 (105) | 236,543 | 144,582 |
| 15:25 (116) | 221,023 | 135,888 |
| filed plays now (+7: two `ini-textfilter*`, `wide-epilogue`, `wide-event-pictures`, `long-galbalan-rally`, `long-gildias-low`, `long-garland-castle`) | **210,484** | **127,005** |
| 20:15 (+ leg-44..46, `wide-goodbyes`, `wide-study`: 128) | **208,622** | **125,630** |
| 15:25 + every temporary run below | 211,415 | 130,688 |

Temporary runs, none with a port error: a tour of maps 8..232 (random player, 3,600 frames), all 118 developers' menu rows at 4:3 and 117 at 16:9 (the 118th unfinished),
~150 boss fights with the boss held low, a Boss Rush, Black Pikkard. Pure = hybrid on each (end state, D3D stream); standalone on the filed ones and a sample.

Areas with 2,000 bytes left after altered calls, filed plays:

| area | functions | bytes | never entered | left | never entered whole |
|---|---|---|---|---|---|
| xx1 | 82 | 65950 | 19360 | 15724 | 26 |
| xx2 | 26 | 58045 | 22922 | 8986 | 8 |
| script | 5 | 15530 | 7535 | 7139 | 0 |
| title | 23 | 20395 | 8852 | 5862 | 1 |
| scrcmd | 97 | 16368 | 5395 | 4584 | 22 |
| motion | 32 | 13016 | 7028 | 3235 | 4 |
| boss7 | 22 | 39998 | 4159 | 3201 | 2 |
| boss3 | 14 | 58762 | 5168 | 2908 | 2 |
| enemy7 | 11 | 18979 | 5657 | 2892 | 2 |
| menu2 | 58 | 47167 | 7859 | 2803 | 1 |
| skybox | 39 | 13019 | 3001 | 2746 | 6 |
| ini | 53 | 11933 | 2873 | 2640 | 12 |
| scndata | 19 | 7136 | 2803 | 2626 | 1 |
| scene | 16 | 9447 | 2597 | 2542 | 3 |
| input | 37 | 9024 | 2485 | 2297 | 4 |
| d3denum | 18 | 5904 | 2193 | 2193 | 7 |
| cpu | 13 | 3965 | 2123 | 2093 | 2 |
| boss4 | 18 | 37374 | 2608 | 2027 | 2 |

Functions, most left first:

| function | left | why it is left |
|---|---|---|
| `yscript_run` | 6959 | at 15:25, of 7073: 4869: cases of funcids no shipped script calls; 1221: the interpreter's own paths; 983: cases scripts do call |
| `yxx_proj_update` | 3714 | behaviours nothing spawns (below) |
| `yxx_pic_draw` | 1135 | off 4:3, by the picture's name: `v_10*` (725 B, 217 of them left since `wide-study`: `v_100`, `v_101`, only in `S_0120`'s After_Garuba = the two statues shown in the mayor's study after **Gyalva**: flag 197 set, 200 clear), `v_5*` (571 B: the ending; `wide-parting` runs it), `v_9*` (84 B: `v_999`, `BATTLE.XSO`), the rest small |
| `title_extra` | 2572 | Steam's leaderboard pages |
| `yen_ai81` | 2052 | state 81 is on no map (`ysf-enemy-states.tsv`) |
| `yboss7_update`, `yboss3_think`, `yboss4_update` | 2264, 1613, 1409 | states nothing sets, guards (below) |
| `xx_ribbon_update` | 1759 | no maker (below) |
| `ypl_status_add` | 1732 | no hit carries status bits (below) |
| `transition_draw` | 1575 | funcid 225 |
| `xx_blow_update`, `xx_glow_update`, `yxx_mist29_update` | 1458, 1364, 1287 | motion funcid 10; funcids 268, 282 |
| `wndzzz_update` | 1433 | Steam's board rows |
| `cpu_caches`, `os_identify` | 1198, 1108 | the start-up's CPU and Windows identification: one machine |
| `ysky_layers`, `xx_ripples_update`, `xx_climb_update`, `xx_mirror_update`, `xx_wakes_update` | 1190, 1182, 982, 927, 797 | funcids 281, 283, 250, 258, 251 |
| `ym_book_fill` | 1127 | picture-book pages: needs a save with the entries |
| `yscript_start`, `mot_step` | 1113, 1079 | rows of the script name table (one compare and one 10-byte copy each) no map asks for; 0x4040cd (927 B): the error thrown for a motion file without its table |

## Unreachable by play, with the evidence

- **Script funcids no shipped `.XSO` calls** (all 1,767 walked; `docs/findings/ysf-script-funcs.md`), and whose maker has no other caller (`show.py --xrefs`): 225 (`transition_draw`), 250 (climb), 251 (wakes),
  258 (mirror, sub 26), 268 (`yxx_sub9`: the glow, sub 9), 281 (`ysky_layers`), 282 (mist 29), 283 (ripples). With `yscript_run`'s cases: ~17 kB.
- **Motion funcid 10 is in no `.ASO`** (`reach.motion_calls`): `mot_object` is its only caller of `xx_blow_setup` / `xx_wade_setup`: blow, wade, `mot_object`, 3.5 kB.
- **`ypl_status_add`**: from a hit's status byte or the worn equipment's flags 1 / 2. Status byte: every `.ASO` attack has d10 = 0; `hit_start`'s other callers push 0 or an effect's +0x180, which is
  `fx_spawn`'s k = 0 in all 109 calls of the port. Equipment flags: the accessories give 0x100 .. 0x8000 only (`ps_equip_fx`'s table), nothing else stores bit 1 or 2.
- **`xx_ribbon_update`** (sub 0x15), `xx_glob_update` (0x1b), 0x21: settled over the whole `.text`. A GoXx is made by 0x4e25a0 alone (the one store of the vtable 0x5600ac outside its destructor; sub 0 from
  0x479e20); its sub (+0x12, a word) is written by 36 stores, each a constant within 200 instructions (4e360e: `ebx` = 1), none indexed, no dword store over +0x10 with class 0x13. No sub comes from data: these three are
  not among the constants. (Ys VI's ribbon: actor kind 49.)
- **Projectile behaviours 4, 6, 10 .. 21, 23, 24, 28, 33** (and 22: only the burst's, 18; `yxx_proj_update`): all 88 calls of the maker 0x4f5ee0 read, 0x4f6090 has that one caller. 86 push a constant: 0 .. 3, 5, 8, 9, 22, 26, 29 .. 32, 34 .. 39;
  0x47948a 38 / 39; two take it from data: 0x4051bd (motion funcid 37: every `.ASO` of both archives gives 0, 2, 7, 8, 25, 26, 27) and 0x4bbc90 (script funcid 237: no shipped `.XSO` calls it). Nothing changes it after the set-up.
- **Bosses, blocks of 20 bytes and more** (what the `long-*` plays leave):
  - boss 3 (`think`, `update`): nearly all are the guard of an inlined normalize (length < 0.01 → the zero vector: 0x562eb8), met only with two points in one place. 0x48cb26: `10 < y && 2 > y` (retail's own, never both). Left: 0x48c23f
    (the effect 86 made again when it ended within the act's step 1).
  - boss 4: 0x4993b3 needs +0xbdc, which only the set-up writes (0); 0x49e185, 0x49e22e motion 2: no store gives it, the scripts ask for 0, 1 (S_4599); 0x49b446, 0x49b555 (`at_12`'s stone at a random place): its table marks all five places as fixed.
  - boss 5: act 7 (0x4a48ed .. 0x4a4a32) and 0x49fd6a need +0x298 = 1, only ever cleared (0x4a22b7); 0x4a57c1, the stamp's hit, needs the player's y < 1: he stands at 1.08 (map of the last fight), 3.07 (the castle). 0x4a3dd7: the blast takes the player.
  - boss 7 (Galbalan): hands' motions 19 and 21 (0x4aec5e, 0x4aeee2, 0x4afc69, 1,150 bytes): 19 is set nowhere, 21 follows 20, which nothing sets; the scripts give him 0 only. 0x4acc07 (568): the orbs' time 550 without another flight: the
    flag falls only where the time is put to 551. 0x4ad1ca: the orbs' trails, made in motion 10, which ends act 0, while motion 8 plays in act 0 only. 0x4aaeae: his place 5 is asked for where it is always 4.
- **Steam's** (`title_extra`'s boards, `ytitle_ach`, `ytitle_ta_story`): whited out under rhost.
- **Hardware and errors**: joystick (`input_pad`), 16-bit colour, other display adapters (`d3denum`), another CPU (`gcpu`), `rt_error` / crash report, Steam Cloud arms of the record writers.

## Left, reachable or not known

- The book's pages (`ym_book_fill`), the shop's `ysh_open` states; boss 3's effect 86, boss 5's blast on a player near death.

## How code was reached (tools)

- `tools/drive/longfight.py`: a boss row of the developers' menu + a random player. `--zoos N,..` warps to any map index (the tour). Seeds 5..11 hold the boss low from the start: a later act switches at a
  fixed HP (Galbalan: act 1 under 2/3, act 2 at 1,000), which the thirds of seeds 1..4 never reached. In act 2 Adol falls and the game ends.
- The same, seeds from 20 on: a duelist (stands, faces the boss, swings: strikes Galbalan's ball back ten times, `long-galbalan-rally`); from 30 on Galbalan also opened in act 0 (+0x464 bit 1 poked).
- Garland at the castle (`long-garland-castle`): `longfight.trace` with the menu path 6, 10, 2 (map 208); the same object address as Boss Test's.
- `tools/drive/bossrush.py`: the whole rush, each boss put to 0, places read from dumps (`--diff 2`: Nightmare, ends in Berhardt: `long-boss-rush`). Berhardt's fight uses three enemies' AI (6.9 kB).
- The developers' menu rows with a 16:9 ini line added reach the off-4:3 code.
- The story's best time (`record.ta2`) is written by an ending after a long enough play: poke 0x5c5728 (play time, 60ths), 0x5c5724 = 0.

## Read against the disassembly

Read, no error: `boss8` (set-up, end, idle 0x4b1bc0, 0x4b1360: no play and no altered call enters these two), `mesh_update`'s effects 0x7D / 0x7E at `f_0002` .. `f_0011` and its blob shadows (0x4b49d1 .. 0x4b4ca6),
`yen_keep_out`, `ygame_over` (map 142's three voices), `yxx_proj_setup`, sub 22 / 23 / 24's set-ups, `ym_book_fill`, GoBoss8's set-up and update, `yen_ai81`, `yen_rise_after`, `ysky_layers`, `yboss_cmd`'s last two arms,
`mot_cut` (motions 16, 17), `yscript_run`'s unrun funcids and opcodes, the wakes' / climb's / ribbon's / mirror's / glob's / ripples' / wade's / blow's / line's set-ups and updates. `mot_step`, `mot_frames`: against Ys VI's twin
only (`twindiff.py`). **Not read**: `wndzzz_update`'s board rows, the start-up. Errors reading and altered calls found earlier: the commits (homing shot's hit, Galbalan's hands under a script, key handler, a
script file with no entries, sub 9's textures, `actor_init` kinds 71..73, `ypl_magic_kind`).
