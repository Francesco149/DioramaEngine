# Felghana — script functions no scenario has run

Generated: `python3 tools/formats/ysf_script_funcs.py BATCH --write` (BATCH = a `pb hybrid` over all scenarios; the port counts, `g_yscript_ran`). 1,767 shipped scripts call 145 funcids; **143 run by the 73 scenarios, 2 never**. Altered calls cannot reach these: the interpreter opens windows, maps and music mid-call, and its cases need operands of the script's own.

Scripts: those with the fewest others first are the cheapest way in. `case` = the first line of its body in `src/ysf/script.c`.

| funcid | calls | scripts | where (up to 6) | case |
|---|---|---|---|---|
| 117 | 16 | 11 | S_1000/ADOL_BACK_1 S_1001/MOVE_ADOL_5 S_1100/ADOL_BACK_1 S_1100/ADOL_BACK_2 S_1101/ADOL_BACK_1 S_1000/ADOL_BACK_2 | `s->reg = ysa_near(d[0], &FL(1), FL(4));` |
| 160 | 7 | 3 | S_0150/SELYES_1 S_0200/SELYES_1 S_0110/SELYES | `VAR(0) -= (uint32_t)d[1];` |

Scripts that call the most of them: `MAP\S_10\S_1000\ADOL_BACK_1.XSO` 1, `MAP\S_10\S_1000\ADOL_BACK_2.XSO` 1, `MAP\S_10\S_1000\STOP_ADOL_1.XSO` 1, `MAP\S_10\S_1000\STOP_ADOL_2.XSO` 1, `MAP\S_10\S_1001\MOVE_ADOL_5.XSO` 1, `MAP\S_11\S_1100\ADOL_BACK_1.XSO` 1, `MAP\S_11\S_1100\ADOL_BACK_2.XSO` 1, `MAP\S_11\S_1100\STOP_ADOL_1.XSO` 1, `MAP\S_11\S_1100\STOP_ADOL_2.XSO` 1, `MAP\S_11\S_1101\ADOL_BACK_1.XSO` 1, `MAP\S_11\S_1101\STOP_ADOL_1.XSO` 1, `MAP\S_01\S_0110\SELYES.XSO` 1, `MAP\S_01\S_0150\SELYES_1.XSO` 1, `MAP\S_02\S_0200\SELYES_1.XSO` 1.

In the interpreter, but in no shipped script (dead for the game): 46 47 49 59 70 73 82 88 93 99 101 108 109 120 124 127 140 145 147 151 153 154 156 157 159 161 162 163 164 165 166 167 168 169 170 171 172 173 174 175 176 178 179 180 181 182 184 185 186 187 188 189 190 191 192 193 194 195 196 197 198 199 200 201 202 203 204 205 206 207 208 209 210 211 212 213 214 215 225 226 227 234 235 237 239 243 245 247 250 251 253 255 256 257 258 259 260 267 268 269 270 271 272 273 274 275 276 277 278 279 281 282 283 286 287 288 299 300 301.

Run by one scenario only: 51 (last-boss), 53 (leg-03), 54 (leg-03), 67 (leg-27), 76 (leg-03), 78 (tower-gears), 100 (leg-35), 183 (leg-33), 242 (leg-01), 261 (leg-01).
