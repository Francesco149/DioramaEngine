# Felghana: what no scenario has entered

Measured, not remembered: `DE_ED=ysf python3 tools/rhost/rhost.py coverage -j 3 --target farm` (~2 min), then `python3
tools/xgame/unrun.py [--area A..] [--callers]`. 2026-12-23, 28 scenarios (leg-01..19 + side): **464 of 1850** game functions
never entered (352,209 of 1,180,745 bytes; crt, platform left out; 206 of them ported).

## Monsters and bosses (by far the most bytes)

Placement = `CAST_Mxxx` in a map's `.SCT`; AI = state `rec+0x64` of the kind record (0x42e310's table); M100.. = state 3..

| never run | maps | how a player gets there |
|---|---|---|
| M300-M380, M520, M550 | 4000-4013 (M300 M330 M350 M360 M520), 4500-4513 (M310 M320 M370 M380 M520 M550) | Elderm Mountains, walkthrough leg 8 (next) |
| M530, M570 (AI), M600, M640, M650, M670-M690 | 3xxx / 45xx / 5xxx | see `--callers`; M530 4505-4513 |
| M390-M490, M510 | 5001-5404 | castle and clock tower |
| M740, M750, M770, M780, M800-M900 | 5xxx-6xxx, 1100-1103 (M860) | late game; 1100-1103 = the night roads |
| boss4 (19/19), boss5 (15/16), boss7 (23/23), boss8 (7/10) | arenas `S_xx99` | Ligaty (S_4099) on: the bosses after Istersiva |

## The rest, by how a player gets there

| group (areas) | how |
|---|---|
| `ytitle_diff1/3/4/5`, `ytitle_back` (skybox) | title: New Game, another difficulty; Cancel |
| `ytitle_ta`, `ytitle_ta_story`, `ytitle_ach`; title_extra 0x4e0b80, ta_end 0x4e2290.., ta*_records_save (title, scndata) | title: Time Attack (both), Achievements; a finished time attack saves records |
| GoWndZzz 0x4df720.. 0x4dfa10 (title) | the screens behind title_extra's caller; ending / credits unverified |
| sky (sky_new, `ysky_*`, 0x4be6e0..0x4bf180) | only `S_BATTLE0`, `S_HIDDEN0`, `S_TEST5` have a sky record in their `.SOB`: not the campaign (boss rush?) |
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
