# Felghana: what no scenario has entered

Blocks of the ported functions. Measure: `tools/port/blocks.py` (docstring: `list`, a coverage run over the plays, `map BATCH ..`, `areas`, `top`, `show VA`);
coverage run = `python3 tools/farm/farm.py scen . --ed ysf -j 5 --coverage $DIORAMA_EPHE/xgame/blocks-ysf.in`. Whole functions only: `tools/xgame/unrun.py`.

## Measured 2026-12-24, 15:25 (116 plays; 1,814 functions, 1,177,143 bytes)

| | never entered | left after altered calls (batches on disk) |
|---|---|---|
| filed plays at 13:20 (105) | 236,543 | 144,582 |
| filed plays now (+10: eight `long-*`, `epilogue-story-time`, `records-ranking`) | **221,023** | **135,888** |
| + every temporary run below | 211,415 | 130,688 |

Temporary runs, none with a port error: a tour of maps 8..232 (random player, 3,600 frames), all 118 developers' menu rows at 4:3 and 117 at 16:9 (the 118th unfinished),
~150 boss fights with the boss held low, a Boss Rush, Black Pikkard. Pure = hybrid on each (end state, D3D stream); standalone on the filed ones and a sample.

Areas with 2,000 bytes left after altered calls, filed plays:

| area | functions | bytes | never entered | left | never entered whole |
|---|---|---|---|---|---|
| xx1 | 82 | 65950 | 20578 | 16942 | 26 |
| xx2 | 26 | 58045 | 24154 | 10110 | 8 |
| script | 5 | 15530 | 7649 | 7253 | 0 |
| title | 23 | 20395 | 8866 | 5862 | 1 |
| boss7 | 22 | 39998 | 6411 | 5083 | 2 |
| scrcmd | 97 | 16368 | 5397 | 4584 | 22 |
| textsub | 21 | 4723 | 3719 | 3472 | 9 |
| motion | 32 | 13016 | 7028 | 3235 | 4 |
| boss3 | 14 | 58762 | 5168 | 2908 | 2 |
| enemy7 | 11 | 18979 | 5657 | 2892 | 2 |
| menu2 | 58 | 47167 | 7859 | 2803 | 1 |
| skybox | 39 | 13019 | 3001 | 2746 | 6 |
| ini | 53 | 11933 | 2878 | 2645 | 12 |
| scndata | 19 | 7136 | 2803 | 2626 | 1 |
| scene | 16 | 9447 | 2597 | 2542 | 3 |
| boss4 | 18 | 37374 | 3102 | 2430 | 2 |
| input | 37 | 9024 | 2485 | 2297 | 4 |
| d3denum | 18 | 5904 | 2193 | 2193 | 7 |
| cpu | 13 | 3965 | 2123 | 2093 | 2 |

Functions, most left first:

| function | left | why it is left |
|---|---|---|
| `yscript_run` | 7073 | 4869: cases of funcids no shipped script calls; 1221: the interpreter's own paths; 983: cases scripts do call |
| `yxx_proj_update` | 4838 | behaviours no spawner was found for (below) |
| `yboss7_update` | 3795 | Galbalan's: not attributed |
| `yxx_pic_draw` | 3381 | off 4:3 with event pictures: two wide plays ready (below) |
| `title_extra` | 2572 | Steam's leaderboard pages |
| `yen_ai81` | 2052 | state 81 is on no map (`ysf-enemy-states.tsv`) |
| `yboss4_update`, `yboss3_think` | 1791, 1613 | attacks no fight drew; not attributed |
| `xx_ribbon_update` | 1759 | no maker (below) |
| `ypl_status_add` | 1732 | no hit carries status bits (below) |
| `transition_draw` | 1575 | funcid 225 |
| `ytextsub_load` | 1468 | ini `TextFilter_Dictionary` (below) |
| `xx_blow_update`, `xx_glow_update`, `yxx_mist29_update` | 1458, 1364, 1287 | motion funcid 10; funcids 268, 282 |
| `wndzzz_update` | 1433 | Steam's board rows |
| `cpu_caches`, `os_identify` | 1198, 1108 | the start-up's CPU and Windows identification: one machine |
| `ysky_layers`, `xx_ripples_update`, `xx_climb_update`, `xx_mirror_update`, `xx_wakes_update` | 1190, 1182, 982, 927, 797 | funcids 281, 283, 250, 258, 251 |
| `ym_book_fill` | 1127 | picture-book pages: needs a save with the entries |
| `yscript_start`, `mot_step` | 1113, 1079 | not attributed (much of it: error paths, motion funcids no `.ASO` uses) |

## Unreachable by play, with the evidence

- **Script funcids no shipped `.XSO` calls** (all 1,767 walked; `docs/findings/ysf-script-funcs.md`), and whose maker has no other caller (`show.py --xrefs`): 225 (`transition_draw`), 250 (climb), 251 (wakes),
  258 (mirror, sub 26), 268 (`yxx_sub9`: the glow, sub 9), 281 (`ysky_layers`), 282 (mist 29), 283 (ripples). With `yscript_run`'s cases: ~17 kB.
- **Motion funcid 10 is in no `.ASO`** (`reach.motion_calls`): `mot_object` is its only caller of `xx_blow_setup` / `xx_wade_setup`: blow, wade, `mot_object`, 3.5 kB.
- **`ypl_status_add`**: from a hit's status byte or the worn equipment's flags 1 / 2. Status byte: every `.ASO` attack has d10 = 0; `hit_start`'s other callers push 0 or an effect's +0x180, which is
  `fx_spawn`'s k = 0 in all 109 calls of the port. Equipment flags: the accessories give 0x100 .. 0x8000 only (`ps_equip_fx`'s table), nothing else stores bit 1 or 2.
- **`xx_ribbon_update`** (sub 0x15): no constant store of that sub anywhere in the exe (Ys VI's maker is actor kind 49). The weakest of these: a sub passed in a variable would not show.
- **Steam's** (`title_extra`'s boards, `ytitle_ach`, `ytitle_ta_story`): whited out under rhost.
- **Hardware and errors**: joystick (`input_pad`), 16-bit colour, other display adapters (`d3denum`), another CPU (`gcpu`), `rt_error` / crash report, Steam Cloud arms of the record writers.

## Left, reachable or not known

- **Projectile behaviours** 4, 6, 10..23, 36, 37 (ranges of the jump table 0x500aa8): no fight, map or scene spawned one; constants in the C pass 0..3, 5, 8, 9, 26, 29..39, the motions' data 0, 2, 7, 8, 25..27.
- **Wide event pictures** (~3.5 kB, `yxx_pic_draw`, `dialog_draw`): traces in `$DIORAMA_EPHE/unrun2/ready/` (`wide-epilogue`, `wide-event-pictures`): bless, gates, `site/plays.tsv`. The second ran pure = hybrid.
- **Text filter** (`ytextsub_load`, `items_*`; 3.5 kB): `newgame-boot` + ini `[game] TextFilter_Dictionary = xrelease/music/bgmdef.txt`, `TextFilter_Delimiter = ","` (with quotes). Pure = hybrid in the D3D stream
  and all of the state but one dword: `_mbstok`'s saved position in the CRT's per-thread block, a dead stack address that the port rebuilds from retail's ESP only when retail calls it (`g_ytextsub_esp`;
  0x20000030 = 0x58fff7b0 pure, 0xffffff98 hybrid). Not filed: the standalone gate compares the state.
- Attacks of bosses 3, 4, 7 and 5 that a random player with a held boss does not draw; the book's pages (`ym_book_fill`), the shop's `ysh_open` states.

## How code was reached (tools)

- `tools/drive/longfight.py`: a boss row of the developers' menu + a random player. `--zoos N,..` warps to any map index (the tour). Seeds 5..11 hold the boss low from the start: a later act switches at a
  fixed HP (Galbalan: act 1 under 2/3, act 2 at 1,000), which the thirds of seeds 1..4 never reached. In act 2 Adol falls and the game ends.
- `tools/drive/bossrush.py`: the whole rush, each boss put to 0, places read from dumps (`--diff 2`: Nightmare, ends in Berhardt: `long-boss-rush`). Berhardt's fight uses three enemies' AI (6.9 kB).
- The developers' menu rows with a 16:9 ini line added reach the off-4:3 code.
- The story's best time (`record.ta2`) is written by an ending after a long enough play: poke 0x5c5728 (play time, 60ths), 0x5c5724 = 0.

## Read against the disassembly

Read, no error: `boss8` (set-up, end, idle 0x4b1bc0, 0x4b1360: no play and no altered call enters these two), `mesh_update`'s effects 0x7D / 0x7E at `f_0002` .. `f_0011` and its blob shadows (0x4b49d1 .. 0x4b4ca6),
`yen_keep_out`, `ygame_over` (map 142's three voices), `yxx_proj_setup`, sub 22 / 23 / 24's set-ups, `ym_book_fill`, GoBoss8's set-up and update, `yen_ai81`, `yen_rise_after`, `ysky_layers`, `yboss_cmd`'s last two arms,
`mot_cut` (motions 16, 17), `yscript_run`'s unrun funcids and opcodes, the wakes' / climb's / ribbon's / mirror's / glob's / ripples' / wade's / blow's / line's set-ups and updates. `mot_step`, `mot_frames`: against Ys VI's twin
only (`twindiff.py`). **Not read**: `wndzzz_update`'s board rows, the start-up. Errors reading and altered calls found earlier: the commits (homing shot's hit, Galbalan's hands under a script, key handler, a
script file with no entries, sub 9's textures, `actor_init` kinds 71..73, `ypl_magic_kind`).
