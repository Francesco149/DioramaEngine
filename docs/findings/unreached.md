# Ported functions no scenario has run (Ys VI)

2026-12-22. Function coverage of pure retail over every filed scenario + ~150 one-time sweeps. Game functions only: **114** of 2,474 ported
ones, 14,106 bytes. None is open: each row has its reason below.

**What holds:** every ported function that the shipped game can call on the reference machine has run under rhost with the port in retail's place and
ended like retail. What that does not say:
- *Function*, not path: 5,723 of 32,074 basic blocks have never run (error exits, rare branches, other hardware), not looked at one by one.
- The reference machine: class H and X need another card, sound card or Windows, or a second program.
- Class E needs an exception (the error scenarios reach the handlers, not these unwinding steps).
- The settings: every play runs a normal installation's (the four vertex shader options on, 32-bit, compressed textures:
  `tools/rhost/ys6_win.ini`, since 2026-12-22; before, off); `noshader-leg-08` / `-17b` keep the options-off branches.
  `[debug] NoInitializeGameCtrl` and `[kernel] Don'tUseMutex` only a hand edit can set.

| class | functions | bytes | meaning |
|---|---|---|---|
| A | 6 | 437 | dead: no call to it in the exe and its address nowhere in it |
| B | 5 | 386 | dead: called only from this list |
| D | 29 | 2737 | dead: the exe's own code never lets the call happen (the reason names it) |
| N | 18 | 2056 | the shipped data never asks for it (`reach.py`, or the reason) |
| F | 24 | 2645 | a script function no shipped .XSO calls, or only one of an unreachable map |
| S | 8 | 1888 | an actor state nothing makes |
| T | 4 | 2573 | test map only |
| E | 11 | 495 | an exception or a CRT failure on its way: only with a failed allocation, or a missing / corrupt file |
| H | 7 | 752 | other hardware or another Windows: an answer the reference machine does not give |
| X | 2 | 137 | outside the port or the host (Steam, the config tool) |

**The data side is a program:** `python3 tools/formats/reach.py --check` re-derives from the archives: the map graph (exits `.SEN`, funcids 49 / 56 / 75 /
226, the scene list's +0x84, the exe's map strings), the functions of every `.XSO` and `.ASO`, the kinds of every `.SCT` and funcid 110, exit kinds, text
tags, the decoder's class ids. By hand: `SPAWNED` (the kinds the exe's spawner calls pass: 0x453e80, 0x453bf0, 0x449d20; the thrown eggs
0x458638 / 0x45e7d8 hatch 27 31 41 55, 0x4746ec 37) and the code reasons of D, E, H. That walk was wrong once (kind 61, scenario
`enemy-rare-moth`: a spawner drops it), which is why the spawners are in it now.

Corrected 2026-12-22: 0x499a80, 0x4ee040, 0x4f8be1, 0x521850 stood here as dead / open; IDA lists no function there, so coverage had no
breakpoint. With one they run (`quit-title`).

| VA | function | bytes | class | reason |
|---|---|---|---|---|
| `0x401170` | `file_ctor` | 27 | A | no call to it in the exe, its address nowhere in it |
| `0x401190` | `file_vdtor` | 30 | D | a File slot (0x52bdc0): every File object is a local (24 places), every File method on them is called directly |
| `0x4021b0` | `mot_shift` | 20 | N | a shift in a script or motion (funcids 174..176, 181, 206..208, 213): in no shipped .XSO and no .ASO |
| `0x403440` | `mot_dust` | 23 | N | motion function 22: in none of the 146 shipped .ASO |
| `0x4035e0` | `mot_fx_b` | 115 | N | motion function 29: in none of the 146 shipped .ASO |
| `0x403a60` | `ForwardToHandler_403A60` | 16 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x409620` | `MyString__Tidy_409620` | 38 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor (its other 4 callers are Steam's, not ported) |
| `0x409f70` | `DestroyItem56_stdcall_409F70` | 35 | E | the insert's catch (...) blocks (0x4ca9ab, 0x4ca9da, 0x4caace: destroy, delete, rethrow), and the copy-assignment 0x4cab70 nothing live calls |
| `0x40cf50` | `crandom_next_40CF50` | 75 | A | no call to it in the exe, its address nowhere in it |
| `0x426380` | `mv_cf_take` | 199 | N | the game asks release\xvid.ax for the class `divx`; the shipped filter's factory has only `xvid` (0x426640: DllGetClassObject fails) |
| `0x426520` | `mv_cf_from` | 130 | N | the game asks release\xvid.ax for the class `divx`; the shipped filter's factory has only `xvid` (0x426640: DllGetClassObject fails) |
| `0x426dc0` | `fx_move_set` | 78 | B | its only callers are in this list: 0x491190 |
| `0x436470` | `Forward_436470` | 16 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x437220` | `sub_437220` | 532 | D | 0x48fe50 sweeps with a radius only when +0x254 ≠ 0; its one setter 0x48fb00 is called once, with 0.0 (0x42a58e) |
| `0x43d560` | `clip_set` | 39 | F | script function 47: in no shipped script |
| `0x43f980` | `map_sbe` | 315 | F | script function 46: in no shipped script |
| `0x442af0` | `transition_draw` | 1422 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x443350` | `se_cmd7` | 15 | F | script function 67: in no shipped script |
| `0x443e10` | `sa_se` | 154 | F | script function 64: only in `S_HIDDEN0`, a map nothing leads to |
| `0x4458a0` | `light_amb_set` | 182 | F | script function 54: in no shipped script |
| `0x446d10` | `light_dir_set` | 126 | F | script function 53: in no shipped script |
| `0x452680` | `player_live1` | 163 | N | the player in actor state 1 / 73: the player is always made from CAST_ADOL (0x43f4a0, funcid 110 kind 13), whose state is 0 |
| `0x456a80` | `actor_shell` | 236 | S | actor state 6: only kind 17 CAST_M130 has it; no .SCT, script (funcid 110) or spawner (`SPAWNED` in reach.py) makes one |
| `0x456c70` | `actor_shell` | 236 | S | actor state 34: only kind 45 CAST_M410 has it; no .SCT, script (funcid 110) or spawner (`SPAWNED` in reach.py) makes one |
| `0x456d60` | `actor_shell` | 236 | S | actor state 43: only kind 54 CAST_M500 has it; no .SCT, script (funcid 110) or spawner (`SPAWNED` in reach.py) makes one |
| `0x456f50` | `actor_shell` | 236 | S | actor state 53: no kind in CASTINFO has it, the state is always the kind's (0x449d20; kind 163: 73) |
| `0x457040` | `actor_shell` | 236 | S | actor state 54: no kind in CASTINFO has it, the state is always the kind's (0x449d20; kind 163: 73) |
| `0x457130` | `actor_shell` | 236 | S | actor state 56: no kind in CASTINFO has it, the state is always the kind's (0x449d20; kind 163: 73) |
| `0x457220` | `actor_shell` | 236 | S | actor state 57: no kind in CASTINFO has it, the state is always the kind's (0x449d20; kind 163: 73) |
| `0x457310` | `actor_shell` | 236 | S | actor state 58: no kind in CASTINFO has it, the state is always the kind's (0x449d20; kind 163: 73) |
| `0x472a90` | `sub_472A90` | 69 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x478810` | `sub_478810` | 82 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x47dab0` | `sub_47DAB0` | 69 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x47e7f0` | `GoBossCtor_47E7F0` | 75 | A | no call to it in the exe, its address nowhere in it |
| `0x4820e0` | `sub_4820E0` | 72 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x487c90` | `sub_487C90` | 85 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x48ed80` | `Obj48EC__Dispatch_48ED80` | 29 | D | 0x48fe50 sweeps with a radius only when +0x254 ≠ 0; its one setter 0x48fb00 is called once, with 0.0 (0x42a58e) |
| `0x490bc0` | `script_dummy` | 43 | N | an exit of kind 1: none among the 576 of the shipped .SEN (kinds 0 and 2), exits come from nowhere else (0x43b070's one caller) |
| `0x491190` | `fx_moving` | 166 | F | script function 135: only in `S_HIDDEN0`, a map nothing leads to |
| `0x494a00` | `sa_place` | 42 | F | script function 130: in no shipped script |
| `0x494bd0` | `scr_actor_flag10` | 49 | F | script function 124: in no shipped script |
| `0x494d00` | `scr_actor_flag40` | 49 | F | script function 127: in no shipped script |
| `0x494e70` | `sa_solid` | 84 | F | script function 145: in no shipped script |
| `0x494ed0` | `scr_actor_turn` | 30 | F | script function 234: in no shipped script |
| `0x494ef0` | `sa_shot` | 190 | F | script function 237: in no shipped script |
| `0x495060` | `sa_unk394` | 30 | F | script function 255: in no shipped script |
| `0x495a90` | `boss4_cmd` | 25 | N | a command ≠ 0 for the fourth boss (funcid 149 on s_5599): the shipped scripts send it only 0 |
| `0x495b10` | `boss7_moving` | 24 | B | its only callers are in this list: 0x496700 |
| `0x495c00` | `scr_mesh_alpha` | 30 | F | script function 143: in no shipped script |
| `0x496590` | `sm_node_fx` | 199 | F | script function 147: in no shipped script |
| `0x496700` | `sb_idle` | 149 | F | script function 109: in no shipped script |
| `0x496de0` | `scr_wnd_opening` | 156 | F | script function 99: in no shipped script |
| `0x496e80` | `se_done` | 40 | F | script function 104: in no shipped script |
| `0x496fd0` | `scr_menu` | 9 | F | script function 88: in no shipped script |
| `0x497470` | `no_window` | 26 | F | script function 100: in no shipped script |
| `0x497590` | `wnd_dialog` | 476 | F | script function 82: in no shipped script |
| `0x497960` | `sx_colors` | 59 | F | script function 93: in no shipped script |
| `0x4979a0` | `pic_order` | 30 | F | script function 94: in no shipped script |
| `0x498670` | `steam_stats` | 18 | X | Steam: not ported (owner policy) |
| `0x4a1530` | `sub_4A1530` | 13 | N | the homing shots' sort of two targets or more: targets are actors of kind 13 (the player); the one script that makes a second (S_7000 ARRIVENAPI) has neither shooter (Majunun, state 61's boss) |
| `0x4a26e0` | `xx_expire_update` | 33 | D | GoXx sub 32: its set-up 0x4a26c0 has no caller |
| `0x4c1840` | `io_yield` | 42 | H | Windows before 2000 (the OS index 0x5dac1c < 0xB): newer ones read and write overlapped |
| `0x4c1960` | `file_open_write` | 77 | D | a File slot (0x52bdc0): every File object is a local (24 places), every File method on them is called directly |
| `0x4c1a00` | `file_seek` | 127 | D | a File slot, and 0x4c2d30 (a .bmp reader), which nothing calls |
| `0x4c1c90` | `file_flush` | 38 | D | a File slot (0x52bdc0): every File object is a local (24 places), every File method on them is called directly |
| `0x4c1d30` | `file_mtime` | 112 | A | no call to it in the exe, its address nowhere in it |
| `0x4c47b0` | `img16_from32` | 170 | H | the adapter has no X8R8G8B8 textures while the back buffer is 32-bit (0x5da31c = 0) |
| `0x4c7370` | `ForceSetForegroundWindow_4C7370` | 119 | X | the open window of the config tool (0x407310) |
| `0x4c7560` | `rgba_unpack` | 106 | B | its only callers are in this list: 0x4458a0, 0x446d10 |
| `0x4c9790` | `CopyBackwardItem56Array_4C9790` | 70 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4c9890` | `CopyItem56Array_4C9890` | 70 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca010` | `FillItem56Array_4CA010` | 60 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca080` | `CopyBackwardItem56_4CA080` | 101 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca120` | `CopyItem56_4CA120` | 94 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca310` | `Item56_447___Unchecked_copy_4CA310` | 43 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca340` | `Item56_447___Umove_4CA340` | 44 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca4a0` | `____Unchecked_move_backward_PAUItem56_447__P` | 43 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca500` | `sub_4CA500` | 162 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca630` | `Item56_447___Ucopy_4CA630` | 44 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4ca660` | `sub_4CA660` | 63 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cab70` | `sub_4CAB70` | 393 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cae10` | `CopyElem52Array_4CAE10` | 66 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cae60` | `CopyBackwardElem52Array_4CAE60` | 66 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cafc0` | `FillElem52Array_4CAFC0` | 56 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cb000` | `CopyBackwardElem52_4CB000` | 89 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cb690` | `CopyElem52_4CB690` | 85 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cb8e0` | `Elem52_4CA___Unchecked_move_backward_4CB8E0` | 43 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cb9b0` | `sub_4CB9B0` | 142 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cba40` | `__Ucopy___VectorHelper_UElem52_4CA____QAEPAU` | 44 | D | std::vector's insert with room to spare or in the middle: the only caller of the insert is push_back, and only when full, at the end (0x4caeb0 → 0x4cad20 → 0x4ca790; 0x4cbf40 → 0x4cbe70 → 0x4cbab0); or a copy-assignment 0x4cab70 nothing live calls |
| `0x4cba70` | `sub_4CBA70` | 63 | A | no call to it in the exe, its address nowhere in it |
| `0x4cbe10` | `sub_4CBE10` | 85 | A | no call to it in the exe, its address nowhere in it |
| `0x4d55e0` | `se_playing` | 37 | B | its only callers are in this list: 0x496e80 |
| `0x4d6000` | `bank_busy` | 141 | B | its only callers are in this list: 0x4d55e0 |
| `0x4d9780` | `rs_bind_vb_tl_ds_t2` | 119 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x4db310` | `CopyBackwardStruct88Array_4DB310` | 62 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4db600` | `CopyBackwardStruct88_4DB600` | 92 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4db810` | `sub_4DB810` | 43 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4db9f0` | `____Unchecked_move_backward_PAUStruct88__PAU` | 43 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4dba90` | `Struct88___Ufill_4DBA90` | 61 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4dbcb0` | `Struct88___Umove_4DBCB0` | 44 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4dc5b0` | `sub_4DC5B0` | 719 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4dc9f0` | `sub_4DC9F0` | 205 | N | the cache's vectors hold 1,024 textures / 256 models (.rdata 0x52c56c) and grow past that: 749 / 80 measured at most (leg-17a), of them 643 / 75 the global tables' (the same in every map); the largest map's models name 41 more, a boss 68 |
| `0x4df550` | `rt_set_font` | 56 | N | the font tag: the texts of the shipped scripts hold only <color> (678) and <scale> (25) |
| `0x4e2890` | `CopyBlockByIndex_4E2890` | 241 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x4e29a0` | `sub_4E29A0` | 791 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x4e3050` | `anim_copy` | 90 | D | +0x54 is allocated by 0x4e8b10 for flag 2: its 9 callers pass 0xD, 0xD … (bosses) or 4 / 5 (0x48f1c0) |
| `0x4e7f50` | `Forward_4E7F50` | 5 | E | every call to it is in the exe's unwind maps: runs only when an exception leaves a constructor |
| `0x4ecc10` | `rt_glyph_compact` | 124 | H | GetGlyphOutlineA fails |
| `0x4eed90` | `Obj4EEE__sub_4EED90` | 99 | H | a sound card with EAX (the property set answers) |
| `0x4eee90` | `Obj4EEE__sub_4EEE90` | 167 | H | a sound card with EAX (the property set answers) |
| `0x4eef40` | `gs_eax_query` | 89 | H | a sound card with EAX (the property set answers) |
| `0x4efb10` | `depth_ok_4EFB10` | 61 | H | the adapter refuses the 32-bit depth formats |
| `0x4f96d9` | `sub_4F96D9` | 3 | D | setlocale walks the categories 1..5; this is the table's entry 0 (LC_ALL) |
| `0x5110ab` | `sub_5110AB` | 8 | E | a CRT invalid-parameter / stack-cookie report |
