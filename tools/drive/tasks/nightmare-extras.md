---
name: nightmare-extras
start: end:leg-06-quatera
steps:
  - loaded on Nightmare: difficulty == 2
  - in map 89 (Undersea Exit) with both kind-26 extras spawned: map == 89 and count(0, s32(o+0x164) == 26) >= 2
  - actors 175 and 176 killed (vars 0x5a / 0x5b set): simi1_kill != 0 and simi2_kill != 0
forbid: []
---
**Probe: difficulty-only spawns** (Hard / Nightmare field content; the corpus fought only bosses above Normal). Script
var 0x59 = the difficulty 0x579c2c (vars base 0x579ac8). Map 89's `S_2508.XSO` (`python3 tools/formats/xso.py --dis
'MAP\S_25\S_2508\S_2508.XSO'`): when Adol enters a trigger it spawns nine kind-71 actors (166..174) and, at difficulty ≥ 1,
actor 175 (kind 26) + script `CheckSimi1Kill` (funcid 270 `sa_alive` — never run by the corpus — sets var 0x5a when 175
dies); at difficulty ≥ 2 also actor 176 + `CheckSimi2Kill` (var 0x5b).

Start: the earliest filed save past the Mythos Path with a route back to map 89 (walkthrough.md: Mythos Path = s_25
"Undersea" 81..91; leg-02-mythos crosses it, leg-03-rimorge ends at Rimorge). E.g. `rd new R --from end:leg-03-rimorge
--save-patch ys6_NN.nacci:difficulty=2` (the slot leg-03 saved; `nacci.py show`; see galba-roa-hard's trace header for the
form). Nightmare hurts: heal, level and gear are what that save has — use healing items, retreat if needed.

Steps: load → confirm difficulty 2 → walk to 89 (rd map) → trigger the spawns → kill 175 and 176 (and the kind-71 wave as
needed) → see vars 0x5a / 0x5b set → leave the map once. If 89 proves unreachable from that save, pick another listed map
whose script spawns difficulty extras (the scan: `S_30\S_3020\BRIDGEENEMY`, `S_50\S_5312\HELPURU`, `S_20\S_2099\
LOCLAZERZAKO`, `S_75\S_7500\LOCFLAMEZAKO`, S_1008 / S_2009 / S_4699 / S_5505 / S_5599 / S_7300 / S_7301 / S_7500 / S_7599)
and report why.

Report: run name, frames, step frames, what spawned (kinds, HP), named state, tool gaps.
