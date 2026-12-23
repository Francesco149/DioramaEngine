# Felghana: what no scenario has entered

Measured, not remembered: `DE_ED=ysf python3 tools/rhost/rhost.py coverage -j 3 --target farm` (~2 min), then `python3
tools/xgame/unrun.py [UNION..] [--area A..] [--callers]`. Several unions merge.

2026-12-23 (after leg-22): **351 of 1850** game functions never entered (140,667 of 1,180,745 bytes; crt, platform left out;
190 of them ported). After leg-20: 358 (148,690). Before the time attack, title and Elderm scenarios: 464 (352,209 bytes).

**Time attack = every boss from the title** (ini `[game] GameClearFlag=3`, + `GameClearFlagNightMare=1`,
`GameClearFlagEasy=3`; scenarios `ta-ligaty`, `ta-bosses`, `title-difficulty`): no campaign needed for boss code.

## Monsters and bosses (by far the most bytes)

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
