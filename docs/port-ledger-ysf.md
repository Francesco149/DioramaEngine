# Port ledger — Felghana

> **DERIVED** by `tools/gen_port_ledger.py` (pre-commit hook) — do not edit.

Functions of `ysf_win_dx9.exe` the port cites as `YSF_<va>` (src/). *row* = its line in `tools/rhost/ysf/ports/<module>.json`
(`tools/port/pb shadow <module>` is the evidence run).

<!-- game: 2103 functions, 1219354 bytes -->
**2024 game functions / 1,200,703 bytes** cited, of 2,103 non-library functions / 1,219,354 bytes (98.47% of bytes); + 170 library functions; 2190 with a row.

| VA | IDA name | bytes | kind | row | port source |
|---|---|---|---|---|---|
| `0x401000` | `ani_get_401000` | 191 | game | `ani`: `ani_get` | src/ani.c |
| `0x4010c0` | `aso_get_4010C0` | 177 | game | `ani`: `aso_get` | src/gplstate.c |
| `0x401180` | `ani_file_ctor_401180` | 32 | game | `statics`: `ani_file_ctor` | src/gminit.c |
| `0x4011a0` | `ani_load_4011A0` | 720 | game | `ani`: `ani_load` | src/ani.c |
| `0x401470` | `ani_frame_index_401470` | 139 | game | `ani`: `ani_frame_index` | src/ani.c |
| `0x401500` | `aso_load_401500` | 91 | game | `ani`: `aso_load` | src/gactnew.c |
| `0x401560` | `aso_open_401560` | 381 | game | `ani`: `aso_open` | src/gactnew.c |
| `0x4016e0` | `anitex_create_4016E0` | 98 | game | `ani`: `anitex_create` | src/rani.c |
| `0x401750` | `anitex_upload_401750` | 428 | game | `ani`: `anitex_upload` | src/rani.c |
| `0x401900` | `img32_rle_401900` | 327 | game | `image`: `img32_rle` | src/image.c |
| `0x401a50` | `img16_rle_401A50` | 337 | game | `image`: `img16_rle` | src/image.c |
| `0x401bb0` | `Image16__vf8` | 6 | game | `image`: `img16_bpp` | src/ysf/imgview.c, src/ysf/imgview.h |
| `0x401bc0` | `Image16__Image16_401BC0` | 103 | game | `image`: `img16_init_view` | src/ysf/imgview.c, src/ysf/imgview.h |
| `0x401c30` | `ImageHandler__vf4` | 66 | game | `image`: `img_vdtor` | src/ysf/imgview.c, src/ysf/imgview.h |
| `0x401cc0` | `img32_init_view_401CC0` | 103 | game | `image`: `img32_init_view` | src/gmovie.c |
| `0x401d30` | `tex_create_401D30` | 47 | game | `image`: `tex_create` | src/gmovie.c |
| `0x401d80` | `File__vf0` | 63 | game | `image`: `file_vdtor` | src/gfile.c |
| `0x401dc0` | `mot_entry_401DC0` | 42 | game | `motion`: `mot_entry` | src/gmotion.c |
| `0x401df0` | `sub_401DF0` | 27 | game | `motion`: `mot_flag` | src/gmotion.c |
| `0x401e10` | `chan_clear_401E10` | 30 | game | `motion`: `chan_clear` | src/gmotion.c |
| `0x401e30` | `sub_401E30` | 6 | game | `motion`: `ysf_5c4118` | src/ysf/motion.c, src/ysf/motion.h |
| `0x401e40` | `sub_401E40` | 5 | game |  | src/gobj.c |
| `0x401e50` | `sub_401E50` | 89 | game | `motion`: `act_blend` | src/gmotion.c |
| `0x401eb0` | `act_blend_401EB0` | 89 | game | `motion`: `act_blend_col` | src/ysf/motion.c, src/ysf/motion.h |
| `0x401f10` | `chan_init_401F10` | 524 | game | `motion`: `chan_init` | src/gactnew.c |
| `0x402120` | `chan_release_402120` | 47 | game | `motion`: `chan_release` | src/gactnew.c |
| `0x402150` | `chan_bias_402150` | 96 | game | `motion`: `chan_bias` | src/gactdraw.c |
| `0x4021b0` | `sub_4021B0` | 210 | game | `motion`: `chan_face` | src/gactdraw.c |
| `0x402290` | `chan_upload_402290` | 233 | game | `motion`: `chan_upload` | src/gactdraw.c |
| `0x402380` | `chan_quad_402380` | 333 | game | `motion`: `chan_quad` | src/gactdraw.c |
| `0x4024d0` | `chan_motion_4024D0` | 258 | game | `motion`: `chan_motion` | src/gai.c |
| `0x4025e0` | `sub_4025E0` | 60 | game | `motion`: `chan_set` | src/gai.c |
| `0x402620` | `mot_start_402620` | 375 | game | `motion`: `mot_start` | src/gmotion.c |
| `0x4027a0` | `mot_frames_4027A0` | 2046 | game | `motion`: `mot_frames` | src/gmotion.c |
| `0x403180` | `mot_step_403180` | 4844 | game | `motion`: `mot_step` | src/gmotion.c |
| `0x404740` | `mot_object_404740` | 656 | game | `motion`: `mot_object` | src/gmotobj.c |
| `0x4049d0` | `mot_push_4049D0` | 87 | game | `motion`: `mot_push` | src/gmotion.c |
| `0x404a30` | `mot_take_off_404A30` | 85 | game | `motion`: `mot_take_off` | src/gmotion.c |
| `0x404a90` | `mot_attack_404A90` | 194 | game | `motion`: `mot_attack` | src/gmotion.c |
| `0x404b60` | `sub_404B60` | 496 | game | `motion`: `mot_effect` | src/gmotobj.c |
| `0x404d50` | `mot_se_404D50` | 140 | game | `motion`: `mot_se` | src/gmotion.c |
| `0x404de0` | `mot_fx_a_404DE0` | 213 | game | `motion`: `mot_fx_a` | src/gmotion.c |
| `0x404ec0` | `mot_fx_b_404EC0` | 107 | game | `motion`: `mot_fx_b` | src/gmotion.c |
| `0x404f30` | `sub_404F30` | 665 | game | `motion`: `mot_shot` | src/gmotobj.c |
| `0x4051d0` | `spr_point_4051D0` | 493 | game | `motion`: `spr_point` | src/gxx21.c |
| `0x4053c0` | `ItemQueue__Alloc_4053C0` | 253 | game | `motion`: `xx_pool_alloc` | src/gobj.c |
| `0x4054c0` | `sub_4054C0` | 118 | game | `motion`: `xx_pool_free` | src/gobj.c |
| `0x405540` | `actor_sqrt_405540` | 59 | game | `motion`: `actor_sqrt` | src/gactmove.c |
| `0x405580` | `vec3_length_405580` | 87 | game | `collide`: `vec3_length` | src/rgoxx.c |
| `0x4055e0` | `vec3_normalize_4055E0` | 81 | game | `collide`: `vec3_normalize` | src/rgoxx.c |
| `0x405640` | `sub_405640` | 670 | game | `crandom`: `crandom_reload` | src/crandom.c |
| `0x4058e0` | `RandomInt_4058E0` | 73 | game | `crandom`: `random_u32` | src/crandom.c |
| `0x405930` | `sub_405930` | 48 | game | `crandom`: `random_scaled` | src/crandom.c, src/crandom.h |
| `0x405960` | `sub_405960` | 76 | game | `crandom`: `random_range` | src/crandom.c |
| `0x4059d0` | `Func_4059D0` | 17 | game | `bootwin`: `ysteam_ctx` | src/ysf/bootwin.c, src/ysf/bootwin.h |
| `0x4059f0` | `Network_SetConnectionState_4059F0` | 83 | game | `bootwin`: `ynet_state` | src/ysf/bootwin.c, src/ysf/bootwin.h |
| `0x405a50` | `cmdline_parse_405A50` | 355 | game | `bootwin`: `cmdline_parse` | src/gboot.c |
| `0x405c00` | `os_at_least_405C00` | 197 | game | `bootwin`: `yos_vista` | src/ysf/bootwin.c, src/ysf/bootwin.h |
| `0x405cd0` | `ime_attach_405CD0` | 143 | game | `bootwin`: `ime_attach` | src/gboot.c |
| `0x405d60` | `ime_disable_405D60` | 80 | game | `bootwin`: `ime_disable` | src/gboot.c |
| `0x405db0` | `sub_405DB0` | 58 | game | `bootwin`: `yini_path` | src/ysf/bootwin.c, src/ysf/bootwin.h |
| `0x405df0` | `app_window_405DF0` | 666 | game | `frame`: `app_window` | src/gapp.c |
| `0x406090` | `sub_406090` | 236 | game | `frame`: `engine_ini` | src/gapp.c |
| `0x406180` | `sub_406180` | 2391 | game | `engcfg`: `ygame_config` | src/ysf/engcfg.c, src/ysf/engcfg.h |
| `0x406ae0` | `engine_config_406AE0` | 3213 | game | `engcfg`: `yengine_config` | src/ysf/engcfg.c, src/ysf/engcfg.h |
| `0x407770` | `platform_startup_407770` | 818 | game | `platform`: `platform_startup` | src/gplatform.c |
| `0x407ab0` | `sub_407AB0` | 1310 | game | `engcfg`: `yapp_init` | src/ysf/engcfg.c, src/ysf/engcfg.h |
| `0x407fd0` | `sub_407FD0` | 698 | game | `engcfg`: `ycfg_save_game` | src/ysf/engcfg.c, src/ysf/engcfg.h |
| `0x408290` | `gq_cfg_kernel_408290` | 98 | game | `engcfg`: `ycfg_save_kernel` | src/ysf/engcfg.c, src/ysf/engcfg.h |
| `0x408300` | `gq_shutdown_408300` | 552 | game | `engcfg`: `yapp_shutdown` | src/ysf/engcfg.c, src/ysf/engcfg.h |
| `0x408530` | `crash_report_408530` | 313 | game | `engcfg`: `crash_report` | src/gsstp.c |
| `0x408670` | `sub_408670` | 66 | game | `engcfg`: `yreport_error` | src/ysf/engcfg.c, src/ysf/engcfg.h |
| `0x4086c0` | `app_main_4086C0` | 310 | game | `appmain`: `yapp_main` | src/ysf/appmain.c, src/ysf/appmain.h |
| `0x408800` | `sub_408800` | 495 | game | `appmain`: `ycrash_dump` | src/ysf/appmain.c, src/ysf/appmain.h |
| `0x4089f0` | `app_winmain_4089F0` | 186 | game | `appmain`: `yapp_winmain` | src/ysf/appmain.c, src/ysf/appmain.h |
| `0x408ab0` | `app_set_active_408AB0` | 441 | game | `frame`: `app_set_active` | src/gwndproc.c |
| `0x408c70` | `sub_408C70` | 1410 | game | `frame`: `ykey_down` | src/ysf/frame.c, src/ysf/frame.h |
| `0x409230` | `wndproc_409230` | 832 | game | `frame`: `wndproc` | src/gwndproc.c |
| `0x409690` | `item56_vec_ctor_409690` | 97 | game | `stl`: `stl_vec_init` | src/ysf/stl.c |
| `0x409700` | `sub_409700` | 114 | game | `stl`: `stl_vec_free` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409780` | `sub_409780` | 70 | game | `stl`: `stl_vec_aux_free` | src/ysf/stl.c |
| `0x4097d0` | `__0___Vector_val_UItem56_447b__V__allocator_UItem56_447b___std___std__IAE_V__allocator_UItem56_447b___1__Z_4097D0` | 78 | game | `stl`: `stl_vec_val_init` | src/ysf/stl.c |
| `0x409830` | `item56_aux_ctor_409830` | 100 | game | `stl`: `stl_aux_init` | src/ysf/stl.c, src/ysf/stl.h |
| `0x4098a0` | `std__allocator_int___allocate_4098A0` | 64 | game | `stl`: `stl_alloc4` | src/ysf/stl.c, src/ysf/stl.h |
| `0x4098f0` | `sub_4098F0` | 72 | game | `stl`: `length_free` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409940` | `sub_409940` | 93 | game | `stl`: `length_copy` | src/ysf/stl.c, src/ysf/stl.h |
| `0x4099a0` | `std__string__basic_string_substr_4099A0` | 121 | game | `stl`: `logic_copy` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409a20` | `ms_assign_409A20` | 214 | game | `stl`: `ms_assign` | src/ginifile.c |
| `0x409b00` | `std__basic_string_char___basic_string_409B00` | 57 | game | `stl`: `ms_init_cstr` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409b40` | `SafeMemcpy_409B40` | 33 | game | `stl`: `stl_move` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409b70` | `std__string__erase_409B70` | 131 | game | `stl`: `ms_erase` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409c00` | `std__bad_alloc__bad_alloc_409C00` | 93 | game | `stl`: `bad_alloc_init` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409c60` | `sub_409C60` | 72 | game | `stl`: `bad_alloc_free` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409cb0` | `std__bad_alloc__vf0` | 96 | game | `stl`: `bad_alloc_del` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409d10` | `std__bad_alloc__bad_alloc_copy_409D10` | 93 | game | `stl`: `bad_alloc_copy` | src/ysf/stl.c, src/ysf/stl.h |
| `0x409d70` | `ms_alloc_409D70` | 66 | game | `stl`: `ms_alloc` | src/ginifile.c |
| `0x409dc0` | `ms_copy_409DC0` | 332 | game | `stl`: `ms_copy` | src/ginifile.c |
| `0x409f10` | `ms_assign_sub_409F10` | 218 | game | `stl`: `ms_assign_sub` | src/ginifile.c |
| `0x409ff0` | `std__logic_error__logic_error_409FF0` | 115 | game | `stl`: `logic_init` | src/ysf/stl.c, src/ysf/stl.h |
| `0x40a070` | `FreeQuad_409590__reset_40A070` | 30 | game | `stl`: `logic_del` | src/ysf/stl.c, src/ysf/stl.h |
| `0x40a090` | `std__logic_error___logic_error_40A090` | 122 | game | `stl`: `logic_free` | src/ysf/stl.c, src/ysf/stl.h |
| `0x40a110` | `std__length_error__vf0` | 96 | game | `stl`: `length_del` | src/ysf/stl.c, src/ysf/stl.h |
| `0x40a180` | `std__length_error__length_error_40A180` | 93 | game | `stl`: `length_init` | src/ysf/stl.c, src/ysf/stl.h |
| `0x40a1e0` | `input_cursor_clear_40A1E0` | 29 | game | `stl`: `input_cursor_clear` | src/gwndproc.c |
| `0x40a200` | `D3D_Present_40A200` | 27 | game | `stl`: `d3d_present` | src/gapp.c |
| `0x40a220` | `sub_40A220` | 73 | game | `stl`: `stl_aux_free` | src/ysf/stl.c, src/ysf/stl.h |
| `0x40a270` | `ms_tidy_40A270` | 38 | game | `stl`: `ms_tidy` | src/ginifile.c |
| `0x40a2a0` | `sub_40A2A0` | 134 | game | `stl`: `item_free` | src/ginifile.c |
| `0x40a330` | `DestroyItem56Array_40A330` | 22 | game | `stl`: `items_destroy` | src/ginifile.c |
| `0x40a350` | `items_tidy_40A350` | 73 | game | `stl`: `items_tidy` | src/ginifile.c |
| `0x40a3a0` | `items_free_40A3A0` | 89 | game | `stl`: `items_free` | src/ginifile.c |
| `0x40a400` | `sec_free_40A400` | 117 | game | `stl`: `sec_free` | src/ginifile.c |
| `0x40a480` | `DestroyElem52_stdcall_40A480` | 22 | game | `stl`: `secs_destroy` | src/ginifile.c |
| `0x40a4a0` | `VecElem52__Tidy_40A4A0` | 73 | game | `stl`: `secs_tidy` | src/ginifile.c |
| `0x40a4f0` | `VecElem52___VecElem52_40A4F0` | 89 | game | `stl`: `secs_free` | src/ginifile.c |
| `0x40a550` | `gini_free_40A550` | 117 | game | `stl`: `gini_free` | src/ginifile.c |
| `0x40a5d0` | `pump_frame_40A5D0` | 612 | game | `frame`: `ypump_frame` | src/ysf/frame.c, src/ysf/frame.h |
| `0x40a840` | `app_pump_40A840` | 175 | game | `frame`: `app_pump` | src/gapp.c |
| `0x40a8f0` | `rm_pair_ctor_40A8F0` | 25 | game | `frame`: `ygd_post_init` | src/ysf/frame.c, src/ysf/frame.h |
| `0x40a910` | `sub_40A910` | 138 | game | `frame`: `ygd_reset` | src/ysf/frame.c, src/ysf/frame.h |
| `0x40a9a0` | `sub_40A9A0` | 14 | game | `frame`: `yinput_slot` | src/ysf/frame.c, src/ysf/frame.h |
| `0x40a9b0` | `aim_turn_40A9B0` | 677 | game | `frame`: `aim_turn` | src/gaim.c |
| `0x40ac60` | `sub_40AC60` | 581 | game | `frame`: `mat_aim` | src/gxxnew.c |
| `0x40aeb0` | `mat_rot_y_40AEB0` | 110 | game | `frame`: `mat_rot_y` | src/gxx17.c |
| `0x40af20` | `sub_40AF20` | 129 | game | `sprite`: `yspr_dir_flat` | src/ysf/sprite.c, src/ysf/sprite.h |
| `0x40afb0` | `sh_chantext_init_40AFB0` | 166 | game | `sprite`: `yspr_text_init` | src/ysf/sprite.c, src/ysf/sprite.h |
| `0x40b060` | `sub_40B060` | 925 | game | `sprite`: `yspr_load` | src/ysf/sprite.c, src/ysf/sprite.h |
| `0x40b420` | `rs_channel_reset_40B420` | 92 | game | `sprite`: `rs_channel_reset` | src/rsprite.c |
| `0x40b480` | `rs_channel_rect_40B480` | 58 | game | `sprite`: `rs_channel_rect` | src/rsprite.c |
| `0x40b4c0` | `rs_channel_step_40B4C0` | 1472 | game | `sprite`: `rs_channel_step` | src/rsprite.c |
| `0x40ba80` | `sub_40BA80` | 109 | game | `sprite`: `rs_channel_text` | src/rsprite.c |
| `0x40baf0` | `rs_channel_draw_40BAF0` | 837 | game | `sprite`: `rs_channel_draw` | src/rsprite.c |
| `0x40be40` | `sub_40BE40` | 240 | game | `sprite`: `rs_channel_hit` | src/rsprite.c |
| `0x40bf30` | `sub_40BF30` | 87 | game | `sprite`: `yspr_put4` | src/ysf/sprite.c, src/ysf/sprite.h |
| `0x40bf90` | `sub_40BF90` | 28 | game | `movie`: `rs_draw_primitive` | src/ysf/movie.c, src/ysf/movie.h |
| `0x40bfb0` | `sub_40BFB0` | 38 | game | `anim`: `rs_set_texture` | src/rstate.c |
| `0x40bfe0` | `sub_40BFE0` | 48 | game | `movie`: `rt_release` | src/gdtor.c |
| `0x40c010` | `sub_40C010` | 302 | game | `movie`: `mv_dll_object` | src/gmovie.c |
| `0x40c140` | `sub_40C140` | 858 | game | `movie`: `mv_open` | src/gmovie.c |
| `0x40c4a0` | `mv_release_40C4A0` | 129 | game | `movie`: `mv_release` | src/gmovie.c |
| `0x40c530` | `mv_step_40C530` | 130 | game | `movie`: `mv_step` | src/gmovie.c |
| `0x40c5c0` | `mv_upload_40C5C0` | 506 | game | `movie`: `mv_upload` | src/gmovie.c |
| `0x40c7c0` | `mv_texture_40C7C0` | 580 | game | `movie`: `mv_texture` | src/gmovie.c |
| `0x40ca20` | `Object_425A10__CreateSurface1_40CA20` | 128 | game | `movie`: `mv_cf_from` | src/gmovie.c |
| `0x40caa0` | `Object_425A10__CreateSurface2_40CAA0` | 128 | game | `movie`: `mv_flt_from` | src/gmovie.c |
| `0x40cb20` | `Object_425A10__ReleaseSurface1_40CB20` | 195 | game | `movie`: `mv_cf_take` | src/gmovie.c |
| `0x40cbf0` | `Object_425A10__ReleaseSurface2_40CBF0` | 195 | game | `movie`: `mv_flt_take` | src/gmovie.c |
| `0x40ccc0` | `sub_40CCC0` | 23 | game | `movie`: `next_pow2` | src/gmovie.c |
| `0x40cce0` | `sub_40CCE0` | 95 | game | `movie`: `img16_init` | src/gmovie.c |
| `0x40cd40` | `img32_init_40CD40` | 95 | game | `movie`: `img32_init` | src/gmovie.c |
| `0x40cda0` | `shadow_put_40CDA0` | 93 | game | `movie`: `shadow_put` | src/gshadow.c |
| `0x40ce10` | `sub_40CE10` | 7 | game |  | src/ysf/effect.c, src/ysf/effect.h |
| `0x40ce20` | `GoBase___GoBase_40CE20` | 31 | game | `effect`: `ygobase_del` | src/ysf/effect.c, src/ysf/effect.h |
| `0x40ce60` | `curve_scale_40CE60` | 105 | game | `effect`: `curve_scale` | src/gparticle.c |
| `0x40ced0` | `basis_from_40CED0` | 277 | game | `effect`: `basis_from` | src/geffect.c |
| `0x40cff0` | `rot_axes_40CFF0` | 122 | game | `effect`: `rot_axes` | src/geffect.c |
| `0x40d070` | `sub_40D070` | 346 | game | `effect`: `rand_cone` | src/geffect.c |
| `0x40d1d0` | `vec_turn_40D1D0` | 117 | game | `effect`: `vec_turn` | src/geffect.c |
| `0x40d250` | `fx_rscale_40D250` | 114 | game | `effect`: `fx_rscale` | src/geffect.c |
| `0x40d2d0` | `ptcurve_at_40D2D0` | 184 | game | `effect`: `ptcurve_at` | src/gparticle.c |
| `0x40d390` | `psys_ring_40D390` | 506 | game | `effect`: `psys_ring` | src/geffect.c |
| `0x40d590` | `psys_init_40D590` | 1324 | game | `effect`: `psys_init` | src/geffect.c |
| `0x40dac0` | `sub_40DAC0` | 17 | game | `effect`: `actor_draw_cb` | src/ractor.c |
| `0x40dae0` | `sub_40DAE0` | 8118 | game | `effect`: `particle_step` | src/gparticle.c |
| `0x40fab0` | `sub_40FAB0` | 397 | game | `effect`: `yparticle_hit` | src/ysf/effect.c, src/ysf/effect.h |
| `0x40fc40` | `sub_40FC40` | 2153 | game | `effect`: `actor_draw` | src/ractor.c |
| `0x4104b0` | `fx_child_4104B0` | 764 | game | `effect`: `fx_child` | src/geffect.c |
| `0x4107b0` | `sub_4107B0` | 1317 | game | `effect`: `fx_spawn` | src/ysf/effect.c |
| `0x410ce0` | `sub_410CE0` | 716 | game | `effect`: `eft_load` | src/gdata.c |
| `0x410fb0` | `eft_names_load_410FB0` | 612 | game | `effect`: `eft_names_load` | src/gdata.c |
| `0x411220` | `sub_411220` | 958 | game | `effect`: `eft_table_load` | src/gdata.c |
| `0x4115e0` | `sub_4115E0` | 125 | game | `effect`: `yfx_table_free` | src/ysf/effect.c, src/ysf/effect.h |
| `0x411660` | `sub_411660` | 74 | game | `effect`: `yfx_move` | src/ysf/effect.c, src/ysf/effect.h |
| `0x4116b0` | `sub_4116B0` | 131 | game | `effect`: `effect_new` | src/geffect.c |
| `0x411740` | `GoEffect__vf4` | 27 | game | `effect`: `yeffect_del` | src/ysf/effect.c, src/ysf/effect.h |
| `0x411760` | `effect_dtor_411760` | 98 | game | `effect`: `yeffect_dtor` | src/ysf/effect.c, src/ysf/effect.h |
| `0x4117d0` | `sub_4117D0` | 180 | game | `effect`: `yfx_setup` | src/ysf/effect.c, src/ysf/effect.h |
| `0x411890` | `fx_place_411890` | 212 | game | `effect`: `fx_place` | src/geffect.c |
| `0x411970` | `sub_411970` | 121 | game | `effect`: `yfx_place0` | src/ysf/effect.c, src/ysf/effect.h |
| `0x4119f0` | `fx_attach_4119F0` | 225 | game | `effect`: `yfx_attach` | src/ysf/effect.c, src/ysf/effect.h |
| `0x411ae0` | `effect_update_411AE0` | 535 | game | `effect`: `effect_update` | src/rfx.c |
| `0x411d00` | `fx_end_owned_411D00` | 79 | game | `effect`: `yfx_end_owned` | src/ysf/effect.c, src/ysf/effect.h |
| `0x411d50` | `sub_411D50` | 253 | game | `effect`: `alloc_effect` | src/ysf/effect.c |
| `0x411e50` | `sub_411E50` | 118 | game | `effect`: `free_effect` | src/ysf/effect.c |
| `0x411ed0` | `PoolManager4271D0__Alloc_411ED0` | 253 | game | `gdraw`: `p58ed14_alloc` | src/ysf/gdraw.c |
| `0x411fd0` | `sub_411FD0` | 118 | game | `gdraw`: `p58ed14_free` | src/ysf/gdraw.c |
| `0x412050` | `PoolManager427240__Remove_412050` | 96 | game | `gdraw`: `pool_any_free` | src/ysf/gdraw.c |
| `0x4120b0` | `sub_4120B0` | 35 | game | `gdraw`: `ybillboard_at` | src/ysf/gdraw.c, src/ysf/gdraw.h |
| `0x4120e0` | `rs_draw_indexed_4120E0` | 43 | game | `anim`: `rs_draw_indexed` | src/rmesh.c |
| `0x412110` | `D3D_SetVertexShaderConstantF_412110` | 25 | game | `gdraw`: `yvsc_set1` | src/ysf/gdraw.c, src/ysf/gdraw.h |
| `0x412130` | `sub_412130` | 38 | game | `gdraw`: `yfloor` | src/ysf/gdraw.c, src/ysf/gdraw.h |
| `0x412160` | `sub_412160` | 70 | game | `collide`: `seg_init` | src/gcast.c |
| `0x4121b0` | `ray_init_4121B0` | 183 | game | `gdraw`: `ray_init` | src/gactmove.c |
| `0x412270` | `rs_frustum_sphere_412270` | 70 | game | `anim`: `rs_frustum_sphere` | src/rmesh.c |
| `0x4122c0` | `rf_sys_draw_4122C0` | 1343 | game | `gdraw`: `rf_sys_draw` | src/rfont.c |
| `0x412800` | `rf_sys_measure_412800` | 246 | game | `gdraw`: `rf_sys_measure` | src/rfont.c |
| `0x412900` | `d3dvbuf_put_412900` | 106 | game | `rtext`: `d3dvbuf_put` | src/d3dbuf.c |
| `0x412970` | `menu_font_init_412970` | 1242 | game | `gdraw`: `menu_font_init` | src/gtables.c |
| `0x412e50` | `sub_412E50` | 1249 | game | `gdraw`: `timer_font_init` | src/gtables.c |
| `0x413340` | `markup_413340` | 276 | game | `gdraw`: `markup` | src/rfont.c |
| `0x413460` | `rf_build_413460` | 1755 | game | `gdraw`: `rf_build` | src/rfont.c |
| `0x413b40` | `rf_draw_413B40` | 331 | game | `gdraw`: `rf_draw` | src/rfont.c |
| `0x413c90` | `rf_measure_413C90` | 331 | game | `gdraw`: `rf_measure` | src/rfont.c |
| `0x413de0` | `actors_fell_413DE0` | 122 | game | `gstats`: `actors_fell` | src/gaistep.c |
| `0x413e70` | `sub_413E70` | 556 | game | `gstats`: `ygame_reset` | src/ysf/gstats.c, src/ysf/gstats.h |
| `0x4140a0` | `sub_4140A0` | 197 | game | `gstats`: `pl_level_set` | src/gscr_actor.c |
| `0x414170` | `sub_414170` | 245 | game | `gstats`: `ta_unlocked` | src/ysf/gstats.c |
| `0x414270` | `stats_tint_414270` | 92 | game | `gstats`: `stats_tint` | src/gscr_act.c |
| `0x4142e0` | `sub_4142E0` | 1550 | game | `gstats`: `enemy_stats` | src/ysf/gstats.c |
| `0x414930` | `sub_414930` | 76 | game | `gstats`: `ps_stats_with` | src/ysf/gstats.c |
| `0x414980` | `sub_414980` | 376 | game | `gstats`: `ps_equip_fx` | src/ysf/gstats.c |
| `0x414b10` | `ps_update_414B10` | 1658 | game | `gstats`: `ps_update` | src/ysf/gstats.c |
| `0x415190` | `PoolManager__Alloc_415190` | 253 | game | `pools`: `alloc_14` | src/gobj.c |
| `0x415290` | `sub_415290` | 118 | game | `pools`: `free_14` | src/gobj.c |
| `0x415310` | `effects_sl2_load_415310` | 201 | game | `ggfx`: `ytrails_load` | src/ysf/ggfx.c, src/ysf/ggfx.h |
| `0x4153e0` | `sub_4153E0` | 679 | game | `ggfx`: `ytex_rehook` | src/ysf/ggfx.c, src/ysf/ggfx.h |
| `0x415690` | `tex_lost_415690` | 229 | game | `ggfx`: `ytex_lost` | src/ysf/ggfx.c, src/ysf/ggfx.h |
| `0x415780` | `gshot_capture_415780` | 1092 | game | `ggfx`: `gshot_capture` | src/gshot.c |
| `0x415bd0` | `shadow_blob_415BD0` | 973 | game | `ggfx`: `shadow_blob` | src/gshadow.c |
| `0x415fa0` | `decal_tris_415FA0` | 3508 | game | `ggfx`: `decal_tris` | src/gshadow.c |
| `0x416d60` | `shadow_decal_416D60` | 641 | game | `ggfx`: `shadow_decal` | src/gshadow.c |
| `0x416ff0` | `sub_416FF0` | 129 | game | `cast`: `ray_set` | src/gcast.c |
| `0x417080` | `area_ray_init_417080` | 162 | game | `pools`: `area_ray_init` | src/geffect.c |
| `0x417130` | `pools_build_417130` | 694 | game | `pools`: `pools_build` | src/gobj.c |
| `0x4173f0` | `sub_4173F0` | 255 | game | `pools`: `ypools_quit` | src/ysf/pools.c, src/ysf/pools.h |
| `0x4174f0` | `MonsterAxisTable_431C10__Build_4174F0` | 230 | game | `pools`: `build_23` | src/gobj.c |
| `0x4175e0` | `sub_4175E0` | 75 | game | `pools`: `quit_23` | src/ysf/pools.c |
| `0x417630` | `AxisTable_431D30__Build_417630` | 232 | game | `pools`: `build_16` | src/gobj.c |
| `0x417720` | `sub_417720` | 75 | game | `pools`: `quit_16` | src/ysf/pools.c |
| `0x417770` | `AxisTable_431E50__Build_417770` | 232 | game | `pools`: `build_9` | src/gobj.c |
| `0x417860` | `sub_417860` | 75 | game | `pools`: `quit_9` | src/ysf/pools.c |
| `0x4178b0` | `AxisTable_431F70__Build_4178B0` | 232 | game | `pools`: `build_0` | src/gobj.c |
| `0x4179a0` | `sub_4179A0` | 75 | game | `pools`: `quit_0` | src/ysf/pools.c |
| `0x4179f0` | `AxisTable_432090__Build_4179F0` | 232 | game | `pools`: `build_2` | src/gobj.c |
| `0x417ae0` | `sub_417AE0` | 75 | game | `pools`: `quit_2` | src/ysf/pools.c |
| `0x417b30` | `AxisTable_4321B0__Build_417B30` | 232 | game | `pools`: `build_3` | src/gobj.c |
| `0x417c20` | `sub_417C20` | 75 | game | `pools`: `quit_3` | src/ysf/pools.c |
| `0x417c70` | `AxisTable_4322D0__Build_417C70` | 232 | game | `pools`: `build_4` | src/gobj.c |
| `0x417d60` | `sub_417D60` | 75 | game | `pools`: `quit_4` | src/ysf/pools.c |
| `0x417db0` | `AxisTable_4323F0__Build_417DB0` | 232 | game | `pools`: `build_5` | src/gobj.c |
| `0x417ea0` | `sub_417EA0` | 75 | game | `pools`: `quit_5` | src/ysf/pools.c |
| `0x417ef0` | `AxisTable_432510__Build_417EF0` | 230 | game | `pools`: `build_6` | src/gobj.c |
| `0x417fe0` | `sub_417FE0` | 75 | game | `pools`: `quit_6` | src/ysf/pools.c |
| `0x418030` | `AxisTable_432630__Build_418030` | 232 | game | `pools`: `build_7` | src/gobj.c |
| `0x418120` | `sub_418120` | 75 | game | `pools`: `quit_7` | src/ysf/pools.c |
| `0x418170` | `AxisTable_432750__Build_418170` | 232 | game | `pools`: `build_8` | src/gobj.c |
| `0x418260` | `sub_418260` | 75 | game | `pools`: `quit_8` | src/ysf/pools.c |
| `0x4182b0` | `AxisTable_432870__Build_4182B0` | 232 | game | `pools`: `build_10` | src/gobj.c |
| `0x4183a0` | `sub_4183A0` | 75 | game | `pools`: `quit_10` | src/ysf/pools.c |
| `0x4183f0` | `AxisTable_432990__Build_4183F0` | 232 | game | `pools`: `build_11` | src/gobj.c |
| `0x4184e0` | `sub_4184E0` | 75 | game | `pools`: `quit_11` | src/ysf/pools.c |
| `0x418530` | `AxisTable_432AB0__Build_418530` | 232 | game | `pools`: `build_12` | src/gobj.c |
| `0x418620` | `sub_418620` | 75 | game | `pools`: `quit_12` | src/ysf/pools.c |
| `0x418670` | `AxisTable_432BD0__Build_418670` | 232 | game | `pools`: `build_13` | src/gobj.c |
| `0x418760` | `sub_418760` | 75 | game | `pools`: `quit_13` | src/ysf/pools.c |
| `0x4187b0` | `sub_4187B0` | 32 | game | `pools`: `ypool_init` | src/ysf/pools.c, src/ysf/pools.h |
| `0x4187d0` | `Teardown_4187D0` | 62 | game | `pools`: `ypool_quit` | src/ysf/pools.c, src/ysf/pools.h |
| `0x418810` | `AxisTable_432CF0__Build_418810` | 176 | game | `pools`: `build_hits` | src/gobj.c |
| `0x4188c0` | `AxisTable_432E10__Build_4188C0` | 232 | game | `pools`: `build_14` | src/gobj.c |
| `0x4189b0` | `sub_4189B0` | 75 | game | `pools`: `quit_14` | src/ysf/pools.c |
| `0x418a00` | `AxisTable_432F30__Build_418A00` | 232 | game | `pools`: `build_15` | src/gobj.c |
| `0x418af0` | `sub_418AF0` | 75 | game | `pools`: `quit_15` | src/ysf/pools.c |
| `0x418b40` | `AxisTable_433050__Build_418B40` | 232 | game | `pools`: `build_1` | src/gobj.c |
| `0x418c30` | `sub_418C30` | 75 | game | `pools`: `quit_1` | src/ysf/pools.c |
| `0x418c80` | `AxisTable_433170__Build_418C80` | 232 | game | `pools`: `build_17` | src/gobj.c |
| `0x418d70` | `sub_418D70` | 75 | game | `pools`: `quit_17` | src/ysf/pools.c |
| `0x418dc0` | `AxisTable_433290__Build_418DC0` | 232 | game | `pools`: `build_18` | src/gobj.c |
| `0x418eb0` | `sub_418EB0` | 75 | game | `pools`: `quit_18` | src/ysf/pools.c |
| `0x418f00` | `AxisTable_4333B0__Build_418F00` | 232 | game | `pools`: `build_20` | src/gobj.c |
| `0x418ff0` | `sub_418FF0` | 75 | game | `pools`: `quit_20` | src/ysf/pools.c |
| `0x419040` | `AxisTable_4334D0__Build_419040` | 230 | game | `pools`: `build_19` | src/gobj.c |
| `0x419130` | `sub_419130` | 75 | game | `pools`: `quit_19` | src/ysf/pools.c |
| `0x419180` | `AxisTable_4335F0__Build_419180` | 232 | game | `pools`: `build_21` | src/gobj.c |
| `0x419270` | `sub_419270` | 75 | game | `pools`: `quit_21` | src/ysf/pools.c |
| `0x4192c0` | `AxisTable_433710__Build_4192C0` | 230 | game | `pools`: `build_22` | src/gobj.c |
| `0x4193b0` | `sub_4193B0` | 75 | game | `pools`: `quit_22` | src/ysf/pools.c |
| `0x419400` | `?` | 0 | game | `cursor`: `ycursor_ctor` | src/ysf/cursor.c, src/ysf/cursor.h |
| `0x4194c0` | `cursor_update_4194C0` | 1996 | game | `cursor`: `cursor_update` | src/rcursor.c |
| `0x419c90` | `cursor_turn_419C90` | 130 | game | `cursor`: `ycursor_turn` | src/ysf/cursor.c, src/ysf/cursor.h |
| `0x419d20` | `sub_419D20` | 93 | game | `cursor`: `cursor_scale` | src/gboot.c |
| `0x419d80` | `sub_419D80` | 85 | game | `cursor`: `ycursor_limits` | src/gboot.c, src/ysf/cursor.c, src/ysf/cursor.h |
| `0x419de0` | `sub_419DE0` | 241 | game | `cursor`: `cursor_place` | src/rcursor.c |
| `0x419ee0` | `cursor_draw_419EE0` | 469 | game | `cursor`: `cursor_draw` | src/rcursor.c |
| `0x41a0c0` | `sub_41A0C0` | 22 | game | `cursor`: `yatan2` | src/ysf/cursor.c, src/ysf/cursor.h |
| `0x41a0e0` | `sub_41A0E0` | 23 | game | `cursor`: `yflash_colors` | src/ysf/cursor.c, src/ysf/cursor.h |
| `0x41a110` | `sub_41A110` | 727 | game | `update`: `ymesh_home` | src/ysf/update.c, src/ysf/update.h |
| `0x41a400` | `sub_41A400` | 130 | game | `update`: `yretry` | src/ysf/update.c, src/ysf/update.h |
| `0x41a490` | `game_title_41A490` | 120 | game | `update`: `ytitle` | src/ysf/update.c, src/ysf/update.h |
| `0x41a510` | `sub_41A510` | 1273 | game | `update`: `ygame_over` | src/ysf/update.c, src/ysf/update.h |
| `0x41aa10` | `game_update_41AA10` | 4378 | game | `update`: `ygame_update` | src/ysf/update.c, src/ysf/update.h |
| `0x41bb30` | `Region_UpdateAndProcess_41BB30` | 62 | game | `update`: `ygstep_update` | src/ysf/update.c, src/ysf/update.h |
| `0x41bb70` | `objs_sweep_41BB70` | 1016 | game | `update`: `objs_sweep` | src/gobj.c |
| `0x41bf70` | `objs_reset_41BF70` | 1865 | game | `update`: `objs_reset` | src/gobj.c |
| `0x41c6c0` | `ray_cast_b_41C6C0` | 424 | game | `cast`: `ray_cast_b` | src/gcast.c |
| `0x41c870` | `sub_41C870` | 424 | game | `cast`: `ray_cast_a` | src/gcast.c |
| `0x41ca20` | `sub_41CA20` | 476 | game | `cast`: `ray_cast_c` | src/gcast.c |
| `0x41cc00` | `sweep_meshes_41CC00` | 718 | game | `cast`: `sweep_meshes` | src/gcast.c |
| `0x41ced0` | `sweep_meshes_c_41CED0` | 727 | game | `cast`: `sweep_meshes_c` | src/gcast.c |
| `0x41d1b0` | `fps_draw_41D1B0` | 216 | game | `cast`: `yfps_draw` | src/ysf/cast.c, src/ysf/cast.h |
| `0x41d290` | `sub_41D290` | 735 | game | `cast`: `yhud_task` | src/ysf/cast.c, src/ysf/cast.h |
| `0x41d570` | `sub_41D570` | 749 | game | `cast`: `lantern_draw` | src/gupdate.c |
| `0x41d860` | `sub_41D860` | 118 | game | `cast`: `p58ee_free` | src/ysf/cast.c |
| `0x41d8e0` | `PoolManager435E10__Alloc_41D8E0` | 253 | game | `cast`: `p58ed_alloc` | src/ysf/cast.c |
| `0x41d9e0` | `sub_41D9E0` | 118 | game | `cast`: `p58ed_free` | src/ysf/cast.c |
| `0x41da60` | `sweep_to_world_41DA60` | 86 | game | `cast`: `sweep_to_world` | src/gcast.c |
| `0x41dac0` | `sub_41DAC0` | 129 | game | `cast`: `sweep_set` | src/gcast.c |
| `0x41db50` | `sweep_to_local_41DB50` | 124 | game | `cast`: `sweep_to_local` | src/gcast.c |
| `0x41dbd0` | `plane_set_41DBD0` | 142 | game | `collide`: `plane_set` | src/gcast.c |
| `0x41dc60` | `tri_center_41DC60` | 102 | game | `collide`: `tri_center` | src/gcast.c |
| `0x41dcd0` | `tri_finish_41DCD0` | 193 | game | `cast`: `tri_finish` | src/gcast.c |
| `0x41dda0` | `ray_hit_to_world_41DDA0` | 85 | game | `cast`: `ray_hit_to_world` | src/gcast.c |
| `0x41de00` | `decal_set_41DE00` | 124 | game | `cast`: `ray_to_local` | src/gcast.c |
| `0x41de80` | `sub_41DE80` | 29 | game | `region`: `yinput_put` | src/ysf/region.c, src/ysf/region.h |
| `0x41dea0` | `rs_light_set_41DEA0` | 91 | game | `region`: `rs_light_set` | src/rscene.c |
| `0x41df00` | `sub_41DF00` | 179 | game | `region`: `cams_init` | src/gtables.c |
| `0x41dfc0` | `sub_41DFC0` | 724 | game | `region`: `rv_follow` | src/rview.c |
| `0x41e2a0` | `sub_41E2A0` | 2033 | game | `region`: `gcams_update` | src/gregion.c |
| `0x41eaa0` | `gcams_slot_41EAA0` | 68 | game | `region`: `gcams_slot` | src/gregion.c |
| `0x41eaf0` | `sub_41EAF0` | 409 | game | `region`: `gcams_reset` | src/gregion.c |
| `0x41ec90` | `gcam_reset_41EC90` | 380 | game | `region`: `gcam_reset` | src/gregion.c |
| `0x41ee10` | `sub_41EE10` | 115 | game | `region`: `ycam_add` | src/ysf/region.c, src/ysf/region.h |
| `0x41ee90` | `sub_41EE90` | 716 | game | `region`: `gcam_spec_eval` | src/gregion.c |
| `0x41f160` | `sub_41F160` | 228 | game | `region`: `gcam_terms_update` | src/gregion.c |
| `0x41f250` | `sub_41F250` | 390 | game | `region`: `gcams_pick` | src/gregion.c |
| `0x41f3e0` | `sub_41F3E0` | 79 | game | `region`: `gshape_xform` | src/gregion.c |
| `0x41f430` | `ease01_41F430` | 49 | game | `gmath`: `ease01` | src/gmath.c |
| `0x41f470` | `gentry_reset_41F470` | 39 | game | `region`: `gentry_reset` | src/gregion.c |
| `0x41f4b0` | `cams_init_41F4B0` | 137 | game | `region`: `entries_init` | src/gtables.c |
| `0x41f540` | `sub_41F540` | 497 | game | `region`: `gentries_update` | src/gregion.c |
| `0x41f740` | `sub_41F740` | 516 | game | `region`: `gentry_exit` | src/ysf/region.c |
| `0x41f950` | `Rec_43AA20__Alloc_41F950` | 68 | game | `region`: `gentry_slot` | src/ysf/region.c, src/ysf/region.h |
| `0x41f9a0` | `gentries_reset_41F9A0` | 44 | game | `region`: `gentries_reset` | src/gregion.c |
| `0x41f9d0` | `sub_41F9D0` | 84 | game | `region`: `gentries_add` | src/gscr_scene.c |
| `0x41fa30` | `region_bounds_41FA30` | 121 | game | `region`: `region_bounds` | src/gscr_scene.c |
| `0x41fab0` | `sub_41FAB0` | 255 | game | `region`: `gentry_setup` | src/gscr_scene.c |
| `0x41fbb0` | `sub_41FBB0` | 135 | game | `region`: `gentry_at` | src/ysf/region.c, src/ysf/region.h |
| `0x41fc40` | `PoolManager43AC40__Alloc_41FC40` | 253 | game | `region`: `alloc_script` | src/gobj.c |
| `0x41fd40` | `sub_41FD40` | 118 | game | `region`: `free_script` | src/gobj.c |
| `0x41fdc0` | `gzone_reset_41FDC0` | 33 | game | `region`: `gzone_reset` | src/gregion.c |
| `0x41fdf0` | `entries_init_41FDF0` | 134 | game | `region`: `fog_init` | src/gtables.c |
| `0x41fe80` | `sub_41FE80` | 1100 | game | `region`: `fog_blend` | src/gregion.c |
| `0x4202d0` | `fog_slot_4202D0` | 62 | game | `region`: `fog_slot` | src/gregion.c |
| `0x420310` | `fog_reset_420310` | 68 | game | `region`: `fog_reset` | src/gregion.c |
| `0x420360` | `fog_zone_new_420360` | 103 | game | `region`: `yfog_zone_new` | src/ysf/region.c, src/ysf/region.h |
| `0x4203d0` | `fog_color_4203D0` | 162 | game | `region`: `fog_color` | src/gregion.c |
| `0x420480` | `ripple_spawn_420480` | 124 | game | `ripple`: `ripple_spawn` | src/gxx.c |
| `0x420500` | `ripple_spawn_turned_420500` | 194 | game | `ripple`: `ripple_spawn_turned` | src/gxx.c |
| `0x4205d0` | `ripples_update_4205D0` | 173 | game | `ripple`: `ripples_update` | src/rparticles.c |
| `0x420680` | `sub_420680` | 1212 | game | `ripple`: `particles_draw` | src/rparticles.c |
| `0x420b40` | `sub_420B40` | 98 | game | `ripple`: `vb24_put` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x420bb0` | `GlobalObj55A074__Alloc_420BB0` | 253 | game | `ripple`: `ripple_alloc` | src/gobj.c |
| `0x420cb0` | `rs_upload_camera_420CB0` | 110 | game | `drawlist`: `rs_upload_camera` | src/rxform.c |
| `0x420d20` | `sub_420D20` | 1442 | game | `ripple`: `ysv_save` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x4212d0` | `sv_delete_4212D0` | 250 | game | `save`: `ysv_delete` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x4213d0` | `?` | 0 | game | `save`: `ysv_ok` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x4213e0` | `sv_load_4213E0` | 1238 | game | `save`: `ysv_load` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x4218c0` | `sub_4218C0` | 958 | game | `save`: `ysv_info` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x421cc0` | `map_dir_421CC0` | 77 | game | `save`: `map_dir` | src/gload.c |
| `0x421d10` | `GetResourceType_421D10` | 118 | game | `save`: `ystage_of` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x421e70` | `map_change_start_421E70` | 560 | game | `ripple`: `ymap_change` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x4220a0` | `bgm_find_4220A0` | 46 | game | `save`: `bgm_find` | src/gload.c |
| `0x4220d0` | `sub_4220D0` | 1627 | game | `save`: `ygload` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x422730` | `sub_422730` | 2252 | game | `save`: `ymap_load` | src/ysf/ysave.c, src/ysf/ysave.h |
| `0x423030` | `scene_file_load_423030` | 518 | game | `scene`: `yscene_load` | src/ysf/scene.c, src/ysf/scene.h |
| `0x423240` | `sub_423240` | 436 | game | `scene`: `ybgm_play` | src/ysf/scene.c, src/ysf/scene.h |
| `0x423400` | `sub_423400` | 109 | game | `scene`: `yvoice_say` | src/ysf/boss7.c, src/ysf/scene.c, src/ysf/scene.h |
| `0x423470` | `bgm_stop_423470` | 25 | game | `scene`: `ybgm_stop` | src/ysf/scene.c, src/ysf/scene.h |
| `0x423490` | `scene_chain_423490` | 192 | game | `scene`: `yscene_chain` | src/ysf/scene.c, src/ysf/scene.h |
| `0x423550` | `sub_423550` | 1257 | game | `scene`: `ymap_objs` | src/ysf/scene.c, src/ysf/scene.h |
| `0x423a40` | `sub_423A40` | 484 | game | `scene`: `ymap_fx` | src/ysf/scene.c, src/ysf/scene.h |
| `0x423c30` | `sub_423C30` | 658 | game | `scene`: `ymap_fog` | src/ysf/scene.c, src/ysf/scene.h |
| `0x423ed0` | `sub_423ED0` | 372 | game | `scene`: `ymap_cams` | src/ysf/scene.c, src/ysf/scene.h |
| `0x424050` | `map_exits_load_424050` | 783 | game | `scene`: `ymap_exits` | src/ysf/scene.c, src/ysf/scene.h |
| `0x424360` | `player_place_424360` | 425 | game | `scene`: `yplayer_place` | src/ysf/scene.c, src/ysf/scene.h |
| `0x424510` | `sub_424510` | 829 | game | `scene`: `ymap_actors` | src/ysf/scene.c, src/ysf/scene.h |
| `0x424850` | `sub_424850` | 381 | game | `scene`: `ymap_sbe` | src/ysf/scene.c, src/ysf/scene.h |
| `0x4249d0` | `sub_4249D0` | 69 | game | `scene`: `yclip_set` | src/ysf/scene.c, src/ysf/scene.h |
| `0x424a20` | `script_start_424A20` | 2861 | game | `scene`: `yscript_start` | src/ysf/scene.c, src/ysf/scene.h |
| `0x425550` | `mesh_find_425550` | 74 | game | `scene`: `ymesh_find` | src/gxx.h, src/ysf/scene.c, src/ysf/scene.h |
| `0x4255a0` | `sub_4255A0` | 43 | game | `scndata`: `actor_by_sid` | src/gscr_actor.c |
| `0x4255d0` | `sub_4255D0` | 106 | game | `scndata`: `actor_id` | src/gactnew.c |
| `0x425640` | `PoolManager43D6E0__Alloc_425640` | 253 | game | `scndata`: `alloc_scn0` | src/gobj.c |
| `0x425740` | `sub_425740` | 118 | game | `scndata`: `free_scn0` | src/gobj.c |
| `0x4257c0` | `PoolManager43D840__Alloc_4257C0` | 253 | game | `scndata`: `alloc_scn1` | src/gobj.c |
| `0x4258c0` | `sub_4258C0` | 118 | game | `scndata`: `free_scn1` | src/gobj.c |
| `0x425940` | `PoolManager43D9A0__Alloc_425940` | 253 | game | `scndata`: `alloc_scn2` | src/gobj.c |
| `0x425a40` | `sub_425A40` | 118 | game | `scndata`: `free_scn2` | src/gobj.c |
| `0x425ac0` | `PoolManager43DB00__Alloc_425AC0` | 253 | game | `scndata`: `alloc_scn3` | src/gobj.c |
| `0x425bc0` | `sub_425BC0` | 118 | game | `scndata`: `free_scn3` | src/gobj.c |
| `0x425c40` | `kind_find_425C40` | 109 | game | `scndata`: `kind_find` | src/gactnew.c |
| `0x425cb0` | `scn_data_load_425CB0` | 641 | game | `scndata`: `scn_data_load` | src/gdata.c |
| `0x425f50` | `scene_list_load_425F50` | 861 | game | `scndata`: `scene_list_load` | src/gdata.c |
| `0x4262b0` | `map_find_4262B0` | 190 | game | `scndata`: `map_find` | src/gscr_scene.c |
| `0x426370` | `sub_426370` | 895 | game | `scndata`: `ta_records_load` | src/gdata.c |
| `0x4266f0` | `sub_4266F0` | 977 | game | `scndata`: `ta_records_save` | src/gtarec.c |
| `0x426ad0` | `sub_426AD0` | 846 | game | `scndata`: `ta2_records_load` | src/gdata.c |
| `0x426e20` | `sub_426E20` | 963 | game | `scndata`: `ta2_records_save` | src/gtarec.c |
| `0x4271f0` | `sub_4271F0` | 97 | game | `scndata`: `flash_reset` | src/gfade.c |
| `0x427260` | `flash_layout_427260` | 126 | game | `sound`: `flash_layout` | src/gfade.c |
| `0x4272e0` | `fade_update_4272E0` | 298 | game | `sound`: `fade_update` | src/gfade.c |
| `0x427410` | `sub_427410` | 251 | game | `sound`: `flash_draw` | src/rfx.c |
| `0x427510` | `sub_427510` | 1575 | game | `sound`: `transition_draw` | src/rfx.c |
| `0x427b40` | `sub_427B40` | 91 | game | `sound`: `flash_put` | src/ysf/sound.c, src/ysf/sound.h |
| `0x427ba0` | `sub_427BA0` | 810 | game | `sound`: `bgm_table_load` | src/gdata.c |
| `0x427ed0` | `sub_427ED0` | 1152 | game | `sound`: `effect_table_load` | src/gtables.c |
| `0x428390` | `gs_effect_load_428390` | 251 | game | `sound`: `gs_effect_load` | src/gsound.c |
| `0x428490` | `sub_428490` | 91 | game | `sound`: `effect_preload` | src/gtables.c |
| `0x4284f0` | `fx_preload_4284F0` | 35 | game | `sound`: `yfx_preload` | src/ysf/sound.c, src/ysf/sound.h |
| `0x428520` | `gs_play_428520` | 64 | game | `sound`: `gs_play` | src/gsound.c |
| `0x428560` | `gs_play_at_428560` | 64 | game | `sound`: `gs_play_at` | src/gsound.c |
| `0x4285a0` | `sa_se_4285A0` | 203 | game | `sound`: `ysa_se` | src/ysf/sound.c, src/ysf/sound.h |
| `0x428670` | `sub_428670` | 20 | game | `sound`: `yse_fade` | src/ysf/sound.c, src/ysf/sound.h |
| `0x428690` | `img_table_load_428690` | 135 | game | `sound`: `img_table_load` | src/gtables.c |
| `0x428720` | `sub_428720` | 168 | game | `hud`: `model_table_load` | src/gtables.c |
| `0x4287d0` | `sub_4287D0` | 44 | game | `hud`: `yhud_text` | src/ysf/hud.c, src/ysf/hud.h |
| `0x428800` | `hud_time_428800` | 239 | game | `hud`: `hud_time` | src/rhud.c |
| `0x4288f0` | `sub_4288F0` | 69 | game | `hud`: `hud_set` | src/rhud.c |
| `0x428940` | `sub_428940` | 177 | game | `hud`: `hud_update` | src/rhud.c |
| `0x428a00` | `hud_color_428A00` | 215 | game | `hud`: `hud_color` | src/rhud.c |
| `0x428ae0` | `hud_bar_428AE0` | 730 | game | `hud`: `hud_bar` | src/rhud.c |
| `0x428dc0` | `sub_428DC0` | 2063 | game | `hud`: `yhud_main` | src/ysf/hud.c, src/ysf/hud.h |
| `0x4295d0` | `sub_4295D0` | 485 | game | `hud`: `yhud_mp` | src/ysf/hud.c, src/ysf/hud.h |
| `0x4297c0` | `sub_4297C0` | 787 | game | `hud`: `yhud_mp_ready` | src/ysf/hud.c, src/ysf/hud.h |
| `0x429ae0` | `sub_429AE0` | 405 | game | `hud`: `yhud_boost` | src/ysf/hud.c, src/ysf/hud.h |
| `0x429c80` | `sub_429C80` | 2847 | game | `hud`: `yhud_draw` | src/ysf/hud.c, src/ysf/hud.h |
| `0x42a7b0` | `aso_ent_ctor_42A7B0` | 20 | game | `gstate`: `yaso_ctor` | src/ysf/gtabs.c, src/ysf/gtabs.h |
| `0x42a7d0` | `gt_arr_free_42A7D0` | 28 | game | `gstate`: `yaso_free` | src/ysf/gtabs.c, src/ysf/gtabs.h |
| `0x42a7f0` | `ani_free_42A7F0` | 32 | game | `gstate`: `yani_free` | src/ysf/gtabs.c, src/ysf/gtabs.h |
| `0x42a810` | `sub_42A810` | 20 | game | `gstate`: `ysword_ctor` | src/ysf/gtabs.c, src/ysf/gtabs.h |
| `0x42a830` | `Obj4BA630__Free_42A830` | 28 | game | `gstate`: `ysword_free` | src/ysf/gtabs.c, src/ysf/gtabs.h |
| `0x42a870` | `sub_42A870` | 875 | game | `gstate`: `ygame_tables_init` | src/ysf/gtabs.c, src/ysf/gtabs.h |
| `0x42abe0` | `gq_tables_free_42ABE0` | 563 | game | `gstate`: `ygame_tables_free` | src/ysf/gtabs.c, src/ysf/gtabs.h |
| `0x42ae20` | `frame_pre_42AE20` | 379 | game | `gstate`: `frame_pre` | src/gframe.c |
| `0x42afa0` | `pause_toggle_42AFA0` | 252 | game | `gstate`: `ypause_toggle` | src/ysf/gstate.c, src/ysf/gstate.h |
| `0x42b0a0` | `shop_toggle_42B0A0` | 235 | game | `gstate`: `yshop_toggle` | src/ysf/gstate.c, src/ysf/gstate.h |
| `0x42b190` | `sub_42B190` | 1971 | game | `gstate`: `yitem_use` | src/ysf/gstate.c, src/ysf/gstate.h |
| `0x42b950` | `ang_from_deg_42B950` | 154 | game | `gstate`: `ang_from_deg` | src/genemy_c.c |
| `0x42b9f0` | `deg_wrap_rad_42B9F0` | 77 | game | `gstate`: `deg_wrap_rad` | src/gscr_scene.c |
| `0x42ba40` | `sub_42BA40` | 376 | game | `gstate`: `ystats_by_kind` | src/ysf/gstats.c, src/ysf/gstats.h |
| `0x42bbe0` | `sub_42BBE0` | 141 | game | `gstate`: `yitem_worn` | src/ysf/gstate.c, src/ysf/gstate.h |
| `0x42bc70` | `sub_42BC70` | 177 | game | `gstate`: `ycheckpoint` | src/ysf/gstate.c, src/ysf/gstate.h |
| `0x42bd30` | `light_dir_set_42BD30` | 115 | game | `gstate`: `light_dir_set` | src/gscr_env.c |
| `0x42bdb0` | `sub_42BDB0` | 173 | game | `gstate`: `light_amb_set` | src/gscr_env.c |
| `0x42be60` | `sub_42BE60` | 120 | game | `gstate`: `yitem_price` | src/ysf/gstate.c, src/ysf/gstate.h |
| `0x42bf20` | `pl_revive_all_42BF20` | 163 | game | `gstate`: `ypl_revive` | src/ysf/gstate.c, src/ysf/gstate.h |
| `0x42bfd0` | `fmt_time_42BFD0` | 134 | game | `gstate`: `fmt_time` | src/rtitle.c |
| `0x42c060` | `sub_42C060` | 253 | game | `gstate`: `alloc_shop` | src/gobj.c |
| `0x42c160` | `sub_42C160` | 118 | game | `gstate`: `free_shop` | src/gobj.c |
| `0x42c1e0` | `PoolManager445B30__Alloc_42C1E0` | 253 | game | `textsub`: `alloc_19` | src/ysf/textsub.c |
| `0x42c2e0` | `sub_42C2E0` | 118 | game | `textsub`: `free_19` | src/ysf/textsub.c |
| `0x42c360` | `sub_42C360` | 160 | game | `textsub`: `item_make_ts` | src/ysf/textsub.c |
| `0x42c400` | `str_subst_find_42C400` | 105 | game | `textsub`: `str_subst_find` | src/strutil.c |
| `0x42c470` | `Delta_42C470` | 15 | game | `textsub`: `ytextsub_cmp` | src/ysf/textsub.c, src/ysf/textsub.h |
| `0x42c480` | `sub_42C480` | 1572 | game | `textsub`: `ytextsub_load` | src/ysf/textsub.c, src/ysf/textsub.h |
| `0x42cab0` | `str_subst_apply_42CAB0` | 300 | game | `textsub`: `str_subst_apply` | src/strutil.c |
| `0x42cbe0` | `__0__vector_UItem56_447__V__allocator_UItem56_447___std___std__QAE_XZ_42CBE0` | 97 | game | `ini`: `items_init` | src/ginifile.c |
| `0x42cc50` | `sub_42CC50` | 332 | game | `textsub`: `items_reserve` | src/ysf/textsub.c, src/ysf/textsub.h |
| `0x42cda0` | `sub_42CDA0` | 162 | game | `textsub`: `items_push_back_ts` | src/ysf/textsub.c |
| `0x42ce50` | `sub_42CE50` | 181 | game | `textsub`: `items_insert_it_ts` | src/ysf/textsub.c |
| `0x42cf80` | `__0___Vector_val_UItem56_447__V__allocator_UItem56_447___std___std__IAE_V__allocator_UItem56_447___1__Z_42CF80` | 81 | game | `textsub`: `vec_val_init_ts` | src/ysf/textsub.c |
| `0x42cfe0` | `sub_42CFE0` | 830 | game | `textsub`: `items_insert_n_ts` | src/ysf/textsub.c |
| `0x42d320` | `sub_42D320` | 90 | game | `textsub`: `aux_init_ts` | src/ysf/textsub.c |
| `0x42d380` | `sub_42D380` | 126 | game | `ini`: `item_copy` | src/ginifile.c |
| `0x42d400` | `Item56_447___Umove_42D400` | 36 | game | `ini`: `items_umove` | src/ginifile.c |
| `0x42d430` | `sub_42D430` | 91 | game | `ini`: `items_copy_back_t` | src/ginifile.c |
| `0x42d490` | `sub_42D490` | 60 | game | `textsub`: `items_copy_back_a` | src/ysf/textsub.c |
| `0x42d4e0` | `mot_value_42D4E0` | 64 | game | `textsub`: `mot_value` | src/gactmove.c |
| `0x42d520` | `obj_dec_counts_42D520` | 47 | game | `textsub`: `obj_dec_counts` | src/gupdate.c |
| `0x42d560` | `actor_new_42D560` | 158 | game | `textsub`: `actor_new` | src/gactnew.c |
| `0x42d600` | `GoActor__vf4` | 27 | game | `acttick`: `yactor_delete` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x42d620` | `actor_dtor_42D620` | 177 | game | `acttick`: `yactor_dtor` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x42d6e0` | `actor_kill_42D6E0` | 72 | game | `acttick`: `actor_kill` | src/gobj.c |
| `0x42d730` | `sub_42D730` | 2050 | game | `acttick`: `actor_init` | src/ysf/acttick.c |
| `0x42e080` | `actor_place_42E080` | 642 | game | `acttick`: `actor_place` | src/genemy_c.c |
| `0x42e310` | `GoActor__vf8` | 15 | game | `aistep`: `yactor_update` | src/ysf/aistep.c, src/ysf/aistep.h |
| `0x42e320` | `gcam_subject_42E320` | 114 | game | `region`: `gcam_subject` | src/gregion.c |
| `0x42e3a0` | `actor_move_42E3A0` | 6132 | game | `acttick`: `actor_move` | src/gactmove.c |
| `0x42fba0` | `act_tick_42FBA0` | 3089 | game | `acttick`: `act_tick` | src/gacttick.c |
| `0x4307c0` | `sub_4307C0` | 200 | game | `acttick`: `yemotion_new` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x430890` | `actor_path_set_430890` | 92 | game | `acttick`: `actor_path_set` | src/gactnew.c |
| `0x4308f0` | `sub_4308F0` | 123 | game | `acttick`: `yact_path_pick` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x430970` | `act_step_se_430970` | 304 | game | `acttick`: `act_step_se` | src/gacttick.c |
| `0x430aa0` | `sub_430AA0` | 222 | game | `motion`: `yact_se` | src/ysf/motion.c, src/ysf/motion.h |
| `0x430b80` | `sub_430B80` | 78 | game | `acttick`: `yact_hold` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x430bd0` | `sub_430BD0` | 120 | game | `acttick`: `yact_anim_init` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x430c50` | `sub_430C50` | 1222 | game | `acttick`: `yact_preload` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x4312e0` | `PoolManager4496D0__Alloc_4312E0` | 253 | game | `acttick`: `alloc_emotion` | src/ysf/acttick.c |
| `0x4313e0` | `sub_4313E0` | 118 | game | `locus`: `free_emotion` | src/gobj.c |
| `0x431460` | `sub_431460` | 61 | game | `acttick`: `rand_dir_xz` | src/gxxnew.c |
| `0x4314a0` | `sub_4314A0` | 91 | game | `acttick`: `rand_ring_xz` | src/gxxnew.c |
| `0x431500` | `Vec3_Equal_431500` | 52 | game | `acttick`: `actor_vec3_eq` | src/gactmove.c |
| `0x431540` | `sweep_init_431540` | 180 | game | `mesh`: `sweep_init` | src/gactmove.c |
| `0x431600` | `sub_431600` | 2880 | game | `acttick`: `act_push` | src/gactpush.c |
| `0x432140` | `hit_start_432140` | 223 | game | `damage`: `hit_start` | src/ghit.c |
| `0x432220` | `sub_432220` | 1027 | game | `player`: `yactor_die1` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x432630` | `state1_of_42E310_432630` | 174 | game | `player`: `yactor_state1` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x4326e0` | `act_hover_4326E0` | 229 | game | `player`: `act_hover` | src/gactidle.c |
| `0x4327d0` | `act_idle_4327D0` | 85 | game | `player`: `act_idle` | src/gactidle.c |
| `0x432830` | `act_motion_432830` | 3068 | game | `player`: `act_motion` | src/gactidle.c |
| `0x433440` | `act_wander_433440` | 418 | game | `player`: `act_wander` | src/gactidle.c |
| `0x4335f0` | `sub_4335F0` | 1155 | game | `player`: `pl_talk` | src/gplstate.c |
| `0x433a90` | `sub_433A90` | 647 | game | `player`: `ypl_revive_item` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x433d20` | `status_cure_433D20` | 31 | game | `player`: `ypl_boosts_end` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x433d40` | `pl_auras_off_433D40` | 139 | game | `player`: `ypl_auras_off` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x433dd0` | `sub_433DD0` | 139 | game | `player`: `ypl_auras2_off` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x433e60` | `sub_433E60` | 1499 | game | `player`: `ypl_auras` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x434440` | `sub_434440` | 1150 | game | `player`: `ypl_auras2` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x4348c0` | `sub_4348C0` | 1194 | game | `player`: `ypl_status` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x434d70` | `sub_434D70` | 412 | game | `player`: `ypl_boost_tick` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x434f10` | `sub_434F10` | 1732 | game | `player`: `ypl_status_add` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x4355e0` | `sub_4355E0` | 1534 | game | `player`: `ypl_boost_add` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x435be0` | `sub_435BE0` | 326 | game | `player`: `ymot_locus` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x435d30` | `act_near_ground_435D30` | 235 | game | `player`: `act_near_ground` | src/gactidle.c |
| `0x435e20` | `pl_skin_435E20` | 83 | game | `player`: `ypl_skin` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x435e80` | `sub_435E80` | 7578 | game | `player`: `ypl_state` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x437c40` | `pl_sword_pick_437C40` | 267 | game | `player`: `ypl_sword_pick` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x437d50` | `sub_437D50` | 607 | game | `player`: `ypl_gauge_add` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x437fb0` | `sub_437FB0` | 1351 | game | `player`: `ypl_magic` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x438500` | `sub_438500` | 51 | game | `player`: `ypl_magic_kind` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x438600` | `sub_438600` | 41 | game | `player`: `ypl_magic_lv` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x438630` | `sub_438630` | 75 | game | `player`: `ypl_mot_elem` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x4386a0` | `sub_4386A0` | 1266 | game | `player`: `ypl_attack` | src/ysf/plstate.c, src/ysf/plstate.h |
| `0x438bb0` | `Matrix44E__SetRotationY_438BB0` | 91 | game | `actai`: `act_rot_y` | src/gactidle.c |
| `0x438c10` | `pl_reset_438C10` | 482 | game | `actai`: `pl_reset` | src/gscr_actor.c |
| `0x438e00` | `sub_438E00` | 242 | game | `actai`: `yplayer_die` | src/ysf/actai.c, src/ysf/actai.h |
| `0x438f00` | `player_live_438F00` | 289 | game | `actai`: `player_live` | src/gactpl.c |
| `0x439030` | `player_live1_439030` | 157 | game | `actai`: `player_live1` | src/gactpl.c |
| `0x4390d0` | `actor_state0_4390D0` | 703 | game | `actai`: `yactor_state0` | src/ysf/actai.c, src/ysf/actai.h |
| `0x439390` | `sub_439390` | 253 | game | `actai`: `alloc_locus` | src/gobj.c |
| `0x439490` | `sub_439490` | 118 | game | `locus`: `free_locus` | src/gobj.c |
| `0x439510` | `sub_439510` | 3339 | game | `actai`: `actor_draw_step` | src/gactdraw.c |
| `0x43a220` | `actor_gauge_draw_43A220` | 271 | game | `actai`: `actor_gauge_draw` | src/gactdraw.c |
| `0x43a330` | `sub_43A330` | 318 | game | `actai`: `yactor_spawn` | src/ysf/actai.c, src/ysf/actai.h |
| `0x43a470` | `ai_reset_43A470` | 43 | game | `actai`: `ai_reset` | src/gai.c |
| `0x43a4a0` | `ai_reset2_43A4A0` | 57 | game | `actai`: `ai_reset2` | src/gai.c |
| `0x43a4e0` | `sub_43A4E0` | 237 | game | `actai`: `ai_aim` | src/gai.c |
| `0x43a5f0` | `sub_43A5F0` | 321 | game | `actai`: `ai_sees` | src/gai.c |
| `0x43a740` | `sub_43A740` | 604 | game | `actai`: `ai_chase` | src/gai.c |
| `0x43a9a0` | `sub_43A9A0` | 382 | game | `actai`: `ai_step_ahead` | src/gai.c |
| `0x43ab20` | `ai_face_43AB20` | 88 | game | `actai`: `ai_face` | src/gai.c |
| `0x43ab80` | `ai_hover_43AB80` | 444 | game | `actai`: `ai_hover` | src/gai.c |
| `0x43ad40` | `sub_43AD40` | 345 | game | `actai`: `yactor_child` | src/ysf/actai.c, src/ysf/actai.h |
| `0x43aea0` | `sub_43AEA0` | 524 | game | `actai`: `ai_wander` | src/gai.c |
| `0x43b0b0` | `ai_take_off_43B0B0` | 36 | game | `actai`: `ai_take_off` | src/genemy_c.c |
| `0x43b0e0` | `sub_43B0E0` | 298 | game | `actai`: `ai_probe` | src/gai.c |
| `0x43b210` | `ai_stop_43B210` | 40 | game | `actai`: `ai_stop` | src/gai.c |
| `0x43b240` | `sub_43B240` | 450 | game | `actai`: `ai_walk` | src/gai.c |
| `0x43b410` | `ai_attack_43B410` | 151 | game | `actai`: `ai_attack` | src/gai.c |
| `0x43b4b0` | `act_ai_move_43B4B0` | 105 | game | `actai`: `act_ai_move` | src/gactidle.c |
| `0x43b520` | `sub_43B520` | 2380 | game | `aistep`: `yai_die` | src/ysf/aistep.c, src/ysf/aistep.h |
| `0x43be70` | `ai_init_43BE70` | 188 | game | `aistep`: `ai_init` | src/gai.c |
| `0x43bf30` | `sub_43BF30` | 127 | game | `aistep`: `ai_idle` | src/gai.c |
| `0x43bfb0` | `sub_43BFB0` | 2108 | game | `aistep`: `yai_hit` | src/ysf/aistep.c, src/ysf/aistep.h |
| `0x43c7f0` | `sub_43C7F0` | 173 | game | `aistep`: `ai_event` | src/gaistep.c |
| `0x43c8a0` | `sub_43C8A0` | 2188 | game | `aistep`: `ai_prestep` | src/gaistep.c |
| `0x43d130` | `sub_43D130` | 933 | game | `aistep`: `yai_hop` | src/ysf/aistep.c, src/ysf/aistep.h |
| `0x43d4e0` | `Update_43D4E0` | 282 | game | `enemy`: `yenemy_3` | src/ysf/enemy.c |
| `0x43d600` | `sub_43D600` | 2238 | game | `enemy`: `yen_ai4` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x43ded0` | `Update_43DED0` | 282 | game | `enemy`: `yenemy_4` | src/ysf/enemy.c |
| `0x43dff0` | `sub_43DFF0` | 1651 | game | `enemy`: `yen_ai5` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x43e670` | `Update_43E670` | 300 | game | `enemy`: `yenemy_5` | src/ysf/enemy.c |
| `0x43e7a0` | `sub_43E7A0` | 3183 | game | `enemy`: `yen_ai6` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x43f410` | `Update_43F410` | 282 | game | `enemy`: `yenemy_6` | src/ysf/enemy.c |
| `0x43f530` | `sub_43F530` | 1248 | game | `enemy`: `yen_ai7` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x43fa10` | `Update_43FA10` | 282 | game | `enemy`: `yenemy_7` | src/ysf/enemy.c |
| `0x43fb30` | `sub_43FB30` | 1049 | game | `enemy`: `yen_ai8` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x43ff50` | `Update_43FF50` | 282 | game | `enemy`: `yenemy_8` | src/ysf/enemy.c |
| `0x440070` | `sub_440070` | 2189 | game | `enemy`: `yen_ai9` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x440900` | `Update_440900` | 282 | game | `enemy`: `yenemy_9` | src/ysf/enemy.c |
| `0x440a20` | `sub_440A20` | 785 | game | `enemy`: `yen_ai10` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x440d40` | `Update_440D40` | 282 | game | `enemy`: `yenemy_10` | src/ysf/enemy.c |
| `0x440e60` | `sub_440E60` | 1296 | game | `enemy`: `yen_ai11` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x441380` | `Update_441380` | 282 | game | `enemy`: `yenemy_11` | src/ysf/enemy.c |
| `0x4414a0` | `sub_4414A0` | 909 | game | `enemy`: `yen_ai12` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x441830` | `Update_441830` | 282 | game | `enemy`: `yenemy_12` | src/ysf/enemy.c |
| `0x441950` | `sub_441950` | 1427 | game | `enemy`: `yen_ai13` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x441ef0` | `state13_of_42E310_441EF0` | 724 | game | `enemy`: `yenemy_13` | src/ysf/enemy.c |
| `0x4421d0` | `sub_4421D0` | 2610 | game | `enemy`: `yen_ai14` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x442c20` | `Update_442C20` | 282 | game | `enemy`: `yenemy_14` | src/ysf/enemy.c |
| `0x442d40` | `sub_442D40` | 1285 | game | `enemy`: `yen_ai15` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x443250` | `Update_443250` | 282 | game | `enemy`: `yenemy_15` | src/ysf/enemy.c |
| `0x443370` | `sub_443370` | 2681 | game | `enemy`: `yen_ai16` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x443df0` | `Update_443DF0` | 282 | game | `enemy`: `yenemy_16` | src/ysf/enemy.c |
| `0x443f10` | `sub_443F10` | 2858 | game | `enemy`: `yen_ai17` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x444a60` | `Update_444A60` | 283 | game | `enemy`: `yenemy_17` | src/ysf/enemy.c |
| `0x444b80` | `sub_444B80` | 1273 | game | `enemy`: `yen_ai18` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x445080` | `Update_445080` | 282 | game | `enemy`: `yenemy_18` | src/ysf/enemy.c |
| `0x4451a0` | `sub_4451A0` | 2779 | game | `enemy`: `yen_ai19` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x445c90` | `Update_445C90` | 282 | game | `enemy`: `yenemy_19` | src/ysf/enemy.c |
| `0x445db0` | `sub_445DB0` | 2695 | game | `enemy`: `yen_ai20` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x446850` | `state20_of_42E310_446850` | 282 | game | `enemy`: `yenemy_20` | src/ysf/enemy.c |
| `0x446970` | `sub_446970` | 1311 | game | `enemy`: `yen_ai21` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x446e90` | `Update_446E90` | 282 | game | `enemy`: `yenemy_21` | src/ysf/enemy.c |
| `0x446fb0` | `sub_446FB0` | 1020 | game | `enemy`: `yen_ai22` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x4473b0` | `Update_4473B0` | 282 | game | `enemy`: `yenemy_22` | src/ysf/enemy.c |
| `0x4474d0` | `sub_4474D0` | 2017 | game | `enemy`: `yen_ai23` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x447cd0` | `Update_447CD0` | 282 | game | `enemy`: `yenemy_23` | src/ysf/enemy.c |
| `0x447df0` | `sub_447DF0` | 2959 | game | `enemy`: `yen_ai24` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x448980` | `state24_of_42E310_448980` | 423 | game | `enemy`: `yenemy_24` | src/ysf/enemy.c |
| `0x448b30` | `sub_448B30` | 1320 | game | `enemy`: `yen_ai25` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x449060` | `state25_of_42E310_449060` | 1198 | game | `enemy`: `yenemy_25` | src/ysf/enemy.c |
| `0x449510` | `sub_449510` | 1395 | game | `enemy`: `yen_ai26` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x449a90` | `Update_449A90` | 282 | game | `enemy`: `yenemy_26` | src/ysf/enemy.c |
| `0x449bb0` | `sub_449BB0` | 1384 | game | `enemy`: `yen_ai27` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44a120` | `Update_44A120` | 289 | game | `enemy`: `yenemy_27` | src/ysf/enemy.c |
| `0x44a250` | `sub_44A250` | 1367 | game | `enemy`: `yen_ai28` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44a7b0` | `state28_of_42E310_44A7B0` | 282 | game | `enemy`: `yenemy_28` | src/ysf/enemy.c |
| `0x44a8d0` | `sub_44A8D0` | 1019 | game | `enemy`: `yen_ai29` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44acd0` | `state29_of_42E310_44ACD0` | 282 | game | `enemy`: `yenemy_29` | src/ysf/enemy.c |
| `0x44adf0` | `sub_44ADF0` | 1178 | game | `enemy`: `yen_ai30` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44b290` | `Update_44B290` | 282 | game | `enemy`: `yenemy_30` | src/ysf/enemy.c |
| `0x44b3b0` | `sub_44B3B0` | 1445 | game | `enemy`: `yen_ai31` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44b960` | `state31_of_42E310_44B960` | 282 | game | `enemy`: `yenemy_31` | src/ysf/enemy.c |
| `0x44ba80` | `sub_44BA80` | 2293 | game | `enemy`: `yen_ai32` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44c380` | `Update_44C380` | 282 | game | `enemy`: `yenemy_32` | src/ysf/enemy.c |
| `0x44c4a0` | `sub_44C4A0` | 2359 | game | `enemy`: `yen_ai33` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44cdf0` | `Update_44CDF0` | 283 | game | `enemy`: `yenemy_33` | src/ysf/enemy.c |
| `0x44cf10` | `sub_44CF10` | 1550 | game | `enemy`: `yen_ai34` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44d540` | `Update_44D540` | 282 | game | `enemy`: `yenemy_34` | src/ysf/enemy.c |
| `0x44d660` | `sub_44D660` | 1592 | game | `enemy`: `yen_ai35` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44dca0` | `state35_of_42E310_44DCA0` | 282 | game | `enemy`: `yenemy_35` | src/ysf/enemy.c |
| `0x44ddc0` | `sub_44DDC0` | 3649 | game | `enemy`: `yen_ai36` | src/ysf/enemy.h, src/ysf/enemy2.c |
| `0x44ec10` | `Update_44EC10` | 282 | game | `enemy`: `yenemy_36` | src/ysf/enemy.c |
| `0x44ed30` | `sub_44ED30` | 1442 | game | `enemy`: `yen_ai37` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x44f2e0` | `Update_44F2E0` | 339 | game | `enemy`: `yenemy_37` | src/ysf/enemy.c |
| `0x44f440` | `sub_44F440` | 824 | game | `enemy`: `yen_ai38` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x44f780` | `Update_44F780` | 282 | game | `enemy`: `yenemy_38` | src/ysf/enemy.c |
| `0x44f8a0` | `sub_44F8A0` | 1146 | game | `enemy`: `yen_ai39` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x44fd20` | `Update_44FD20` | 282 | game | `enemy`: `yenemy_39` | src/ysf/enemy.c |
| `0x44fe40` | `sub_44FE40` | 2754 | game | `enemy`: `yen_ai40` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x450910` | `Update_450910` | 282 | game | `enemy`: `yenemy_40` | src/ysf/enemy.c |
| `0x450a30` | `sub_450A30` | 1380 | game | `enemy`: `yen_ai41` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x450fa0` | `state41_of_42E310_450FA0` | 282 | game | `enemy`: `yenemy_41` | src/ysf/enemy.c |
| `0x4510c0` | `sub_4510C0` | 1349 | game | `enemy`: `yen_ai42` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x451610` | `state42_of_42E310_451610` | 1081 | game | `enemy`: `yenemy_42` | src/ysf/enemy.c |
| `0x451a50` | `sub_451A50` | 1860 | game | `enemy`: `yen_ai43` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x4521b0` | `state43_of_42E310_4521B0` | 628 | game | `enemy`: `yenemy_43` | src/ysf/enemy.c |
| `0x452430` | `sub_452430` | 2066 | game | `enemy`: `yen_ai44` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x452c60` | `state44_of_42E310_452C60` | 106 | game | `enemy`: `yenemy_44` | src/ysf/enemy.c |
| `0x452f60` | `sub_452F60` | 1575 | game | `enemy`: `yen_ai45` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x453590` | `Update_453590` | 282 | game | `enemy`: `yenemy_45` | src/ysf/enemy.c |
| `0x4536b0` | `sub_4536B0` | 1461 | game | `enemy`: `yen_ai46` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x453c70` | `Update_453C70` | 314 | game | `enemy`: `yenemy_46` | src/ysf/enemy.c |
| `0x453db0` | `sub_453DB0` | 1179 | game | `enemy`: `yen_ai47` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x454250` | `Update_454250` | 294 | game | `enemy`: `yenemy_47` | src/ysf/enemy.c |
| `0x454380` | `sub_454380` | 3261 | game | `enemy`: `yen_ai48` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x455040` | `Update_455040` | 282 | game | `enemy`: `yenemy_48` | src/ysf/enemy.c |
| `0x455160` | `sub_455160` | 1030 | game | `enemy`: `yen_ai49` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x455570` | `Update_455570` | 282 | game | `enemy`: `yenemy_49` | src/ysf/enemy.c |
| `0x455690` | `sub_455690` | 456 | game | `enemy`: `yen_ai50` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x455860` | `Update_455860` | 282 | game | `enemy`: `yenemy_50` | src/ysf/enemy.c |
| `0x455980` | `sub_455980` | 1439 | game | `enemy`: `yen_ai51` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x455f40` | `Update_455F40` | 282 | game | `enemy`: `yenemy_51` | src/ysf/enemy.c |
| `0x456060` | `enemy_ai20_456060` | 786 | game | `enemy`: `yen_ai52` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x456380` | `rdata_ref_004631c0_456380` | 282 | game | `enemy`: `yenemy_52` | src/ysf/enemy.c |
| `0x4564a0` | `sub_4564A0` | 123 | game | `enemy`: `yen_ai53` | src/ysf/enemy.h, src/ysf/enemy3.c |
| `0x456520` | `Update_456520` | 282 | game | `enemy`: `yenemy_53` | src/ysf/enemy.c |
| `0x456640` | `sub_456640` | 2678 | game | `enemy`: `yen_ai54` | src/ysf/enemy.h, src/ysf/enemy1.c |
| `0x4570d0` | `Update_4570D0` | 282 | game | `enemy`: `yenemy_54` | src/ysf/enemy.c |
| `0x4571f0` | `sub_4571F0` | 1170 | game | `enemy`: `yen_ai55` | src/ysf/enemy.h, src/ysf/enemy4.c |
| `0x457690` | `Update_457690` | 282 | game | `enemy`: `yenemy_55` | src/ysf/enemy.c |
| `0x4577b0` | `sub_4577B0` | 2899 | game | `enemy`: `yen_ai56` | src/ysf/enemy.h, src/ysf/enemy4.c |
| `0x458310` | `Update_458310` | 282 | game | `enemy`: `yenemy_56` | src/ysf/enemy.c |
| `0x458430` | `sub_458430` | 352 | game | `enemy`: `yen_ai57` | src/ysf/enemy.h, src/ysf/enemy4.c |
| `0x458590` | `Update_458590` | 282 | game | `enemy`: `yenemy_57` | src/ysf/enemy.c |
| `0x4586b0` | `sub_4586B0` | 1087 | game | `enemy`: `yen_ai58` | src/ysf/enemy.h, src/ysf/enemy4.c |
| `0x458af0` | `state58_of_42E310_458AF0` | 282 | game | `enemy`: `yenemy_58` | src/ysf/enemy.c |
| `0x458c10` | `sub_458C10` | 3364 | game | `enemy`: `yen_ai59` | src/ysf/enemy.h, src/ysf/enemy4.c |
| `0x459940` | `Update_459940` | 282 | game | `enemy`: `yenemy_59` | src/ysf/enemy.c |
| `0x459a60` | `sub_459A60` | 1115 | game | `enemy`: `yen_trio_strike` | src/ysf/entrio.c |
| `0x459ec0` | `sub_459EC0` | 1205 | game | `enemy`: `yen_trio_fall` | src/ysf/entrio.c |
| `0x45a380` | `sub_45A380` | 3414 | game | `enemy`: `yen_trio_last` | src/ysf/entrio.c |
| `0x45b0e0` | `sub_45B0E0` | 3963 | game | `enemy`: `yen_trio_turn` | src/ysf/entrio.c |
| `0x45c0b0` | `sub_45C0B0` | 6944 | game | `enemy`: `yen_ai60` | src/ysf/enemy.h |
| `0x45dbd0` | `state60_of_42E310_45DBD0` | 749 | game | `enemy`: `yenemy_60` | src/ysf/enemy.c |
| `0x45dec0` | `sub_45DEC0` | 7176 | game | `enemy`: `yen_ai61` | src/ysf/enemy.h |
| `0x45fad0` | `state61_of_42E310_45FAD0` | 755 | game | `enemy`: `yenemy_61` | src/ysf/enemy.c |
| `0x45fdd0` | `sub_45FDD0` | 6470 | game | `enemy`: `yen_ai62` | src/ysf/enemy.h |
| `0x461720` | `state62_of_42E310_461720` | 744 | game | `enemy`: `yenemy_62` | src/ysf/enemy.c |
| `0x461a10` | `sub_461A10` | 489 | game | `enemy`: `yen_shell` | src/ysf/enemy.h |
| `0x461c00` | `sub_461C00` | 473 | game | `enemy`: `yen_shock` | src/ysf/enemy.h |
| `0x461de0` | `sub_461DE0` | 2402 | game | `enemy`: `yen_ai63` | src/ysf/enemy.h, src/ysf/enemy4.c |
| `0x462750` | `state63_of_42E310_462750` | 405 | game | `enemy`: `yenemy_63` | src/ysf/enemy.c |
| `0x4628f0` | `sub_4628F0` | 9577 | game | `enemy`: `yen_ai64` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x464e80` | `state64_of_42E310_464E80` | 282 | game | `enemy`: `yenemy_64` | src/ysf/enemy.c |
| `0x464fa0` | `sub_464FA0` | 635 | game | `enemy`: `yen_ai65` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x465220` | `state65_of_42E310_465220` | 282 | game | `enemy`: `yenemy_65` | src/ysf/enemy.c |
| `0x465340` | `sub_465340` | 647 | game | `enemy`: `yen_ai66` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x4655d0` | `Update_4655D0` | 282 | game | `enemy`: `yenemy_66` | src/ysf/enemy.c |
| `0x4656f0` | `sub_4656F0` | 5902 | game | `enemy`: `yen_ai67` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x466e00` | `Update_466E00` | 305 | game | `enemy`: `yenemy_67` | src/ysf/enemy.c |
| `0x466f40` | `sub_466F40` | 8890 | game | `enemy`: `yen_ai68` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x469200` | `Update_469200` | 282 | game | `enemy`: `yenemy_68` | src/ysf/enemy.c |
| `0x469320` | `sub_469320` | 472 | game | `enemy`: `yen_throws` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x469500` | `sub_469500` | 9781 | game | `enemy`: `yen_ai69` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x46bb40` | `state69_of_42E310_46BB40` | 521 | game | `enemy`: `yenemy_69` | src/ysf/enemy.c |
| `0x46bd50` | `sub_46BD50` | 12130 | game | `enemy`: `yen_ai70` | src/ysf/enemy.h, src/ysf/enemy5.c |
| `0x46ecd0` | `state70_of_42E310_46ECD0` | 384 | game | `enemy`: `yenemy_70` | src/ysf/enemy.c |
| `0x46ee50` | `sub_46EE50` | 5826 | game | `enemy`: `yen_ai71` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x470540` | `state71_of_42E310_470540` | 412 | game | `enemy`: `yenemy_71` | src/ysf/enemy.c |
| `0x4706e0` | `sub_4706E0` | 714 | game | `enemy`: `yen_ai72` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x4709b0` | `Update_4709B0` | 362 | game | `enemy`: `yenemy_72` | src/ysf/enemy.c |
| `0x470b20` | `sub_470B20` | 3934 | game | `enemy`: `yen_ai73` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x471a90` | `state73_of_42E310_471A90` | 282 | game | `enemy`: `yenemy_73` | src/ysf/enemy.c |
| `0x471bb0` | `sub_471BB0` | 4082 | game | `enemy`: `yen_ai74` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x472bb0` | `rdata_ref_00467be0_472BB0` | 282 | game | `enemy`: `yenemy_74` | src/ysf/enemy.c |
| `0x472cd0` | `sub_472CD0` | 2354 | game | `enemy`: `yen_ai75` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x473610` | `Update_473610` | 283 | game | `enemy`: `yenemy_75` | src/ysf/enemy.c |
| `0x473730` | `sub_473730` | 980 | game | `enemy`: `yen_ai76` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x473b10` | `state76_of_42E310_473B10` | 490 | game | `enemy`: `yenemy_76` | src/ysf/enemy.c |
| `0x473f00` | `sub_473F00` | 1792 | game | `enemy`: `yen_ai77` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x474600` | `Update_474600` | 282 | game | `enemy`: `yenemy_77` | src/ysf/enemy.c |
| `0x474720` | `sub_474720` | 1924 | game | `enemy`: `yen_ai78` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x474ec0` | `Update_474EC0` | 282 | game | `enemy`: `yenemy_78` | src/ysf/enemy.c |
| `0x474fe0` | `sub_474FE0` | 615 | game | `enemy`: `yen_ai79` | src/ysf/enemy.h, src/ysf/enemy6.c |
| `0x475250` | `Update_475250` | 282 | game | `enemy`: `yenemy_79` | src/ysf/enemy.c |
| `0x475370` | `sub_475370` | 2589 | game | `enemy`: `yen_ai80` | src/ysf/enemy.h, src/ysf/enemy7.c |
| `0x475d90` | `Update_475D90` | 282 | game | `enemy`: `yenemy_80` | src/ysf/enemy.c |
| `0x475eb0` | `sub_475EB0` | 3920 | game | `enemy`: `yen_ai81` | src/ysf/enemy.h, src/ysf/enemy7.c |
| `0x476e10` | `Update_476E10` | 282 | game | `enemy`: `yenemy_81` | src/ysf/enemy.c |
| `0x476f30` | `sub_476F30` | 1304 | game | `enemy`: `yen_ai82` | src/ysf/enemy.h, src/ysf/enemy7.c |
| `0x477450` | `rdata_ref_0046adf0_477450` | 282 | game | `enemy`: `yenemy_82` | src/ysf/enemy.c |
| `0x477570` | `sub_477570` | 5866 | game | `enemy`: `yen_ai83` | src/ysf/enemy.h, src/ysf/enemy7.c |
| `0x478c60` | `state83_of_42E310_478C60` | 983 | game | `enemy`: `yenemy_83` | src/ysf/enemy.c, src/ysf/enemy7.c |
| `0x479040` | `sub_479040` | 2914 | game | `enemy`: `yen_ai84` | src/ysf/enemy.h, src/ysf/enemy7.c |
| `0x479bc0` | `Update_479BC0` | 282 | game | `enemy`: `yenemy_84` | src/ysf/enemy.c |
| `0x479ce0` | `sub_479CE0` | 313 | game | `damage`: `view_sees` | src/ysf/damage.c |
| `0x479e20` | `gobase_init_479E20` | 165 | game | `textsub`: `gobase_init` | src/geffect.c |
| `0x479ed0` | `coll_test_479ED0` | 775 | game | `damage`: `coll_test` | src/gactpush.c |
| `0x47a1e0` | `sub_47A1E0` | 172 | game | `damage`: `dmg_text` | src/gdamage.c |
| `0x47a290` | `sub_47A290` | 247 | game | `damage`: `hp_hud` | src/ysf/damage.c |
| `0x47a390` | `hp_add_47A390` | 148 | game | `damage`: `hp_add` | src/gdamage.c |
| `0x47a430` | `emel_add_47A430` | 56 | game | `damage`: `emel_add` | src/genemy_c.c |
| `0x47a470` | `gold_add_47A470` | 69 | game | `damage`: `gold_add` | src/genemy_c.c |
| `0x47a4c0` | `sub_47A4C0` | 242 | game | `damage`: `yexp_by_level` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47a5c0` | `sub_47A5C0` | 105 | game | `damage`: `ygold_scaled` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47a630` | `exp_award_47A630` | 157 | game | `damage`: `exp_award` | src/ysf/damage.c |
| `0x47a6d0` | `boss_award_47A6D0` | 99 | game | `damage`: `yboss_award` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47a740` | `sub_47A740` | 471 | game | `damage`: `ydmg_roll` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47a920` | `sub_47A920` | 498 | game | `damage`: `ydmg_player` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47ab20` | `sub_47AB20` | 326 | game | `damage`: `ydmg_ally` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47ac70` | `contact_seen_47AC70` | 102 | game | `damage`: `contact_seen` | src/gactpush.c |
| `0x47ace0` | `sweat_47ACE0` | 168 | game | `damage`: `sweat` | src/ysf/damage.c |
| `0x47ad90` | `sub_47AD90` | 214 | game | `damage`: `dmg_number` | src/gdamage.c |
| `0x47ae70` | `hit_flag_47AE70` | 82 | game | `damage`: `yhit_flag` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47aed0` | `sub_47AED0` | 3302 | game | `damage`: `hit_object` | src/ysf/damage.c |
| `0x47bc00` | `sub_47BC00` | 114 | game | `damage`: `hit_actor` | src/ysf/damage.c |
| `0x47bc80` | `sub_47BC80` | 5783 | game | `damage`: `hurt_actor` | src/ysf/damage.c |
| `0x47d350` | `sub_47D350` | 2109 | game | `damage`: `hurt_player` | src/ysf/damage.c |
| `0x47db90` | `hit_player_47DB90` | 255 | game | `damage`: `hit_player` | src/ysf/damage.c |
| `0x47dc90` | `sub_47DC90` | 1155 | game | `damage`: `hit_test` | src/ysf/damage.c |
| `0x47e160` | `sub_47E160` | 57 | game | `damage`: `ycom_pair_free` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47e1a0` | `sub_47E1A0` | 175 | game | `damage`: `yobj2_new` | src/ysf/damage.c, src/ysf/damage.h |
| `0x47e250` | `GoBoss1__vf4` | 27 | game | `boss`: `yboss1_delete` | src/ysf/boss.h, src/ysf/boss1.c |
| `0x47e270` | `sub_47E270` | 567 | game | `boss`: `yboss1_dtor` | src/ysf/boss.h, src/ysf/boss1.c |
| `0x47e4b0` | `sub_47E4B0` | 1496 | game | `boss`: `yboss1_setup` | src/ysf/boss.h, src/ysf/boss1.c |
| `0x47ea90` | `sub_47EA90` | 1542 | game | `boss`: `yboss1_think` | src/ysf/boss.h, src/ysf/boss1.c |
| `0x47f0a0` | `GoBoss1__vf8` | 5646 | game | `boss`: `yboss1_update` | src/ysf/boss.h, src/ysf/boss1.c |
| `0x4806e0` | `sub_4806E0` | 403 | game | `boss`: `yboss1_draw` | src/ysf/boss.h, src/ysf/boss1.c |
| `0x480880` | `sub_480880` | 118 | game | `boss`: `boss1_free` | src/ysf/boss1.c |
| `0x480900` | `ang_norm_480900` | 125 | game | `gmath`: `ang_norm` | src/gmath.c |
| `0x480990` | `sub_480990` | 68 | game | `boss`: `ymesh_send` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4809f0` | `sub_4809F0` | 57 | game | `ggfx`: `yboss2_lost` | src/ysf/ggfx.h |
| `0x480a30` | `sub_480A30` | 181 | game | `boss`: `yboss2_new` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x480af0` | `GoBoss2__vf4` | 27 | game | `boss`: `yboss2_delete` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x480b10` | `sub_480B10` | 483 | game | `boss`: `yboss2_dtor` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x480d00` | `sub_480D00` | 2579 | game | `boss`: `yboss2_setup` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x481720` | `sub_481720` | 3064 | game | `boss`: `yboss2_scene` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x482380` | `sub_482380` | 4858 | game | `boss`: `yboss2_think` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x4836f0` | `sub_4836F0` | 508 | game | `boss`: `yboss2_ball` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x4838f0` | `sub_4838F0` | 428 | game | `boss`: `yboss2_cmd` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x483aa0` | `sub_483AA0` | 70 | game | `boss`: `yboss2_wave0` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x483af0` | `sub_483AF0` | 70 | game | `boss`: `yboss2_wave1` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x483b40` | `sub_483B40` | 4027 | game | `boss`: `yboss2_floor` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x484b00` | `sub_484B00` | 878 | game | `boss`: `yboss2_balls` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x484e70` | `GoBoss2__vf8` | 8022 | game | `boss`: `yboss2_update` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x486e20` | `boss1_draw_486E20` | 286 | game | `boss`: `yboss2_draw` | src/ysf/boss.h, src/ysf/boss2.c |
| `0x486f40` | `sub_486F40` | 118 | game | `boss`: `boss2_free` | src/ysf/boss2.c |
| `0x486fe0` | `sub_486FE0` | 23 | game | `boss`: `yboss3_cam` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x487010` | `sub_487010` | 17 | game | `boss`: `yboss3_seq` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x487030` | `sub_487030` | 21 | game | `boss`: `yboss3_paced` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x487050` | `sub_487050` | 57 | game | `ggfx`: `yboss3_lost` | src/ysf/ggfx.h |
| `0x487090` | `sub_487090` | 175 | game | `boss`: `yboss3_new` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x487140` | `boss1_delete_487140` | 27 | game | `boss`: `yboss3_delete` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x487160` | `boss1_parts_new_487160` | 92 | game | `boss`: `yboss3_parts_new` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x4871c0` | `sub_4871C0` | 83 | game | `boss`: `yboss3_parts_dtor` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x487220` | `sub_487220` | 504 | game | `boss`: `yboss3_dtor` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x487420` | `sub_487420` | 3107 | game | `boss`: `yboss3_setup` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x488050` | `sub_488050` | 446 | game | `boss`: `yboss3_cmd` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x488210` | `sub_488210` | 244 | game | `boss`: `yboss3_touch` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x488310` | `sub_488310` | 227 | game | `boss`: `yboss3_ahead` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x488400` | `sub_488400` | 34876 | game | `boss`: `yboss3_think` | src/ysf/boss.h, src/ysf/boss3a.c |
| `0x490d80` | `GoBoss3__vf8` | 18130 | game | `boss`: `yboss3_update` | src/ysf/boss.h, src/ysf/boss3u.c |
| `0x495460` | `sub_495460` | 682 | game | `boss`: `yboss3_draw` | src/ysf/boss.h, src/ysf/boss3.c |
| `0x495710` | `sub_495710` | 118 | game | `boss`: `boss3_free` | src/ysf/boss3.c |
| `0x4957a0` | `sub_4957A0` | 57 | game | `ggfx`: `yboss4_lost` | src/ysf/ggfx.h |
| `0x4957e0` | `boss1_new_4957E0` | 229 | game | `boss`: `yboss4_new` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x4958d0` | `boss2_delete_4958D0` | 27 | game | `boss`: `yboss4_delete` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x4958f0` | `GoBossCtor_4958F0` | 72 | game | `boss`: `yboss4_parts_dtor` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x495940` | `sub_495940` | 706 | game | `boss`: `yboss4_dtor` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x495c10` | `sub_495C10` | 2231 | game | `boss`: `yboss4_setup` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x4964d0` | `sub_4964D0` | 273 | game | `boss`: `yboss4_room` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x4965f0` | `sub_4965F0` | 1796 | game | `boss`: `yboss4_grow` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x496d00` | `sub_496D00` | 229 | game | `boss`: `yboss4_topple` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x496df0` | `sub_496DF0` | 52 | game | `boss`: `yboss4_rocks` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x496e30` | `sub_496E30` | 253 | game | `boss`: `yboss4_smash` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x496f30` | `sub_496F30` | 1617 | game | `boss`: `yboss4_rocks_step` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x497590` | `sub_497590` | 7522 | game | `boss`: `yboss4_think` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x499300` | `GoBoss4__vf8` | 21783 | game | `boss`: `yboss4_update` | src/ysf/boss.h, src/ysf/boss4u.c |
| `0x49e870` | `sub_49E870` | 358 | game | `boss`: `yboss4_draw` | src/ysf/boss.h, src/ysf/boss4.c |
| `0x49e9e0` | `sub_49E9E0` | 118 | game | `boss`: `boss4_free` | src/ysf/boss4.c |
| `0x49ea60` | `sub_49EA60` | 18 | game | `boss`: `yboss4_cos` | src/ysf/boss.h, src/ysf/boss4u.c |
| `0x49ea80` | `sub_49EA80` | 18 | game | `boss`: `yboss4_sin` | src/ysf/boss.h, src/ysf/boss4u.c |
| `0x49eab0` | `sub_49EAB0` | 57 | game | `boss`: `yboss5_mirror_free` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x49eaf0` | `boss2_new_49EAF0` | 273 | game | `boss`: `yboss5_new` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x49ec10` | `GoBoss5__vf4` | 27 | game | `boss`: `yboss5_delete` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x49ec30` | `sub_49EC30` | 758 | game | `boss`: `yboss5_dtor` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x49ef30` | `sub_49EF30` | 3312 | game | `boss`: `yboss5_setup` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x49fc20` | `sub_49FC20` | 1641 | game | `boss`: `yboss5_think` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a0290` | `GoBoss5__vf8` | 27521 | game | `boss`: `yboss5_update` | src/ysf/boss.h, src/ysf/boss5u.c |
| `0x4a6ec0` | `sub_4A6EC0` | 269 | game | `boss`: `yboss5_draw` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a6fd0` | `sub_4A6FD0` | 150 | game | `boss`: `yboss5_face` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a7070` | `boss3_floor_4A7070` | 479 | game | `boss`: `yboss5_mesh` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a7250` | `sub_4A7250` | 219 | game | `boss`: `yboss5_meshes_free` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a7330` | `sub_4A7330` | 118 | game | `boss`: `boss5_free` | src/ysf/boss5.c |
| `0x4a73b0` | `Math_Sin_4A73B0` | 9 | game | `input`: `input_fcos` | src/rinput.c |
| `0x4a73d0` | `sub_4A73D0` | 38 | game | `boss`: `yboss_shake` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a7400` | `sub_4A7400` | 148 | game | `boss`: `yboss7_mirrors` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a74a0` | `sub_4A74A0` | 101 | game | `boss`: `yboss7_mirrors_free` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a7510` | `boss3_new_4A7510` | 204 | game | `boss`: `yboss7_new` | src/ysf/boss.h, src/ysf/boss5.c |
| `0x4a75e0` | `GoBoss7__vf4` | 27 | game | `boss`: `yboss7_delete` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a7600` | `boss4_parts_dtor_4A7600` | 92 | game | `boss`: `yboss7_parts_new` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a7660` | `sub_4A7660` | 83 | game | `boss`: `yboss7_parts_dtor` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a76c0` | `boss4_dtor_4A76C0` | 636 | game | `boss`: `yboss7_dtor` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a7940` | `sub_4A7940` | 2636 | game | `boss`: `yboss7_setup` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a8390` | `sub_4A8390` | 116 | game | `boss`: `yboss7_rise` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a8410` | `sub_4A8410` | 135 | game | `boss`: `yboss7_side` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a84a0` | `sub_4A84A0` | 96 | game | `boss`: `yboss7_play` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a8500` | `sub_4A8500` | 236 | game | `boss`: `yboss7_turn` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a85f0` | `sub_4A85F0` | 254 | game | `boss`: `yboss7_turn_hand` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a86f0` | `sub_4A86F0` | 618 | game | `boss`: `yboss7_go` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a8970` | `sub_4A8970` | 398 | game | `boss`: `yboss7_go_hand` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a8b00` | `sub_4A8B00` | 47 | game | `boss`: `yboss7_hands_idle` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a8b30` | `sub_4A8B30` | 91 | game | `boss`: `yboss7_hands_down` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4a8b90` | `sub_4A8B90` | 10357 | game | `boss`: `yboss7_think` | src/ysf/boss.h, src/ysf/boss7a.c |
| `0x4ab440` | `GoBoss7__vf8` | 21490 | game | `boss`: `yboss7_update` | src/ysf/boss.h, src/ysf/boss7u.c |
| `0x4b08f0` | `sub_4B08F0` | 280 | game | `boss`: `yboss7_draw` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4b0a10` | `sub_4B0A10` | 324 | game | `boss`: `yboss7_draw_hands` | src/ysf/boss.h, src/ysf/boss7.c |
| `0x4b0b60` | `sub_4B0B60` | 1772 | game | `boss`: `yboss7_next` | src/ysf/boss.h, src/ysf/boss7a.c |
| `0x4b12d0` | `sub_4B12D0` | 118 | game | `boss`: `boss7_free` | src/ysf/boss7.c |
| `0x4b1360` | `sub_4B1360` | 57 | game | `boss`: `yboss8_lost` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b13a0` | `boss4_new_4B13A0` | 175 | game | `boss`: `yboss8_new` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b1450` | `boss5_delete_4B1450` | 27 | game | `boss`: `yboss8_delete` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b1470` | `boss5_parts_new_4B1470` | 100 | game | `boss`: `yboss_parts_new` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b14e0` | `sub_4B14E0` | 399 | game | `boss`: `yboss8_dtor` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b1670` | `sub_4B1670` | 1355 | game | `boss`: `yboss8_setup` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b1bc0` | `sub_4B1BC0` | 170 | game | `boss`: `yboss8_idle` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b1c70` | `GoBoss8__vf8` | 1939 | game | `boss`: `yboss8_update` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b2410` | `boss8s_draw_4B2410` | 269 | game | `boss`: `yboss8_draw` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4b2520` | `sub_4B2520` | 118 | game | `boss`: `boss8_free` | src/ysf/boss.c |
| `0x4b25a0` | `boss_script_cmd_4B25A0` | 348 | game | `boss`: `boss_script_cmd` | src/gmisc.c |
| `0x4b2720` | `sub_4B2720` | 134 | game | `acttick`: `yemotion_ctor` | src/ysf/acttick.c, src/ysf/acttick.h |
| `0x4b27b0` | `emotion_delete_4B27B0` | 93 | game | `locus`: `yemotion_delete` | src/ysf/locus.c, src/ysf/locus.h |
| `0x4b2810` | `emotion_update_4B2810` | 854 | game | `locus`: `emotion_update` | src/gemotion.c |
| `0x4b2b70` | `emotion_ctor_4B2B70` | 134 | game | `locus`: `locus_new` | src/gmotobj.c |
| `0x4b2c00` | `GoLocusSword__vf4` | 27 | game | `locus`: `locus_delete` | src/gdtor.c |
| `0x4b2c20` | `locus_dtor_4B2C20` | 90 | game | `locus`: `locus_dtor` | src/gdtor.c |
| `0x4b2c80` | `locus_setup_4B2C80` | 438 | game | `locus`: `locus_setup` | src/gmotobj.c |
| `0x4b2e40` | `locus_update_4B2E40` | 3251 | game | `locus`: `locus_update` | src/glocus.c |
| `0x4b3b00` | `sub_4B3B00` | 105 | game | `locus`: `locus_draw` | src/rlocus.c |
| `0x4b3b70` | `mesh_new_4B3B70` | 258 | game | `mesh`: `mesh_new` | src/gscr_scene.c |
| `0x4b3c80` | `GoMesh__vf4` | 27 | game | `mesh`: `ymesh_delete` | src/ysf/mesh.c, src/ysf/mesh.h |
| `0x4b3ca0` | `Obj48EDA0__Obj48EDA0_4B3CA0` | 103 | game | `mesh`: `ymesh_part_ctor` | src/ysf/mesh.c, src/ysf/mesh.h |
| `0x4b3d10` | `sub_4B3D10` | 75 | game | `mesh`: `ymesh_part_dtor` | src/ysf/mesh.c, src/ysf/mesh.h |
| `0x4b3d60` | `sub_4B3D60` | 210 | game | `mesh`: `ymesh_dtor` | src/ysf/mesh.c, src/ysf/mesh.h |
| `0x4b3e40` | `mesh_setup_4B3E40` | 1592 | game | `mesh`: `ymesh_setup` | src/ysf/mesh.c, src/ysf/mesh.h |
| `0x4b4480` | `mesh_coll_set_4B4480` | 79 | game | `mesh`: `mesh_coll_set` | src/gscr_scene.c |
| `0x4b44d0` | `sub_4B44D0` | 256 | game | `mesh`: `mesh_queue1` | src/gupdate.c |
| `0x4b45d0` | `sub_4B45D0` | 223 | game | `mesh`: `mesh_queue0` | src/gupdate.c |
| `0x4b46b0` | `mesh_xform_4B46B0` | 120 | game | `mesh`: `mesh_xform` | src/gupdate.c |
| `0x4b4730` | `GoMesh__vf8` | 2439 | game | `mesh`: `mesh_update` | src/gupdate.c |
| `0x4b50c0` | `sub_4B50C0` | 81 | game | `mesh`: `mesh_draw` | src/gupdate.c |
| `0x4b5120` | `mesh_decal_4B5120` | 64 | game | `mesh`: `mesh_decal` | src/gshadow.c |
| `0x4b5170` | `particle_new_4B5170` | 134 | game | `effect`: `particle_new` | src/geffect.c |
| `0x4b5200` | `GoParticle__vf4` | 27 | game | `mesh`: `particle_delete` | src/gdtor.c |
| `0x4b5220` | `sub_4B5220` | 186 | game | `mesh`: `particle_dtor` | src/gdtor.c |
| `0x4b52e0` | `sub_4B52E0` | 272 | game | `mesh`: `particle_sweep` | src/gupdate.c |
| `0x4b53f0` | `sub_4B53F0` | 44 | game | `mesh`: `particle_hit` | src/gdamage.c |
| `0x4b5420` | `GoParticle__vf8` | 306 | game | `mesh`: `particle_update` | src/gupdate.c |
| `0x4b5560` | `sub_4B5560` | 43 | game | `mesh`: `particle_find` | src/geffect.c |
| `0x4b5590` | `MempoolAlloc_4B5590` | 231 | game | `effect`: `alloc_hit` | src/ysf/effect.c |
| `0x4b5680` | `popup_new_4B5680` | 134 | game | `mesh`: `popup_new` | src/gpopup.c |
| `0x4b5710` | `GoPopup__vf4` | 27 | game | `mesh`: `popup_delete` | src/gdtor.c |
| `0x4b5730` | `sub_4B5730` | 113 | game | `mesh`: `popup_dtor` | src/gdtor.c |
| `0x4b57b0` | `popup_set_4B57B0` | 877 | game | `mesh`: `popup_set` | src/gpopup.c |
| `0x4b5b20` | `popup_update_4B5B20` | 381 | game | `mesh`: `popup_update` | src/rfx.c |
| `0x4b5ca0` | `sub_4B5CA0` | 678 | game | `mesh`: `popup_draw` | src/rfx.c |
| `0x4b5f50` | `sub_4B5F50` | 114 | game | `mesh`: `cams_lerp_set` | src/gscr_env.c |
| `0x4b5fd0` | `sub_4B5FD0` | 82 | game | `mesh`: `ycams_back` | src/ysf/mesh.c, src/ysf/mesh.h |
| `0x4b6030` | `flash_at_target_4B6030` | 30 | game | `mesh`: `flash_at_target` | src/gscr_flow.c |
| `0x4b6050` | `xso_ptr_4B6050` | 42 | game | `mesh`: `xso_ptr` | src/gscr_flow.c |
| `0x4b6080` | `sub_4B6080` | 27 | game | `mesh`: `scr_var` | src/gscr_flow.c |
| `0x4b60a0` | `script_new_4B60A0` | 139 | game | `mesh`: `yscript_new` | src/ysf/mesh.c, src/ysf/mesh.h |
| `0x4b6130` | `GoScript__vf4` | 27 | game | `script`: `yscript_delete` | src/ysf/script.c, src/ysf/script.h |
| `0x4b6150` | `sub_4B6150` | 143 | game | `script`: `yscript_dtor` | src/ysf/script.c, src/ysf/script.h |
| `0x4b61e0` | `script_setup_4B61E0` | 444 | game | `script`: `yscript_setup` | src/ysf/script.c, src/ysf/script.h |
| `0x4b63a0` | `GoScript__vf8` | 25 | game | `script`: `yscript_update` | src/ysf/script.c, src/ysf/script.h |
| `0x4b63c0` | `sub_4B63C0` | 14891 | game | `script`: `yscript_run` | src/ysf/script.c, src/ysf/script.h |
| `0x4ba300` | `sub_4BA300` | 240 | game | `scrcmd2`: `yscr_lock` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4ba3f0` | `scr_unlock_4BA3F0` | 101 | game | `scrcmd2`: `yscr_unlock` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4ba460` | `sub_4BA460` | 77 | game | `scrcmd`: `yscr_idle` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba4b0` | `map_goto_4BA4B0` | 25 | game | `scrcmd`: `ymap_goto` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba4d0` | `set_5797b0_4BA4D0` | 45 | game | `scrcmd`: `ycams_to` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba500` | `cam_force_blend_4BA500` | 47 | game | `scrcmd`: `ycam_force` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba530` | `sub_4BA530` | 149 | game | `scrcmd`: `yfx_put` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba5d0` | `sub_4BA5D0` | 144 | game | `scrcmd`: `yfx_turned` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba660` | `sub_4BA660` | 531 | game | `scrcmd`: `ysa_fx` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba880` | `sub_4BA880` | 181 | game | `scrcmd`: `ypic_show` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4ba940` | `mot_cmp_4BA940` | 85 | game | `motion`: `mot_cmp` | src/gmotion.c |
| `0x4ba9c0` | `chan_set_4BA9C0` | 63 | game | `scrcmd`: `ychan_next` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4baa00` | `sub_4BAA00` | 307 | game | `scrcmd`: `ysa_new_1` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bab40` | `sub_4BAB40` | 332 | game | `scrcmd`: `ysa_new` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bac90` | `sub_4BAC90` | 49 | game | `scrcmd`: `ysa_kill` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bacd0` | `sub_4BACD0` | 66 | game | `scrcmd`: `ysa_name` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bad20` | `sub_4BAD20` | 105 | game | `scrcmd`: `ysa_look_at` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bad90` | `sub_4BAD90` | 79 | game | `scrcmd`: `ysa_look_pt` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bade0` | `sa_look_yaw_4BADE0` | 105 | game | `scrcmd`: `ysa_look_yaw` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bae50` | `sub_4BAE50` | 95 | game | `scrcmd`: `ysa_yaw` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4baeb0` | `sub_4BAEB0` | 109 | game | `scrcmd`: `ysa_yaw_cam` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4baf20` | `sub_4BAF20` | 148 | game | `scrcmd`: `ysa_face` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bafc0` | `scr_actor_jump_4BAFC0` | 114 | game | `scrcmd`: `ysa_jump` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb040` | `sub_4BB040` | 85 | game | `scrcmd`: `ysa_place` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb0a0` | `sa_shadow_4BB0A0` | 78 | game | `scrcmd`: `ysa_shadow` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb0f0` | `sa_walk_to_4BB0F0` | 115 | game | `scrcmd`: `ysa_walk_to` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb170` | `sa_walk3_to_4BB170` | 148 | game | `scrcmd`: `ysa_walk3_to` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb210` | `sub_4BB210` | 435 | game | `scrcmd2`: `ysa_held` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bb3d0` | `sa_alive_4BB3D0` | 75 | game | `scrcmd`: `ysa_alive` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb420` | `scr_actor_walking_4BB420` | 81 | game | `scrcmd`: `ysa_walking` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb480` | `sub_4BB480` | 153 | game | `scrcmd`: `ysa_near` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb520` | `sub_4BB520` | 172 | game | `scrcmd`: `ysa_near2` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb5d0` | `sub_4BB5D0` | 143 | game | `scrcmd`: `ysa_in_box` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb660` | `scr_actor_flag10_4BB660` | 78 | game | `scrcmd`: `ysa_flag10` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb6b0` | `sa_exits_4BB6B0` | 78 | game | `scrcmd`: `ysa_exits` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb700` | `sub_4BB700` | 193 | game | `scrcmd`: `ysa_motion` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb7d0` | `sub_4BB7D0` | 68 | game | `scrcmd`: `ysa_blend` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb820` | `scr_actor_flag40_4BB820` | 78 | game | `scrcmd`: `ysa_flag40` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb870` | `sub_4BB870` | 84 | game | `scrcmd`: `ysa_flag2000040` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb8d0` | `sub_4BB8D0` | 84 | game | `scrcmd`: `ysa_coll80` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb930` | `sub_4BB930` | 69 | game | `scrcmd`: `ysa_entry` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb980` | `sub_4BB980` | 73 | game | `scrcmd`: `ysa_5ba` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bb9d0` | `sub_4BB9D0` | 61 | game | `scrcmd`: `ysa_6b0` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bba10` | `sa_no_hit_4BBA10` | 68 | game | `scrcmd`: `ysa_no_hit` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bba60` | `sa_wander_4BBA60` | 139 | game | `scrcmd`: `ysa_wander` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbaf0` | `sa_solid_4BBAF0` | 114 | game | `scrcmd`: `ysa_solid` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbb70` | `sub_4BBB70` | 59 | game | `scrcmd`: `ysa_484` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbbb0` | `sa_shot_4BBBB0` | 237 | game | `scrcmd2`: `ysa_shot` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bbca0` | `sub_4BBCA0` | 142 | game | `scrcmd`: `ysa_ramp` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbd30` | `sub_4BBD30` | 137 | game | `scrcmd`: `ysa_color` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbdc0` | `scr_actor_mode400_4BBDC0` | 84 | game | `scrcmd`: `ysa_mode400` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbe20` | `sub_4BBE20` | 59 | game | `scrcmd`: `ysa_3a4` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbe60` | `sub_4BBE60` | 62 | game | `scrcmd`: `ysa_vanish` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbea0` | `sa_tint_4BBEA0` | 63 | game | `scrcmd`: `ysa_tint` | src/ysf/scrcmd.c, src/ysf/scrcmd.h |
| `0x4bbee0` | `sub_4BBEE0` | 231 | game | `scrcmd2`: `ysa_popup` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bbfd0` | `scr_kind_preload_4BBFD0` | 115 | game | `scrcmd2`: `yscr_preload` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc050` | `img_bind_4BC050` | 224 | game | `scrcmd2`: `yimg_bind` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc130` | `sx_sub9_4BC130` | 140 | game | `scrcmd2`: `yxx_sub9` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc1c0` | `sub_4BC1C0` | 114 | game | `region`: `box_test` | src/gmath.c |
| `0x4bc240` | `scr_mesh_fade_4BC240` | 60 | game | `scrcmd2`: `ysm_fade` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc280` | `sm_anim_4BC280` | 129 | game | `scrcmd2`: `ysm_anim` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc310` | `sub_4BC310` | 184 | game | `scrcmd2`: `ysm_node_fx` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc3d0` | `sub_4BC3D0` | 496 | game | `scrcmd2`: `ysm_hit` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc5c0` | `sub_4BC5C0` | 100 | game | `scrcmd2`: `ysm_408` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc630` | `sub_4BC630` | 97 | game | `scrcmd2`: `ysm_pickup` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc6a0` | `sub_4BC6A0` | 58 | game | `scrcmd2`: `ysm_still` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc6e0` | `sub_4BC6E0` | 58 | game | `scrcmd2`: `ysm_dead` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc720` | `sub_4BC720` | 114 | game | `scrcmd2`: `ysm_near` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc7a0` | `sub_4BC7A0` | 239 | game | `scrcmd2`: `ysm_in_box` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc890` | `sub_4BC890` | 187 | game | `scrcmd2`: `yboss_done` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bc950` | `scr_mesh_still_4BC950` | 162 | game | `scrcmd2`: `yboss_still` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bca00` | `sub_4BCA00` | 1186 | game | `scrcmd2`: `yboss_cmd` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bceb0` | `sub_4BCEB0` | 109 | game | `scrcmd2`: `ysky_layer` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bcf20` | `MempoolAlloc_4BCF20` | 253 | game | `scrcmd2`: `alloc_boss0` | src/ysf/scrcmd2.c |
| `0x4bd020` | `MempoolAlloc_4BD020` | 253 | game | `scrcmd2`: `alloc_boss1` | src/ysf/scrcmd2.c |
| `0x4bd120` | `MempoolAlloc_4BD120` | 253 | game | `scrcmd2`: `alloc_boss2` | src/ysf/scrcmd2.c |
| `0x4bd220` | `MempoolAlloc_4BD220` | 253 | game | `scrcmd2`: `alloc_boss3` | src/ysf/scrcmd2.c |
| `0x4bd320` | `MempoolAlloc_4BD320` | 253 | game | `scrcmd2`: `alloc_boss4` | src/ysf/scrcmd2.c |
| `0x4bd420` | `MempoolAlloc_4BD420` | 253 | game | `scrcmd2`: `alloc_boss5` | src/ysf/scrcmd2.c |
| `0x4bd520` | `MempoolAlloc_4BD520` | 253 | game | `scrcmd2`: `alloc_boss6` | src/ysf/scrcmd2.c |
| `0x4bd630` | `wnd_drop_4BD630` | 73 | game | `scrcmd2`: `ywnd_drop` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bd680` | `wnd_text_4BD680` | 458 | game | `scrcmd2`: `ywnd_text` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bd850` | `wnd_wait_4BD850` | 207 | game | `scrcmd2`: `ywnd_wait` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bd920` | `sub_4BD920` | 147 | game | `scrcmd2`: `ywnd_opening` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bd9c0` | `no_window_4BD9C0` | 26 | game | `scrcmd2`: `no_window` | src/gscr_flow.c |
| `0x4bd9e0` | `sub_4BD9E0` | 48 | game | `scrcmd2`: `yse_idle` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bda10` | `scr_msg_4BDA10` | 233 | game | `scrcmd2`: `yscr_msg` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bdb00` | `wnd_dialog_4BDB00` | 473 | game | `scrcmd2`: `ywnd_dialog` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bdce0` | `scr_ask_4BDCE0` | 249 | game | `scrcmd2`: `yscr_ask` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bdde0` | `sub_4BDDE0` | 121 | game | `scrcmd2`: `ywnd_msg` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4bde60` | `pic_find_4BDE60` | 79 | game | `scrcmd2`: `pic_find` | src/gscr_xx.c |
| `0x4bdeb0` | `sub_4BDEB0` | 1155 | game | `scrcmd2`: `ypic_new` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4be340` | `sub_4BE340` | 173 | game | `scrcmd2`: `ypic_move` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4be3f0` | `sx_colors_4BE3F0` | 49 | game | `scrcmd2`: `ypic_colors` | src/ysf/scrcmd2.c, src/ysf/scrcmd2.h |
| `0x4be430` | `PoolManager497100__Alloc_4BE430` | 253 | game | `scrcmd2`: `alloc_wndtext` | src/ysf/scrcmd2.c |
| `0x4be530` | `sub_4BE530` | 118 | game | `scrcmd2`: `free_wndtext` | src/ysf/scrcmd2.c |
| `0x4be5b0` | `sky_new_4BE5B0` | 134 | game | `scrcmd2`: `sky_new` | src/gscr_scene.c |
| `0x4be640` | `GoSkyBox__vf4` | 27 | game | `skybox`: `ysky_delete` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4be660` | `sub_4BE660` | 120 | game | `skybox`: `ysky_dtor` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4be6e0` | `sub_4BE6E0` | 1131 | game | `skybox`: `ysky_setup` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4beb50` | `sub_4BEB50` | 1190 | game | `skybox`: `ysky_layers` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf000` | `sky_update_4BF000` | 371 | game | `skybox`: `ysky_update` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf180` | `sub_4BF180` | 589 | game | `skybox`: `ysky_draw` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf3f0` | `sub_4BF3F0` | 17 | game | `skybox`: `ysteam_first` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf440` | `demo_new_4BF440` | 201 | game | `skybox`: `ydemo_new` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf510` | `GoWndDemo__vf4` | 27 | game | `skybox`: `ydemo_delete` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf530` | `sub_4BF530` | 179 | game | `skybox`: `ydemo_dtor` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf5f0` | `GoWndDemo__vf8` | 33 | game | `skybox`: `ydemo_update` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf620` | `demo_map_set_4BF620` | 25 | game | `skybox`: `ydemo_map_set` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf640` | `sub_4BF640` | 159 | game | `skybox`: `ydemo_end` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf6e0` | `sub_4BF6E0` | 98 | game | `skybox`: `ytitle_run` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bf750` | `sub_4BF750` | 66 | game | `skybox`: `ytitle_diff0` | src/ysf/skybox.c |
| `0x4bf7a0` | `sub_4BF7A0` | 65 | game | `skybox`: `ytitle_diff1` | src/ysf/skybox.c |
| `0x4bf7f0` | `sub_4BF7F0` | 63 | game | `skybox`: `ytitle_diff2` | src/ysf/skybox.c |
| `0x4bf830` | `sub_4BF830` | 65 | game | `skybox`: `ytitle_diff3` | src/ysf/skybox.c |
| `0x4bf880` | `sub_4BF880` | 65 | game | `skybox`: `ytitle_diff4` | src/ysf/skybox.c |
| `0x4bf8d0` | `sub_4BF8D0` | 67 | game | `skybox`: `ytitle_diff5` | src/ysf/skybox.c |
| `0x4bf920` | `title_back_4BF920` | 18 | game | `skybox`: `ytitle_back` | src/ysf/skybox.c |
| `0x4bf940` | `title_pick_new_4BF940` | 25 | game | `skybox`: `ytitle_new` | src/ysf/skybox.c |
| `0x4bf960` | `title_pick_ta_4BF960` | 42 | game | `skybox`: `ytitle_ta` | src/ysf/skybox.c |
| `0x4bf990` | `sub_4BF990` | 41 | game | `skybox`: `ytitle_ta_story` | src/ysf/skybox.c |
| `0x4bf9c0` | `sub_4BF9C0` | 69 | game | `skybox`: `ytitle_ach` | src/ysf/skybox.c |
| `0x4bfa10` | `sub_4BFA10` | 341 | game | `skybox`: `ytitle_load` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bfb70` | `sub_4BFB70` | 411 | game | `skybox`: `ytitle_options` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4bfd10` | `sub_4BFD10` | 19 | game | `skybox`: `ytitle_quit` | src/ysf/skybox.c |
| `0x4bfd30` | `sub_4BFD30` | 2378 | game | `skybox`: `ytitle_start` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4c0680` | `sub_4C0680` | 1162 | game | `skybox`: `ytitle_step` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4c0b10` | `sub_4C0B10` | 1096 | game | `skybox`: `title_draw` | src/rtitle.c |
| `0x4c0f60` | `sub_4C0F60` | 850 | game | `skybox`: `ymovie_start` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4c12c0` | `sub_4C12C0` | 351 | game | `skybox`: `ymovie_step` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4c1420` | `sub_4C1420` | 967 | game | `skybox`: `title_preview_draw` | src/rtitle.c |
| `0x4c17f0` | `PoolManager4985E0__Alloc_4C17F0` | 253 | game | `skybox`: `alloc_zzz` | src/gobj.c |
| `0x4c18f0` | `sub_4C18F0` | 118 | game | `skybox`: `free_zzz` | src/gobj.c |
| `0x4c1970` | `sub_4C1970` | 86 | game | `dialog`: `dialog_pick_label` | src/gscr_win.c |
| `0x4c19d0` | `sub_4C19D0` | 29 | game | `dialog`: `dialog_input` | src/gwnddialognew.c |
| `0x4c19f0` | `dialog_new_4C19F0` | 223 | game | `dialog`: `dialog_new` | src/gwnddialognew.c |
| `0x4c1ad0` | `demo_delete_4C1AD0` | 27 | game | `dialog`: `dialog_delete` | src/gdtor.c |
| `0x4c1af0` | `sub_4C1AF0` | 191 | game | `dialog`: `dialog_dtor` | src/gdtor.c |
| `0x4c1bb0` | `dialog_msg_4C1BB0` | 511 | game | `dialog`: `dialog_msg` | src/gmisc2.c |
| `0x4c1db0` | `dialog_setup_4C1DB0` | 100 | game | `dialog`: `dialog_setup` | src/gwnddialognew.c |
| `0x4c1e20` | `dialog_cancel_label_4C1E20` | 112 | game | `dialog`: `dialog_cancel_label` | src/gscr_win.c |
| `0x4c1e90` | `dialog_entry_4C1E90` | 193 | game | `dialog`: `dialog_entry` | src/gscr_wnd.c |
| `0x4c1f60` | `dialog_add_4C1F60` | 95 | game | `dialog`: `dialog_add` | src/gwnddialognew.c |
| `0x4c1fc0` | `dialog_layout_4C1FC0` | 560 | game | `dialog`: `dialog_layout` | src/gwnddialognew.c |
| `0x4c2200` | `dialog_pick_4C2200` | 56 | game | `dialog`: `dialog_pick` | src/gmisc2.c |
| `0x4c2240` | `dialog_update_4C2240` | 1937 | game | `dialog`: `dialog_update` | src/gwnddialog.c |
| `0x4c29e0` | `sub_4C29E0` | 4205 | game | `dialog`: `dialog_draw` | src/rdialog.c |
| `0x4c3a50` | `sub_4C3A50` | 83 | game | `drawlist`: `yibuf_put` | src/ysf/drawlist.c, src/ysf/drawlist.h |
| `0x4c3ab0` | `sub_4C3AB0` | 216 | game | `skybox`: `ymenu_sprites_init` | src/ysf/skybox.c, src/ysf/skybox.h |
| `0x4c3b90` | `main2_new_4C3B90` | 146 | game | `dialog`: `main2_new` | src/gmisc.c |
| `0x4c3c30` | `main2_delete_4C3C30` | 27 | game | `main2`: `ymain2_delete` | src/ysf/main2.h |
| `0x4c3c50` | `sub_4C3C50` | 323 | game | `main2`: `ymain2_dtor` | src/ysf/main2.h |
| `0x4c3da0` | `sub_4C3DA0` | 275 | game | `mendraw`: `ym_open` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c3ed0` | `GoWndMain2__vf8` | 164 | game | `main2`: `ymain2_update` | src/ysf/main2.h |
| `0x4c3f80` | `sub_4C3F80` | 2376 | game | `menstep`: `ym_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c48d0` | `sub_4C48D0` | 259 | game | `mendraw`: `ym_draw_all` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4c4a00` | `sub_4C4A00` | 2395 | game | `mendraw`: `ym_tabs_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c5360` | `sub_4C5360` | 1482 | game | `menstep`: `ym_tabs_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c5950` | `sub_4C5950` | 130 | game | `main2`: `ym2_tabs_draw` | src/ysf/main2.h |
| `0x4c59e0` | `?` | 0 | game | `mendraw`: `ym_equip_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c5c90` | `sub_4C5C90` | 2199 | game | `mendraw`: `ym_equip_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c6530` | `sub_4C6530` | 2651 | game | `menstep`: `ym_equip_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c6fa0` | `sub_4C6FA0` | 811 | game | `mendraw`: `ym_equip_tint` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c72d0` | `sub_4C72D0` | 595 | game | `mendraw`: `ym_equip_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4c7530` | `sub_4C7530` | 96 | game | `menstep`: `ym_equip_rect` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c7590` | `sub_4C7590` | 414 | game | `mendraw`: `ym_items_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c7730` | `sub_4C7730` | 1073 | game | `mendraw`: `ym_items_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c7b70` | `sub_4C7B70` | 1359 | game | `menstep`: `ym_items_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c80d0` | `sub_4C80D0` | 1309 | game | `mendraw`: `ym_items_tint` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c85f0` | `sub_4C85F0` | 670 | game | `mendraw`: `ym_items_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4c8890` | `sub_4C8890` | 94 | game | `menstep`: `ym_items_rect` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c88f0` | `sub_4C88F0` | 623 | game | `mendraw`: `ym_flags_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c8b60` | `sub_4C8B60` | 4200 | game | `mendraw`: `ym_flags_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c9bd0` | `sub_4C9BD0` | 186 | game | `menstep`: `ym_wing` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c9c90` | `sub_4C9C90` | 234 | game | `mendraw`: `ym_region_open` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4c9da0` | `sub_4C9DA0` | 33 | game | `menstep`: `ym_map_free` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4c9dd0` | `sub_4C9DD0` | 4689 | game | `menstep`: `ym_flags_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4cb060` | `sub_4CB060` | 365 | game | `mendraw`: `ym_flags_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4cb1d0` | `?` | 0 | game | `mendraw`: `ym_info_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cb250` | `sub_4CB250` | 652 | game | `mendraw`: `ym_info_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cb4e0` | `sub_4CB4E0` | 648 | game | `mendraw`: `ysh_info_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cb770` | `sub_4CB770` | 550 | game | `menstep`: `ym_info_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4cb9c0` | `sub_4CB9C0` | 259 | game | `menstep`: `ysh_info_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4cbae0` | `sub_4CBAE0` | 1433 | game | `menstep`: `ym_info_item` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4cc0a0` | `rm_infobar_draw_4CC0A0` | 894 | game | `mendraw`: `ym_info_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4cc420` | `sub_4CC420` | 632 | game | `mendraw`: `ym_stats_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cc6a0` | `sub_4CC6A0` | 3120 | game | `mendraw`: `ym_stats_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4cd2d0` | `sub_4CD2D0` | 416 | game | `mendraw`: `ym_stats_equip` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4cd470` | `sub_4CD470` | 236 | game | `mendraw`: `ym_stats_shop` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4cd580` | `?` | 0 | game | `mendraw`: `ym_saves_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cd690` | `sub_4CD690` | 943 | game | `mendraw`: `ym_saves_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cda40` | `sub_4CDA40` | 1459 | game | `mendraw`: `ym_saves_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4ce000` | `sub_4CE000` | 693 | game | `mendraw`: `ym_saves_tint` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4ce2c0` | `sub_4CE2C0` | 2044 | game | `menstep`: `ym_saves_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4cead0` | `?` | 0 | game | `mendraw`: `ym_ask_c_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4ceb80` | `sub_4CEB80` | 363 | game | `mendraw`: `ym_ask_c_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cecf0` | `sub_4CECF0` | 1453 | game | `menstep`: `ym_ask_c_step` | src/gmlist.c |
| `0x4cf2b0` | `sub_4CF2B0` | 66 | game | `mendraw`: `ym_ask_c_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4cf300` | `?` | 0 | game | `mendraw`: `ym_ask_a_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cf3b0` | `sub_4CF3B0` | 382 | game | `mendraw`: `ym_ask_a_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cf530` | `sub_4CF530` | 1603 | game | `menstep`: `ym_ask_a_step` | src/gmlist.c |
| `0x4cfb90` | `sub_4CFB90` | 66 | game | `mendraw`: `ym_ask_a_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4cfbe0` | `?` | 0 | game | `mendraw`: `ym_ask_b_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cfc90` | `sub_4CFC90` | 382 | game | `mendraw`: `ym_ask_b_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4cfe10` | `sub_4CFE10` | 1514 | game | `menstep`: `ym_ask_b_step` | src/gmlist.c |
| `0x4d0410` | `sub_4D0410` | 66 | game | `mendraw`: `ym_ask_b_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d0460` | `sub_4D0460` | 165 | game | `mendraw`: `ym_picker_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d0510` | `sub_4D0510` | 821 | game | `menstep`: `rm_pick_reset` | src/gmitem.c |
| `0x4d0850` | `sub_4D0850` | 991 | game | `menstep`: `rm_pick_update` | src/gmitem.c |
| `0x4d0c40` | `sub_4D0C40` | 281 | game | `menstep`: `rm_slider_set` | src/gmitem.c |
| `0x4d0d60` | `sub_4D0D60` | 665 | game | `menstep`: `ym_slider_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d1000` | `sub_4D1000` | 417 | game | `menstep`: `ym_slider_default` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d11b0` | `sub_4D11B0` | 398 | game | `mendraw`: `ym_config_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d1340` | `sub_4D1340` | 1826 | game | `mendraw`: `ym_config_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d1a70` | `sub_4D1A70` | 174 | game | `menstep`: `ym_marks_uv` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d1b20` | `sub_4D1B20` | 1994 | game | `menstep`: `ym_config_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d2320` | `sub_4D2320` | 302 | game | `mendraw`: `ym_config_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d2450` | `sub_4D2450` | 1642 | game | `menstep`: `ym_shade` | src/gmlist.c, src/gmlist.h |
| `0x4d2ac0` | `sub_4D2AC0` | 918 | game | `shpstep`: `ysh_shade` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d2e60` | `?` | 0 | game | `mendraw`: `ym_extra_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d2f10` | `sub_4D2F10` | 671 | game | `mendraw`: `ym_extra_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d31b0` | `sub_4D31B0` | 761 | game | `menstep`: `ym_extra_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d34c0` | `sub_4D34C0` | 49 | game | `mendraw`: `ym_extra_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d3500` | `?` | 0 | game | `mendraw`: `ym_extra2_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d35b0` | `sub_4D35B0` | 759 | game | `mendraw`: `ym_extra2_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d38b0` | `sub_4D38B0` | 49 | game | `mendraw`: `ym_extra2_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d38f0` | `sub_4D38F0` | 1035 | game | `menstep`: `ym_extra2_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d3d10` | `sub_4D3D10` | 230 | game | `mendraw`: `ym_pics_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d3e00` | `sub_4D3E00` | 68 | game | `menstep`: `ym_pics_open` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d3e50` | `sub_4D3E50` | 1236 | game | `mendraw`: `ym_pics_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d4330` | `sub_4D4330` | 69 | game | `mendraw`: `ym_pics_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d4380` | `sub_4D4380` | 1321 | game | `menstep`: `ym_pics_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d48c0` | `sub_4D48C0` | 781 | game | `menstep`: `ym_pics_chapter` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d4bd0` | `sub_4D4BD0` | 1369 | game | `menstep`: `ym_pics_move` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d5130` | `sub_4D5130` | 47 | game | `mendraw`: `ym_pic_first` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d5160` | `sub_4D5160` | 85 | game | `mendraw`: `ym_pic_rec` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d51c0` | `sub_4D51C0` | 624 | game | `mendraw`: `ym_book_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d5430` | `sub_4D5430` | 89 | game | `menstep`: `ym_book_free` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d5490` | `sub_4D5490` | 1708 | game | `mendraw`: `ym_book_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d5b40` | `sub_4D5B40` | 1862 | game | `mendraw`: `ym_book_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d6290` | `sub_4D6290` | 999 | game | `menstep`: `ym_book_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d6690` | `sub_4D6690` | 3412 | game | `menstep`: `ym_book_fill` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d73f0` | `?` | 0 | game | `mendraw`: `ym_help_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d7520` | `sub_4D7520` | 1157 | game | `mendraw`: `ym_help_reset` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d79b0` | `sub_4D79B0` | 91 | game | `mendraw`: `ym_help_draw` | src/ysf/mendraw.c, src/ysf/menu.h |
| `0x4d7a10` | `sub_4D7A10` | 932 | game | `menstep`: `ym_help_step` | src/ysf/menstep.c, src/ysf/menstep.h |
| `0x4d7dc0` | `sub_4D7DC0` | 280 | game | `mendraw`: `ym_help_load` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d7ee0` | `rs_color_mul_4D7EE0` | 323 | game | `mendraw`: `rs_color_mul_m` | src/rsprite.c |
| `0x4d8030` | `sh_wnd_new_4D8030` | 271 | game | `shpstep`: `ysh_new` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d8140` | `GoWndShop2__vf4` | 27 | game | `shpstep`: `ysh_delete` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d8160` | `sub_4D8160` | 379 | game | `shpstep`: `ysh_dtor` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d82e0` | `sub_4D82E0` | 2629 | game | `shpstep`: `ysh_open` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d8d30` | `GoWndShop2__vf8` | 213 | game | `shpstep`: `ysh_update` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d8e10` | `sh_step_4D8E10` | 500 | game | `shpstep`: `ysh_step` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d9010` | `sub_4D9010` | 154 | game | `mendraw`: `ysh_draw` | src/ysf/menu.h, src/ysf/shpdraw.c |
| `0x4d90b0` | `?` | 0 | game | `mendraw`: `ysh_cmd_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d9170` | `sub_4D9170` | 640 | game | `shpstep`: `ysh_cmd_reset` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d93f0` | `sub_4D93F0` | 1297 | game | `shpstep`: `ysh_cmd_step` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d9920` | `sub_4D9920` | 59 | game | `mendraw`: `ysh_cmd_draw` | src/ysf/menu.h, src/ysf/shpdraw.c |
| `0x4d9960` | `?` | 0 | game | `mendraw`: `ysh_list_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4d9aa0` | `sub_4D9AA0` | 1100 | game | `shpstep`: `ysh_list_reset` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4d9ef0` | `sh_list_4D9EF0` | 675 | game | `mendraw`: `sh_list` | src/rshop.c |
| `0x4da1a0` | `sub_4DA1A0` | 1765 | game | `shpstep`: `ysh_list_step` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4da8a0` | `sub_4DA8A0` | 304 | game | `shpstep`: `ysh_list_tint` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4da9d0` | `?` | 0 | game | `mendraw`: `ysh_qty_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4daa90` | `sub_4DAA90` | 426 | game | `shpstep`: `ysh_qty_reset` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4dac40` | `sub_4DAC40` | 2579 | game | `shpstep`: `ysh_qty_step` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4db6b0` | `sh_qty_4DB6B0` | 578 | game | `mendraw`: `sh_qty` | src/rshop.c |
| `0x4db900` | `?` | 0 | game | `mendraw`: `ysh_up_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4dba80` | `sub_4DBA80` | 926 | game | `shpstep`: `ysh_up_reset` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4dbe20` | `sub_4DBE20` | 1360 | game | `shpstep`: `ysh_up_step` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4dc380` | `sub_4DC380` | 454 | game | `shpstep`: `ysh_up_tint` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4dc550` | `sub_4DC550` | 1406 | game | `mendraw`: `ysh_up_draw` | src/ysf/menu.h, src/ysf/shpdraw.c |
| `0x4dcad0` | `sub_4DCAD0` | 89 | game | `shpstep`: `ysh_up_rect` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4dcb30` | `?` | 0 | game | `mendraw`: `ysh_ask_new` | src/ysf/menreset.c, src/ysf/menu.h |
| `0x4dcbe0` | `sub_4DCBE0` | 333 | game | `shpstep`: `ysh_ask_reset` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4dcd30` | `sub_4DCD30` | 1772 | game | `shpstep`: `ysh_ask_step` | src/ysf/shpstep.c, src/ysf/shpstep.h |
| `0x4dd430` | `sub_4DD430` | 66 | game | `mendraw`: `ysh_ask_draw` | src/ysf/menu.h, src/ysf/shpdraw.c |
| `0x4dd480` | `wndtext_new_4DD480` | 269 | game | `title`: `wndtext_new` | src/gscr_wnd.c |
| `0x4dd590` | `shop2_delete_4DD590` | 27 | game | `title`: `wndtext_delete` | src/gdtor.c |
| `0x4dd5b0` | `sub_4DD5B0` | 227 | game | `title`: `wndtext_dtor` | src/gdtor.c |
| `0x4dd6a0` | `wndtext_init_4DD6A0` | 174 | game | `title`: `wndtext_init` | src/gscr_wnd.c |
| `0x4dd750` | `GoWndText__vf8` | 965 | game | `title`: `wndtext_update` | src/gwndtext.c |
| `0x4ddb20` | `sub_4DDB20` | 1235 | game | `title`: `dialog_cue_draw` | src/rdialog.c |
| `0x4de000` | `sub_4DE000` | 3592 | game | `title`: `wndtext_draw` | src/rwndtext.c |
| `0x4dee10` | `str_escapes_4DEE10` | 638 | game | `dialog`: `ystr_escapes` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x4df090` | `sub_4DF090` | 1678 | game | `title`: `ywndtext_set` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x4df720` | `wndzzz_new_4DF720` | 146 | game | `title`: `wndzzz_new` | src/gwndzzz.c |
| `0x4df7c0` | `GoWndZzz___GoWndZzz_4DF7C0` | 93 | game | `title`: `wndzzz_delete` | src/gwndzzz.c |
| `0x4df820` | `wndzzz_open_4DF820` | 80 | game | `title`: `wndzzz_open` | src/gwndzzz.c |
| `0x4df870` | `sub_4DF870` | 410 | game | `title`: `yzzz_find` | src/ysf/tamenu.h |
| `0x4dfa10` | `GoWndZzz__vf8` | 3055 | game | `title`: `wndzzz_update` | src/gwndzzz.c, src/ysf/tamenu.h |
| `0x4e0630` | `sub_4E0630` | 1179 | game | `title`: `wndzzz_draw` | src/rtitle.c |
| `0x4e0ad0` | `ta_fmt_time_4E0AD0` | 161 | game | `title`: `ta_fmt_time` | src/rtitle.c |
| `0x4e0b80` | `title_extra_4E0B80` | 5010 | game | `title`: `title_extra` | src/ysf/tamenu.c |
| `0x4e1f20` | `title_rank_4E1F20` | 818 | game | `title`: `title_rank` | src/ysf/tamenu.c |
| `0x4e2260` | `sub_4E2260` | 35 | game | `title`: `ta_clear_new` | src/gwndzzz.c |
| `0x4e2290` | `ta_end_4E2290` | 140 | game | `title`: `yta_end` | src/ysf/tamenu.h |
| `0x4e2320` | `sub_4E2320` | 114 | game | `title`: `yta_rec_stage` | src/ysf/tamenu.h |
| `0x4e23a0` | `sub_4E23A0` | 116 | game | `title`: `yta_rec_run` | src/ysf/tamenu.h |
| `0x4e2420` | `sub_4E2420` | 375 | game | `title`: `yta_next` | src/ysf/tamenu.h |
| `0x4e25a0` | `xx_new_4E25A0` | 134 | game | `locus`: `xx_new` | src/gxxnew.c |
| `0x4e2630` | `GoXx__vf4` | 27 | game | `xx1`: `xx_delete` | src/gdtor.c |
| `0x4e2650` | `sub_4E2650` | 570 | game | `xx1`: `xx_dtor` | src/gmisc.c |
| `0x4e28e0` | `xx_drift_setup_4E28E0` | 409 | game | `locus`: `xx_drift_setup` | src/gxxnew.c |
| `0x4e2a80` | `particle_quad_4E2A80` | 249 | game |  | src/rfx.c |
| `0x4e2b80` | `xx_puff_update_4E2B80` | 462 | game | `xx1`: `xx_drift_update` | src/gxx.c |
| `0x4e2d50` | `sub_4E2D50` | 605 | game | `xx1`: `fx_particle_draw` | src/rfx.c |
| `0x4e2fb0` | `xx_dust_4E2FB0` | 1098 | game | `boss`: `yxx_dust` | src/ysf/boss.c, src/ysf/boss.h |
| `0x4e3400` | `xx_sparkle_4E3400` | 512 | game | `xx1`: `xx_sparkle` | src/gxxnew.c |
| `0x4e3600` | `xx_item_setup_4E3600` | 515 | game | `xx1`: `xx_item_setup` | src/gxxnew.c |
| `0x4e3810` | `sub_4E3810` | 5804 | game | `xx1`: `xx_item_update` | src/gxx.c, src/gxx.h |
| `0x4e4ee0` | `sub_4E4EE0` | 583 | game | `xx1`: `fx_bill_draw` | src/rfx.c |
| `0x4e5130` | `sub_4E5130` | 418 | game | `xx1`: `fx_bill_shadow_draw` | src/rfx.c |
| `0x4e52e0` | `xx_items_4E52E0` | 1024 | game | `xx1`: `xx_items` | src/gxxnew.c |
| `0x4e56e0` | `xx_pickups_4E56E0` | 161 | game | `xx1`: `xx_pickups` | src/gxxnew.c |
| `0x4e5790` | `xx_pickups_rgb_4E5790` | 149 | game | `xx1`: `xx_pickups_rgb` | src/gxxnew.c |
| `0x4e5830` | `xx_item_drop_4E5830` | 235 | game | `xx1`: `xx_item_drop` | src/gscr_xx.c |
| `0x4e5920` | `xx_homing_setup_4E5920` | 2244 | game | `xx1`: `xx_homing_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4e61f0` | `sub_4E61F0` | 4380 | game | `xx1`: `xx_homing_update` | src/gxx2.c |
| `0x4e7310` | `sub_4E7310` | 1316 | game | `xx1`: `xx_homing_draw` | src/gxx2.c |
| `0x4e7840` | `sub_4E7840` | 1669 | game | `xx1`: `yxx_homing_shots` | src/ysf/xx4.h |
| `0x4e7ed0` | `sub_4E7ED0` | 484 | game | `xx1`: `xx_trail_setup` | src/gxxnew.c |
| `0x4e80c0` | `xx_trail_update_4E80C0` | 1415 | game | `xx1`: `xx_trail_update` | src/gxx.c |
| `0x4e8650` | `sub_4E8650` | 1496 | game | `xx1`: `goxx_trail_draw` | src/rgoxx.c |
| `0x4e8c30` | `sub_4E8C30` | 738 | game | `xx1`: `yxx_burst` | src/ysf/xx1.h |
| `0x4e8f20` | `sub_4E8F20` | 521 | game | `xx1`: `spark_burst` | src/glocus.c |
| `0x4e9130` | `sub_4E9130` | 1208 | game | `xx1`: `xx_decal_tris` | src/gxxnew.c |
| `0x4e95f0` | `xx_floor_setup_4E95F0` | 838 | game | `xx1`: `xx_floor_setup` | src/gxxnew.c |
| `0x4e9940` | `sub_4E9940` | 1009 | game | `xx1`: `xx_floor_update` | src/gxx.c |
| `0x4e9d40` | `xx_scorch_4E9D40` | 218 | game | `xx1`: `yxx_scorch` | src/gxx17.c, src/ysf/xx1.h |
| `0x4e9e20` | `xx_splash_4E9E20` | 827 | game | `xx1`: `xx_splash` | src/gxxnew.c |
| `0x4ea160` | `xx_blood_4EA160` | 550 | game | `xx1`: `yxx_blood` | src/gxxnew.c, src/ysf/xx1.h |
| `0x4ea390` | `xx_drip_4EA390` | 374 | game | `xx1`: `yxx_drip` | src/gxxnew.c, src/ysf/xx1.h |
| `0x4ea510` | `xx_footprint_4EA510` | 219 | game | `xx1`: `xx_footprint` | src/gxxnew.c |
| `0x4ea5f0` | `sub_4EA5F0` | 124 | game | `xx1`: `xx_flare_setup` | src/gscr_xx.c |
| `0x4ea670` | `xx_flare_update_4EA670` | 678 | game | `xx1`: `xx_flare_update` | src/gxx.c |
| `0x4ea920` | `sub_4EA920` | 1622 | game | `xx1`: `goxx_flare_draw` | src/rgoxx.c |
| `0x4eaf80` | `sub_4EAF80` | 348 | game | `xx1`: `yxx_mark_setup` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4eb0e0` | `sub_4EB0E0` | 596 | game | `xx1`: `yxx_mark_update` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4eb340` | `sub_4EB340` | 417 | game | `xx1`: `xx_sprite_setup` | src/gscr_xx.c |
| `0x4eb4f0` | `sub_4EB4F0` | 595 | game | `xx1`: `xx_sprite_update` | src/gxx2.c |
| `0x4eb750` | `sub_4EB750` | 135 | game | `xx1`: `yimg_kind` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4eb7e0` | `sub_4EB7E0` | 44 | game | `xx1`: `yxx_pics_free` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4eb810` | `sub_4EB810` | 270 | game | `xx1`: `yxx_pic_setup` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4eb920` | `xx_pic_update_4EB920` | 521 | game | `xx1`: `xx_pic_update` | src/gxx.c |
| `0x4ebb30` | `sub_4EBB30` | 5419 | game | `xx1`: `yxx_pic_draw` | src/ysf/xx4.h |
| `0x4ed060` | `xx_sub9_setup_4ED060` | 258 | game | `xx1`: `xx_sub9_setup` | src/gscr_obj.c |
| `0x4ed170` | `xx_glow_update_4ED170` | 1364 | game | `xx1`: `xx_glow_update` | src/gxx2.c |
| `0x4ed6d0` | `sub_4ED6D0` | 813 | game | `xx1`: `yxx_spring_update` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4eda00` | `sub_4EDA00` | 375 | game | `xx1`: `xx_puff_setup` | src/gxxnew.c |
| `0x4edb80` | `sub_4EDB80` | 450 | game | `xx1`: `xx_puff_update` | src/gxx.c |
| `0x4edd50` | `sub_4EDD50` | 489 | game | `xx1`: `yxx_fan` | src/ysf/xx1.h |
| `0x4edf40` | `xx_light_init_4EDF40` | 85 | game | `effect`: `yxx_light_init` | src/gxxnew.c, src/ysf/effect.c, src/ysf/effect.h |
| `0x4edfa0` | `sub_4EDFA0` | 465 | game | `xx1`: `xx_light_update` | src/gxx.c |
| `0x4ee180` | `xx_ribbon_update_4EE180` | 1762 | game | `xx1`: `xx_ribbon_update` | src/gxx21.c |
| `0x4ee890` | `sub_4EE890` | 223 | game | `xx1`: `xx_ribbon_draw` | src/gxx21.c |
| `0x4ee970` | `sub_4EE970` | 132 | game | `xx1`: `xx_climb_setup` | src/gscr_xx.c |
| `0x4eea00` | `sub_4EEA00` | 982 | game | `xx1`: `xx_climb_update` | src/gxx.c |
| `0x4eede0` | `xx_wakes_setup_4EEDE0` | 90 | game | `xx1`: `xx_wakes_setup` | src/gscr_obj.c |
| `0x4eee40` | `xx_wakes_update_4EEE40` | 805 | game | `xx1`: `xx_wakes_update` | src/gxx.c |
| `0x4ef170` | `sub_4EF170` | 94 | game | `xx1`: `xx_s24_setup` | src/gscr_xx.c |
| `0x4ef1d0` | `xx_line_update_4EF1D0` | 366 | game | `xx1`: `xx_line_update` | src/gxx2.c |
| `0x4ef340` | `xx_shade_setup_4EF340` | 168 | game | `xx1`: `xx_shade_setup` | src/gscr_xx.c |
| `0x4ef3f0` | `sub_4EF3F0` | 189 | game | `xx1`: `xx_shade_update` | src/gxx2.c |
| `0x4ef4b0` | `sub_4EF4B0` | 136 | game | `xx1`: `xx_shade_draw` | src/gxx2.c |
| `0x4ef540` | `sub_4EF540` | 94 | game | `xx1`: `xx_mirror_setup` | src/gscr_xx.c |
| `0x4ef5a0` | `sub_4EF5A0` | 57 | game | `xx1`: `yxx_mirror_release` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4ef5e0` | `xx_mirror_update_4EF5E0` | 927 | game | `xx1`: `xx_mirror_update` | src/gxx.c |
| `0x4ef980` | `xx_glob_update_4EF980` | 416 | game | `xx1`: `xx_glob_update` | src/gxx2.c |
| `0x4efb20` | `sub_4EFB20` | 69 | game | `xx1`: `xx_ripples_setup` | src/gxx2.c |
| `0x4efb70` | `xx_ripples_update_4EFB70` | 1182 | game | `xx1`: `xx_ripples_update` | src/gxx2.c |
| `0x4f0010` | `sub_4F0010` | 1287 | game | `xx1`: `yxx_mist29_update` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4f0520` | `sub_4F0520` | 873 | game | `xx1`: `yxx_mist30_update` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4f0890` | `sub_4F0890` | 773 | game | `xx1`: `yxx_mist31_update` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4f0ba0` | `sub_4F0BA0` | 827 | game | `xx1`: `yxx_mist32_update` | src/ysf/xx3.c, src/ysf/xx3.h |
| `0x4f0ee0` | `sub_4F0EE0` | 433 | game | `xx1`: `xx_aura_update` | src/gxx2.c |
| `0x4f10a0` | `sub_4F10A0` | 63 | game | `xx1`: `xx_sub30_setup` | src/gxx17.c |
| `0x4f10e0` | `sub_4F10E0` | 355 | game | `xx1`: `xx_fade_update` | src/gxx2.c |
| `0x4f1250` | `sub_4F1250` | 98 | game | `xx1`: `xx_fade_draw` | src/gxx2.c |
| `0x4f12c0` | `xx_plunge_update_4F12C0` | 809 | game | `xx1`: `xx_plunge_update` | src/gmisc.c |
| `0x4f15f0` | `sub_4F15F0` | 78 | game | `xx1`: `yxx_s36_setup` | src/ysf/xx1.h |
| `0x4f1640` | `sub_4F1640` | 2880 | game | `xx1`: `yxx_floe_update` | src/ysf/xx4.h |
| `0x4f2180` | `sub_4F2180` | 54 | game | `xx1`: `yxx_s37_setup` | src/ysf/xx1.h |
| `0x4f21c0` | `sub_4F21C0` | 2631 | game | `xx1`: `yxx_cue_update` | src/ysf/xx4.h |
| `0x4f2c70` | `GoXx__vf8` | 473 | game | `xx1`: `yxx_update` | src/ysf/xx4.h |
| `0x4f2ef0` | `rs_upload_camera2_4F2EF0` | 110 | game | `drawlist`: `rs_upload_camera2` | src/rxform.c |
| `0x4f2f60` | `mat_axis_angle_4F2F60` | 226 | game | `xx1`: `mat_axis_angle` | src/gxxnew.c |
| `0x4f3050` | `sub_4F3050` | 232 | game | `xx1`: `view_corners_scaled` | src/gxx2.c |
| `0x4f3140` | `xx_wade_setup_4F3140` | 361 | game | `xx1`: `xx_wade_setup` | src/gxxnew.c |
| `0x4f32b0` | `sub_4F32B0` | 514 | game | `xx1`: `xx_wade_update` | src/gxx2.c |
| `0x4f34c0` | `xx_blow_setup_4F34C0` | 492 | game | `xx1`: `xx_blow_setup` | src/gxxnew.c |
| `0x4f36b0` | `xx_blow_update_4F36B0` | 1458 | game | `xx1`: `xx_blow_update` | src/gxx2.c |
| `0x4f3c70` | `bolt_drift_4F3C70` | 131 | game | `xx1`: `bolt_drift` | src/gbolt.c |
| `0x4f3d00` | `aim_ground_4F3D00` | 247 | game | `xx1`: `aim_ground` | src/glocus.c |
| `0x4f3e00` | `xx_bolt_setup_4F3E00` | 1734 | game | `xx1`: `xx_bolt_setup` | src/gbolt.c |
| `0x4f44d0` | `xx_bolt_update_4F44D0` | 1076 | game | `xx1`: `xx_bolt_update` | src/gbolt.c |
| `0x4f4910` | `sub_4F4910` | 1035 | game | `xx1`: `xx_bolt_draw` | src/gbolt.c |
| `0x4f4d20` | `bolt_push_4F4D20` | 357 | game | `xx1`: `bolt_push` | src/gbolt.c |
| `0x4f4e90` | `xx_aim_4F4E90` | 80 | game | `xx1`: `xx_aim` | src/gdamage.c |
| `0x4f4ee0` | `sub_4F4EE0` | 1999 | game | `xx1`: `xx_aim_setup` | src/glocus.c |
| `0x4f56b0` | `aim_sweep_4F56B0` | 345 | game | `xx1`: `aim_sweep` | src/gbolt.c |
| `0x4f5810` | `xx_aim_update_4F5810` | 1737 | game | `xx1`: `xx_aim_update` | src/gbolt.c |
| `0x4f5ee0` | `xx_projectile_4F5EE0` | 390 | game | `xx2`: `xx_projectile` | src/ysf/xx2.c |
| `0x4f6070` | `aim_rank_4F6070` | 23 | game | `xx1`: `aim_rank` | src/glocus.c |
| `0x4f6090` | `sub_4F6090` | 7967 | game | `xx2`: `yxx_proj_setup` | src/ysf/xx2.c, src/ysf/xx2.h |
| `0x4f7fd0` | `sub_4F7FD0` | 35541 | game | `xx5`: `yxx_proj_update` | src/ysf/xx5.c, src/ysf/xx5.h |
| `0x500b50` | `sub_500B50` | 289 | game | `xx5`: `xx_proj_waterline` | src/gxx17.c |
| `0x500c80` | `sub_500C80` | 73 | game | `xx5`: `yxx_image_setup` | src/ysf/xx5.c, src/ysf/xx5.h |
| `0x500cd0` | `sub_500CD0` | 136 | game | `xx1`: `xx_banner_update` | src/gxx.c |
| `0x500d60` | `sub_500D60` | 1030 | game | `xx5`: `banner_draw` | src/rhud.c |
| `0x501170` | `xx_spin_setup_501170` | 372 | game | `boss`: `yxx_spin_setup` | src/ysf/boss.h, src/ysf/boss7u.c |
| `0x5012f0` | `sub_5012F0` | 609 | game | `xx1`: `xx_spin_update` | src/gxx.c |
| `0x501560` | `sub_501560` | 446 | game | `xx5`: `fx_spin_draw` | src/rfx.c |
| `0x501720` | `xx_attack_setup_501720` | 426 | game | `boss`: `xx_attack_setup` | src/gxxnew.c |
| `0x5018d0` | `sub_5018D0` | 135 | game | `xx1`: `xx_attack_update` | src/gxx.c |
| `0x501960` | `fsin_501960` | 9 | game | `input`: `input_fsin` | src/rinput.c |
| `0x502560` | `platform_ach_get_502560` | 352 | game | `platform`: `platform_ach_get` | src/gplatform.c |
| `0x502900` | `sub_502900` | 127 | game | `platform`: `yach_unlock` | src/ysf/platform.c, src/ysf/platform.h |
| `0x502980` | `sub_502980` | 958 | game | `platform`: `yach_kills` | src/ysf/platform.c, src/ysf/platform.h |
| `0x502d40` | `sub_502D40` | 235 | game | `platform`: `yach_play_time` | src/ysf/platform.c, src/ysf/platform.h |
| `0x502e30` | `sub_502E30` | 99 | game | `platform`: `yach_clear_time` | src/ysf/platform.c, src/ysf/platform.h |
| `0x502ea0` | `sub_502EA0` | 427 | game | `platform`: `yach_chris` | src/ysf/platform.c, src/ysf/platform.h |
| `0x503050` | `sub_503050` | 427 | game | `platform`: `yach_elena` | src/ysf/platform.c, src/ysf/platform.h |
| `0x503200` | `sub_503200` | 187 | game | `platform`: `yach_36` | src/ysf/platform.c, src/ysf/platform.h |
| `0x5032c0` | `sub_5032C0` | 247 | game | `platform`: `yach_kill` | src/ysf/platform.c, src/ysf/platform.h |
| `0x5033c0` | `sub_5033C0` | 284 | game | `platform`: `yach_3d` | src/ysf/platform.c, src/ysf/platform.h |
| `0x5034e0` | `sub_5034E0` | 281 | game | `platform`: `yach_34` | src/ysf/platform.c, src/ysf/platform.h |
| `0x503600` | `sub_503600` | 186 | game | `platform`: `yach_level` | src/ysf/platform.c, src/ysf/platform.h |
| `0x5036c0` | `sub_5036C0` | 224 | game | `platform`: `yach_death` | src/ysf/platform.c, src/ysf/platform.h |
| `0x5037a0` | `sub_5037A0` | 258 | game | `platform`: `yach_jewels` | src/ysf/platform.c, src/ysf/platform.h |
| `0x5038b0` | `sub_5038B0` | 301 | game | `platform`: `yach_forged` | src/ysf/platform.c, src/ysf/platform.h |
| `0x5039e0` | `sub_5039E0` | 239 | game | `platform`: `yach_clear` | src/ysf/platform.c, src/ysf/platform.h |
| `0x503ad0` | `sub_503AD0` | 27 | game | `platform`: `yach_spot` | src/ysf/platform.c, src/ysf/platform.h |
| `0x503af0` | `sub_503AF0` | 68 | game | `platform`: `yach_rush` | src/ysf/platform.c, src/ysf/platform.h |
| `0x504560` | `sub_504560` | 83 | game | `statics`: `yst_listeners_end` | src/ysf/statics.c, src/ysf/statics.h |
| `0x504870` | `gt_listeners_clear_504870` | 191 | game | `platform`: `ygalaxy_clear` | src/ysf/platform.c, src/ysf/platform.h |
| `0x506ad0` | `sub_506AD0` | 382 | game | `boss`: `mirror_target` | src/gres.c |
| `0x506c50` | `mirror_rt_begin_506C50` | 112 | game | `boss`: `mirror_rt_begin` | src/gxx.c |
| `0x506cc0` | `mirror_pass_506CC0` | 488 | game | `boss`: `mirror_pass` | src/gboss2.c |
| `0x506eb0` | `mirror_fmt_ok_506EB0` | 50 | game | `boss`: `mirror_fmt_ok` | src/gres.c |
| `0x506ef0` | `sub_506EF0` | 669 | game | `bootwin`: `sstp_post` | src/gsstp.c |
| `0x507190` | `sub_507190` | 287 | game | `bootwin`: `sstp_send` | src/gsstp.c |
| `0x5072b0` | `sl2_load_5072B0` | 285 | game | `platform`: `sl2_load` | src/gmisc2.c |
| `0x5073d0` | `locus_key_5073D0` | 238 | game | `locus`: `locus_key` | src/glocus.c |
| `0x5074c0` | `sub_5074C0` | 1602 | game | `locus`: `locus_trail` | src/rlocus.c |
| `0x507b10` | `rt_format_507B10` | 805 | game | `corefile`: `rt_format` | src/rterror.c |
| `0x507e40` | `sub_507E40` | 273 | game | `corefile`: `rt_error_text` | src/rterror.c |
| `0x507f60` | `sub_507F60` | 18 | game | `corefile`: `rt_error` | src/rterror.c |
| `0x507f80` | `io_yield_507F80` | 42 | game | `gfile`: `io_yield` | src/gfile.c |
| `0x507fb0` | `file_dtor_507FB0` | 43 | game | `gfile`: `file_dtor` | src/gfile.c |
| `0x507fe0` | `file_create_507FE0` | 120 | game | `gfile`: `file_create` | src/gfile.c |
| `0x508060` | `file_open_read_508060` | 98 | game | `gfile`: `file_open_read` | src/gfile.c |
| `0x5080d0` | `file_open_write_5080D0` | 77 | game | `gfile`: `file_open_write` | src/gfile.c |
| `0x508120` | `file_close_508120` | 37 | game | `gfile`: `file_close` | src/gfile.c |
| `0x508150` | `file_seek_508150` | 127 | game | `gfile`: `file_seek` | src/gfile.c |
| `0x5081d0` | `file_done_5081D0` | 25 | game | `gfile`: `file_done` | src/gfile.c |
| `0x5081f0` | `file_read_5081F0` | 252 | game | `gfile`: `file_read` | src/gfile.c |
| `0x5082f0` | `file_write_5082F0` | 232 | game | `gfile`: `file_write` | src/gfile.c |
| `0x5083e0` | `file_flush_5083E0` | 38 | game | `gfile`: `file_flush` | src/gfile.c |
| `0x508410` | `ini_strncpy_mb_508410` | 81 | game | `corefile`: `ini_strncpy_mb` | src/ini.c |
| `0x508470` | `str_prefix_nocase_508470` | 77 | game | `corefile`: `str_prefix_nocase` | src/strutil.c |
| `0x5084c0` | `str_hexdigit_5084C0` | 25 | game | `corefile`: `str_hexdigit` | src/strutil.c |
| `0x5084e0` | `str_parse_ints_5084E0` | 1042 | game | `corefile`: `str_parse_ints` | src/strutil.c |
| `0x508900` | `path_dir_508900` | 86 | game | `corefile`: `path_dir` | src/gscr_scene.c |
| `0x508960` | `path_compose_508960` | 183 | game | `corefile`: `path_compose` | src/strutil.c |
| `0x508a20` | `path_slashes_508A20` | 64 | game | `gfile`: `path_slashes` | src/gscr_scene.c |
| `0x508a60` | `sub_508A60` | 74 | game | `corefile`: `str_strip_blanks` | src/ysf/corefile.c, src/ysf/corefile.h |
| `0x508ab0` | `unpack_inflate_508AB0` | 273 | game | `corefile`: `unpack_inflate` | src/unpack.c |
| `0x508bd0` | `unpack_load_508BD0` | 412 | game | `corefile`: `unpack_load` | src/unpack.c |
| `0x508d70` | `rect_clip_508D70` | 224 | game | `image`: `rect_clip` | src/image.c |
| `0x508e50` | `img_reset_508E50` | 40 | game | `movie`: `img_reset` | src/gmovie.c |
| `0x508e80` | `img32_clear_508E80` | 90 | game | `image`: `img32_clear` | src/image.c |
| `0x508ee0` | `img32_blit_508EE0` | 212 | game | `movie`: `img32_blit` | src/gmovie.c |
| `0x508fc0` | `img16_blit_508FC0` | 183 | game | `movie`: `img16_blit` | src/gmovie.c |
| `0x509080` | `img16_clear_509080` | 88 | game | `image`: `img16_clear` | src/image.c |
| `0x5090e0` | `img16_from32_5090E0` | 166 | game | `movie`: `img16_from32` | src/gmovie.c |
| `0x509190` | `sub_509190` | 1402 | game | `xform`: `view_defaults` | src/gboot.c |
| `0x509710` | `view_vp_matrix_509710` | 251 | game | `xform`: `view_vp_matrix` | src/gdevice.c |
| `0x509810` | `rv_planes_509810` | 555 | game | `region`: `rv_planes` | src/rview.c |
| `0x509a40` | `rv_build_509A40` | 655 | game | `region`: `rv_build` | src/rview.c |
| `0x509cd0` | `rv_look_509CD0` | 326 | game | `region`: `rv_look` | src/rview.c |
| `0x509e20` | `sub_509E20` | 152 | game | `xform`: `xf_in_depth` | src/ysf/xform.c, src/ysf/xform.h |
| `0x509ec0` | `approach_509EC0` | 93 | game | `gmath`: `approach` | src/gmath.c |
| `0x509f20` | `sub_509F20` | 162 | game | `region`: `box_test_rot` | src/gmath.c |
| `0x509fd0` | `box_clamp_509FD0` | 157 | game | `gmath`: `box_clamp` | src/gmath.c |
| `0x50a070` | `sub_50A070` | 293 | game | `region`: `box_clamp_rot` | src/gmath.c |
| `0x50a1a0` | `ray_sphere_50A1A0` | 379 | game | `bootwin`: `ray_sphere` | src/gbolt.c |
| `0x50a320` | `box_order_50A320` | 99 | game | `region`: `box_order` | src/gscr_scene.c |
| `0x50a390` | `random_discard_50A390` | 46 | game | `crandom`: `random_discard` | src/crandom.c |
| `0x50a3c0` | `sub_50A3C0` | 263 | game | `bootwin`: `xf_cone_dir` | src/ysf/xform.c, src/ysf/xform.h |
| `0x50a4d0` | `?` | 0 | game | `statics`: `yst_rng_seed` | src/ysf/statics.c, src/ysf/statics.h |
| `0x50a520` | `user_save_path_50A520` | 160 | game | `scndata`: `user_save_path` | src/gpath.c |
| `0x50a5c0` | `window_force_front_50A5C0` | 119 | game | `bootwin`: `window_force_front` | src/gsstp.c |
| `0x50a640` | `exe_dir_cwd_50A640` | 94 | game | `bootwin`: `exe_dir_cwd` | src/gboot.c |
| `0x50a6a0` | `path_mkdirs_50A6A0` | 191 | game | `gfile`: `path_mkdirs` | src/gfile.c |
| `0x50a760` | `sub_50A760` | 68 | game | `scndata`: `ta_key_decode` | src/gtarec.c |
| `0x50a7b0` | `rgba_unpack_50A7B0` | 92 | game | `ini`: `rgba_unpack` | src/gscr_env.c |
| `0x50a810` | `item_make_50A810` | 163 | game | `ini`: `item_make` | src/ginifile.c |
| `0x50a8c0` | `sec_make_50A8C0` | 130 | game | `ini`: `sec_make` | src/ginifile.c |
| `0x50a950` | `sub_50A950` | 182 | game | `ini`: `gini_init` | src/ginifile.c |
| `0x50aa10` | `sub_50AA10` | 423 | game | `ini`: `gini_load` | src/ginifile.c |
| `0x50abc0` | `sub_50ABC0` | 398 | game | `ini`: `gini_tokenize` | src/ginifile.c |
| `0x50ad50` | `sub_50AD50` | 364 | game | `ini`: `gini_line` | src/ginifile.c |
| `0x50aec0` | `gini_save_50AEC0` | 1726 | game | `ini`: `gini_save` | src/ginifile.c |
| `0x50b580` | `gini_sec_find_50B580` | 201 | game | `ini`: `gini_sec_find` | src/ginifile.c |
| `0x50b650` | `sub_50B650` | 194 | game | `ini`: `gini_sec_select` | src/ginifile.c |
| `0x50b720` | `sub_50B720` | 265 | game | `ini`: `gini_find` | src/ginifile.c |
| `0x50b830` | `gini_item_50B830` | 253 | game | `ini`: `gini_item` | src/ginifile.c |
| `0x50b930` | `sub_50B930` | 911 | game | `ini`: `gini_get_guid` | src/ginifile.c |
| `0x50bcc0` | `gini_set_str_50BCC0` | 280 | game | `ini`: `gini_set_str` | src/ginifile.c |
| `0x50bde0` | `sub_50BDE0` | 281 | game | `ini`: `gini_get_str` | src/ginifile.c |
| `0x50bf00` | `sub_50BF00` | 109 | game | `ini`: `gini_set_gamma` | src/ysf/ini.c, src/ysf/ini.h |
| `0x50bf70` | `gini_set_int_50BF70` | 251 | game | `ini`: `gini_set_int` | src/ginifile.c |
| `0x50c070` | `Config4C8__sub_50C070` | 113 | game | `ini`: `gini_get_int` | src/ginifile.c |
| `0x50c0f0` | `sub_50C0F0` | 164 | game | `ini`: `gi_items_push_back` | src/ginifile.c |
| `0x50c1a0` | `gi_secs_push_back_50C1A0` | 152 | game | `ini`: `gi_secs_push_back` | src/ginifile.c |
| `0x50c240` | `sub_50C240` | 181 | game | `ini`: `items_insert_it` | src/ysf/ini.c, src/ysf/ini.h |
| `0x50c300` | `items_buy_50C300` | 44 | game | `ini`: `items_buy` | src/ginifile.c |
| `0x50c330` | `sub_50C330` | 43 | game | `ini`: `items_ufill` | src/ginifile.c |
| `0x50c360` | `secs_insert_50C360` | 199 | game | `ini`: `secs_insert_it` | src/ysf/ini.c, src/ysf/ini.h |
| `0x50c430` | `Elem52_4CA___Ufill_50C430` | 42 | game | `ini`: `secs_ufill` | src/ginifile.c |
| `0x50c460` | `ms_append_sub_50C460` | 240 | game | `ini`: `ms_append_sub` | src/ginifile.c |
| `0x50c550` | `ms_append_50C550` | 259 | game | `ini`: `ms_append` | src/ginifile.c |
| `0x50c660` | `sub_50C660` | 830 | game | `ini`: `items_insert_n` | src/ginifile.c |
| `0x50c9a0` | `std__allocator_Item56___allocate_50C9A0` | 75 | game | `ini`: `items_alloc` | src/ginifile.c |
| `0x50c9f0` | `secs_insert_n_50C9F0` | 760 | game | `ini`: `secs_insert_n` | src/ginifile.c |
| `0x50ccf0` | `std__string__basic_string_copy_50CCF0` | 115 | game | `stl`: `stl_vec_xlen` | src/ysf/stl.c, src/ysf/stl.h |
| `0x50cd70` | `secs_alloc_50CD70` | 63 | game | `ini`: `secs_alloc` | src/ginifile.c |
| `0x50cdb0` | `sec_copy_50CDB0` | 117 | game | `ini`: `sec_copy` | src/ginifile.c |
| `0x50ce30` | `items_init_copy_50CE30` | 305 | game | `ini`: `items_init_copy` | src/ginifile.c |
| `0x50cf70` | `std___Vector_const_iterator_Item56___operator___50CF70` | 84 | game | `ini`: `items_iter_add_it` | src/ysf/ini.c, src/ysf/ini.h |
| `0x50cfd0` | `ms_cstr_cat_50CFD0` | 211 | game | `ini`: `ms_cstr_cat` | src/ginifile.c |
| `0x50d0b0` | `ms_cat_cstr_50D0B0` | 208 | game | `ini`: `ms_cat_cstr` | src/ginifile.c |
| `0x50d180` | `__Ucopy___VectorHelper_UElem52_4CA____QAEPAUElem52_4CA__PAU2_00_Z_50D180` | 36 | game | `ini`: `secs_ucopy_v` | src/ginifile.c |
| `0x50d1b0` | `sub_50D1B0` | 83 | game | `ini`: `secs_copy_back_t` | src/ginifile.c |
| `0x50d210` | `UninitFillItem56Array_50D210` | 155 | game | `ini`: `items_ufill_n` | src/ginifile.c |
| `0x50d2b0` | `sub_50D2B0` | 155 | game | `ini`: `secs_ufill_n` | src/ginifile.c |
| `0x50d350` | `FillItem56Array_50D350` | 58 | game | `ini`: `items_fill` | src/ginifile.c |
| `0x50d390` | `secs_fill_50D390` | 57 | game | `ini`: `secs_fill` | src/ginifile.c |
| `0x50d3d0` | `gi_items_assign_50D3D0` | 399 | game | `ini`: `gi_items_assign` | src/ginifile.c |
| `0x50d560` | `sub_50D560` | 61 | game | `ini`: `items_clear` | src/ginifile.c |
| `0x50d5a0` | `items_erase_50D5A0` | 180 | game | `ini`: `items_erase_it` | src/ysf/ini.c, src/ysf/ini.h |
| `0x50d660` | `UninitCopyItem56Array_50D660` | 166 | game | `ini`: `items_ucopy` | src/ginifile.c |
| `0x50d710` | `Item56_447___Unchecked_copy_50D710` | 37 | game | `ini`: `items_copy_t` | src/ginifile.c |
| `0x50d740` | `CopyBackwardElem52Array_50D740` | 57 | game | `ini`: `secs_copy_back_a` | src/ginifile.c |
| `0x50d780` | `CopyItem56_50D780` | 84 | game | `ini`: `items_copy` | src/ginifile.c |
| `0x50d7e0` | `sub_50D7E0` | 166 | game | `ini`: `secs_ucopy` | src/ginifile.c |
| `0x50d890` | `items_copy_a_50D890` | 60 | game | `ini`: `items_copy_a` | src/ginifile.c |
| `0x50d8d0` | `sub_50D8D0` | 147 | game | `input`: `input_config` | src/gboot.c |
| `0x50d970` | `stick_deadzone_50D970` | 141 | game | `input`: `stick_deadzone` | src/gboot.c |
| `0x50da00` | `stick_angle_50DA00` | 211 | game | `input`: `stick_angle` | src/rinput.c |
| `0x50dae0` | `input_poll_50DAE0` | 2221 | game | `input`: `input_poll` | src/rinput.c |
| `0x50e3c0` | `cursor_set_pos_50E3C0` | 250 | game | `input`: `cursor_put` | src/ysf/sysboot.c, src/ysf/sysboot.h |
| `0x50e4c0` | `sub_50E4C0` | 134 | game | `input`: `rumble_play` | src/ysf/sysboot.c, src/ysf/sysboot.h |
| `0x50e550` | `sub_50E550` | 97 | game | `input`: `sysvec_a_init` | src/ysf/stl.c |
| `0x50e5c0` | `sub_50E5C0` | 114 | game | `input`: `sysvec_a_free` | src/ysf/stl.c |
| `0x50e640` | `sub_50E640` | 97 | game | `input`: `sysvec_b_init` | src/ysf/stl.c |
| `0x50e6b0` | `sub_50E6B0` | 114 | game | `input`: `sysvec_b_free` | src/ysf/stl.c |
| `0x50e730` | `sub_50E730` | 70 | game | `input`: `sysvec_a_aux_free` | src/ysf/stl.c |
| `0x50e780` | `sub_50E780` | 70 | game | `input`: `sysvec_b_aux_free` | src/ysf/stl.c |
| `0x50e7d0` | `sub_50E7D0` | 78 | game | `input`: `sysvec_a_val_init` | src/ysf/stl.c |
| `0x50e830` | `sub_50E830` | 78 | game | `input`: `sysvec_b_val_init` | src/ysf/stl.c |
| `0x50e890` | `sub_50E890` | 100 | game | `input`: `sysvec_a_aux_init` | src/ysf/stl.c |
| `0x50e900` | `sub_50E900` | 100 | game | `input`: `sysvec_b_aux_init` | src/ysf/stl.c |
| `0x50e970` | `mouse_open_50E970` | 187 | game | `input`: `mouse_open` | src/gboot.c |
| `0x50ea30` | `kbd_open_50EA30` | 108 | game | `input`: `kbd_open` | src/gboot.c |
| `0x50eaa0` | `sub_50EAA0` | 67 | game | `input`: `pad_enum_dev` | src/gboot.c |
| `0x50eaf0` | `pad_enum_axis_50EAF0` | 100 | game | `input`: `pad_enum_axis` | src/gboot.c |
| `0x50eb60` | `sub_50EB60` | 341 | game | `input`: `pad_open` | src/gboot.c |
| `0x50ecc0` | `dinput_init_50ECC0` | 99 | game | `input`: `dinput_devices` | src/ysf/sysboot.c, src/ysf/sysboot.h |
| `0x50ed30` | `gqd_input_release_50ED30` | 188 | game | `input`: `gqd_input_release` | src/gquitdev.c |
| `0x50edf0` | `input_mouse_50EDF0` | 74 | game | `input`: `input_mouse` | src/rinput.c |
| `0x50ee40` | `input_kbd_50EE40` | 83 | game | `input`: `input_kbd` | src/rinput.c |
| `0x50eea0` | `input_pad_50EEA0` | 132 | game | `input`: `input_pad` | src/rinput.c |
| `0x50ef30` | `input_devices_50EF30` | 79 | game | `input`: `input_devices` | src/rinput.c |
| `0x50ef80` | `time_init_period_50EF80` | 41 | game | `input`: `time_init_period` | src/system.c |
| `0x50efb0` | `sub_50EFB0` | 195 | game | `input`: `window_origin` | src/gboot.c |
| `0x50f080` | `os_identify_50F080` | 1519 | game | `input`: `os_identify` | src/system.c |
| `0x50f670` | `system_startup_50F670` | 515 | game | `input`: `system_startup` | src/system.c |
| `0x50f880` | `sub_50F880` | 853 | game | `input`: `subsys_start` | src/ysf/sysboot.c, src/ysf/sysboot.h |
| `0x50fbe0` | `sub_50FBE0` | 253 | game | `input`: `subsys_stop` | src/ysf/sysboot.c, src/ysf/sysboot.h |
| `0x50fce0` | `sub_50FCE0` | 89 | game | `input`: `frame_quantum` | src/gboot.c |
| `0x50fd40` | `_NewHandler_50FD40` | 55 | game | `input`: `new_handler` | src/ysf/sysboot.c, src/ysf/sysboot.h |
| `0x50fd80` | `sys_handlers_50FD80` | 21 | game | `input`: `sys_handlers` | src/system.c |
| `0x50fda0` | `sub_50FDA0` | 58 | game | `input`: `heap_touch` | src/ysf/sysboot.c, src/ysf/sysboot.h |
| `0x50fde0` | `mem_trim_50FDE0` | 126 | game | `input`: `mem_trim` | src/gboot.c |
| `0x50fe60` | `sub_50FE60` | 176 | game | `collide`: `seg_plane_dist` | src/gcast.c |
| `0x50ff10` | `sub_50FF10` | 192 | game | `collide`: `seg_plane_ray` | src/gcast.c |
| `0x50ffd0` | `sub_50FFD0` | 149 | game | `collide`: `seg_plane_project` | src/gcast.c |
| `0x510070` | `sub_510070` | 84 | game | `collide`: `seg_ud` | src/gcast.c |
| `0x5100d0` | `sub_5100D0` | 39 | game | `collide`: `seg_unit` | src/gcast.c |
| `0x510100` | `sub_510100` | 132 | game | `collide`: `plane_dist` | src/gcast.c |
| `0x510190` | `sub_510190` | 146 | game | `collide`: `plane_ray` | src/gcast.c |
| `0x510230` | `sub_510230` | 255 | game | `collide`: `tri_scale` | src/gcast.c |
| `0x510330` | `sub_510330` | 559 | game | `collide`: `tri_has_point` | src/gcast.c |
| `0x510560` | `sub_510560` | 433 | game | `collide`: `tri_edge_near` | src/gcast.c |
| `0x510720` | `sub_510720` | 193 | game | `collide`: `cast_tables_init` | src/gengine.c |
| `0x5107f0` | `gq_eng_free_5107F0` | 101 | game | `collide`: `gq_eng_free` | src/gquit.c |
| `0x510860` | `Elem_510860` | 89 | game | `collide`: `cpairs_grow` | src/gcast.c |
| `0x5108c0` | `nnk_grow_5108C0` | 137 | game | `collide`: `skip_push` | src/gcast.c |
| `0x510950` | `sub_510950` | 194 | game | `collide`: `hits_push` | src/gcast.c |
| `0x510a20` | `sub_510A20` | 239 | game | `collide`: `seg_sphere` | src/gcast.c |
| `0x510b10` | `sub_510B10` | 250 | game | `collide`: `tri_sphere_near` | src/gcast.c |
| `0x510c10` | `sub_510C10` | 3432 | game | `collide`: `sweep_contacts` | src/gcast.c |
| `0x511980` | `sub_511980` | 3526 | game | `collide`: `sweep_slide` | src/gcast.c |
| `0x512750` | `sub_512750` | 556 | game | `collide`: `cpairs_ray` | src/gcast.c |
| `0x512980` | `sub_512980` | 125 | game | `collide`: `seg_within` | src/gcast.c |
| `0x512a00` | `sub_512A00` | 289 | game | `collide`: `line_near` | src/gcast.c |
| `0x512b30` | `sub_512B30` | 385 | game | `collide`: `seg_near` | src/gcast.c |
| `0x512cc0` | `app_data_dir_512CC0` | 218 | game | `d3dcore`: `app_data_dir` | src/gpath.c |
| `0x512da0` | `make_dirs_512DA0` | 188 | game | `d3dcore`: `make_dirs` | src/gboot.c |
| `0x512e80` | `sub_512E80` | 348 | game | `d3dcore`: `rd_cfg_reset` | src/rdevice.c |
| `0x512fe0` | `sub_512FE0` | 198 | game | `d3dcore`: `rd_cfg_caps` | src/rdevice.c |
| `0x5130b0` | `rd_aspect_5130B0` | 274 | game | `d3dcore`: `rd_aspect` | src/gboot.c |
| `0x5131d0` | `sub_5131D0` | 616 | game | `d3dcore`: `rs_fit` | src/rsprite.c |
| `0x513440` | `sub_513440` | 23 | game | `d3dcore`: `rs_fit_x` | src/rsprite.c |
| `0x513460` | `sub_513460` | 224 | game | `d3dcore`: `rd_params` | src/rdevice.c |
| `0x513540` | `sub_513540` | 895 | game | `d3dcore`: `rd_init` | src/rdevice.c |
| `0x5138c0` | `sub_5138C0` | 1108 | game | `d3dcore`: `rd_validate` | src/rdevice.c |
| `0x513d20` | `rd_describe_513D20` | 619 | game | `d3dcore`: `rd_describe` | src/rdevice.c |
| `0x513fd0` | `sub_513FD0` | 458 | game | `d3dcore`: `rd_reset` | src/gdevice.c |
| `0x5141a0` | `rs_clear_5141A0` | 56 | game | `xform`: `rs_clear` | src/rscene.c |
| `0x5141e0` | `sub_5141E0` | 420 | game | `d3dcore`: `rd_gamma` | src/rdevice.c |
| `0x514390` | `Lock_4D4980__Init_514390` | 10 | game | `d3dcore`: `dc_groups_free` | src/ysf/d3dcore.c, src/ysf/d3dcore.h |
| `0x5143a0` | `ga_bank_fade_5143A0` | 102 | game | `audio`: `ga_bank_fade` | src/gaudio.c |
| `0x514410` | `sub_514410` | 186 | game | `audio`: `vol_db` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5144d0` | `ga_snd_pause_5144D0` | 233 | game | `audio`: `ysnd_pause` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5145c0` | `StartAddress` | 502 | game | `audio`: `ythread` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5147e0` | `sub_5147E0` | 178 | game | `audio`: `yaudio_init` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5148a0` | `sub_5148A0` | 141 | game | `audio`: `yaudio_quit` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514930` | `ga_init_streams_514930` | 260 | game | `audio`: `ystreams_init` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514a40` | `gqd_sound_cleanup_514A40` | 87 | game | `audio`: `ysound_cleanup` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514aa0` | `gs_slot_alloc_514AA0` | 87 | game | `audio`: `gs_slot_alloc` | src/gsound.c |
| `0x514b00` | `sub_514B00` | 90 | game | `audio`: `ycmd_play` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514b60` | `sub_514B60` | 76 | game | `audio`: `ycmd_voice_play` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514bb0` | `sub_514BB0` | 92 | game | `audio`: `ycmd_volume` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514c10` | `sub_514C10` | 81 | game | `audio`: `ycmd_voice_stop` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514c70` | `sub_514C70` | 118 | game | `audio`: `ycmd_bank_volume` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514cf0` | `music_fade_514CF0` | 102 | game | `audio`: `ymusic_fade` | src/ysf/audio.c, src/ysf/audio.h |
| `0x514d60` | `ga_music_play_514D60` | 684 | game | `audio`: `ymusic_play` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515010` | `sub_515010` | 681 | game | `audio`: `yvoice_play` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5152c0` | `sub_5152C0` | 87 | game | `audio`: `ymusic_volume` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515320` | `sub_515320` | 85 | game | `audio`: `yvoice_stop` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515380` | `gs_queue_play_515380` | 121 | game | `audio`: `gs_queue_play` | src/gsound.c |
| `0x515400` | `gs_queue_play_at_515400` | 139 | game | `audio`: `gs_queue_play_at` | src/gsound.c |
| `0x515490` | `sub_515490` | 88 | game | `audio`: `ybank_fade` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5154f0` | `ga_fade_all_5154F0` | 117 | game | `audio`: `ybanks_fade` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515570` | `sub_515570` | 95 | game | `audio`: `ybank_volume` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5155d0` | `sub_5155D0` | 82 | game | `audio`: `ychan_fade` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515630` | `sub_515630` | 76 | game | `audio`: `ychan_set` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515680` | `sub_515680` | 73 | game | `audio`: `ychan_apply` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5156d0` | `sub_5156D0` | 40 | game | `audio`: `yvol_music` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515700` | `sub_515700` | 59 | game | `audio`: `yvol_banks` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515770` | `EAXInterface__vf4` | 27 | game | `audio`: `gqd_eax_release` | src/gquitdev.c |
| `0x515790` | `gqd_eax_release_515790` | 53 | game | `audio`: `yeaxi_del` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5157d0` | `sub_5157D0` | 113 | game | `audio`: `yeaxl_free` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515850` | `EAXListener__vf0` | 31 | game | `audio`: `yeaxl_del` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515870` | `sub_515870` | 105 | game | `audio`: `yeaxsrc_init` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5158e0` | `EAXSource__vf0` | 31 | game | `audio`: `yeaxsrc_del` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515900` | `sub_515900` | 92 | game | `audio`: `yeaxsrc_free` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515980` | `ds_enum_dev_515980` | 50 | game | `audio`: `yds_enum` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5159c0` | `sub_5159C0` | 594 | game | `audio`: `yds_init` | src/ysf/audio.c, src/ysf/audio.h |
| `0x515c20` | `sub_515C20` | 110 | game | `audio`: `snd_listener` | src/gsound.c |
| `0x515c90` | `sub_515C90` | 133 | game | `audio`: `gs_voice_init` | src/gsound.c |
| `0x515d20` | `ga_bank_ctor_515D20` | 13 | game | `audio`: `ga_bank_ctor` | src/gaudio.c |
| `0x515d30` | `sub_515D30` | 989 | game | `audio`: `gs_bank_create` | src/gsound.c |
| `0x516110` | `sub_516110` | 76 | game | `audio`: `yvoice_ctor` | src/ysf/audio.c, src/ysf/audio.h |
| `0x516160` | `sub_516160` | 70 | game | `audio`: `yvoice_dtor` | src/ysf/audio.c, src/ysf/audio.h |
| `0x5161b0` | `sub_5161B0` | 154 | game | `audio`: `ybank_free` | src/ysf/audio.c, src/ysf/audio.h |
| `0x516250` | `ga_voice_pick_516250` | 194 | game | `audio`: `ga_voice_pick` | src/gaudio.c |
| `0x516320` | `gs_bank_restore_516320` | 330 | game | `audio`: `gs_bank_restore` | src/gsound.c |
| `0x516470` | `bank_busy_516470` | 163 | game | `audio`: `ybank_busy` | src/ysf/audio.c, src/ysf/audio.h |
| `0x516520` | `ga_bank_play_516520` | 285 | game | `audio`: `ga_bank_play` | src/gaudio.c |
| `0x516640` | `ga_bank_volume_516640` | 93 | game | `audio`: `ga_bank_volume` | src/gaudio.c |
| `0x5166a0` | `ga_bank_tick_5166A0` | 352 | game | `audio`: `ga_bank_tick` | src/gaudio.c |
| `0x516800` | `nnk_hash_516800` | 68 | game | `nnk`: `nnk_hash` | src/nnk.c |
| `0x516850` | `sub_516850` | 130 | game | `nnk`: `nnk_vfs_init` | src/nnk.c, src/nnk.h |
| `0x5168e0` | `nnk_load_index_5168E0` | 459 | game | `nnk`: `nnk_load_index` | src/nnk.c |
| `0x516ab0` | `sub_516AB0` | 13 | game | `nnk`: `nnk_cmp_hash` | src/nnk.c |
| `0x516ac0` | `sub_516AC0` | 582 | game | `nnk`: `nnk_mount_overlay` | src/nnk.c |
| `0x516d10` | `sub_516D10` | 170 | game | `nnk`: `nnk_grow` | src/nnk.c |
| `0x516dc0` | `nnk_mount_base_516DC0` | 506 | game | `nnk`: `nnk_mount_base` | src/nnk.c |
| `0x516fc0` | `nnk_slot_open_516FC0` | 118 | game | `nnk`: `nnk_slot_open` | src/nnk.c |
| `0x517040` | `nnk_release_517040` | 152 | game | `nnk`: `nnk_release` | src/nnk.c |
| `0x5170e0` | `nnk_collapse_5170E0` | 125 | game | `nnk`: `nnk_collapse` | src/nnk.c |
| `0x517160` | `nnk_find_517160` | 299 | game | `nnk`: `nnk_find` | src/nnk.c |
| `0x517290` | `sub_517290` | 7 | game | `nnk`: `nnk_file_clear` | src/nnk.c, src/nnk.h |
| `0x5172a0` | `nnk_read_5172A0` | 417 | game | `nnk`: `nnk_read` | src/nnk.c |
| `0x517450` | `sub_517450` | 211 | game | `drawlist`: `pacer_init` | src/pacer.c |
| `0x517530` | `pacer_measure_517530` | 597 | game | `drawlist`: `pacer_measure` | src/pacer.c, src/ysf/drawlist.c |
| `0x517790` | `pacer_substep_517790` | 96 | game | `drawlist`: `pacer_substep` | src/pacer.c |
| `0x5177f0` | `pacer_elapsed_ms_5177F0` | 121 | game | `drawlist`: `pacer_elapsed_ms` | src/pacer.c |
| `0x517870` | `D3D_SetVertexShaderIfChanged_517870` | 75 | game | `drawlist`: `rs_bind_shader` | src/rstate.c |
| `0x5178c0` | `rs_set_stream_5178C0` | 41 | game | `drawlist`: `rs_set_stream` | src/rstate.c |
| `0x5178f0` | `sub_5178F0` | 113 | game | `drawlist`: `isort_depth` | src/drawlist.c, src/drawlist.h |
| `0x517970` | `sub_517970` | 113 | game | `drawlist`: `isort_batch` | src/drawlist.c, src/drawlist.h |
| `0x5179f0` | `sub_5179F0` | 195 | game | `drawlist`: `draw_sort_depth` | src/drawlist.c |
| `0x517ac0` | `sub_517AC0` | 195 | game | `drawlist`: `draw_sort_batch` | src/drawlist.c |
| `0x517b90` | `draw_alloc_517B90` | 59 | game | `drawlist`: `draw_alloc` | src/drawlist.c |
| `0x517bd0` | `sub_517BD0` | 102 | game | `drawlist`: `draw_alloc_n` | src/drawlist.c |
| `0x517c40` | `rs_render_setup_517C40` | 218 | game | `drawlist`: `rs_render_setup` | src/rscene.c |
| `0x517d20` | `rs_rt_restore_517D20` | 142 | game | `drawlist`: `rs_rt_restore` | src/gxx.c |
| `0x517db0` | `rs_flush_517DB0` | 3863 | game | `drawlist`: `rs_flush` | src/rflush.c |
| `0x518ce0` | `sub_518CE0` | 163 | game | `cache`: `rc_init` | src/gboot.c |
| `0x518d90` | `sub_518D90` | 87 | game | `cache`: `rc_quit` | src/ysf/cache.c, src/ysf/cache.h |
| `0x518df0` | `sub_518DF0` | 252 | game | `cache`: `rc_empty` | src/ysf/cache.c, src/ysf/cache.h |
| `0x518ef0` | `sub_518EF0` | 388 | game | `cache`: `rc_purge_resident` | src/ysf/cache.c, src/ysf/cache.h |
| `0x519080` | `sub_519080` | 253 | game | `cache`: `rc_restore_all` | src/ysf/cache.c, src/ysf/cache.h |
| `0x519180` | `sub_519180` | 220 | game | `cache`: `rc_lose_all` | src/ysf/cache.c, src/ysf/cache.h |
| `0x519260` | `rc_new_id_519260` | 260 | game | `cache`: `rc_new_id` | src/gcache.c |
| `0x519370` | `rc_load_519370` | 452 | game | `cache`: `rc_load` | src/gcache.c |
| `0x519540` | `rc_release_519540` | 196 | game | `cache`: `rc_release` | src/gcache.c |
| `0x519610` | `rc_find_519610` | 184 | game | `cache`: `rc_find` | src/gcache.c |
| `0x5196d0` | `sub_5196D0` | 70 | game | `cache`: `rc_rec_free` | src/ysf/cache.c, src/ysf/cache.h |
| `0x519720` | `sub_519720` | 99 | game | `cache`: `rc_list_init` | src/gboot.c |
| `0x519790` | `sub_519790` | 109 | game | `cache`: `rc_list_dtor` | src/ysf/cache.c, src/ysf/cache.h |
| `0x519800` | `sub_519800` | 300 | game | `cache`: `rc_list_reserve` | src/gboot.c |
| `0x519930` | `sub_519930` | 31 | game | `cache`: `rc_begin` | src/ysf/cache.c, src/ysf/cache.h |
| `0x519950` | `sub_519950` | 31 | game | `cache`: `rc_end` | src/ysf/cache.c, src/ysf/cache.h |
| `0x519970` | `rc_push_back_519970` | 151 | game | `cache`: `rc_push_back` | src/gcache.c |
| `0x519a10` | `rc_erase_519A10` | 92 | game | `cache`: `rc_erase` | src/gcache.c |
| `0x519a70` | `VectorIterator8__CheckBounds_519A70` | 43 | game | `cache`: `rc_iter_deref` | src/gcache.c |
| `0x519aa0` | `rc_insert_519AA0` | 202 | game | `cache`: `rc_insert` | src/gcache.c |
| `0x519b70` | `rc_ufill_519B70` | 35 | game | `cache`: `rc_ufill` | src/gcache.c |
| `0x519bb0` | `rc_alloc_519BB0` | 68 | game | `cache`: `rc_alloc` | src/gcache.c |
| `0x519c00` | `rc_insert_n_519C00` | 720 | game | `cache`: `rc_insert_n` | src/gcache.c |
| `0x519ed0` | `Struct88___Umove_519ED0` | 36 | game | `cache`: `rc_umove` | src/gcache.c |
| `0x519f00` | `rc_fill_519F00` | 40 | game | `cache`: `rc_fill` | src/gcache.c |
| `0x519f30` | `rc_copy_519F30` | 78 | game | `cache`: `rc_copy` | src/gcache.c |
| `0x519f80` | `sub_519F80` | 131 | game | `cache`: `rc_ufill_n` | src/gcache.c |
| `0x51a010` | `sub_51A010` | 91 | game | `cache`: `rc_copy_backward` | src/gcache.c |
| `0x51a070` | `sub_51A070` | 136 | game | `cache`: `rc_ucopy` | src/gcache.c |
| `0x51a160` | `trilist_ctor_51A160` | 23 | game | `cache`: `rc_tl_ctor` | src/ysf/cache.c, src/ysf/cache.h |
| `0x51a180` | `gqd_tl_free_51A180` | 33 | game | `cache`: `rc_tl_free` | src/ysf/cache.c, src/ysf/cache.h |
| `0x51a1b0` | `sub_51A1B0` | 125 | game | `cache`: `vbuf0_exit` | src/d3dbuf.c |
| `0x51a230` | `sub_51A230` | 125 | game | `cache`: `vbuf1_exit` | src/d3dbuf.c |
| `0x51a2b0` | `sub_51A2B0` | 125 | game | `cache`: `vbuf2_exit` | src/d3dbuf.c |
| `0x51a330` | `sub_51A330` | 125 | game | `cache`: `vbuf3_exit` | src/d3dbuf.c |
| `0x51a3b0` | `sub_51A3B0` | 125 | game | `cache`: `vbuf4_exit` | src/d3dbuf.c |
| `0x51a430` | `sub_51A430` | 125 | game | `cache`: `vbuf5_exit` | src/d3dbuf.c |
| `0x51a4b0` | `sub_51A4B0` | 125 | game | `cache`: `vbuf6_exit` | src/d3dbuf.c |
| `0x51a530` | `sub_51A530` | 125 | game | `cache`: `vbuf7_exit` | src/d3dbuf.c |
| `0x51a5b0` | `sub_51A5B0` | 125 | game | `cache`: `ibuf0_exit` | src/d3dbuf.c |
| `0x51a630` | `sub_51A630` | 108 | game | `cache`: `d3dibuf_release` | src/d3dbuf.c |
| `0x51a6a0` | `rs_lights_upload_51A6A0` | 526 | game | `xform`: `rs_lights_upload` | src/rscene.c |
| `0x51a8b0` | `rs_upload_world_51A8B0` | 189 | game | `xform`: `rs_upload_world` | src/rxform.c |
| `0x51a970` | `rs_upload_lights_51A970` | 147 | game | `xform`: `rs_upload_lights` | src/rxform.c |
| `0x51aa10` | `rs_upload_light_world_51AA10` | 53 | game | `xform`: `rs_upload_light_world` | src/rxform.c |
| `0x51aa50` | `rs_upload_glow_51AA50` | 148 | game | `xform`: `rs_upload_glow` | src/rxform.c |
| `0x51aaf0` | `sub_51AAF0` | 3835 | game | `xform`: `xf_renderer_init` | src/ysf/xform.c, src/ysf/xform.h |
| `0x51b9f0` | `gqd_streams_free_51B9F0` | 88 | game | `xform`: `xf_lists_free` | src/ysf/xform.c, src/ysf/xform.h |
| `0x51ba50` | `rs_buffers_create_51BA50` | 1908 | game | `xform`: `rs_buffers_create` | src/gdevice.c |
| `0x51c1d0` | `sub_51C1D0` | 728 | game | `xform`: `rs_buffers_release` | src/gdevice.c |
| `0x51c4b0` | `rs_scene_reset_51C4B0` | 152 | game | `xform`: `rs_scene_reset` | src/rscene.c |
| `0x51c550` | `rs_lights_reset_51C550` | 336 | game | `xform`: `rs_lights_reset` | src/rscene.c |
| `0x51c6a0` | `rs_screen_scales_51C6A0` | 225 | game | `xform`: `rs_screen_scales` | src/gdevice.c |
| `0x51c790` | `rt_snap_51C790` | 120 | game | `rtext`: `rt_snap` | src/rtext.c |
| `0x51c810` | `rs_screen_scale_51C810` | 192 | game | `rtext`: `rs_screen_scale` | src/rsprite.c |
| `0x51c8d0` | `rs_bind_vb_tris_vs17_51C8D0` | 120 | game | `rtext`: `rs_bind_vb_tris_vs17` | src/rstate.c |
| `0x51c950` | `rs_bind_vb_quads_vs3_51C950` | 120 | game | `rtext`: `rs_bind_vb_quads_vs3` | src/rstate.c |
| `0x51c9d0` | `sub_51C9D0` | 119 | game | `rtext`: `rs_bind_vb_tl_ds` | src/rstate.c |
| `0x51ca50` | `sub_51CA50` | 119 | game | `rtext`: `rs_bind_vb_tl_d_t1` | src/rstate.c |
| `0x51cad0` | `sub_51CAD0` | 119 | game | `rtext`: `rs_bind_vb_tl_ds_t1` | src/rstate.c |
| `0x51cb50` | `sub_51CB50` | 119 | game | `rtext`: `rs_bind_vb_tl_ds_t2` | src/rstate.c |
| `0x51cbd0` | `rs_material_shader_51CBD0` | 196 | game | `rtext`: `rs_material_shader` | src/rxform.c |
| `0x51cca0` | `sub_51CCA0` | 129 | game | `rtext`: `vbuf0_ctor` | src/ysf/rtext.c, src/ysf/rtext.h |
| `0x51cd30` | `sub_51CD30` | 129 | game | `rtext`: `vbuf1_ctor` | src/ysf/rtext.c |
| `0x51cdc0` | `sub_51CDC0` | 129 | game | `rtext`: `vbuf2_ctor` | src/ysf/rtext.c |
| `0x51ce50` | `sub_51CE50` | 129 | game | `rtext`: `vbuf3_ctor` | src/ysf/rtext.c |
| `0x51cee0` | `sub_51CEE0` | 129 | game | `rtext`: `vbuf4_ctor` | src/ysf/rtext.c |
| `0x51cf70` | `sub_51CF70` | 129 | game | `rtext`: `vbuf5_ctor` | src/ysf/rtext.c |
| `0x51d000` | `sub_51D000` | 129 | game | `rtext`: `vbuf6_ctor` | src/ysf/rtext.c |
| `0x51d090` | `rc_list_init_51D090` | 129 | game | `rtext`: `vbuf7_ctor` | src/ysf/rtext.c, src/ysf/rtext.h |
| `0x51d120` | `sub_51D120` | 122 | game | `rtext`: `ibuf0_ctor` | src/ysf/rtext.c, src/ysf/rtext.h |
| `0x51d1a0` | `sub_51D1A0` | 67 | game | `geom`: `d3dibuf_lock` | src/d3dbuf.c |
| `0x51d1f0` | `sub_51D1F0` | 95 | game | `rtext`: `rtx_image8_ctor` | src/ysf/rtext.c, src/ysf/rtext.h |
| `0x51d250` | `Image8__vf8` | 6 | game | `rtext`: `rtx_ret1` | src/ysf/rtext.c, src/ysf/rtext.h |
| `0x51d260` | `Image16__vf4` | 31 | game | `rtext`: `rtx_image_delete` | src/ysf/rtext.c, src/ysf/rtext.h |
| `0x51d280` | `sub_51D280` | 105 | game | `rtext`: `rtx_image_fini` | src/ysf/rtext.c, src/ysf/rtext.h |
| `0x51d2f0` | `rt_mat2_51D2F0` | 137 | game | `rtext`: `rt_mat2` | src/rtext.c |
| `0x51d380` | `rt_fixed_51D380` | 21 | game | `rtext`: `rt_fixed` | src/rtext.c |
| `0x51d3a0` | `rt_set_font_51D3A0` | 43 | game | `rtext`: `rt_set_font` | src/rtext.c |
| `0x51d3d0` | `rt_measure_spaces_51D3D0` | 94 | game | `rtext`: `rt_measure_spaces` | src/rtext.c |
| `0x51d430` | `rt_init_51D430` | 67 | game | `rtext`: `rt_init` | src/gwnddialognew.c |
| `0x51d480` | `rt_setup_51D480` | 214 | game | `rtext`: `rt_setup` | src/gres.c |
| `0x51d560` | `rt_tex_clear_51D560` | 67 | game | `rtext`: `rt_tex_clear` | src/gres.c |
| `0x51d5b0` | `rt_blit_51D5B0` | 352 | game | `rtext`: `rt_blit` | src/rtext.c |
| `0x51d710` | `rt_tag_51D710` | 164 | game | `rtext`: `rt_tag` | src/rtext.c |
| `0x51d7c0` | `rt_measure_51D7C0` | 1525 | game | `rtext`: `rt_measure` | src/rtext.c |
| `0x51ddf0` | `rt_layout_51DDF0` | 2575 | game | `rtext`: `rt_layout` | src/rtext.c |
| `0x51e840` | `rt_draw_51E840` | 1630 | game | `rtext`: `rt_draw` | src/rtext.c |
| `0x51eea0` | `rc_tex_loader_51EEA0` | 1740 | game | `cache`: `rc_tex_loader` | src/gcache.c |
| `0x51f570` | `rc_tex_load_51F570` | 157 | game | `cache`: `rc_tex_load` | src/gcache.c |
| `0x51f650` | `inv_sqrt_51F650` | 78 | game | `gmath`: `inv_sqrt` | src/gmath.c |
| `0x51f700` | `rs_invalidate_51F700` | 223 | game | `rstate`: `rs_invalidate` | src/rstate.c |
| `0x51f7e0` | `sub_51F7E0` | 1626 | game | `rstate`: `rs_defaults` | src/rstate.c |
| `0x51fe40` | `rs_select_51FE40` | 5040 | game | `rstate`: `rs_select` | src/rstate.c |
| `0x521210` | `sub_521210` | 223 | game | `rstate`: `rs_tss_save` | src/rstate.c, src/rstate.h |
| `0x521300` | `sub_521300` | 918 | game | `rstate`: `rs_tss_restore` | src/rstate.c, src/rstate.h |
| `0x5216b0` | `d3dvbuf_create_5216B0` | 116 | game | `geom`: `d3dvbuf_create` | src/d3dbuf.c |
| `0x521730` | `sub_521730` | 91 | game | `geom`: `d3dvbuf_lock_ring` | src/d3dbuf.c |
| `0x521790` | `d3dibuf_unlock_521790` | 25 | game | `geom`: `d3dibuf_unlock` | src/d3dbuf.c |
| `0x5217b0` | `sub_5217B0` | 93 | game | `geom`: `d3dibuf_lock_ring` | src/d3dbuf.c |
| `0x521810` | `ImageHandler__ImageHandler_521810` | 41 | game | `anim`: `rs_rec_mesh` | src/rmesh.c |
| `0x521840` | `anim_points_out_521840` | 55 | game | `anim`: `anim_points_out` | src/ranimstep.c |
| `0x521880` | `anim_copy_521880` | 90 | game | `anim`: `anim_copy` | src/ranimstep.c |
| `0x5218e0` | `anim_snap_blend_5218E0` | 181 | game | `anim`: `anim_snap_blend` | src/ranimstep.c |
| `0x5219a0` | `anim_track_sample_5219A0` | 2351 | game | `anim`: `anim_track_sample` | src/ranim.c |
| `0x5222d0` | `anim_pose_5222D0` | 173 | game | `anim`: `anim_pose` | src/ranim.c |
| `0x522380` | `anim_points_522380` | 293 | game | `anim`: `anim_points` | src/ranimstep.c |
| `0x5224b0` | `anim_node_world_5224B0` | 65 | game | `anim`: `anim_node_world` | src/ranim.c |
| `0x522500` | `sub_522500` | 79 | game | `anim`: `rs_walk_models_culled` | src/rmesh.c |
| `0x522550` | `rs_draw_model_culled_522550` | 637 | game | `anim`: `rs_draw_model_culled` | src/rmesh.c |
| `0x5227d0` | `rs_draw_mesh_rec_5227D0` | 105 | game | `anim`: `rs_draw_mesh_rec` | src/rflush.c |
| `0x522840` | `rs_draw_model_522840` | 796 | game | `anim`: `rs_draw_model` | src/rmesh.c |
| `0x522b60` | `Obj4E4E__TraverseAndDispatch4B10_522B60` | 73 | game | `anim`: `rs_walk_models` | src/rmesh.c |
| `0x522bb0` | `rs_mesh_end_522BB0` | 96 | game | `anim`: `rs_mesh_end` | src/rmesh.c |
| `0x522c10` | `rs_mesh_material_522C10` | 2495 | game | `anim`: `rs_mesh_material` | src/rmesh.c |
| `0x5235f0` | `sub_5235F0` | 328 | game | `anim`: `rs_quad` | src/rsprite.c |
| `0x523740` | `ease_523740` | 113 | game | `gmath`: `ease` | src/gmath.c |
| `0x5237c0` | `nnk_decrypt_5237C0` | 23 | game | `nnk`: `nnk_decrypt` | src/nnk.c |
| `0x5237e0` | `sub_5237E0` | 178 | game | `model`: `random_bits` | src/gsave.c |
| `0x5238a0` | `sub_5238A0` | 138 | game | `model`: `crc32_table` | src/gsave.c |
| `0x523930` | `sub_523930` | 63 | game | `model`: `crc32_of` | src/gsave.c |
| `0x523970` | `ang_delta_523970` | 110 | game | `gmath`: `ang_delta` | src/gmath.c |
| `0x5239e0` | `sub_5239E0` | 260 | game | `model`: `ang_turn` | src/gmath.c |
| `0x523af0` | `ang_toward_523AF0` | 296 | game | `model`: `ang_toward` | src/gactidle.c |
| `0x523c20` | `ang_wrap_523C20` | 83 | game | `gmath`: `ang_wrap` | src/gmath.c |
| `0x523c80` | `mdl_entry_load_523C80` | 304 | game | `model`: `mdl_entry_load` | src/gmodel.c |
| `0x523dc0` | `sub_523DC0` | 23 | game | `model`: `mdl_model_ctor` | src/ysf/model.c, src/ysf/model.h |
| `0x523de0` | `sub_523DE0` | 10 | game | `model`: `mdl_model_dtor_ecx` | src/ysf/model.c, src/ysf/model.h |
| `0x523df0` | `mdl_node_init_523DF0` | 295 | game | `model`: `mdl_node_init` | src/gmodel.c |
| `0x523f20` | `mdl_track_dtor_523F20` | 104 | game | `model`: `mdl_track_dtor` | src/gmodel.c |
| `0x523f90` | `mdl_ctx_free_523F90` | 409 | game | `model`: `mdl_ctx_free` | src/gmodel.c |
| `0x524130` | `mdl_model_dtor_524130` | 342 | game | `model`: `mdl_model_dtor` | src/gmodel.c |
| `0x524290` | `mdl_mat_textures_524290` | 288 | game | `model`: `mdl_mat_textures` | src/gmodel.c |
| `0x5243b0` | `mdl_load_file_5243B0` | 718 | game | `model`: `mdl_load_file` | src/gmodel.c |
| `0x524680` | `mdl_parse_524680` | 1008 | game | `model`: `mdl_parse` | src/gmodel.c |
| `0x524a70` | `mdl_read_node_524A70` | 436 | game | `model`: `mdl_read_node` | src/gmodel.c |
| `0x524c30` | `mdl_read_track_524C30` | 538 | game | `model`: `mdl_read_track` | src/gmodel.c |
| `0x524e50` | `mdl_read_point_524E50` | 93 | game | `model`: `mdl_read_point` | src/gmodel.c |
| `0x524eb0` | `mdl_read_model_524EB0` | 2636 | game | `model`: `mdl_read_model` | src/gmodel.c |
| `0x525900` | `mdl_model_by_name_525900` | 108 | game | `model`: `mdl_model_by_name` | src/gmodel.c |
| `0x525970` | `model_node_525970` | 115 | game | `model`: `model_node` | src/gscr_xx.c |
| `0x5259f0` | `model_node_world_5259F0` | 15 | game | `model`: `model_node_world` | src/gboss1.c |
| `0x525a00` | `mdl_mats_flag_525A00` | 47 | game | `model`: `mdl_mats_flag` | src/gmodel.c |
| `0x525a30` | `ray_tri_525A30` | 617 | game | `model`: `ray_tri` | src/gcast.c |
| `0x525ca0` | `anim_ctl_new_525CA0` | 36 | game | `model`: `anim_ctl_new` | src/gscr_scene.c |
| `0x525cd0` | `anim_ctl_reset_525CD0` | 99 | game | `model`: `anim_ctl_reset` | src/gres.c |
| `0x525d40` | `anim_ctl_init_525D40` | 312 | game | `model`: `anim_ctl_init` | src/gres.c |
| `0x525e80` | `anim_seek_525E80` | 60 | game | `model`: `anim_seek` | src/gscr_obj.c |
| `0x525ec0` | `anim_set_525EC0` | 224 | game | `model`: `anim_set` | src/ranimstep.c |
| `0x525fa0` | `anim_step_525FA0` | 423 | game | `model`: `anim_step` | src/ranimstep.c |
| `0x526150` | `anim_ctl_pose_526150` | 197 | game | `model`: `anim_ctl_pose` | src/ranimstep.c |
| `0x526220` | `coct_free_526220` | 76 | game | `model`: `coct_free` | src/gres.c |
| `0x526270` | `cpart_free_526270` | 87 | game | `model`: `cpart_free` | src/gres.c |
| `0x5262d0` | `col_parse_5262D0` | 403 | game | `model`: `col_parse` | src/gres.c |
| `0x526470` | `col_load_526470` | 502 | game | `model`: `col_load` | src/gres.c |
| `0x526670` | `coct_load_526670` | 262 | game | `model`: `coct_load` | src/gres.c |
| `0x526780` | `cbox_ends_in_526780` | 180 | game | `model`: `cbox_ends_in` | src/gcast.c |
| `0x526840` | `cbox_ends_in_r_526840` | 284 | game | `model`: `cbox_ends_in_r` | src/gcast.c |
| `0x526960` | `sub_526960` | 123 | game | `model`: `cnode_sweep` | src/gcast.c |
| `0x5269e0` | `cnode_sweep_5269E0` | 135 | game | `model`: `cnode_ray` | src/gcast.c |
| `0x526a70` | `cbox_grown_526A70` | 305 | game | `model`: `cbox_grown` | src/gshadow.c |
| `0x526bb0` | `cnode_decal_526BB0` | 125 | game | `model`: `cnode_decal` | src/gshadow.c |
| `0x526c30` | `cbox_seg_526C30` | 880 | game | `model`: `cbox_seg` | src/gcast.c |
| `0x526fa0` | `pad_fx_create_526FA0` | 87 | game | `input`: `pad_fx_create` | src/gboot.c |
| `0x527000` | `sub_527000` | 130 | game | `input`: `pad_fx_desc` | src/gboot.c |
| `0x527090` | `cpu_has_cpuid_527090` | 45 | game | `gcpu`: `cpu_has_cpuid` | src/gcpu.c |
| `0x5270c0` | `cpu_cpuid_5270C0` | 26 | game | `gcpu`: `cpu_cpuid` | src/gcpu.c |
| `0x5270e0` | `cpu_detect_5270E0` | 692 | game | `gcpu`: `cpu_detect` | src/gcpu.c |
| `0x5273a0` | `cpu_caches_5273A0` | 1342 | game | `gcpu`: `cpu_caches` | src/gcpu.c |
| `0x527a20` | `cpu_brand_527A20` | 535 | game | `gcpu`: `cpu_brand` | src/gcpu.c |
| `0x527c90` | `cmp_hash_527C90` | 15 | game | `rtext`: `cmp_hash` | src/rtext.c, src/rtext.h |
| `0x527ca0` | `rt_glyph_hash_527CA0` | 78 | game | `rtext`: `rt_glyph_hash` | src/rtext.c |
| `0x527cf0` | `glyph_init_527CF0` | 161 | game | `rtext`: `glyph_init` | src/gboot.c |
| `0x527da0` | `rt_glyph_find_527DA0` | 172 | game | `rtext`: `rt_glyph_find` | src/rtext.c |
| `0x527e50` | `rt_glyph_slot_527E50` | 93 | game | `rtext`: `rt_glyph_slot` | src/rtext.c |
| `0x527eb0` | `rt_glyph_compact_527EB0` | 113 | game | `rtext`: `rt_glyph_compact` | src/rtext.c |
| `0x527f30` | `rt_glyph_527F30` | 310 | game | `rtext`: `rt_glyph` | src/rtext.c |
| `0x528070` | `sub_528070` | 383 | game | `d3dcore`: `dc_folder_shell` | src/ysf/d3dcore.c, src/ysf/d3dcore.h |
| `0x5281f0` | `roaming_app_data_5281F0` | 171 | game | `d3dcore`: `roaming_app_data` | src/gpath.c |
| `0x5282a0` | `sub_5282A0` | 232 | game | `d3dcore`: `dc_folder_win9x` | src/ysf/d3dcore.c, src/ysf/d3dcore.h |
| `0x528390` | `sub_528390` | 70 | game | `d3dcore`: `reg_dword` | src/rdevice.c, src/rdevice.h |
| `0x5283e0` | `sub_5283E0` | 177 | game | `d3dcore`: `rd_enum_build` | src/d3denum.c |
| `0x5284a0` | `rd_mode_cmp_5284A0` | 59 | game | `d3dcore`: `rd_mode_cmp` | src/d3denum.c |
| `0x5284e0` | `sub_5284E0` | 2500 | game | `d3dcore`: `rd_enum_devices` | src/d3denum.c |
| `0x528eb0` | `sub_528EB0` | 68 | game | `d3dcore`: `depth_ok` | src/d3denum.c, src/d3denum.h |
| `0x528f00` | `sub_528F00` | 389 | game | `d3dcore`: `rd_enum_depth` | src/d3denum.c |
| `0x529090` | `sub_529090` | 188 | game | `d3dcore`: `dc_sort` | src/ysf/u32sort.c, src/ysf/u32sort.h |
| `0x529150` | `sub_529150` | 368 | game | `d3dcore`: `dc_partition` | src/ysf/u32sort.c, src/ysf/u32sort.h |
| `0x5292c0` | `sub_5292C0` | 59 | game | `d3dcore`: `dc_make_heap` | src/ysf/u32sort.c, src/ysf/u32sort.h |
| `0x529300` | `sub_529300` | 336 | game | `d3dcore`: `dc_median` | src/ysf/u32sort.c, src/ysf/u32sort.h |
| `0x529450` | `sub_529450` | 59 | game | `d3dcore`: `dc_sort_heap` | src/ysf/u32sort.c, src/ysf/u32sort.h |
| `0x529490` | `sub_529490` | 110 | game | `d3dcore`: `dc_insertion` | src/ysf/u32sort.c, src/ysf/u32sort.h |
| `0x529500` | `sub_529500` | 109 | game | `d3dcore`: `dc_adjust_heap` | src/ysf/u32sort.c, src/ysf/u32sort.h |
| `0x529570` | `rs_load_shaders_529570` | 802 | game | `d3dcore`: `rs_load_shaders` | src/rshader.c |
| `0x5298a0` | `rs_release_shaders_5298A0` | 167 | game | `d3dcore`: `rs_release_shaders` | src/rshader.c |
| `0x529950` | `sub_529950` | 62 | game | `d3dcore`: `dc_thread_start` | src/ysf/d3dcore.c, src/ysf/d3dcore.h |
| `0x529990` | `gqd_thread_stop_529990` | 116 | game | `ogg`: `gqd_thread_stop` | src/gquitdev.c |
| `0x529a30` | `sub_529A30` | 150 | game | `ogg`: `ystream_init` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529ad0` | `sub_529AD0` | 123 | game | `ogg`: `ystream_free` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529b50` | `SoundStream__vf0` | 30 | game | `ogg`: `ystream_del` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529b70` | `SoundStream_OggVorbis__vf20` | 6 | game | `ogg`: `yogg_ext` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529b80` | `gam_vorbis_load_529B80` | 468 | game | `ogg`: `vorbis_load` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529d60` | `j__fread` | 5 | game | `crtx`: `yogg_cb_read` | src/ysf/crtx.c |
| `0x529d70` | `Forward_529D70` | 24 | game | `ogg`: `yogg_cb_seek` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529d90` | `j__fclose` | 5 | game | `crtx`: `yogg_cb_close` | src/ysf/crtx.c |
| `0x529da0` | `j__ftell` | 5 | game | `crtx`: `yogg_cb_tell` | src/ysf/crtx.c |
| `0x529db0` | `sub_529DB0` | 100 | game | `ogg`: `yogg_init` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529e20` | `SoundStream_OggVorbis__vf0` | 31 | game | `ogg`: `yogg_del` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529e40` | `sub_529E40` | 92 | game | `ogg`: `yogg_free` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529ea0` | `ga_ogg_tag_529EA0` | 156 | game | `ogg`: `yogg_tag` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x529f40` | `SoundStream_OggVorbis__vf4` | 877 | game | `ogg`: `yogg_open` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a2b0` | `SoundStream_OggVorbis__vf1C` | 17 | game | `ogg`: `yogg_volume` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a2d0` | `ga_ogg_close_52A2D0` | 131 | game | `ogg`: `yogg_close` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a360` | `ga_ogg_decode_52A360` | 112 | game | `ogg`: `yogg_decode` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a3d0` | `ga_ogg_play_52A3D0` | 39 | game | `ogg`: `yogg_play` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a400` | `ga_ogg_stop_52A400` | 24 | game | `ogg`: `yogg_stop` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a420` | `ga_ogg_resume_52A420` | 37 | game | `ogg`: `yogg_resume` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a450` | `ga_ogg_refill_52A450` | 700 | game | `ogg`: `yogg_refill` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52a710` | `eax_probe_52A710` | 490 | game | `ogg`: `eax_probe` | src/geax.c |
| `0x52a900` | `eaxl_support_52A900` | 93 | game | `ogg`: `eaxl_support` | src/geax.c |
| `0x52a960` | `eaxl_census_52A960` | 60 | game | `ogg`: `eaxl_census` | src/geax.c |
| `0x52a9a0` | `sub_52A9A0` | 156 | game | `ogg`: `eaxl_new` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52aa40` | `EAXListener__vf4` | 93 | game | `ogg`: `gqd_eaxl_clean` | src/gquitdev.c |
| `0x52aaa0` | `eaxl_env_52AAA0` | 159 | game | `ogg`: `eaxl_env` | src/geax.c |
| `0x52ab40` | `gs_eax_query_52AB40` | 89 | game | `ogg`: `eax_query` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52aba0` | `gs_riff_find_52ABA0` | 212 | game | `ogg`: `gs_riff_find` | src/gsound.c |
| `0x52ac80` | `sub_52AC80` | 249 | game | `ogg`: `wave_load` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52ad80` | `gs_wave_upload_52AD80` | 203 | game | `ogg`: `wave_upload` | src/ysf/ogg.c, src/ysf/ogg.h |
| `0x52ae50` | `rs_resolve_52AE50` | 161 | game | `drawlist`: `rs_resolve` | src/rflush.c |
| `0x52af00` | `rs_resolve_flush_52AF00` | 1157 | game | `drawlist`: `rs_resolve_flush` | src/rflush.c |
| `0x52b3a0` | `sub_52B3A0` | 112 | game | `ogg`: `trilist_alloc` | src/gboot.c |
| `0x52b410` | `mdl_dds_free_52B410` | 95 | game | `model2`: `mdl_dds_free` | src/gmodel.c |
| `0x52b470` | `mdl_dds_load_52B470` | 204 | game | `model2`: `mdl_dds_load` | src/gmodel.c |
| `0x52b540` | `mdl_dds_parse_52B540` | 737 | game | `model2`: `mdl_dds_parse` | src/gmodel.c |
| `0x52b830` | `mdl_dds_texture_52B830` | 1915 | game | `model2`: `mdl_dds_texture` | src/gmodel.c |
| `0x52bfb0` | `gam_wu_load_52BFB0` | 959 | game | `model2`: `gam_wu_load` | src/gaudmgr.c |
| `0x52c370` | `gam_wu_unload_52C370` | 237 | game | `model2`: `gam_wu_unload` | src/gaudmgr.c |
| `0x52c510` | `sub_52C510` | 63 | game | `zinflate`: `zi_inflateReset` | src/zinflate.c |
| `0x52c550` | `sub_52C550` | 72 | game | `zinflate`: `zi_inflateEnd` | src/zinflate.c |
| `0x52c5a0` | `sub_52C5A0` | 250 | game | `zinflate`: `zi_inflateInit2_` | src/zinflate.c |
| `0x52c6a0` | `sub_52C6A0` | 26 | game | `zinflate`: `zi_inflateInit_` | src/zinflate.c |
| `0x52c6c0` | `zi_inflate_52C6C0` | 875 | game | `zinflate`: `zi_inflate` | src/zinflate.c |
| `0x52ca70` | `zi_blocks_reset_52CA70` | 125 | game | `zinflate`: `zi_blocks_reset` | src/zinflate.c |
| `0x52caf0` | `zi_blocks_new_52CAF0` | 160 | game | `zinflate`: `zi_blocks_new` | src/zinflate.c |
| `0x52cb90` | `zi_inflate_blocks_52CB90` | 3055 | game | `zinflate`: `zi_inflate_blocks` | src/zinflate.c |
| `0x52d7c0` | `zi_blocks_free_52D7C0` | 53 | game | `zinflate`: `zi_blocks_free` | src/zinflate.c |
| `0x52d800` | `zi_adler32_52D800` | 286 | game | `zinflate`: `zi_adler32` | src/zinflate.c |
| `0x52d920` | `zi_zcalloc_52D920` | 19 | game | `zinflate`: `zi_zcalloc` | src/zinflate.c |
| `0x52d940` | `zi_zcfree_52D940` | 12 | game | `zinflate`: `zi_zcfree` | src/zinflate.c |
| `0x52d950` | `zi_codes_new_52D950` | 57 | game | `zinflate`: `zi_codes_new` | src/zinflate.c |
| `0x52d990` | `zi_inflate_codes_52D990` | 1703 | game | `zinflate`: `zi_inflate_codes` | src/zinflate.c |
| `0x52e060` | `zi_codes_free_52E060` | 20 | game | `zinflate`: `zi_codes_free` | src/zinflate.c |
| `0x52e080` | `zi_trees_bits_52E080` | 163 | game | `zinflate`: `zi_trees_bits` | src/zinflate.c |
| `0x52e130` | `zi_huft_build_52E130` | 1192 | game | `zinflate`: `zi_huft_build` | src/zinflate.c |
| `0x52e5e0` | `zi_trees_dynamic_52E5E0` | 338 | game | `zinflate`: `zi_trees_dynamic` | src/zinflate.c |
| `0x52e740` | `zi_trees_fixed_52E740` | 46 | game | `zinflate`: `zi_trees_fixed` | src/zinflate.c |
| `0x52e770` | `zi_flush_52E770` | 302 | game | `zinflate`: `zi_flush` | src/zinflate.c |
| `0x52e8a0` | `zi_fast_52E8A0` | 970 | game | `zinflate`: `zi_fast` | src/zinflate.c |
| `0x52eead` | `??_U@YAPAXI@Z` | 11 | lib | `crt`: `crt_new_arr` | src/crt_heap.c |
| `0x52ef07` | `sub_52EF07` | 55 | game | `stl`: `stl_xlen` | src/ysf/stl.c, src/ysf/stl.h |
| `0x52ef3f` | `std___Xran_52EF3F` | 55 | game | `stl`: `stl_xran` | src/ysf/stl.c, src/ysf/stl.h |
| `0x52efaf` | `??_V@YAXPAX@Z` | 11 | lib | `crt`: `crt_delete_arr` | src/crt_heap.c |
| `0x52f00b` | `_sprintf` | 125 | lib | `crt`: `crt_sprintf` | src/crt_stdio.c |
| `0x52f0b2` | `??3@YAXPAX@Z` | 11 | lib | `crt`: `crt_delete` | src/crt_heap.c |
| `0x52f0bd` | `_atol` | 22 | lib | `crt`: `crt_atol` | src/crt_ctype.c |
| `0x52f0d3` | `_atoi` | 11 | lib | `crtx`: `ycrt_atoi` | src/ysf/crtx.c |
| `0x52f0de` | `__atoi64` | 22 | lib | `crtx`: `ycrt_atoi64` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x52f190` | `__lockexit` | 9 | lib | `crt`: `crt_lockexit` | src/crt_core.c |
| `0x52f199` | `__unlockexit` | 9 | lib | `crt`: `crt_unlockexit` | src/crt_core.c |
| `0x52f3aa` | `__exit` | 22 | lib | `crt`: `crt__exit` | src/crt_core.c |
| `0x52f60e` | `___onexitinit` | 49 | lib | `crt`: `crt_initonexit` | src/crt_core.c |
| `0x52f63f` | `__onexit` | 60 | lib | `crt`: `crt_onexit` | src/crt_core.c |
| `0x52f67b` | `_atexit` | 23 | lib | `crt`: `crt_atexit` | src/crt_core.c |
| `0x52f7c0` | `__control87` | 783 | lib | `crt`: `crt_control87` | src/crt_start.c |
| `0x52facf` | `??0_LocaleUpdate@@QAE@PAUlocaleinfo_struct@@@Z` | 135 | lib | `crt`: `crt_locale_update` | src/crt_locale.c |
| `0x52fb56` | `__mbschr_l` | 188 | lib | `crt`: `crt_mbschr_l` | src/crt_mbcs.c |
| `0x52fc12` | `__mbschr` | 23 | lib | `crt`: `crt_mbschr` | src/crt_mbcs.c |
| `0x52fc29` | `__mbsrchr_l` | 188 | lib | `crt`: `crt_mbsrchr_l` | src/crt_mbcs.c |
| `0x52fce5` | `__mbsrchr` | 23 | lib | `crt`: `crt_mbsrchr` | src/crt_mbcs.c |
| `0x52fcfc` | `__fsopen` | 196 | lib | `crt`: `crt_fsopen` | src/crt_stdio.c |
| `0x52fdc0` | `_fopen` | 23 | lib | `crt`: `crt_fopen` | src/crt_stdio.c |
| `0x52fdd7` | `__fclose_nolock` | 119 | lib | `crt`: `crt_fclose_nolock` | src/crt_stdio.c |
| `0x52fe4e` | `_fclose` | 124 | lib | `crt`: `crt_fclose` | src/crt_stdio.c |
| `0x52fee5` | `??2@YAPAXI@Z` | 101 | lib | `crt`: `crt_new` | src/crt_heap.c |
| `0x52ff4a` | `___ascii_stricmp` | 57 | lib | `crt`: `crt_ascii_stricmp` | src/crt_ctype.c |
| `0x52ff83` | `__stricmp_l` | 213 | lib | `crt`: `crt_stricmp_l` | src/crt_ctype.c |
| `0x530058` | `__stricmp` | 82 | lib | `crt`: `crt_stricmp` | src/crt_ctype.c |
| `0x5301cc` | `___initstdio` | 177 | lib | `crt`: `crt_initstdio` | src/crt_stdio.c |
| `0x53027d` | `?` | 0 | game | `crt`: `crt_endstdio` | src/crt_stdio.c |
| `0x53029d` | `__lock_file` | 65 | lib | `crt`: `crt_lock_file` | src/crt_stdio.c |
| `0x5302de` | `__lock_file2` | 50 | lib | `crt`: `crt_lock_file2` | src/crt_stdio.c |
| `0x530310` | `__unlock_file` | 60 | lib | `crt`: `crt_unlock_file` | src/crt_stdio.c |
| `0x53034c` | `__unlock_file2` | 47 | lib | `crt`: `crt_unlock_file2` | src/crt_stdio.c |
| `0x53037b` | `_memcpy_s` | 125 | lib | `crt`: `crt_memcpy_s` | src/crt_mem.c |
| `0x5312ff` | `_setlocale` | 323 | lib | `crt`: `crt_setlocale` | src/crt_locale.c |
| `0x53146f` | `?_set_se_translator@@YAP6AXIPAU_EXCEPTION_POINTERS@@@ZP6AXI0@Z@Z` | 36 | lib | `crt`: `crt_set_se_translator` | src/crt_core.c |
| `0x531493` | `Reset4F72E7_531493` | 17 | game | `crtx`: `ycrt_exc_init` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x5314a4` | `??0exception@std@@QAE@ABQBD@Z` | 83 | lib | `crtx`: `ycrt_exc_msg` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x531514` | `??0exception@std@@QAE@ABV01@@Z` | 93 | lib | `crtx`: `ycrt_exc_copy` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x531571` | `Exception4FF0AF__sub_531571` | 22 | game | `crtx`: `ycrt_exc_free` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x5315b5` | `_memmove_s` | 93 | lib | `crtx`: `ycrt_memmove_s` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x531620` | `_strrchr` | 45 | lib | `crt`: `crt_strrchr` | src/crt_mem.c |
| `0x53164d` | `??_L@YGXPAXIHP6EX0@Z1@Z` | 101 | lib | `crt`: `crt_vec_ctor` | src/crt_mem.c |
| `0x531710` | `??_M@YGXPAXIHP6EX0@Z@Z` | 99 | lib | `crt`: `crt_vec_dtor` | src/crt_mem.c |
| `0x531773` | `_srand` | 18 | lib | `crt`: `crt_srand` | src/crt_core.c |
| `0x531785` | `_rand` | 34 | lib | `crt`: `crt_rand` | src/crt_core.c |
| `0x5317f6` | `_malloc` | 202 | lib | `crt`: `crt_malloc` | src/crt_heap.c |
| `0x5318c0` | `crt_aligned_offset_malloc_5318C0` | 174 | game | `crt`: `crt_aligned_offset_malloc` | src/crt_heap.c |
| `0x53196e` | `__aligned_free` | 26 | lib | `crt`: `crt_aligned_free` | src/crt_heap.c |
| `0x531988` | `sub_531988` | 23 | game | `crt`: `crt_aligned_malloc` | src/crt_heap.c |
| `0x53199f` | `_free` | 142 | lib | `crt`: `crt_free` | src/crt_heap.c |
| `0x531b39` | `__itoa` | 42 | lib | `crt`: `crt_itoa` | src/gplitem.c |
| `0x531b80` | `_strchr` | 190 | lib | `crt`: `crt_strchr` | src/crt_mem.c |
| `0x531cff` | `__atof_l` | 171 | lib | `crt`: `crt_atof_l` | src/crt_ctype.c |
| `0x531daa` | `_atof` | 19 | lib | `crt`: `crt_atof` | src/crt_ctype.c |
| `0x531dde` | `__mbstok` | 23 | lib | `crt`: `crt_mbstok` | src/crt_mbcs.c |
| `0x532244` | `__invalid_parameter` | 38 | lib | `crt`: `crt_invalid_parameter` | src/crt_core.c |
| `0x5325f4` | `start` | 10 | lib | `crt`: `crt_entry` | src/crt_start.c |
| `0x5325fe` | `?strtoxl@@YAKPAUlocaleinfo_struct@@PBDPAPBDHH@Z` | 559 | lib | `crt`: `crt_strtoxl` | src/crt_ctype.c |
| `0x53282d` | `_strtol` | 43 | lib | `crt`: `crt_strtol` | src/crt_ctype.c |
| `0x532867` | `?_set_new_handler@@YAP6AHI@ZP6AHI@Z@Z` | 54 | lib | `crt`: `crt_set_new_handler` | src/crt_core.c |
| `0x53289d` | `__callnewh` | 40 | lib | `crt`: `crt_callnewh` | src/crt_heap.c |
| `0x5328c5` | `?_set_new_mode@@YAHH@Z` | 63 | lib | `crt`: `crt_set_new_mode` | src/crt_core.c |
| `0x532a2e` | `__tolower_l` | 277 | lib | `crt`: `crt_tolower_l` | src/crt_ctype.c |
| `0x532b43` | `_tolower` | 44 | lib | `crt`: `crt_tolower` | src/crt_fltcvt.c |
| `0x532c61` | `__strnicmp` | 94 | lib | `crtx`: `crt_strnicmp_x` | src/ysf/crtx.c |
| `0x532cbf` | `__freea` | 32 | lib | `crt`: `crt_freea` | src/crt_heap.c |
| `0x532cdf` | `?_strupr_s_l_stat@@YAHPADIPAUlocaleinfo_struct@@@Z` | 382 | lib |  | src/ysf/crtx.c |
| `0x532e92` | `__strupr` | 101 | lib | `crtx`: `ycrt_strupr` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x532ef7` | `__endthreadex` | 60 | lib | `crt`: `crt_endthreadex` | src/crt_thread.c |
| `0x532f75` | `__threadstartex@4` | 130 | lib | `crt`: `crt_threadstartex` | src/crt_thread.c |
| `0x532ff8` | `__beginthreadex` | 176 | lib | `crt`: `crt_beginthreadex` | src/crt_thread.c |
| `0x5330a8` | `__fread_nolock_s` | 522 | lib | `crt`: `crt_fread_nolock_s` | src/crt_stdio.c |
| `0x5332b2` | `_fread_s` | 150 | lib | `crt`: `crt_fread_s` | src/crt_stdio.c |
| `0x533348` | `_fread` | 29 | lib | `crt`: `crt_fread` | src/crt_stdio.c |
| `0x533365` | `__fseek_nolock` | 138 | lib | `crt`: `crt_fseek_nolock` | src/crt_stdio.c |
| `0x5333ef` | `_fseek` | 133 | lib | `crt`: `crt_fseek` | src/crt_stdio.c |
| `0x533474` | `__ftell_nolock` | 413 | lib | `crt`: `crt_ftell_nolock` | src/crt_stdio.c |
| `0x533611` | `_ftell` | 110 | lib | `crt`: `crt_ftell` | src/crt_stdio.c |
| `0x533680` | `_strstr` | 134 | lib | `crtx`: `ycrt_strstr` | src/ysf/crtx.c, src/ysf/crtx.h |
| `0x533706` | `_calloc` | 64 | lib | `crt`: `crt_calloc` | src/crt_heap.c |
| `0x533750` | `_strlen` | 139 | lib | `crt`: `crt_strlen` | src/crt_mem.c |
| `0x5337db` | `__CxxThrowException@8` | 76 | lib | `stl`: `rt_cxx_throw` | src/rterror.c |
| `0x533df0` | `_strcmp` | 136 | lib | `crt`: `crt_strcmp` | src/crt_mem.c |
| `0x534c1a` | `__get_errno_from_oserr` | 66 | lib | `crt`: `crt_errno_from_oserr` | src/crt_core.c |
| `0x534c5c` | `__errno` | 19 | lib | `crt`: `crt_errno` | src/crt_core.c |
| `0x534c6f` | `___doserrno` | 19 | lib | `crt`: `crt_doserrno` | src/crt_core.c |
| `0x534c82` | `__dosmaperr` | 35 | lib | `crt`: `crt_dosmaperr` | src/crt_core.c |
| `0x534fc1` | `__encode_pointer` | 114 | lib | `crt`: `crt_encode_pointer` | src/crt_core.c |
| `0x535033` | `__encoded_null` | 9 | lib | `crt`: `crt_encoded_null` | src/crt_core.c |
| `0x53503c` | `__decode_pointer` | 114 | lib | `crt`: `crt_decode_pointer` | src/crt_core.c |
| `0x5350b7` | `___fls_getvalue@4` | 26 | lib | `crt`: `crt_fls_getvalue` | src/crt_core.c |
| `0x5350d1` | `sub_5350D1` | 6 | game | `crt`: `crt_get_flsindex` | src/crt_core.c |
| `0x5350d7` | `___set_flsgetvalue` | 52 | lib | `crt`: `crt_set_flsgetvalue` | src/crt_core.c |
| `0x53510b` | `___fls_setvalue@8` | 29 | lib | `crt`: `crt_fls_setvalue` | src/crt_core.c |
| `0x535165` | `__initptd` | 231 | lib | `crt`: `crt_initptd` | src/crt_core.c |
| `0x53524c` | `__getptd_noexit` | 121 | lib | `crt`: `crt_getptd_noexit` | src/crt_core.c |
| `0x5352c5` | `__getptd` | 26 | lib | `crt`: `crt_getptd` | src/crt_core.c |
| `0x5352df` | `__freefls@4` | 303 | lib | `crt`: `crt_freefls` | src/crt_core.c |
| `0x535afb` | `__unlock` | 23 | lib | `crt`: `crt_unlock` | src/crt_core.c |
| `0x535b12` | `__mtinitlocknum` | 195 | lib | `crt`: `crt_mtinitlocknum` | src/crt_core.c |
| `0x535bd5` | `__lock` | 51 | lib | `crt`: `crt_lock` | src/crt_core.c |
| `0x535c2e` | `sub_535C2E` | 38 | game | `crt`: `crt_rtc_terminate` | src/crt_core.c |
| `0x5363e2` | `___crtInitCritSecAndSpinCount` | 96 | lib | `crt`: `crt_init_critsec` | src/crt_core.c |
| `0x536442` | `__malloc_crt` | 69 | lib | `crt`: `crt_malloc_crt` | src/crt_heap.c |
| `0x536487` | `__calloc_crt` | 76 | lib | `crt`: `crt_calloc_crt` | src/crt_heap.c |
| `0x5364d3` | `__realloc_crt` | 78 | lib | `crt`: `crt_realloc_crt` | src/crt_heap.c |
| `0x536521` | `__msize` | 163 | lib | `crt`: `crt_msize` | src/crt_heap.c |
| `0x5365c4` | `__controlfp_s` | 108 | lib | `crt`: `crt_controlfp_s` | src/crt_start.c |
| `0x5366e2` | `crt_init_sse2_available_5366E2` | 13 | game | `crt`: `crt_init_sse2_available` | src/crt_start.c |
| `0x536d59` | `__setmbcp` | 362 | lib | `crt`: `crt_setmbcp` | src/crt_mbcs.c |
| `0x536ef3` | `___initmbctable` | 30 | lib | `crt`: `crt_initmbctable` | src/crt_mbcs.c |
| `0x536f11` | `__openfile` | 713 | lib | `crt`: `crt_openfile` | src/crt_stdio.c |
| `0x5371da` | `__getstream` | 312 | lib | `crt`: `crt_getstream` | src/crt_stdio.c |
| `0x537467` | `__close_nolock` | 156 | lib | `crt`: `crt_close_nolock` | src/crt_lowio.c |
| `0x537503` | `__close` | 205 | lib | `crt`: `crt_close` | src/crt_lowio.c |
| `0x5375d0` | `__fileno` | 50 | lib | `crt`: `crt_fileno` | src/crt_stdio.c |
| `0x537602` | `__freebuf` | 49 | lib | `crt`: `crt_freebuf` | src/crt_stdio.c |
| `0x537633` | `__flush` | 104 | lib | `crt`: `crt_flush` | src/crt_stdio.c |
| `0x53769b` | `__fflush_nolock` | 72 | lib | `crt`: `crt_fflush_nolock` | src/crt_stdio.c |
| `0x5376e3` | `_flsall` | 218 | lib | `crt`: `crt_flsall` | src/crt_stdio.c |
| `0x5377bd` | `sub_5377BD` | 9 | game | `crt`: `crt_flushall` | src/crt_stdio.c |
| `0x537896` | `__ioinit` | 596 | lib | `crt`: `crt_ioinit` | src/crt_lowio.c |
| `0x537aea` | `__fcloseall` | 159 | lib | `crt`: `crt_fcloseall` | src/crt_stdio.c |
| `0x537b90` | `_memset` | 122 | lib | `crt`: `crt_memset` | src/crt_mem.c |
| `0x537c10` | `_memcpy` | 869 | lib | `crt`: `crt_memcpy` | src/crt_mem.c |
| `0x538ea3` | `_strcat_s` | 116 | lib | `crt`: `crt_strcat_s` | src/crt_mem.c |
| `0x538f20` | `_strcspn` | 70 | lib | `crt`: `crt_strcspn` | src/crt_mem.c |
| `0x538f66` | `_strncpy_s` | 181 | lib | `crt`: `crt_strncpy_s` | src/crt_mem.c |
| `0x53901b` | `_strcpy_s` | 104 | lib | `crt`: `crt_strcpy_s` | src/crt_mem.c |
| `0x5391fc` | `_CountryEnumProc@4` | 152 | lib | `crt`: `crt_country_enum_proc` | src/crt_locale.c |
| `0x539308` | `_LangCountryEnumProc@4` | 466 | lib | `crt`: `crt_langcountry_enum_proc` | src/crt_locale.c |
| `0x5394da` | `_LanguageEnumProc@4` | 193 | lib | `crt`: `crt_language_enum_proc` | src/crt_locale.c |
| `0x53982f` | `_memcmp` | 5632 | lib | `crt`: `crt_memcmp` | src/crt_mem.c |
| `0x53bfd9` | `__heap_init` | 48 | lib | `crt`: `crt_heap_init` | src/crt_heap.c |
| `0x53c009` | `__cfltcvt_init` | 96 | lib | `crt`: `crt_cfltcvt_init` | src/crt_stdio.c |
| `0x53c975` | `__fltin2` | 167 | lib | `crt`: `crt_fltin2` | src/crt_fltin.c |
| `0x53ca1c` | `__isctype_l` | 184 | lib | `crt`: `crt_isctype_l` | src/crt_ctype.c |
| `0x53cad4` | `___strgtold12_l` | 1736 | lib | `crt`: `crt_strgtold12_l` | src/crt_fltin.c |
| `0x53d653` | `__sse2_mathfcns_init` | 20 | lib | `crt`: `crt_sse2_mathfcns_init` | src/crt_start.c |
| `0x53d77e` | `crt_init_cxx_uef_53D77E` | 14 | game | `crt`: `crt_init_cxx_uef` | src/crt_start.c |
| `0x53e0f2` | `__isleadbyte_l` | 56 | lib | `crt`: `crt_isleadbyte_l` | src/crt_ctype.c |
| `0x53e1dc` | `__filbuf` | 299 | lib | `crt`: `crt_filbuf` | src/crt_stdio.c |
| `0x53e307` | `__read_nolock` | 1474 | lib | `crt`: `crt_read_nolock` | src/crt_lowio.c |
| `0x53e8c9` | `__read` | 253 | lib | `crt`: `crt_read` | src/crt_lowio.c |
| `0x53e9c6` | `__lseek_nolock` | 117 | lib | `crt`: `crt_lseek_nolock` | src/crt_lowio.c |
| `0x53ea3b` | `__lseek` | 220 | lib | `crt`: `crt_lseek` | src/crt_lowio.c |
| `0x53eb17` | `__calloc_impl` | 286 | lib | `crt`: `crt_calloc_impl` | src/crt_heap.c |
| `0x5402e9` | `__getbuf` | 73 | lib | `crt`: `crt_getbuf` | src/crt_stdio.c |
| `0x540724` | `_isdigit` | 46 | lib | `crt`: `crt_isdigit` | src/crt_ctype.c |
| `0x54094d` | `_realloc` | 539 | lib | `crt`: `crt_realloc` | src/crt_heap.c |
| `0x541353` | `__sopen_s` | 32 | lib | `crt`: `crt_sopen_s` | src/crt_lowio.c |
| `0x541873` | `__set_osfhnd` | 129 | lib | `crt`: `crt_set_osfhnd` | src/crt_lowio.c |
| `0x5418f4` | `__free_osfhnd` | 134 | lib | `crt`: `crt_free_osfhnd` | src/crt_lowio.c |
| `0x54197a` | `__get_osfhandle` | 119 | lib | `crt`: `crt_get_osfhandle` | src/crt_lowio.c |
| `0x5419f1` | `___lock_fhandle` | 160 | lib | `crt`: `crt_lock_fhandle` | src/crt_lowio.c |
| `0x541a91` | `__unlock_fhandle` | 39 | lib | `crt`: `crt_unlock_fhandle` | src/crt_lowio.c |
| `0x541ab8` | `__alloc_osfhnd` | 410 | lib | `crt`: `crt_alloc_osfhnd` | src/crt_lowio.c |
| `0x541c52` | `__commit` | 225 | lib | `crt`: `crt_commit` | src/crt_lowio.c |
| `0x542060` | `__itoa_s` | 42 | lib | `crt`: `crt_itoa_s` | src/crt_stdio.c |
| `0x542287` | `__forcdecpt_l` | 115 | lib | `crt`: `crt_forcdecpt_l` | src/crt_fltcvt.c |
| `0x5422fa` | `__cropzeros_l` | 130 | lib | `crt`: `crt_cropzeros_l` | src/crt_fltcvt.c |
| `0x54237c` | `__positive` | 28 | lib | `crt`: `crt_positive` | src/crt_fltcvt.c |
| `0x542413` | `__forcdecpt` | 19 | lib | `crt`: `crt_forcdecpt` | src/crt_fltcvt.c |
| `0x542426` | `__cropzeros` | 19 | lib | `crt`: `crt_cropzeros` | src/crt_fltcvt.c |
| `0x5425a8` | `__cftoe_l` | 208 | lib | `crt`: `crt_cftoe_l` | src/crt_fltcvt.c |
| `0x542678` | `__cftoe` | 32 | lib | `crt`: `crt_cftoe` | src/crt_fltcvt.c |
| `0x542698` | `__cftoa_l` | 883 | lib | `crt`: `crt_cftoa_l` | src/crt_fltcvt.c |
| `0x542b02` | `__cftof_l` | 187 | lib | `crt`: `crt_cftof_l` | src/crt_fltcvt.c |
| `0x542bbd` | `__cftog_l` | 250 | lib | `crt`: `crt_cftog_l` | src/crt_fltcvt.c |
| `0x542cb7` | `__cfltcvt_l` | 136 | lib | `crt`: `crt_cfltcvt_l` | src/crt_fltcvt.c |
| `0x542d3f` | `__cfltcvt` | 35 | lib | `crt`: `crt_cfltcvt` | src/crt_fltcvt.c |
| `0x542dc9` | `crt_ld12tod_542DC9` | 1348 | game | `crt`: `crt_ld12tod` | src/crt_fltin.c |
| `0x543851` | `___mtold12` | 462 | lib | `crt`: `crt_mtold12` | src/crt_fltin.c |
| `0x543a8b` | `__ismbblead` | 24 | lib | `crt`: `crt_ismbblead` | src/crt_mbcs.c |
| `0x544055` | `crt_get_fmode_544055` | 57 | game | `crt`: `crt_get_fmode` | src/crt_lowio.c |
| `0x5441de` | `__fptostr` | 191 | lib | `crt`: `crt_fptostr` | src/crt_fltcvt.c |
| `0x54429d` | `crt_dtold_54429D` | 184 | game | `crt`: `crt_dtold` | src/crt_fltcvt.c |
| `0x544355` | `__fltout2` | 144 | lib | `crt`: `crt_fltout2` | src/crt_fltcvt.c |
| `0x54450e` | `?` | 0 | game | `crt`: `crt_termconout` | src/crt_lowio.c |
| `0x54453b` | `crt_i10_output_54453B` | 2343 | game | `crt`: `crt_i10_output` | src/crt_fltcvt.c |
| `0x545090` | `__CIlog10` | 79 | lib | `crtx`: `crt_ci_log10` | src/ysf/crtx.h |
| `0x545290` | `__CIsin` | 79 | lib | `crtx`: `crt_ci_sin` | src/ysf/crtx.h |
| `0x5453c0` | `__CIcos` | 79 | lib | `crtx`: `crt_ci_cos` | src/ysf/crtx.h |
| `0x545730` | `__CIpow` | 84 | lib | `crtx`: `crt_ci_pow` | src/ysf/crtx.c |
| `0x54ea90` | `gi_item56_54EA90` | 74 | game | `statics`: `yst_atexit_54ea90` | src/ysf/statics.c |
| `0x54eae0` | `?` | 0 | game | `statics`: `yst_atexit_54eae0` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54eaf0` | `?` | 0 | game | `statics`: `yst_atexit_54eaf0` | src/ysf/statics.c |
| `0x54eb00` | `?` | 0 | game | `statics`: `yst_atexit_54eb00` | src/ysf/statics.c |
| `0x54eb10` | `?` | 0 | game | `statics`: `yst_atexit_54eb10` | src/ysf/statics.c |
| `0x54eb20` | `?` | 0 | game | `statics`: `yst_atexit_54eb20` | src/ysf/statics.c |
| `0x54eb30` | `?` | 0 | game | `statics`: `yst_atexit_54eb30` | src/ysf/statics.c |
| `0x54eb40` | `?` | 0 | game | `statics`: `yst_atexit_54eb40` | src/ysf/statics.c |
| `0x54eb50` | `?` | 0 | game | `statics`: `yst_atexit_54eb50` | src/ysf/statics.c |
| `0x54eb60` | `?` | 0 | game | `statics`: `yst_atexit_54eb60` | src/ysf/statics.c |
| `0x54eb70` | `?` | 0 | game | `statics`: `yst_atexit_54eb70` | src/ysf/statics.c |
| `0x54eb80` | `?` | 0 | game | `statics`: `yst_atexit_54eb80` | src/ysf/statics.c |
| `0x54eb90` | `?` | 0 | game | `statics`: `yst_atexit_54eb90` | src/ysf/statics.c |
| `0x54eba0` | `?` | 0 | game | `statics`: `yst_atexit_54eba0` | src/ysf/statics.c |
| `0x54ebb0` | `?` | 0 | game | `statics`: `yst_atexit_54ebb0` | src/ysf/statics.c |
| `0x54ebc0` | `?` | 0 | game | `statics`: `yst_atexit_54ebc0` | src/ysf/statics.c |
| `0x54ebd0` | `?` | 0 | game | `statics`: `yst_atexit_54ebd0` | src/ysf/statics.c |
| `0x54ebe0` | `?` | 0 | game | `statics`: `yst_atexit_54ebe0` | src/ysf/statics.c |
| `0x54ebf0` | `?` | 0 | game | `statics`: `yst_atexit_54ebf0` | src/ysf/statics.c |
| `0x54ec00` | `?` | 0 | game | `statics`: `yst_atexit_54ec00` | src/ysf/statics.c |
| `0x54ec10` | `?` | 0 | game | `statics`: `yst_atexit_54ec10` | src/ysf/statics.c |
| `0x54ec20` | `?` | 0 | game | `statics`: `yst_atexit_54ec20` | src/ysf/statics.c |
| `0x54ec30` | `?` | 0 | game | `statics`: `yst_atexit_54ec30` | src/ysf/statics.c |
| `0x54ec40` | `?` | 0 | game | `statics`: `yst_atexit_54ec40` | src/ysf/statics.c |
| `0x54ec50` | `?` | 0 | game | `statics`: `yst_atexit_54ec50` | src/ysf/statics.c |
| `0x54ec60` | `?` | 0 | game | `statics`: `yst_atexit_54ec60` | src/ysf/statics.c |
| `0x54ec70` | `?` | 0 | game | `statics`: `yst_atexit_54ec70` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54eca0` | `?` | 0 | game | `statics`: `ycursor_ctor_54eca0` | src/ysf/statics.c |
| `0x54ecb0` | `?` | 0 | game | `statics`: `yst_atexit_54ecb0` | src/ysf/statics.c |
| `0x54ecc0` | `?` | 0 | game | `statics`: `yst_atexit_54ecc0` | src/ysf/statics.c |
| `0x54ecd0` | `?` | 0 | game | `statics`: `yst_atexit_54ecd0` | src/ysf/statics.c |
| `0x54ece0` | `?` | 0 | game | `statics`: `yst_atexit_54ece0` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54ed10` | `?` | 0 | game | `statics`: `yst_atexit_54ed10` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54ed40` | `?` | 0 | game | `statics`: `yst_atexit_54ed40` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54ed70` | `?` | 0 | game | `statics`: `yst_atexit_54ed70` | src/ysf/statics.c |
| `0x54ed80` | `?` | 0 | game | `statics`: `yst_atexit_54ed80` | src/ysf/statics.c |
| `0x54ed90` | `?` | 0 | game | `statics`: `yst_atexit_54ed90` | src/ysf/statics.c |
| `0x54eda0` | `sub_54EDA0` | 2108 | game | `statics`: `yst_ring_a` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54f5e0` | `sub_54F5E0` | 2108 | game | `statics`: `yst_ring_b` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54fe20` | `?` | 0 | game | `statics`: `ymenu_sprites_init_54fe20` | src/ysf/statics.c |
| `0x54fe30` | `?` | 0 | game | `statics`: `ym_equip_new_54fe30` | src/ysf/statics.c |
| `0x54fe40` | `?` | 0 | game | `statics`: `ym_items_new_54fe40` | src/ysf/statics.c |
| `0x54fe50` | `?` | 0 | game | `statics`: `ym_flags_new_54fe50` | src/ysf/statics.c |
| `0x54fe60` | `?` | 0 | game | `statics`: `ym_info_new_54fe60` | src/ysf/statics.c |
| `0x54fe70` | `?` | 0 | game | `statics`: `ym_saves_new_54fe70` | src/ysf/statics.c |
| `0x54fe80` | `?` | 0 | game | `statics`: `ym_ask_a_new_54fe80` | src/ysf/statics.c |
| `0x54fe90` | `?` | 0 | game | `statics`: `ym_ask_b_new_54fe90` | src/ysf/statics.c |
| `0x54fea0` | `?` | 0 | game | `statics`: `ym_ask_c_new_54fea0` | src/ysf/statics.c |
| `0x54feb0` | `?` | 0 | game | `statics`: `ym_config_new_54feb0` | src/ysf/statics.c |
| `0x54fec0` | `?` | 0 | game | `statics`: `ym_extra_new_54fec0` | src/ysf/statics.c |
| `0x54fed0` | `?` | 0 | game | `statics`: `ym_extra2_new_54fed0` | src/ysf/statics.c |
| `0x54fee0` | `?` | 0 | game | `statics`: `ym_pics_new_54fee0` | src/ysf/statics.c |
| `0x54fef0` | `?` | 0 | game | `statics`: `ym_book_new_54fef0` | src/ysf/statics.c |
| `0x54ff00` | `?` | 0 | game | `statics`: `ym_help_new_54ff00` | src/ysf/statics.c |
| `0x54ff10` | `?` | 0 | game | `statics`: `ysh_cmd_new_54ff10` | src/ysf/statics.c |
| `0x54ff20` | `?` | 0 | game | `statics`: `ysh_list_new_54ff20` | src/ysf/statics.c |
| `0x54ff30` | `?` | 0 | game | `statics`: `ysh_qty_new_54ff30` | src/ysf/statics.c |
| `0x54ff40` | `?` | 0 | game | `statics`: `ysh_ask_new_54ff40` | src/ysf/statics.c |
| `0x54ff50` | `?` | 0 | game | `statics`: `ysh_up_new_54ff50` | src/ysf/statics.c |
| `0x54ff60` | `?` | 0 | game | `statics`: `yst_atexit_54ff60` | src/ysf/statics.c |
| `0x54ff70` | `?` | 0 | game | `statics`: `yst_rng_seed_54ff70` | src/ysf/statics.c |
| `0x54ff80` | `?` | 0 | game | `statics`: `yst_atexit_54ff80` | src/ysf/statics.c |
| `0x54ffa0` | `?` | 0 | game | `statics`: `yst_atexit_54ffa0` | src/ysf/statics.c |
| `0x54ffc0` | `gi_zero6_54FFC0` | 33 | game | `statics`: `yst_zero6_54ffc0` | src/ysf/statics.c, src/ysf/statics.h |
| `0x54fff0` | `?` | 0 | game | `statics`: `yst_atexit_54fff0` | src/ysf/statics.c |
| `0x550010` | `?` | 0 | game | `statics`: `yst_atexit_550010` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550030` | `?` | 0 | game | `statics`: `yst_atexit_550030` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550050` | `?` | 0 | game | `statics`: `yst_atexit_550050` | src/ysf/statics.c |
| `0x550070` | `?` | 0 | game | `statics`: `yst_atexit_550070` | src/ysf/statics.c |
| `0x550090` | `?` | 0 | game | `statics`: `yst_atexit_550090` | src/ysf/statics.c |
| `0x5500b0` | `?` | 0 | game | `statics`: `yst_atexit_5500b0` | src/ysf/statics.c |
| `0x5500d0` | `?` | 0 | game | `statics`: `yst_atexit_5500d0` | src/ysf/statics.c |
| `0x5500f0` | `?` | 0 | game | `statics`: `yst_atexit_5500f0` | src/ysf/statics.c |
| `0x550110` | `?` | 0 | game | `statics`: `yst_atexit_550110` | src/ysf/statics.c |
| `0x550130` | `?` | 0 | game | `statics`: `yst_atexit_550130` | src/ysf/statics.c |
| `0x550150` | `?` | 0 | game | `statics`: `yst_atexit_550150` | src/ysf/statics.c |
| `0x550170` | `?` | 0 | game | `statics`: `yst_atexit_550170` | src/ysf/statics.c |
| `0x550190` | `gi_list_a_550190` | 71 | game | `statics`: `yst_atexit_550190` | src/ysf/statics.c |
| `0x5501e0` | `gi_list_b_5501E0` | 71 | game | `statics`: `yst_atexit_5501e0` | src/ysf/statics.c |
| `0x550230` | `sub_550230` | 71 | game | `statics`: `yst_atexit_550230` | src/ysf/statics.c |
| `0x550280` | `?` | 0 | game | `statics`: `yst_atexit_550280` | src/ysf/statics.c, src/ysf/statics.h |
| `0x5502b0` | `sub_5502B0` | 5 | game | `statics`: `yst_listeners_end_5502b0` | src/ysf/statics.c |
| `0x5502c0` | `?` | 0 | game | `statics`: `rt_release_5502c0` | src/ysf/statics.c |
| `0x550300` | `sub_550300` | 5 | game | `statics`: `ypool_quit_550300` | src/ysf/statics.c |
| `0x550310` | `sub_550310` | 5 | game | `statics`: `ypool_quit_550310` | src/ysf/statics.c |
| `0x550320` | `sub_550320` | 5 | game | `statics`: `ypool_quit_550320` | src/ysf/statics.c |
| `0x550330` | `sub_550330` | 5 | game | `statics`: `ypool_quit_550330` | src/ysf/statics.c |
| `0x550340` | `sub_550340` | 5 | game | `statics`: `ypool_quit_550340` | src/ysf/statics.c |
| `0x550350` | `sub_550350` | 5 | game | `statics`: `ypool_quit_550350` | src/ysf/statics.c |
| `0x550360` | `sub_550360` | 5 | game | `statics`: `ypool_quit_550360` | src/ysf/statics.c |
| `0x550370` | `sub_550370` | 5 | game | `statics`: `ypool_quit_550370` | src/ysf/statics.c |
| `0x550380` | `sub_550380` | 5 | game | `statics`: `ypool_quit_550380` | src/ysf/statics.c |
| `0x550390` | `sub_550390` | 5 | game | `statics`: `ypool_quit_550390` | src/ysf/statics.c |
| `0x5503a0` | `sub_5503A0` | 5 | game | `statics`: `ypool_quit_5503a0` | src/ysf/statics.c |
| `0x5503b0` | `sub_5503B0` | 5 | game | `statics`: `ypool_quit_5503b0` | src/ysf/statics.c |
| `0x5503c0` | `sub_5503C0` | 5 | game | `statics`: `ypool_quit_5503c0` | src/ysf/statics.c |
| `0x5503d0` | `sub_5503D0` | 5 | game | `statics`: `ypool_quit_5503d0` | src/ysf/statics.c |
| `0x5503e0` | `sub_5503E0` | 5 | game | `statics`: `ypool_quit_5503e0` | src/ysf/statics.c |
| `0x5503f0` | `sub_5503F0` | 5 | game | `statics`: `ypool_quit_5503f0` | src/ysf/statics.c |
| `0x550400` | `sub_550400` | 5 | game | `statics`: `ypool_quit_550400` | src/ysf/statics.c |
| `0x550410` | `sub_550410` | 5 | game | `statics`: `ypool_quit_550410` | src/ysf/statics.c |
| `0x550420` | `sub_550420` | 5 | game | `statics`: `ypool_quit_550420` | src/ysf/statics.c |
| `0x550430` | `sub_550430` | 5 | game | `statics`: `ypool_quit_550430` | src/ysf/statics.c |
| `0x550440` | `sub_550440` | 5 | game | `statics`: `ypool_quit_550440` | src/ysf/statics.c |
| `0x550450` | `sub_550450` | 5 | game | `statics`: `ypool_quit_550450` | src/ysf/statics.c |
| `0x550460` | `sub_550460` | 5 | game | `statics`: `ypool_quit_550460` | src/ysf/statics.c |
| `0x550470` | `sub_550470` | 5 | game | `statics`: `ypool_quit_550470` | src/ysf/statics.c |
| `0x550480` | `?` | 0 | game | `statics`: `yst_hit_end_550480` | src/ysf/statics.c, src/ysf/statics.h |
| `0x5504a0` | `?` | 0 | game | `statics`: `yst_arr_end_5504a0` | src/ysf/statics.c |
| `0x5504d0` | `?` | 0 | game | `statics`: `yst_arr_end_5504d0` | src/ysf/statics.c, src/ysf/statics.h |
| `0x5504f0` | `?` | 0 | game | `statics`: `yst_arr_end_5504f0` | src/ysf/statics.c |
| `0x550510` | `?` | 0 | game | `statics`: `yst_ani_end_550510` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550530` | `?` | 0 | game | `statics`: `yst_aso_end_550530` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550550` | `?` | 0 | game | `statics`: `yst_sword_end_550550` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550570` | `nullsub_5` | 1 | game | `statics`: `yst_empty_550570` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550580` | `nullsub_6` | 1 | game | `statics`: `yst_empty_550580` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550590` | `?` | 0 | game | `statics`: `rt_release_550590` | src/ysf/statics.c |
| `0x5505d0` | `?` | 0 | game | `statics`: `yst_arr_end_5505d0` | src/ysf/statics.c |
| `0x5505f0` | `?` | 0 | game | `statics`: `stl_vec_free_5505f0` | src/ysf/statics.c |
| `0x550600` | `?` | 0 | game | `statics`: `stl_vec_free_550600` | src/ysf/statics.c |
| `0x550610` | `j_nnk_release_517040` | 5 | game | `statics`: `nnk_release_550610` | src/ysf/statics.c |
| `0x550620` | `?` | 0 | game | `statics`: `gqd_thread_stop_550620` | src/ysf/statics.c |
| `0x550630` | `?` | 0 | game | `statics`: `yst_lock_end` | src/ysf/statics.c, src/ysf/statics.h |
| `0x550660` | `?` | 0 | game | `statics`: `yeaxl_free_550660` | src/ysf/statics.c |
| `0x550670` | `?` | 0 | game | `statics`: `d3dvbuf_release_550670` | src/ysf/statics.c |
| `0x550680` | `?` | 0 | game | `statics`: `d3dvbuf_release_550680` | src/ysf/statics.c |
| `0x550690` | `?` | 0 | game | `statics`: `d3dvbuf_release_550690` | src/ysf/statics.c |
| `0x5506a0` | `?` | 0 | game | `statics`: `d3dvbuf_release_5506a0` | src/ysf/statics.c |
| `0x5506b0` | `?` | 0 | game | `statics`: `d3dvbuf_release_5506b0` | src/ysf/statics.c |
| `0x5506c0` | `?` | 0 | game | `statics`: `d3dvbuf_release_5506c0` | src/ysf/statics.c |
| `0x5506d0` | `?` | 0 | game | `statics`: `d3dvbuf_release_5506d0` | src/ysf/statics.c |
| `0x5506e0` | `?` | 0 | game | `statics`: `d3dvbuf_release_5506e0` | src/ysf/statics.c |
| `0x5506f0` | `?` | 0 | game | `statics`: `d3dibuf_release_5506f0` | src/ysf/statics.c |
| `0x550700` | `rdata_ref_00529dc0_550700` | 11 | game | `statics`: `d3dibuf_release_550700` | src/ysf/statics.c |
| `0x550710` | `rdata_ref_00529dd0_550710` | 11 | game | `statics`: `d3dibuf_release_550710` | src/ysf/statics.c |
| `0x550720` | `rdata_ref_00529de0_550720` | 11 | game | `statics`: `d3dibuf_release_550720` | src/ysf/statics.c |
| `0x550730` | `?` | 0 | game | `statics`: `yst_tri_end_550730` | src/ysf/statics.c, src/ysf/statics.h |
