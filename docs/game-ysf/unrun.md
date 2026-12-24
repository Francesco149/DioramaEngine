# Felghana: what no scenario has entered

Measured, not remembered: `DE_ED=ysf python3 tools/rhost/rhost.py coverage -j 3 --target farm` (~2 min), then `python3
tools/xgame/unrun.py [UNION..] [--area A..] [--callers]`. Several unions merge.

2026-12-24 (after leg-37 and the plays from the developers' menu): **261 of 1850** game functions never entered (72,656 of 1,180,745 bytes; crt, platform left out;
231 of them ported). After leg-22: 351 (140,667). After leg-20: 358 (148,690). Before the time attack, title and Elderm scenarios: 464 (352,209 bytes).

**Time attack = every boss from the title** (ini `[game] GameClearFlag=3`, + `GameClearFlagNightMare=1`,
`GameClearFlagEasy=3`; scenarios `ta-ligaty`, `ta-bosses`, `title-difficulty`): no campaign needed for boss code.

## Monsters and bosses (by far the most bytes)

Every row of the developers' event menu was run once (`docs/ysf-port/probes.md`), and five are filed. What they added: `boss8` (0x4b13a0 .. 0x4b2520) is the seal after Galbalan (`last-boss`; only 1 of its 10 left);
monsters of kinds 39, 72, 83, the gears (`ysm_408`), `actor_gauge_draw`, `yen_trio_strike`. The table below is the state after leg-22 and overstates: regenerate with the command above.

Placement = `CAST_Mxxx` in a map's `.SCT`; AI = state `rec+0x64` of the kind record (0x42e310's table); M100.. = state 3..

| never run | maps | how a player gets there |
|---|---|---|
| M320, M340, M360-M380 (M310, M350 run: leg-21) | 4000-4013 (M360), 4500-4513 (M320 M370 M380) | Elderm Mountains past `S_4099`, walkthrough leg 9 (next; M340 only in 9006) |
| M530, M550, M560, M600, M640, M650 | 4505-4513, 5xxx, 6101-6102 | later |
| M390-M490, M510 | 5001-5404 | castle and clock tower |
| M800-M900 (M880, M890 run), state81, state84 | 1100-1103 (M860 run), 4003 (M870), 5103-5500, 6101-6106 | late game |
| what is left of boss4, boss7 (6 each), boss8 (7/10, 4.3 kB) | arenas `S_xx99` | the parts no time-attack fight reached (boss8: whose it is is not known) |

## The rest, by how a player gets there

| group (areas) | how |
|---|---|
| `ytitle_ta_story`, `ytitle_ach` | rows "View Steam Leaderboards" / Achievements: Steam's, whited out under rhost: unreachable |
| 0x4df870, 0x4e23a0, `ta2_records_save` (title, scndata) | a finished boss rush (or a time attack variant not played) |
| sky (sky_new, `ysky_*`, 0x4be6e0..0x4bf180) | only `S_BATTLE0`, `S_HIDDEN0`, `S_TEST5` have a sky record in their `.SOB`: not the campaign; Boss Rush uses the story arenas, so it does not reach them either |
| xx1 / xx2 effect updaters (ribbon, glow, mirror, wakes, ripples, shade), 0x4f1640 | script-set effects of later maps; `xx_blow` / `xx_wade`: a motion's object in water / on snow |
| `ywnd_text` + `yvoice_stop` (funcid 80 / 81) | 329 scripts; e.g. using an item that cannot be used (`S_NOTUSEITEM`), townspeople's further talks |
| `ybank_volume`, `ycmd_bank_volume` (funcid 67) | one script: `S_4598:AFTER_BOSS` (after Ligaty) |
| `ysm_408`, `ysm_in_box` | clock tower gears `S_54xx:GEAR_*`, buckets `S_5301` / `S_5401` |
| `ysa_near` | the "turn back" scripts of roads 1000 / 1100.. (`STOP_ADOL_*`): walk on where the story does not allow |
| `ysa_coll80`, `ysa_walk3_to` | `S_5699` / `S_6298` endings; `S_4099:CIRCULATEFLY*` (Ligaty) |
| the other `ysa_*`, `ysm_near`, `ysm_node_fx`, `ywnd_opening` / `_dialog`, `yscene_chain`, `ymap_sbe`, `yclip_set` | no script of the data calls their funcid: unreachable by play |
| `ypl_status_add` | a monster's hit with status bits (`ghit_src` +0x143), or worn gear with `eq_flags` 1 / 2 |
| `yactor_die1` 0x432220, player_live1 0x439030 | state-1 (scripted) actors dying / living |
| textsub, stl, ini, corefile, `rt_error`, crash_report | text-substitution lists and error paths: not by play |
| input_pad / pad_enum / stick, coreimg img16, movie mv_cf, `rs_fit` | a joystick, 16-bit colour, narrow text: not under rhost |
| transition_draw 0x427510, cursor_draw 0x419ee0, actor_gauge_draw 0x43a220, hud_time 0x428800 | by pointer; hud_time = a timer on screen (time attack) |

## After the long fights (2026-12-24)

Bytes of ported functions' blocks no run entered: **322,869 before → 216,161** after 426 long fights (`docs/ysf-port/probes.md`); the eight filed `long-*` keep 80 kB
of the 107 kB. The tables below are from before them: their boss and enemy rows overstate.

## Blocks inside the ported functions (2026-12-23, 51 filed plays)

`tools/port/blocks.py` (its docstring: list, coverage run, map, top, show): 1,805 functions, 44,626 blocks. **346,263 of 1,139,164 bytes never entered by a filed play**, 95,057 of them
compared equal in altered calls whose batch is still on disk; 251,206 left. *left* overstates where the probe plays' batches are deleted: boss 3, 4, 5, 7, xx1, xx2 and the enemies were proven by probes
(their commits). Areas from 2,000 bytes left; crt and platform left out:

| area | functions | bytes | never entered | left after altered calls | functions never entered whole |
|---|---|---|---|---|---|
| all | 1805 | 1139164 | 346263 | 251206 | 286 |
| boss7 | 22 | 39998 | 22774 | 22754 | 5 |
| xx1 | 82 | 65950 | 22379 | 21176 | 28 |
| boss5 | 15 | 34966 | 19814 | 12746 | 1 |
| enemy6 | 17 | 24896 | 20561 | 9107 | 13 |
| enemy4 | 23 | 45388 | 11171 | 8941 | 5 |
| script | 5 | 15530 | 8014 | 8014 | 0 |
| boss3 | 14 | 58762 | 19149 | 7966 | 2 |
| enemy7 | 11 | 18979 | 15869 | 7589 | 6 |
| enemy5 | 15 | 50355 | 8670 | 7459 | 0 |
| boss4 | 18 | 37374 | 7581 | 7005 | 2 |
| xx2 | 22 | 21112 | 7135 | 6933 | 7 |
| title | 23 | 20395 | 9258 | 6580 | 2 |
| enemy3 | 38 | 34407 | 15190 | 6315 | 14 |
| scrcmd | 97 | 16368 | 6169 | 5768 | 28 |
| skybox | 39 | 13019 | 5147 | 5006 | 10 |
| geom | 11 | 8472 | 4613 | 4613 | 3 |
| enemy2 | 38 | 41029 | 11787 | 4324 | 8 |
| boss8 | 10 | 4850 | 4483 | 4268 | 7 |
| menu2 | 58 | 47167 | 8315 | 3947 | 1 |
| input | 37 | 9024 | 3922 | 3922 | 8 |
| motion | 32 | 13016 | 7074 | 3798 | 4 |
| textsub | 21 | 4723 | 3719 | 3719 | 9 |
| ini | 52 | 11818 | 3605 | 3605 | 11 |
| scndata | 19 | 7136 | 3737 | 3602 | 3 |
| scene | 16 | 9447 | 2742 | 2687 | 3 |
| d3dcore | 15 | 5646 | 2452 | 2452 | 1 |
| corefile | 24 | 4492 | 2398 | 2398 | 9 |
| engcfg | 8 | 8590 | 2312 | 2312 | 1 |
| enemy1 | 28 | 29817 | 2872 | 2287 | 0 |
| zinflate | 21 | 9787 | 2270 | 2270 | 0 |
| rtext | 36 | 11317 | 2251 | 2251 | 4 |
| menu1 | 32 | 32543 | 3661 | 2214 | 0 |
| d3denum | 18 | 5904 | 2193 | 2193 | 7 |
| cache | 41 | 6131 | 2157 | 2157 | 6 |
| cpu | 13 | 3965 | 2123 | 2123 | 2 |
| ogg | 35 | 6458 | 2083 | 2083 | 6 |
| wndproc | 3 | 2683 | 2063 | 2063 | 1 |
| shop | 25 | 19987 | 5064 | 2003 | 0 |

**The nets over the whole port (2026-12-23 evening, 1,814 functions, 53 plays):** 369,491 bytes never entered, 224,153 left after the altered calls on disk (before: 274,984 of the same 369,491). Functions a play calls: 1,317; with
altered calls compared (batches on disk) 1,283 (before: 770). Left, most first: xx1 18.6 KB, xx2 16.1, boss7 15.3, boss5 11.5, enemy6 8.7, script 7.6, enemy7 7.6, boss3 7.5, boss4 6.7, title 6.5 (Steam's boards), enemy4 6.2.
Errors they found: the homing shot's hit (0x4e61f0: a NULL constant, a crash), the seventh boss's hands under a script's command (0x4ab4c0), the key handler (0x40928c, found by a play at the same time), a script file with no entries (0x4b6442).
Read again too, no error: `ysh_qty_step`, `ysh_cmd_step`, `sh_qty`, `ym_flags_step`, `yscript_start` (its 31 names compared by a script), `ysky_setup`, `ytextsub_load`, `ykey_down`, `title_extra` with its board page, the wakes' / climb's / ribbon's / mirror's /
glob's / ripples' / wade's / blow's / line's set-ups and updates. `rs_select`: its never-entered blocks equal Ys VI's twin (`twindiff.py`), `mdl_dds_texture` too but for its returns.
Still only read: `mdl_dds_texture`, the ribbon, wakes (retail faults: no map s_05\s_0551), climb; the start-up, `reg_dword`, the cpu, a joystick, the platform's DLL paths.

**Read again from the disassembly** (~26 KB): `yscript_run` (every never-run funcid and opcode), `yxx_proj_setup`, sub 9 / 22 / 23 / 24's set-ups, `actor_init`, `ypl_status_add`, `ypl_auras`, `ym_book_fill`,
GoBoss8's set-up and update, `yen_ai81`, `yen_rise_after`, `ysky_layers`, `yboss_cmd` (its last two arms), `mot_cut` (motions 16, 17). Errors: sub 9's two textures (Ys VI's indices), `actor_init`'s kinds 71 .. 73 (a jump
past the difficulty's test); a third by altered calls: `ypl_magic_kind` (items 0x4b .. 0x4d). `mot_step`, `mot_frames`: against Ys VI's twin only (`twindiff.py`).
**Not read again**: `wndzzz_update`'s board rows, the start-up.
`ymesh_setup` 0x4b3e40's one altered call of leg-26 (0x20a218e0 a0>3): closed, the bench's: a dump at frame 798 shows a freed 0x1c0 block there, the byte is the link of `rh_heap.c`'s free list
(0x20a21aa0 made 0x20a21a03), the next block lay misaligned over a live one.

**2026-12-24, the nets again with the new plays** (leg-33 .. leg-38, `last-boss`, `epilogue`, `epilogue-cleared`, `tower-gears`, `escort`, `boss-test-ligaty`, the keys, voices off, `alt-enter`; 92 plays, 1,814 functions):
322,869 of 1,177,143 bytes never entered, **187,365 left** after altered calls (before: 369,491 / 224,153). Of the 1,467 blocks only these plays enter 1,159 compared on altered states. 255 functions, 771,076 attempts,
708,718 compared, every play ends as its pure run, **no port error**; `perturb_verdicts.tsv` has each divergence. Left, most first: `yboss7_update` 10.5 KB, `yboss5_update` 10.1, `yxx_proj_update` 8.8, `yscript_run` 7.1,
`yboss4_update` 6.1, `yboss3_think` 4.8, `yboss7_think` 3.5, `yxx_pic_draw` 3.4; functions no play enters whole: `yen_ai84` 2.4, `yen_ai81` 2.1, the ribbon 1.8, `ypl_status_add` 1.7, `transition_draw` 1.6, blow, glow, mist 29.
Read against the disassembly, no error: `boss8` (set-up, end, idle 0x4b1bc0, 0x4b1360: no play and no altered call enters these two; what is left of update), `mesh_update`'s effects 0x7D / 0x7E at `f_0002` .. `f_0011` and its
blob shadows (0x4b49d1 .. 0x4b4ca6), `yen_keep_out`, `ygame_over` (map 142's three voices). Not judged by altered calls: `ykey_down` 0x408c70, `yxx_mark_setup` 0x4eaf80 (never hooked there; plays, hybrid).
