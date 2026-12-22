# Ported functions no scenario has run (Ys VI)

2026-12-22. Block and function coverage of pure retail over the scenarios filed by 2026-12-22 + 62 one-time sweeps (config tool high / low
over 14 plays, every Time Attack row on Hard and Nightmare). Game functions only; 121 of 2,474 ported ones are left, 14,221 bytes.

**The statement "everything a player can reach has been compared with retail" does not hold yet:** class O is open. Its reason is the condition
at the call site, read from the decompiler; whether the game's data or a player's settings can meet it has not been checked.

| class | functions | bytes | meaning |
|---|---|---|---|
| A | 8 | 437 | dead: no call to it in the exe and its address nowhere in it |
| B | 5 | 386 | dead: called only from this list |
| F | 24 | 2645 | a script function that no script on a reachable map calls (map graph + every shipped .XSO) |
| S | 8 | 1888 | an actor state whose kinds no reachable map or script places (spawner code not checked) |
| T | 4 | 2573 | test map only |
| H | 6 | 710 | other hardware: a card or driver answer the reference machine does not give |
| X | 2 | 137 | outside the port or the host (Steam, the config tool) |
| O | 64 | 5445 | **open**: condition known or callers known, reachability not checked |

F and S rest on a static walk of the exits, scene names and script calls. That walk had called kind 61 (`CAST_M570`) never placed; a spawner
drops it (scenario `enemy-rare-moth`), so spawner code can still prove an S wrong.

| VA | function | bytes | class | reason |
|---|---|---|---|---|
| `0x401170` | `file_ctor` | 27 | A | no call to it in the exe, its address nowhere in it |
| `0x401190` | `file_vdtor` | 30 | O | only in the File vtable 0x52bdc0; no virtual call to it seen |
| `0x4021b0` | `mot_shift` | 20 | O | callers run: 0x402980, 0x404790, 0x491660 |
| `0x403440` | `mot_dust` | 23 | O | motion command 0x16 / 0x1d |
| `0x4035e0` | `mot_fx_b` | 115 | O | motion command 0x16 / 0x1d |
| `0x403a60` | `ForwardToHandler_403A60` | 16 | O | callers run: 0x4044c0, 0x429a20, 0x437790, 0x43fac0 |
| `0x409620` | `MyString__Tidy_409620` | 38 | O | callers run: 0x409710, 0x4097a0, 0x409b20, 0x409d00 |
| `0x409f70` | `DestroyItem56_stdcall_409F70` | 35 | O | callers run: 0x4ca790, 0x4cab70 |
| `0x40cf50` | `crandom_next_40CF50` | 75 | A | no call to it in the exe, its address nowhere in it |
| `0x426380` | `mv_cf_take` | 199 | O | a movie decoder loaded from its DLL file (0x426640, DllGetClassObject) |
| `0x426520` | `mv_cf_from` | 130 | O | a movie decoder loaded from its DLL file (0x426640, DllGetClassObject) |
| `0x426dc0` | `fx_move_set` | 78 | B | its only callers are in this list: 0x491190 |
| `0x427600` | `D3D_SetVertexShaderConstantF_427600` | 32 | O | a shader mesh with fog on (0x5e633c) |
| `0x436470` | `Forward_436470` | 16 | O | callers run: 0x437790, 0x43ca80, 0x497490, 0x497590 |
| `0x437220` | `sub_437220` | 532 | O | the move fails 0x4497c0 (0x48fe50) with a moving object |
| `0x43d560` | `clip_set` | 39 | F | script function 47: in no shipped script a player can reach |
| `0x43f980` | `map_sbe` | 315 | F | script function 46: in no shipped script a player can reach |
| `0x442af0` | `transition_draw` | 1422 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x443350` | `se_cmd7` | 15 | F | script function 67: in no shipped script a player can reach |
| `0x443e10` | `sa_se` | 154 | F | script function 64: in no shipped script a player can reach |
| `0x4458a0` | `light_amb_set` | 182 | F | script function 54: in no shipped script a player can reach |
| `0x446d10` | `light_dir_set` | 126 | F | script function 53: in no shipped script a player can reach |
| `0x452680` | `player_live1` | 163 | O | the player updated by 0x44e520 / 0x44e870 (states 1 / the NPC form) |
| `0x456a80` | `actor_shell` | 236 | S | actor state 6: no kind in CASTINFO that a reachable map or script places has it |
| `0x456c70` | `actor_shell` | 236 | S | actor state 34: no kind in CASTINFO that a reachable map or script places has it |
| `0x456d60` | `actor_shell` | 236 | S | actor state 43: no kind in CASTINFO that a reachable map or script places has it |
| `0x456f50` | `actor_shell` | 236 | S | actor state 53: no kind in CASTINFO that a reachable map or script places has it |
| `0x457040` | `actor_shell` | 236 | S | actor state 54: no kind in CASTINFO that a reachable map or script places has it |
| `0x457130` | `actor_shell` | 236 | S | actor state 56: no kind in CASTINFO that a reachable map or script places has it |
| `0x457220` | `actor_shell` | 236 | S | actor state 57: no kind in CASTINFO that a reachable map or script places has it |
| `0x457310` | `actor_shell` | 236 | S | actor state 58: no kind in CASTINFO that a reachable map or script places has it |
| `0x472a90` | `sub_472A90` | 69 | O | callers run: 0x472ae0, 0x473180 |
| `0x478810` | `sub_478810` | 82 | O | callers run: 0x478870, 0x478fe0 |
| `0x47dab0` | `sub_47DAB0` | 69 | O | callers run: 0x47db00, 0x47e8a0 |
| `0x47e7f0` | `GoBossCtor_47E7F0` | 75 | A | no call to it in the exe, its address nowhere in it |
| `0x4820e0` | `sub_4820E0` | 72 | O | callers run: 0x482130, 0x482bd0 |
| `0x487c90` | `sub_487C90` | 85 | O | callers run: 0x487cf0, 0x48b0f0 |
| `0x48d730` | `emotion_expire` | 30 | O | callers run: 0x449a00 |
| `0x48ed80` | `Obj48EC__Dispatch_48ED80` | 29 | O | the move fails 0x4497c0 (0x48fe50) with a moving object |
| `0x490bc0` | `script_dummy` | 43 | O | an exit record of type 1 (0x43acd0: [+0x44] = 1) |
| `0x491190` | `fx_moving` | 166 | F | script function 135: in no shipped script a player can reach |
| `0x494a00` | `sa_place` | 42 | F | script function 130: in no shipped script a player can reach |
| `0x494bd0` | `scr_actor_flag10` | 49 | F | script function 124: in no shipped script a player can reach |
| `0x494d00` | `scr_actor_flag40` | 49 | F | script function 127: in no shipped script a player can reach |
| `0x494e70` | `sa_solid` | 84 | F | script function 145: in no shipped script a player can reach |
| `0x494ed0` | `scr_actor_turn` | 30 | F | script function 234: in no shipped script a player can reach |
| `0x494ef0` | `sa_shot` | 190 | F | script function 237: in no shipped script a player can reach |
| `0x495060` | `sa_unk394` | 30 | F | script function 255: in no shipped script a player can reach |
| `0x495a90` | `boss4_cmd` | 25 | O | callers run: 0x4967a0 |
| `0x495b10` | `boss7_moving` | 24 | B | its only callers are in this list: 0x496700 |
| `0x495c00` | `scr_mesh_alpha` | 30 | F | script function 143: in no shipped script a player can reach |
| `0x496590` | `sm_node_fx` | 199 | F | script function 147: in no shipped script a player can reach |
| `0x496700` | `sb_idle` | 149 | F | script function 109: in no shipped script a player can reach |
| `0x496de0` | `scr_wnd_opening` | 156 | F | script function 99: in no shipped script a player can reach |
| `0x496e80` | `se_done` | 40 | F | script function 104: in no shipped script a player can reach |
| `0x496fd0` | `scr_menu` | 9 | F | script function 88: in no shipped script a player can reach |
| `0x497470` | `no_window` | 26 | F | script function 100: in no shipped script a player can reach |
| `0x497590` | `wnd_dialog` | 476 | F | script function 82: in no shipped script a player can reach |
| `0x497960` | `sx_colors` | 59 | F | script function 93: in no shipped script a player can reach |
| `0x4979a0` | `pic_order` | 30 | F | script function 94: in no shipped script a player can reach |
| `0x498670` | `steam_stats` | 18 | X | Steam: not ported (owner policy) |
| `0x499a80` | `demo_movie_step` | 0 | A | no call to it in the exe, its address nowhere in it |
| `0x4a1530` | `sub_4A1530` | 13 | O | only by pointer (1 in the exe) |
| `0x4a26e0` | `xx_expire_update` | 33 | O | effect state 32 |
| `0x4c1840` | `io_yield` | 42 | O | callers run: 0x4c1aa0, 0x4c1ba0 |
| `0x4c1960` | `file_open_write` | 77 | O | only in the File vtable 0x52bdc0; no virtual call to it seen |
| `0x4c1a00` | `file_seek` | 127 | O | callers run: 0x4c2d30 |
| `0x4c1c90` | `file_flush` | 38 | O | only in the File vtable 0x52bdc0; no virtual call to it seen |
| `0x4c1d30` | `file_mtime` | 112 | A | no call to it in the exe, its address nowhere in it |
| `0x4c47b0` | `img16_from32` | 170 | H | the adapter has no X8R8G8B8 textures while the back buffer is 32-bit (0x5da31c = 0) |
| `0x4c7370` | `ForceSetForegroundWindow_4C7370` | 119 | X | the open window of the config tool (0x407310) |
| `0x4c7560` | `rgba_unpack` | 106 | B | its only callers are in this list: 0x4458a0, 0x446d10 |
| `0x4c9790` | `CopyBackwardItem56Array_4C9790` | 70 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4c9890` | `CopyItem56Array_4C9890` | 70 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca010` | `FillItem56Array_4CA010` | 60 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca080` | `CopyBackwardItem56_4CA080` | 101 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca120` | `CopyItem56_4CA120` | 94 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca310` | `Item56_447___Unchecked_copy_4CA310` | 43 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca340` | `Item56_447___Umove_4CA340` | 44 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca4a0` | `____Unchecked_move_backward_PAUItem56_447__P` | 43 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca500` | `sub_4CA500` | 162 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca630` | `Item56_447___Ucopy_4CA630` | 44 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4ca660` | `sub_4CA660` | 63 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cab70` | `sub_4CAB70` | 393 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cae10` | `CopyElem52Array_4CAE10` | 66 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cae60` | `CopyBackwardElem52Array_4CAE60` | 66 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cafc0` | `FillElem52Array_4CAFC0` | 56 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cb000` | `CopyBackwardElem52_4CB000` | 89 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cb690` | `CopyElem52_4CB690` | 85 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cb8e0` | `Elem52_4CA___Unchecked_move_backward_4CB8E0` | 43 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cb9b0` | `sub_4CB9B0` | 142 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cba40` | `__Ucopy___VectorHelper_UElem52_4CA____QAEPAU` | 44 | O | STL copies of the ini class: an insert or erase inside a section / key vector |
| `0x4cba70` | `sub_4CBA70` | 63 | A | no call to it in the exe, its address nowhere in it |
| `0x4cbe10` | `sub_4CBE10` | 85 | A | no call to it in the exe, its address nowhere in it |
| `0x4d55e0` | `se_playing` | 37 | B | its only callers are in this list: 0x496e80 |
| `0x4d6000` | `bank_busy` | 141 | B | its only callers are in this list: 0x4d55e0 |
| `0x4d9780` | `rs_bind_vb_tl_ds_t2` | 119 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x4da0c0` | `rs_upload_light_world` | 53 | O | a mesh flag 0x200 |
| `0x4db310` | `CopyBackwardStruct88Array_4DB310` | 62 | O | the texture cache vector grows past its reserve |
| `0x4db600` | `CopyBackwardStruct88_4DB600` | 92 | O | the texture cache vector grows past its reserve |
| `0x4db810` | `sub_4DB810` | 43 | O | the texture cache vector grows past its reserve |
| `0x4db9f0` | `____Unchecked_move_backward_PAUStruct88__PAU` | 43 | O | the texture cache vector grows past its reserve |
| `0x4dba90` | `Struct88___Ufill_4DBA90` | 61 | O | the texture cache vector grows past its reserve |
| `0x4dbcb0` | `Struct88___Umove_4DBCB0` | 44 | O | the texture cache vector grows past its reserve |
| `0x4dc5b0` | `sub_4DC5B0` | 719 | O | the texture cache vector grows past its reserve |
| `0x4dc9f0` | `sub_4DC9F0` | 205 | O | the texture cache vector grows past its reserve |
| `0x4df550` | `rt_set_font` | 56 | O | a dialog text with the font-change code 9 |
| `0x4e2890` | `CopyBlockByIndex_4E2890` | 241 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x4e29a0` | `sub_4E29A0` | 791 | T | script function 225 sets 0x579980 (read at 0x443102), used only by the test map `S_9000`, which no reachable map leads to |
| `0x4e3050` | `anim_copy` | 90 | O | an animation object with a second pose (+0x54) |
| `0x4e7f50` | `Forward_4E7F50` | 5 | O | callers run: 0x4e7ff0 |
| `0x4ecc10` | `rt_glyph_compact` | 124 | H | GetGlyphOutlineA fails |
| `0x4ee040` | `?` | 0 | A | no call to it in the exe, its address nowhere in it |
| `0x4eed90` | `Obj4EEE__sub_4EED90` | 99 | H | a sound card with EAX (the property set answers) |
| `0x4eee90` | `Obj4EEE__sub_4EEE90` | 167 | H | a sound card with EAX (the property set answers) |
| `0x4eef40` | `gs_eax_query` | 89 | H | a sound card with EAX (the property set answers) |
| `0x4efb10` | `depth_ok_4EFB10` | 61 | H | the adapter refuses the 32-bit depth formats |
| `0x4f8be1` | `?` | 0 | O | only by pointer (1 in the exe) |
| `0x4f96d9` | `sub_4F96D9` | 3 | O | callers run: 0x4f9c60 |
| `0x5110ab` | `sub_5110AB` | 8 | O | callers run: 0x4fbd81, 0x4fbee8, 0x50035c |
| `0x521850` | `?` | 0 | O | only by pointer (1 in the exe) |
