# Felghana — script functions no scenario has run

Generated: `python3 tools/formats/ysf_script_funcs.py BATCH --write` (BATCH = a `pb hybrid` over all scenarios; the port counts, `g_yscript_ran`). 1,767 shipped scripts call 145 funcids; **129 run by the 23 scenarios, 16 never**. Altered calls cannot reach these: the interpreter opens windows, maps and music mid-call, and its cases need operands of the script's own.

Scripts: those with the fewest others first are the cheapest way in. `case` = the first line of its body in `src/ysf/script.c`.

| funcid | calls | scripts | where (up to 6) | case |
|---|---|---|---|---|
| 38 | 8 | 8 | S_1112/EV_GIRUN S_1112/GETMAGIC S_1112/GIRUN S_3399/FLAG_INV S_3599/FLAG_INV S_6299/FLAG_INV | `if (*G.new_game > 0) G.equip[0] = d[0];` |
| 51 | 9 | 5 | S_5699/BATTLEEND S_5699/EVENT_2 S_6298/GOOD_BY S_6298/LASTBATTLE_EV S_5699/S_5699 | `ysa_coll80(d[0], d[1]);` |
| 63 | 25 | 25 | S_5003/IRONBALL_00SE S_5003/IRONBALL_04SE S_5003/IRONBALL_07SE S_6101/ROLL_EDGE2_00 S_6101/ROLL_EDGE2_01 S_6101/ROLL_EDGE_00 | `gs_play_at(d[0], &FL(1));` |
| 67 | 22 | 1 | S_4598/AFTER_BOSS | `if (*G.play_effect) ybank_volume(d[0], d[1], d[2]);` |
| 78 | 75 | 75 | S_5400/GEAR_00 S_5400/GEAR_01 S_5400/GEAR_02 S_5400/GEAR_03 S_5400/GEAR_04 S_5400/GEAR_05 | `ysm_408(STR(0), FL(1), FL(2), FL(3));` |
| 100 | 6 | 6 | S_1002/CANCELL S_2003/CANCELL S_5200/CANCELL00 S_5200/CANCELL01 S_5200/CANCELL02 S_5400/CANCELL | `WAIT(no_window());` |
| 117 | 16 | 11 | S_1000/ADOL_BACK_1 S_1001/MOVE_ADOL_5 S_1100/ADOL_BACK_1 S_1100/ADOL_BACK_2 S_1101/ADOL_BACK_1 S_1000/ADOL_BACK_2 | `s->reg = ysa_near(d[0], &FL(1), FL(4));` |
| 160 | 7 | 3 | S_0150/SELYES_1 S_0200/SELYES_1 S_0110/SELYES | `VAR(0) -= (uint32_t)d[1];` |
| 183 | 2 | 1 | S_5109/S_5109 | `s->reg = yitem_worn(d[0]);` |
| 236 | 3 | 3 | S_4099/CIRCULATEFLY1 S_4099/CIRCULATEFLY2 S_4099/CIRCULATEFLY3 | `ysa_walk3_to(d[0], (const uint32_t *)d + 1, FL(4), FL(5));` |
| 240 | 62 | 32 | S_1112/CHES1 S_1112/CHES2 S_1112/DETHFOL S_1112/DURAN1 S_1112/DURAN2 S_1112/ELF | `pl_level_set((uint32_t)d[0]); G.hp[1] = f32(G.hp[0]); stats_to_player();` |
| 241 | 1116 | 32 | S_1112/CHES1 S_1112/CHES2 S_1112/DETHFOL S_1112/DURAN1 S_1112/DURAN2 S_1112/ELF | `G.level[d[0]] = d[1]; *G.dirty \|= 0x10u; ps_update(); stats_to_player();` |
| 248 | 6 | 2 | S_1000/S_1000 S_4009/DOGI_HARMED | `K.blood(&FL(0), 5, 0xff550a00u, 24, 1.3f, 1.8f, 1.25f, 1, 0);` |
| 262 | 14 | 10 | S_5401/BUCKET_RELAY_00 S_5401/BUCKET_RELAY_01 S_5404/BUCKET_RELAY_00 S_5404/BUCKET_RELAY_01 S_5301/BUCKET_00 S_5301/BUCKET_01 | `s->reg = ysm_in_box(STR(0), FL(1), FL(2), FL(3), FL(4), FL(5), FL(6));` |
| 291 | 5 | 5 | S_4006/SNOW_DROP S_4007/SNOW_DROP S_4008/SNOW_DROP S_4009/SNOW_DROP MAP/S_TEST0/SNOW_DROP | `if ((x = xx_make())) xx_plain(x, 31, (*G.player)->pos, d[0]);` |
| 293 | 152 | 12 | S_4513/S_4513 S_4509/S_4509 S_4505/S_4505 S_4512/S_4512 S_4501/S_4501 S_4502/S_4502 | `if ((x = xx_make())) { uint32_t r[6]; memcpy(r, d, sizeof r); K.xx_293(x, r); }` |

Scripts that call the most of them: `MAP\S_11\S_1112\GIRUN.XSO` 3, `MAP\S_33\S_3399\FLAG_INV.XSO` 3, `MAP\S_35\S_3599\FLAG_INV.XSO` 3, `MAP\S_62\S_6299\FLAG_INV.XSO` 3, `MAP\S_TEST0\S_TEST0.XSO` 3, `MAP\S_TEST1\S_TEST1.XSO` 3, `MAP\S_11\S_1112\CHES1.XSO` 2, `MAP\S_11\S_1112\CHES2.XSO` 2, `MAP\S_11\S_1112\DETHFOL.XSO` 2, `MAP\S_11\S_1112\DURAN1.XSO` 2, `MAP\S_11\S_1112\DURAN2.XSO` 2, `MAP\S_11\S_1112\ELF.XSO` 2, `MAP\S_11\S_1112\GARLAND2.XSO` 2, `MAP\S_11\S_1112\GILDIUS.XSO` 2, `MAP\S_11\S_1112\GYAL.XSO` 2, `MAP\S_11\S_1112\INUDOG.XSO` 2, `MAP\S_11\S_1112\ISHTAR.XSO` 2, `MAP\S_11\S_1112\JILLDEW.XSO` 2, `MAP\S_11\S_1112\LASTBOSS.XSO` 2, `MAP\S_11\S_1112\RIGATY.XSO` 2, `MAP\S_20\S_2099\FLAG_INV.XSO` 2, `MAP\S_20\S_2199\FLAG_INV.XSO` 2, `MAP\S_25\S_2599\FLAG_INV.XSO` 2, `MAP\S_36\S_3699\FLAG_INV.XSO` 2, `MAP\S_40\S_4099\FLAG_INV.XSO` 2.

In the interpreter, but in no shipped script (dead for the game): 46 47 49 59 70 73 82 88 93 99 101 108 109 120 124 127 140 145 147 151 153 154 156 157 159 161 162 163 164 165 166 167 168 169 170 171 172 173 174 175 176 178 179 180 181 182 184 185 186 187 188 189 190 191 192 193 194 195 196 197 198 199 200 201 202 203 204 205 206 207 208 209 210 211 212 213 214 215 225 226 227 234 235 237 239 243 245 247 250 251 253 255 256 257 258 259 260 267 268 269 270 271 272 273 274 275 276 277 278 279 281 282 283 286 287 288 299 300 301.

Run by one scenario only: 48 (leg-16), 53 (leg-03), 54 (leg-03), 76 (leg-03), 77 (leg-03), 92 (leg-16), 94 (leg-16), 104 (leg-01), 131 (leg-08), 222 (leg-12), 242 (leg-01), 246 (leg-16), 254 (leg-08), 261 (leg-01).
