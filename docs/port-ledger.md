# Port ledger

> **DERIVED** by `tools/gen_port_ledger.py` (pre-commit hook) — do not edit.

Retail functions the port cites as `FUN_<va>` (src/). *rhost hook* = the function has a shadow /
replace hook in `tools/rhost/rh_hooks.c` (`rhost.py verify` is the evidence run).

<!-- game: 4254 functions, 958891 bytes -->
**2165 game functions / 851,563 bytes** cited, of 4,254 non-library functions / 958,891 bytes in `ys6_win_dx9.exe` (88.81% of bytes); + 314 library (CRT, FLIRT) functions / 68,524 bytes; 1616 with an rhost hook.

| VA | IDA name | bytes | kind | rhost hook | port source |
|---|---|---|---|---|---|
| `0x4010a0` | `ArchiveFile__ArchiveFile_4010A0` | 32 | game |  | src/gminit.c, src/gminit.h |
| `0x4010c0` | `ani_free_4010C0` | 32 | game | `ani_free` | src/ani.c, src/ani.h, src/ysf/gtabs.c |
| `0x4010e0` | `ani_find_4010E0` | 62 | game | `ani_find` | src/ani.c, src/ani.h |
| `0x401120` | `ani_frame_index_401120` | 80 | game | `ani_frame_index` | src/ani.c, src/ani.h |
| `0x401170` | `sub_401170` | 27 | game | `file_ctor` | src/gfile.c, src/gfile.h |
| `0x401190` | `File__VectorDeletingDestructor_401190` | 30 | game | `file_vdtor` | src/gfile.c, src/gfile.h |
| `0x401230` | `D3D_CreateTexture_401230` | 51 | game | `tex_create` | src/gmovie.c, src/gmovie.h |
| `0x401340` | `Image32__Image32_401340` | 114 | game | `img32_init_view` | src/gmovie.c, src/gmovie.h |
| `0x4013f0` | `Image32___Image32_4013F0` | 72 | game | `img32_fini` | src/gmovie.c, src/gmovie.h |
| `0x4014f0` | `Image16___Image16_4014F0` | 72 | game | `img16_fini` | src/gmovie.c, src/gmovie.h |
| `0x401540` | `ani_load_401540` | 622 | game | `ani_load` | src/ani.c, src/ani.h |
| `0x4017b0` | `AnimObj__OpenFile_4017B0` | 319 | game | `aso_open` | src/gactnew.c, src/gactnew.h |
| `0x4018f0` | `anitex_create_4018F0` | 108 | game | `anitex_create` | src/rani.c, src/rani.h |
| `0x401960` | `img32_rle_401960` | 330 | game | `img32_rle` | src/image.c, src/image.h |
| `0x401ab0` | `img16_rle_401AB0` | 340 | game | `img16_rle` | src/image.c, src/image.h |
| `0x401cd0` | `ani_get_401CD0` | 443 | game | `ani_get` | src/ani.c, src/ani.h |
| `0x401e90` | `AnimObj__Load_401E90` | 94 | game | `aso_load` | src/gactnew.c, src/gactnew.h |
| `0x401ef0` | `anitex_upload_401EF0` | 432 | game | `anitex_upload` | src/rani.c, src/rani.h |
| `0x4020a0` | `sub_4020A0` | 182 | game | `aso_get` | src/gplstate.c, src/gplstate.h |
| `0x402160` | `CArchive20__FindEntry_402160` | 53 | game | `mot_entry` | src/gmotion.c, src/gmotion.h |
| `0x4021b0` | `ShiftVal_4021B0` | 20 | game | `mot_shift` | src/gmotion.c, src/gmotion.h |
| `0x402220` | `CWaveData__GetPtr_402220` | 31 | game | `mot_flag` | src/gmotion.c, src/gmotion.h |
| `0x402240` | `CSubData__InitFieldA0_402240` | 34 | game | `chan_clear` | src/gmotion.c, src/gmotion.h |
| `0x402320` | `LightCameraObj__SetVectors_402320` | 91 | game | `act_blend` | src/gmotion.c, src/gmotion.h |
| `0x402390` | `ChannelMgr__ReleaseChannels_402390` | 47 | game | `chan_release` | src/gactnew.c, src/gactnew.h |
| `0x4023c0` | `ChannelSubObj__sub_4023C0` | 96 | game | `chan_bias` | src/gactdraw.c, src/gactdraw.h |
| `0x402460` | `FastSqrt_402460` | 63 | game | `actor_sqrt` | src/gactmove.c, src/gactmove.h |
| `0x4024a0` | `ChannelSubObj__UpdateSprite_4024A0` | 232 | game | `chan_upload` | src/gactdraw.c, src/gactdraw.h |
| `0x4025b0` | `ChannelSubObj__BuildVertices_4025B0` | 319 | game | `chan_quad` | src/gactdraw.c, src/gactdraw.h |
| `0x402930` | `ChannelSubObj__SetState_402930` | 66 | game | `chan_set` | src/gai.c, src/gai.h |
| `0x402980` | `sub_402980` | 2175 | game | `mot_frames` | src/gmotion.c, src/gmotion.h |
| `0x4033e0` | `EntityController__UpdateEntity_4033E0` | 91 | game | `mot_take_off` | src/gmotion.c, src/gmotion.h |
| `0x403440` | `SetFlag494_403440` | 23 | game | `mot_dust` | src/gmotion.c, src/gmotion.h |
| `0x403460` | `Entity__UpdateTargeting_403460` | 198 | game | `mot_attack` | src/gmotion.c, src/gmotion.h |
| `0x403530` | `Entity__UpdateInteraction_403530` | 172 | game | `mot_fx_a` | src/gmotion.c, src/gmotion.h |
| `0x4035e0` | `Entity__RotateCoordinates_4035E0` | 115 | game | `mot_fx_b` | src/gmotion.c, src/gmotion.h |
| `0x403680` | `ItemQueue__Alloc_403680` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x403770` | `ItemQueue__MoveToOther_403770` | 100 | game | `pool_free` | src/gobj.c |
| `0x403940` | `vec3_length_403940` | 93 | game | `vec3_length` | src/rgoxx.c, src/rgoxx.h |
| `0x4039a0` | `vec3_normalize_4039A0` | 98 | game | `vec3_normalize` | src/rgoxx.c, src/rgoxx.h |
| `0x403a60` | `ForwardToHandler_403A60` | 16 | game |  | src/gboss1.c, src/gboss1.h |
| `0x403a70` | `ChannelSubObj__SetDirection_403A70` | 159 | game | `chan_face` | src/gactdraw.c, src/gactdraw.h |
| `0x403b10` | `ChannelSubObj__ProcessEntry_403B10` | 260 | game | `chan_motion` | src/gai.c, src/gai.h |
| `0x403c40` | `sub_403C40` | 94 | game | `mot_push` | src/gmotion.c, src/gmotion.h |
| `0x403ca0` | `Entity__UpdateOrbitOffset_403CA0` | 542 | game | `mot_effect` | src/gmotobj.c, src/gmotobj.h |
| `0x403ec0` | `Entity__UpdateSpriteFacing_403EC0` | 112 | game | `mot_se` | src/gmotion.c, src/gmotion.h |
| `0x403f30` | `sub_403F30` | 402 | game | `mot_shot` | src/gmotobj.c, src/gmotobj.h |
| `0x4040d0` | `Entity__ScaleSpriteFromArchive_4040D0` | 492 | game | `spr_point` | src/gxx21.c, src/gxx21.h |
| `0x4042c0` | `ChannelSubObj__InitAnimation_4042C0` | 509 | game | `chan_init` | src/gactnew.c, src/gactnew.h |
| `0x4044c0` | `Entity__CreateByType_4044C0` | 716 | game | `mot_object` | src/gmotobj.c, src/gmotobj.h |
| `0x404790` | `sub_404790` | 4815 | game | `mot_step` | src/gmotion.c, src/gmotion.h |
| `0x405d30` | `sub_405D30` | 338 | game | `mot_start` | src/gmotion.c, src/gmotion.h |
| `0x406150` | `InitNetworkAddress_406150` | 47 | game |  | src/gsstp.c, src/gsstp.h |
| `0x406210` | `Network_SetConnectionState_406210` | 89 | game |  | src/gboot.c, src/gboot.h |
| `0x406270` | `ParseCommandLine_406270` | 275 | game | `cmdline_parse` | src/gboot.c, src/gboot.h |
| `0x406670` | `CheckWindowsVersion_406670` | 213 | game | `os_at_least` | src/gplatform.c, src/gplatform.h |
| `0x406760` | `fpu_setup_406760` | 70 | game | `fpu_setup` | src/gload.c, src/gload.h |
| `0x4067b0` | `IME_InitContext_4067B0` | 144 | game | `ime_attach` | src/gboot.c, src/gboot.h |
| `0x406840` | `sub_406840` | 80 | game | `ime_disable` | src/gboot.c, src/gboot.h |
| `0x406890` | `sub_406890` | 67 | game | `ini_path` | src/gcredits.c, src/gcredits.h, src/gscrini.c, src/gscrini.h |
| `0x4068e0` | `LoadEngineConfigFromIni_4068E0` | 118 | game | `engine_ini` | src/gapp.c, src/gapp.h |
| `0x406960` | `sub_406960` | 2466 | game | `engine_config` | src/gengine.c, src/gengine.h, src/rdevice.h |
| `0x407310` | `sub_407310` | 313 | game |  | src/gsstp.c, src/gsstp.h |
| `0x407690` | `Input_TranslateNumpadKey_407690` | 238 | game | `numpad_key` | src/gwndproc.c, src/gwndproc.h |
| `0x4078d0` | `D3D_BeginScene_4078D0` | 17 | game | `d3d_begin` | src/gapp.c, src/gapp.h |
| `0x4078f0` | `D3D_EndScene_4078F0` | 17 | game | `d3d_end` | src/gapp.c, src/gapp.h |
| `0x407910` | `D3D_Present_407910` | 27 | game | `d3d_present` | src/gapp.c, src/gapp.h |
| `0x407930` | `sub_407930` | 29 | game | `input_cursor_clear` | src/gwndproc.c, src/gwndproc.h |
| `0x407c70` | `sub_407C70` | 1292 | game | `game_config` | src/gboot.c, src/gboot.h |
| `0x408180` | `InitPlatformAndTitle_408180` | 828 | game | `platform_startup` | src/gplatform.c, src/gplatform.h |
| `0x4084c0` | `SaveGameConfigToIni_4084C0` | 497 | game |  | src/gquit.c, src/gquit.h |
| `0x4086c0` | `sub_4086C0` | 91 | game |  | src/gquit.c, src/gquit.h |
| `0x408720` | `set_active_408720` | 248 | game | `app_set_active` | src/gwndproc.c, src/gwndproc.h |
| `0x408820` | `wndproc_408820` | 1039 | game | `wndproc` | src/gwndproc.c, src/gwndproc.h |
| `0x408e90` | `std__allocator_char___allocate_408E90` | 66 | game |  | src/ginifile.c, src/ginifile.h |
| `0x408f40` | `std__string___Copy_408F40` | 676 | game | `app_window` | src/gapp.c, src/gapp.h |
| `0x409250` | `sub_409250` | 105 | game |  | src/gminit.c, src/gminit.h |
| `0x409440` | `std__string___Grow_409440` | 332 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4095c0` | `__0___Vector_val_UItem56_447b__V__allocator_UItem56_447b___std___std__IAE_V__allocator_UItem56_447b___1__Z_4095C0` | 85 | game |  | src/gminit.c, src/gminit.h |
| `0x409620` | `MyString__Tidy_409620` | 38 | game |  | src/ginifile.c, src/ginifile.h |
| `0x409710` | `Item56___Item56_409710` | 135 | game |  | src/ginifile.c |
| `0x409860` | `std__string__assign_409860` | 109 | game |  | src/gteardown.c, src/gteardown.h |
| `0x4098d0` | `std__string__assign_substr_4098D0` | 218 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4099b0` | `std__string__assign_buffer_4099B0` | 214 | game |  | src/ginifile.c, src/ginifile.h |
| `0x409e50` | `DestroyItem56_cdecl_409E50` | 33 | game |  | src/ginifile.c |
| `0x409f00` | `__0__vector_UItem56_447b__V__allocator_UItem56_447b___std___std__QAE_XZ_409F00` | 98 | game |  | src/gminit.c, src/gminit.h |
| `0x409f70` | `DestroyItem56_stdcall_409F70` | 35 | game |  | src/ginifile.c |
| `0x409ff0` | `VecItem56__Tidy_409FF0` | 70 | game |  | src/ginifile.c |
| `0x40a040` | `VecItem56___VecItem56_40A040` | 89 | game |  | src/ginifile.c |
| `0x40a0a0` | `CompositeItem___CompositeItem_40A0A0` | 117 | game |  | src/ginifile.c |
| `0x40a160` | `DestroyElem52_cdecl_40A160` | 33 | game |  | src/ginifile.c |
| `0x40a1f0` | `VecElem52__Tidy_40A1F0` | 70 | game |  | src/ginifile.c |
| `0x40a240` | `VecElem52___VecElem52_40A240` | 89 | game |  | src/ginifile.c |
| `0x40a2a0` | `CompositeElem52___CompositeElem52_40A2A0` | 117 | game | `gini_free` | src/ginifile.c, src/ginifile.h |
| `0x40a320` | `app_init_40A320` | 1274 | game | `app_init` | src/gapp.c, src/gapp.h |
| `0x40a820` | `sub_40A820` | 547 | game |  | src/gquit.c, src/gquit.h |
| `0x40aa50` | `app_main_40AA50` | 377 | game | `app_main` | src/gapp.c, src/gapp.h, src/rterror.h |
| `0x40abd0` | `sub_40ABD0` | 16 | game | `app_main_try` | src/gapp.c, src/gapp.h |
| `0x40abe0` | `WinMain_40ABE0` | 195 | game | `app_winmain` | src/gapp.c, src/gapp.h |
| `0x40ad10` | `sub_40AD10` | 15 | game | `gd_post_init` | src/gdevice.c, src/gdevice.h |
| `0x40ad20` | `sub_40AD20` | 15 | game |  | src/gquit.c, src/gquit.h |
| `0x40ad60` | `sub_40AD60` | 14 | game |  | src/gframe.c |
| `0x40ae20` | `sub_40AE20` | 11 | game | `reset_request` | src/gwndproc.c, src/gwndproc.h |
| `0x40ae30` | `sub_40AE30` | 92 | game | `gd_reset` | src/gdevice.c, src/gdevice.h |
| `0x40ae90` | `pump_frame_40AE90` | 515 | game | `pump_frame` | src/gframe.c, src/gframe.h |
| `0x40b0a0` | `pump_40B0A0` | 171 | game | `app_pump` | src/gapp.c, src/gapp.h |
| `0x40b180` | `ChannelObj__SetParam0_40B180` | 29 | game | `top_set0` | src/gmisc.c, src/gmisc.h |
| `0x40b1a0` | `ChannelObj__SetParam1_40B1A0` | 30 | game | `sh_top_set` | src/gshopu.c, src/gshopu.h |
| `0x40b1f0` | `sub_40B1F0` | 1812 | game | `rm_menu_frame` | src/gmlist.c, src/gmlist.h |
| `0x40b910` | `ChannelObj__Draw2_40B910` | 765 | game | `sh_top_update` | src/gshopu.c, src/gshopu.h |
| `0x40bce0` | `timer_hold_40BCE0` | 27 | game |  | src/gframe.c, src/gframe.h |
| `0x40bd00` | `timer_release_40BD00` | 27 | game |  | src/gframe.c, src/gframe.h |
| `0x40bd20` | `credits_draw_40BD20` | 39 | game | `credits_draw` | src/rcredits.c, src/rcredits.h |
| `0x40bda0` | `sub_40BDA0` | 539 | game | `credits_end` | src/gcredits.c, src/gcredits.h |
| `0x40bfc0` | `sub_40BFC0` | 170 | game | `credits_update` | src/gmovie.c, src/gmovie.h |
| `0x40c070` | `SoundTimer_Callback_40C070` | 68 | game | `credits_tick` | src/gcredits.c, src/gcredits.h |
| `0x40c0c0` | `sub_40C0C0` | 486 | game | `credits_start` | src/gcredits.c, src/gcredits.h |
| `0x40c2b0` | `sub_40C2B0` | 121 | game | `game_cleared` | src/gscr_sys.c, src/gscr_sys.h |
| `0x40c3d0` | `CEmprAnimeCtrl__CEmprAnimeCtrl_40C3D0` | 75 | game | `sh_uresult_ctor` | src/gminit.c, src/gminit.h |
| `0x40c490` | `Image32__Image32_40C490` | 96 | game | `img32_init` | src/gmovie.c, src/gmovie.h |
| `0x40c4f0` | `Image16__Image16_40C4F0` | 96 | game | `img16_init` | src/gmovie.c, src/gmovie.h |
| `0x40c550` | `crandom_reload_40C550` | 670 | game | `crandom_reload` | src/crandom.c, src/crandom.h |
| `0x40c7f0` | `CEmprAnimeCtrl__UpdateTexture_40C7F0` | 674 | game | `sh_ures_frame` | src/gshopu.c, src/gshopu.h |
| `0x40caa0` | `CEmprAnimeCtrl__StopChannels_40CAA0` | 71 | game | `sh_ures_free` | src/gshopu.c, src/gshopu.h |
| `0x40caf0` | `CEmprAnimeCtrl__Reset_40CAF0` | 303 | game | `sh_uresult_reset` | src/gshopu.c, src/gshopu.h |
| `0x40cc20` | `sh_uresult_40CC20` | 810 | game | `sh_uresult` | src/rshop.c, src/rshop.h |
| `0x40cf50` | `crandom_next_40CF50` | 75 | game |  | src/crandom.c, src/crandom.h |
| `0x40cfa0` | `sub_40CFA0` | 76 | game | `random_u15` | src/crandom.c, src/crandom.h |
| `0x40cff0` | `sub_40CFF0` | 1190 | game | `sh_uresult_update` | src/gshopu.c, src/gshopu.h |
| `0x40d570` | `ChannelObj2__Update_40D570` | 67 | game | `sh_upanel` | src/rshop.c, src/rshop.h |
| `0x40d5c0` | `T40D5C0__Init_40D5C0` | 59 | game | `sh_upanel_ctor` | src/gminit.c, src/gminit.h |
| `0x40d600` | `ChannelObj2__Reset_40D600` | 371 | game | `sh_ures_reset` | src/rshop.c, src/rshop.h |
| `0x40d780` | `ChannelObj2__Draw_40D780` | 1210 | game | `sh_upanel_update` | src/gshopu.c, src/gshopu.h |
| `0x40dc50` | `ChannelObj2__sub_40DC50` | 86 | game | `sh_upanel_rect` | src/gshopu.c, src/gshopu.h |
| `0x40dcd0` | `ChannelBoundsObj__Reset_40DCD0` | 1247 | game | `sh_upgrade_reset` | src/gshopu.c, src/gshopu.h |
| `0x40e1b0` | `T40E1B0__Init_40E1B0` | 155 | game | `sh_upgrade_ctor` | src/gminit.c, src/gminit.h |
| `0x40e250` | `sub_40E250` | 1853 | game | `sh_upgrade_update` | src/gshopu.c, src/gshopu.h |
| `0x40e9b0` | `sh_upgrade_40E9B0` | 955 | game | `sh_upgrade` | src/rshop.c, src/rshop.h |
| `0x40ed70` | `ChannelBoundsObj__GetBounds_40ED70` | 80 | game | `sh_upgrade_rect` | src/gshopu.c, src/gshopu.h |
| `0x40ee70` | `ChannelObj3__Update_40EE70` | 67 | game | `rm_panel_2rows` | src/rmenu.c, src/rmenu.h |
| `0x40eec0` | `T40EEC0__Init_40EEC0` | 59 | game | `rm_panel2_ctor` | src/gminit.c, src/gminit.h |
| `0x40ef00` | `ChannelObj3__Reset_40EF00` | 397 | game | `rm_panel2_reset` | src/gmlist.c, src/gmlist.h |
| `0x40f090` | `ChannelObj3__Draw_40F090` | 1226 | game | `rm_panel2_update` | src/gmlist.c, src/gmlist.h |
| `0x40f570` | `ChannelObj3__sub_40F570` | 86 | game | `rm_panel2_rect` | src/gmlist.c, src/gmlist.h |
| `0x40f680` | `ChannelObj4__Update_40F680` | 67 | game | `rm_panel_3rows_a` | src/rmenu.c, src/rmenu.h |
| `0x40f6d0` | `T40F6D0__Init_40F6D0` | 59 | game | `rm_panel3a_ctor` | src/gminit.c, src/gminit.h |
| `0x40f710` | `ChannelObj4__Reset_40F710` | 443 | game | `rm_panel3a_reset` | src/gmlist.c, src/gmlist.h |
| `0x40f8d0` | `ChannelObj4__Draw_40F8D0` | 1386 | game | `rm_panel3a_update` | src/gmlist.c, src/gmlist.h |
| `0x40fe50` | `ChannelObj4__sub_40FE50` | 86 | game | `rm_panel3a_rect` | src/gmlist.c, src/gmlist.h |
| `0x40ff60` | `ChannelObj5__Update_40FF60` | 67 | game | `rm_panel_3rows_b` | src/rmenu.c, src/rmenu.h |
| `0x40ffb0` | `T40FFB0__Init_40FFB0` | 59 | game | `rm_panel3b_ctor` | src/gminit.c, src/gminit.h |
| `0x40fff0` | `ChannelObj5__Reset_40FFF0` | 443 | game | `rm_panel3b_reset` | src/gmlist.c, src/gmlist.h |
| `0x4101b0` | `ChannelObj5__Draw_4101B0` | 1290 | game | `rm_panel3b_update` | src/gmlist.c, src/gmlist.h |
| `0x4106d0` | `ChannelObj5__sub_4106D0` | 86 | game | `rm_panel3b_rect` | src/gmlist.c, src/gmlist.h |
| `0x410760` | `sub_410760` | 124 | game | `rm_flags_warp` | src/gmlist.c, src/gmlist.h |
| `0x4107e0` | `rm_flag_group_4107E0` | 203 | game | `rm_flag_group` | src/rmenu.c, src/rmenu.h |
| `0x410980` | `rm_flags_panel_410980` | 562 | game | `rm_flags_panel` | src/rmenu.c, src/rmenu.h |
| `0x410be0` | `sub_410BE0` | 235 | game | `rm_flags_ctor` | src/gminit.c, src/gminit.h |
| `0x410cd0` | `sub_410CD0` | 3078 | game | `rm_flags_reset` | src/gmlist.c, src/gmlist.h |
| `0x4118e0` | `MapObject43C__StopChannel_4118E0` | 36 | game | `rm_flags_release` | src/gmlist.c, src/gmlist.h |
| `0x411910` | `sub_411910` | 4571 | game | `rm_flags_update` | src/gmlist.c, src/gmlist.h |
| `0x412b30` | `ChannelObj7__sub_412B30` | 86 | game | `rm_flags_rect` | src/gmlist.c, src/gmlist.h |
| `0x412b90` | `ChannelObj7__sub_412B90` | 247 | game | `rm_grid20_tint` | src/gmgrid.c, src/gmgrid.h |
| `0x412c90` | `ChannelObj7__Update_412C90` | 110 | game | `rm_grid20` | src/rmenu.c, src/rmenu.h |
| `0x412d00` | `T412D00__Init_412D00` | 120 | game | `rm_grid20_ctor` | src/gminit.c, src/gminit.h |
| `0x412d80` | `ChannelObj7__Draw_412D80` | 907 | game | `rm_grid20_reset` | src/gmgrid.c, src/gmgrid.h |
| `0x413110` | `sub_413110` | 1585 | game | `rm_grid20_update` | src/gmgrid.c, src/gmgrid.h |
| `0x413760` | `ChannelObj8__sub_413760` | 91 | game | `rm_grid20_cursor` | src/gmgrid.c, src/gmgrid.h |
| `0x4137c0` | `ChannelObj8__sub_4137C0` | 244 | game | `rm_cgrid12_tint` | src/gmgrid.c, src/gmgrid.h |
| `0x4138c0` | `T4138C0__Init_4138C0` | 106 | game | `rm_cgrid12_ctor` | src/gminit.c, src/gminit.h |
| `0x413930` | `ChannelObj8__Draw_413930` | 854 | game | `rm_cgrid12_reset` | src/gmgrid.c, src/gmgrid.h |
| `0x413c90` | `sub_413C90` | 1548 | game | `rm_cgrid12_update` | src/gmgrid.c, src/gmgrid.h |
| `0x4142b0` | `rm_cgrid12_4142B0` | 411 | game | `rm_cgrid12` | src/rmenu.c, src/rmenu.h |
| `0x414450` | `ChannelObj8__sub_414450` | 89 | game | `rm_cgrid12_cursor` | src/gmgrid.c, src/gmgrid.h |
| `0x4144b0` | `ChannelObj8__sub_4144B0` | 210 | game | `rm_grid9_tint` | src/gmgrid.c, src/gmgrid.h |
| `0x414590` | `ChannelObj8__Update_414590` | 91 | game | `rm_grid9` | src/rmenu.c, src/rmenu.h |
| `0x4145f0` | `T4145F0__Init_4145F0` | 127 | game | `rm_grid9_ctor` | src/gminit.c, src/gminit.h |
| `0x414670` | `sub_414670` | 1042 | game | `rm_grid9_reset` | src/gmgrid.c, src/gmgrid.h |
| `0x414a90` | `sub_414A90` | 1549 | game | `rm_grid9_update` | src/gmgrid.c, src/gmgrid.h |
| `0x4150c0` | `ChannelObj9__sub_4150C0` | 89 | game | `rm_grid9_cursor` | src/gmgrid.c, src/gmgrid.h |
| `0x415120` | `ChannelObj9__sub_415120` | 210 | game | `rm_grid8_tint` | src/gmgrid.c, src/gmgrid.h |
| `0x415200` | `ChannelObj9__Update_415200` | 91 | game | `rm_grid8` | src/rmenu.c, src/rmenu.h |
| `0x415260` | `T415260__Init_415260` | 127 | game | `rm_grid8_ctor` | src/gminit.c, src/gminit.h |
| `0x4152e0` | `sub_4152E0` | 994 | game | `rm_grid8_reset` | src/gmgrid.c, src/gmgrid.h |
| `0x4156d0` | `ChannelObj9__Draw_4156D0` | 1490 | game | `rm_grid8_update` | src/gmgrid.c, src/gmgrid.h |
| `0x415cc0` | `ChannelObj10__sub_415CC0` | 89 | game | `rm_grid8_cursor` | src/gmgrid.c, src/gmgrid.h |
| `0x415d20` | `ChannelObj10__sub_415D20` | 126 | game | `rm_grid15_tint` | src/gmgrid.c, src/gmgrid.h |
| `0x415da0` | `sub_415DA0` | 669 | game | `rm_grid15_tint_sel` | src/gmgrid.c, src/gmgrid.h |
| `0x416040` | `ChannelObj10__Update_416040` | 110 | game | `rm_grid15` | src/rmenu.c, src/rmenu.h |
| `0x4160b0` | `T4160B0__Init_4160B0` | 120 | game | `rm_grid15_ctor` | src/gminit.c, src/gminit.h |
| `0x416130` | `sub_416130` | 846 | game | `rm_grid15_reset` | src/gmgrid.c, src/gmgrid.h |
| `0x416480` | `ChannelObj10__Draw_416480` | 1362 | game | `rm_grid15_update` | src/gmgrid.c, src/gmgrid.h |
| `0x4169f0` | `ChannelObj10__sub_4169F0` | 91 | game | `rm_grid15_cursor` | src/gmgrid.c, src/gmgrid.h |
| `0x416a50` | `T416A50__T416A50` | 84 | game | `rm_infobar_ctor` | src/gminit.c, src/gminit.h |
| `0x416ab0` | `MapObjectA68__sub_416AB0` | 221 | game | `infobar_reset` | src/gmovie.c, src/gmovie.h |
| `0x416b90` | `MapObjectA68__sub_416B90` | 221 | game | `sh_infobar_reset` | src/gshop.c, src/gshop.h |
| `0x416c70` | `MapObjectA68__sub_416C70` | 221 | game | `sh_icon_reset` | src/rshop.c, src/rshop.h |
| `0x416da0` | `rs_color_mul_416DA0` | 385 | game | `rs_color_mul` | src/rsprite.c, src/rsprite.h |
| `0x416f30` | `MapObjectA68__StopChannel_416F30` | 32 | game | `infobar_tex_free` | src/gdtor.c, src/gdtor.h |
| `0x416f50` | `sub_416F50` | 687 | game | `rm_infobar_item` | src/gmitem.c, src/gmitem.h |
| `0x417200` | `rm_infobar_draw_417200` | 868 | game | `rm_infobar_draw` | src/rmenu.c, src/rmenu.h |
| `0x417570` | `sub_417570` | 517 | game | `rm_infobar_update` | src/gmpanel.c, src/gmpanel.h |
| `0x4177e0` | `sub_4177E0` | 405 | game | `sh_infobar` | src/gshop.c, src/gshop.h |
| `0x417a90` | `sub_417A90` | 150 | game | `rm_cgrid32_ctor` | src/gminit.c, src/gminit.h |
| `0x417b30` | `sub_417B30` | 1986 | game | `rm_cgrid32_reset` | src/gmlist.c, src/gmlist.h |
| `0x418300` | `sub_418300` | 3123 | game | `rm_cgrid32_update` | src/gmlist.c, src/gmlist.h |
| `0x418f60` | `rm_cgrid32_418F60` | 466 | game | `rm_cgrid32` | src/rmenu.c, src/rmenu.h |
| `0x419140` | `sub_419140` | 104 | game | `rm_cgrid32_rect` | src/gmlist.c, src/gmlist.h |
| `0x419280` | `T419280__Init_419280` | 150 | game | `rm_cgrid24_ctor` | src/gminit.c, src/gminit.h |
| `0x419320` | `sub_419320` | 2040 | game | `rm_cgrid24_reset` | src/gmlist.c, src/gmlist.h |
| `0x419b20` | `sub_419B20` | 3189 | game | `rm_cgrid24_update` | src/gmlist.c, src/gmlist.h |
| `0x41a7d0` | `rm_cgrid24_41A7D0` | 482 | game | `rm_cgrid24` | src/rmenu.c, src/rmenu.h |
| `0x41a9c0` | `sub_41A9C0` | 104 | game | `rm_cgrid24_rect` | src/gmlist.c, src/gmlist.h |
| `0x41ab30` | `rm_gauge_41AB30` | 73 | game | `rm_gauge` | src/rmenu.c, src/rmenu.h |
| `0x41ab80` | `ChannelObj11__ChannelObj11_41AB80` | 59 | game | `rm_gauge_ctor` | src/gminit.c, src/gminit.h |
| `0x41abc0` | `ChannelObj11__Reset_41ABC0` | 719 | game | `rm_pick_reset` | src/gmitem.c, src/gmitem.h |
| `0x41aea0` | `sub_41AEA0` | 1122 | game | `rm_pick_update` | src/gmitem.c, src/gmitem.h |
| `0x41b340` | `rm_status_41B340` | 143 | game | `rm_status` | src/rmenu.c, src/rmenu.h |
| `0x41b430` | `T41B430__Init_41B430` | 161 | game | `rm_status_ctor` | src/gminit.c, src/gminit.h |
| `0x41b4e0` | `ChannelObj12__Reset_41B4E0` | 1119 | game | `rm_status_reset` | src/gmitem.c, src/gmitem.h |
| `0x41b940` | `ChannelObj12__Draw_41B940` | 1439 | game | `rm_status_update` | src/gmpanel.c, src/gmpanel.h |
| `0x41bf20` | `sub_41BF20` | 381 | game | `rm_status_rect` | src/gmpanel.c, src/gmpanel.h |
| `0x41c0f0` | `sub_41C0F0` | 481 | game | `sh_stats_reset` | src/gshop.c, src/gshop.h |
| `0x41c330` | `rm_stats_panel_41C330` | 2925 | game | `rm_stats_panel` | src/rmenu.c, src/rmenu.h |
| `0x41cea0` | `rm_stats_preview_41CEA0` | 443 | game | `rm_stats_preview` | src/rmenu.c, src/rmenu.h |
| `0x41d080` | `rm_stats_preview_equip_41D080` | 200 | game | `rm_stats_preview_equip` | src/rmenu.c, src/rmenu.h |
| `0x41d1a0` | `Obj41D1A0__FormatName_41D1A0` | 37 | game | `rm_save_name` | src/gmpanel.c, src/gmpanel.h |
| `0x41d2a0` | `T41D2A0__Init_41D2A0` | 88 | game | `rm_saves_ctor` | src/gminit.c, src/gminit.h |
| `0x41d300` | `sub_41D300` | 1012 | game | `rm_saves_reset` | src/gmpanel.c, src/gmpanel.h |
| `0x41d700` | `rm_save_list_41D700` | 1312 | game | `rm_save_list` | src/rmenu.c, src/rmenu.h |
| `0x41dc20` | `sub_41DC20` | 2267 | game | `rm_saves_update` | src/gmpanel.c, src/gmpanel.h |
| `0x41e510` | `Obj41E510__GetVec4_41E510` | 56 | game | `rm_save_rect` | src/gmpanel.c, src/gmpanel.h |
| `0x41e550` | `rm_tabs_41E550` | 140 | game | `rm_tabs` | src/rmenu.c, src/rmenu.h |
| `0x41e5e0` | `T41E5E0__Init_41E5E0` | 107 | game | `rm_tabs_ctor` | src/gminit.c, src/gminit.h |
| `0x41e650` | `sub_41E650` | 1298 | game | `rm_tabs_reset` | src/gmpanel.c, src/gmpanel.h |
| `0x41eb70` | `sub_41EB70` | 1590 | game | `rm_tabs_update` | src/gmpanel.c, src/gmpanel.h |
| `0x41f1d0` | `ChannelObj_174__GetVector_41F1D0` | 48 | game | `rm_tabs_rect` | src/gmpanel.c, src/gmpanel.h |
| `0x41f200` | `ChannelObj_174__Reset_41F200` | 26 | game | `rm_pair_ctor` | src/gminit.c, src/gminit.h |
| `0x41f220` | `ChannelObj_174__SetState_41F220` | 232 | game | `rm_slider_set` | src/gmitem.c, src/gmitem.h |
| `0x41f310` | `rm_pair_41F310` | 23 | game | `rm_pair` | src/rmenu.c, src/rmenu.h |
| `0x41f340` | `ChannelObj_174__Draw_41F340` | 670 | game | `rm_slider_update` | src/gmpanel.c, src/gmpanel.h |
| `0x41f5e0` | `ChannelObj_174__ExecuteAction_41F5E0` | 225 | game | `rm_slider_default` | src/gmpanel.c, src/gmpanel.h |
| `0x41f710` | `fsin_41F710` | 9 | game |  | src/gxxnew.c |
| `0x41f720` | `fcos_41F720` | 9 | game |  | src/gxxnew.c |
| `0x41f810` | `Vec3NormalizeXZ_41F810` | 143 | game | `vec_xz_unit` | src/genemy_c.c, src/genemy_c.h |
| `0x41f8a0` | `sub_41F8A0` | 547 | game | `aim_turn` | src/gaim.c, src/gaim.h |
| `0x41fad0` | `sub_41FAD0` | 457 | game | `mat_aim` | src/gxxnew.c, src/gxxnew.h |
| `0x41fdc0` | `sub_41FDC0` | 642 | game | `aim_throw` | src/gaim.c, src/gaim.h |
| `0x420050` | `MatrixRotationY_420050` | 114 | game |  | src/gxx17.c, src/gxx17.h |
| `0x4200d0` | `MatrixRotationAxis_4200D0` | 236 | game |  | src/gboss7.c, src/gboss7.h |
| `0x4201c0` | `ChannelObj420__sub_4201C0` | 269 | game | `sh_qty_tint` | src/gshopp.c, src/gshopp.h |
| `0x4202d0` | `T4202D0__Init_4202D0` | 88 | game | `sh_qty_ctor` | src/gminit.c, src/gminit.h |
| `0x420330` | `ChannelObj420__Reset_420330` | 496 | game | `sh_qty_reset` | src/gshopp.c, src/gshopp.h |
| `0x420520` | `sub_420520` | 2146 | game | `sh_qty_update` | src/gshopp.c, src/gshopp.h |
| `0x420da0` | `sh_qty_420DA0` | 603 | game | `sh_qty` | src/rshop.c, src/rshop.h |
| `0x4210b0` | `Obj4210B0__Update_4210B0` | 67 | game | `sh_panel2` | src/rshop.c, src/rshop.h |
| `0x421100` | `Obj421100__GetVec4_421100` | 42 | game | `sh_panel2_cursor` | src/gshopp.c, src/gshopp.h |
| `0x421130` | `T421130__Init_421130` | 59 | game | `sh_panel2_ctor` | src/gminit.c, src/gminit.h |
| `0x421170` | `sub_421170` | 329 | game | `sh_panel2_reset` | src/gshopp.c, src/gshopp.h |
| `0x4212c0` | `sub_4212C0` | 1626 | game | `sh_panel2_update` | src/gshopp.c, src/gshopp.h |
| `0x421930` | `sub_421930` | 356 | game | `sh_list_tint` | src/gshopp.c, src/gshopp.h |
| `0x421aa0` | `T421AA0__Init_421AA0` | 121 | game | `sh_list_ctor` | src/gminit.c, src/gminit.h |
| `0x421b20` | `sub_421B20` | 964 | game | `sh_list_reset` | src/gshopp.c, src/gshopp.h |
| `0x421ef0` | `sh_list_421EF0` | 661 | game | `sh_list` | src/rshop.c, src/rshop.h |
| `0x422190` | `sub_422190` | 1493 | game | `sh_list_update` | src/gshopp.c, src/gshopp.h |
| `0x422840` | `Obj422840__GetVec4_422840` | 42 | game | `sh_cgrid12_cursor` | src/gshopp.c, src/gshopp.h |
| `0x422880` | `sub_422880` | 66 | game | `sh_cgrid12_ctor` | src/gminit.c, src/gminit.h |
| `0x4228d0` | `sub_4228D0` | 500 | game | `sh_cgrid12_reset` | src/gshopp.c, src/gshopp.h |
| `0x422ad0` | `sub_422AD0` | 1543 | game | `sh_cgrid12_update` | src/gshopp.c, src/gshopp.h |
| `0x4230e0` | `sub_4230E0` | 328 | game | `sh_cgrid12` | src/rshop.c, src/rshop.h |
| `0x4232e0` | `Obj4232E0__GetVec4_4232E0` | 42 | game | `sh_cgrid4_rect` | src/gshopu.c, src/gshopu.h |
| `0x423310` | `T423310__Init_423310` | 66 | game | `sh_cgrid4_ctor` | src/gminit.c, src/gminit.h |
| `0x423360` | `sub_423360` | 500 | game | `sh_cgrid4_reset` | src/gshopu.c, src/gshopu.h |
| `0x423560` | `sub_423560` | 1543 | game | `sh_cgrid4_update` | src/gshopu.c, src/gshopu.h |
| `0x423b70` | `sub_423B70` | 328 | game | `sh_cgrid4` | src/rshop.c, src/rshop.h |
| `0x423cc0` | `sub_423CC0` | 587 | game | `sh_panel_reset` | src/gshopu.c, src/gshopu.h |
| `0x423f10` | `sub_423F10` | 1222 | game | `sh_panel_update` | src/gshopu.c, src/gshopu.h |
| `0x4243f0` | `sh_panel_4243F0` | 100 | game | `sh_panel` | src/rshop.c, src/rshop.h |
| `0x424460` | `Obj424460__GetVec4_424460` | 42 | game | `sh_panel_rect` | src/gshopu.c, src/gshopu.h |
| `0x424490` | `T424490__Init_424490` | 83 | game | `sh_panel_ctor` | src/gminit.c, src/gminit.h |
| `0x424500` | `sub_424500` | 173 | game | `sh_chantext_init` | src/gshopu.c, src/gshopu.h, src/ysf/sprite.c |
| `0x4245b0` | `ChannelCleanup_4245B0` | 31 | game | `chan_text_free` | src/gdtor.c, src/gdtor.h |
| `0x4245d0` | `rs_channel_reset_4245D0` | 92 | game | `rs_channel_reset` | src/rsprite.c, src/rsprite.h |
| `0x424630` | `rs_channel_rect_424630` | 62 | game | `rs_channel_rect` | src/rsprite.c, src/rsprite.h |
| `0x424670` | `_sub_424670_Channel172__QAEXMMMMMMHH_Z_424670` | 106 | game | `rs_channel_target` | src/rsprite.c, src/rsprite.h |
| `0x4246e0` | `Channel172__AddOffset_4246E0` | 85 | game | `rs_channel_offset` | src/rsprite.c, src/rsprite.h |
| `0x424740` | `Channel172__AddOffsetAndDispatch_424740` | 115 | game | `rs_channel_retarget` | src/rsprite.c, src/rsprite.h |
| `0x4247c0` | `rs_channel_colors_4247C0` | 23 | game | `rs_channel_colors` | src/rsprite.c, src/rsprite.h |
| `0x4247e0` | `rs_channel_fade_4247E0` | 24 | game | `rs_channel_fade` | src/rsprite.c, src/rsprite.h |
| `0x424800` | `Channel172__sub_424800` | 48 | game | `rs_channel_blink` | src/rsprite.c, src/rsprite.h |
| `0x424830` | `Channel172__sub_424830` | 48 | game | `rs_channel_flash` | src/rsprite.c, src/rsprite.h |
| `0x424860` | `rs_channel_uv_424860` | 31 | game | `rs_channel_uv` | src/rsprite.c, src/rsprite.h |
| `0x424880` | `rs_channel_tex_id_424880` | 32 | game | `rs_channel_tex_id` | src/rsprite.c, src/rsprite.h |
| `0x4248a0` | `Channel172__sub_4248A0` | 10 | game | `rs_channel_tex` | src/rsprite.c, src/rsprite.h |
| `0x4248b0` | `Channel172__sub_4248B0` | 10 | game | `rs_channel_mode` | src/rsprite.c, src/rsprite.h |
| `0x4248c0` | `rs_channel_text_4248C0` | 119 | game | `rs_channel_text` | src/rsprite.c, src/rsprite.h |
| `0x424940` | `Channel172__SetupVertices_424940` | 246 | game | `rs_channel_hit` | src/rsprite.c, src/rsprite.h |
| `0x424a60` | `D3D_DrawPrimitive_424A60` | 32 | game |  | src/ractor.c |
| `0x424a80` | `rs_select_cached_424A80` | 22 | game | `rs_select_cached` | src/rstate.c, src/rstate.h |
| `0x424aa0` | `rs_set_texture_424AA0` | 46 | game | `rs_set_texture` | src/rstate.c, src/rstate.h |
| `0x424ae0` | `j_Obj4DF270__Release_4DF270` | 5 | game |  | src/gdtor.c, src/gdtor.h |
| `0x424af0` | `sub_424AF0` | 927 | game | `sh_sprite_load` | src/gshopu.c, src/gshopu.h, src/ysf/sprite.c |
| `0x424eb0` | `StopAllChannels_424EB0` | 38 | game | `sprite_tex_free` | src/gdtor.c, src/gdtor.h |
| `0x424ee0` | `ChannelQuad_424ee0` | 1478 | game | `rs_channel_step` | src/rsprite.c, src/rsprite.h |
| `0x425500` | `rs_channel_draw_425500` | 1050 | game | `rs_channel_draw` | src/rsprite.c, src/rsprite.h |
| `0x425940` | `Object_425A10__Reset_425940` | 53 | game | `mv_init` | src/gmovie.c, src/gmovie.h |
| `0x425980` | `Object_425A10__Release_425980` | 133 | game | `mv_release` | src/gmovie.c, src/gmovie.h |
| `0x425a10` | `Object_425A10__Enable_425A10` | 17 | game | `mv_play` | src/gmovie.c, src/gmovie.h |
| `0x425a60` | `Object_425A10__IsStateZero_425A60` | 36 | game | `mv_done` | src/gmovie.c, src/gmovie.h |
| `0x425ab0` | `Object_425A10__Draw_425AB0` | 130 | game | `mv_step` | src/gmovie.c, src/gmovie.h |
| `0x425d50` | `NextPowerOfTwo_425D50` | 23 | game | `next_pow2` | src/gmovie.c, src/gmovie.h |
| `0x425d70` | `Object_425A10___Object_425A10_425D70` | 5 | game | `mv_free` | src/gmovie.c, src/gmovie.h |
| `0x425e00` | `Object_425A10__UpdateTexture_425E00` | 507 | game | `mv_upload` | src/gmovie.c, src/gmovie.h |
| `0x426000` | `Object_425A10__CreateTexture_426000` | 577 | game | `mv_texture` | src/gmovie.c, src/gmovie.h |
| `0x426380` | `Object_425A10__CreateSurface1_426380` | 199 | game | `mv_cf_take` | src/gmovie.c, src/gmovie.h |
| `0x426450` | `Object_425A10__CreateSurface2_426450` | 199 | game | `mv_flt_take` | src/gmovie.c, src/gmovie.h |
| `0x426520` | `Object_425A10__ReleaseSurface1_426520` | 130 | game | `mv_cf_from` | src/gmovie.c, src/gmovie.h |
| `0x4265b0` | `Object_425A10__ReleaseSurface2_4265B0` | 130 | game | `mv_flt_from` | src/gmovie.c, src/gmovie.h |
| `0x426640` | `Object_425A10__SetupViewport_426640` | 302 | game | `mv_dll_object` | src/gmovie.c, src/gmovie.h |
| `0x426770` | `Object_425A10__Render_426770` | 818 | game | `mv_open` | src/gmovie.c, src/gmovie.h |
| `0x426b50` | `Monster_EnsureAction_426B50` | 101 | game | `shadow_put` | src/gshadow.c, src/gshadow.h |
| `0x426bf0` | `GoBase_426__GetFlag10_426BF0` | 4 | game |  | src/gdtor.c, src/gdtor.h |
| `0x426c50` | `sub_426C50` | 105 | game | `curve_scale` | src/gparticle.c, src/gparticle.h |
| `0x426cc0` | `fsin_426CC0` | 9 | game |  | src/geffect.c |
| `0x426cd0` | `fcos_426CD0` | 9 | game |  | src/geffect.c |
| `0x426d20` | `FreeItems20_426D20` | 145 | game |  | src/gquit.c, src/gquit.h |
| `0x426dc0` | `StateObj168__SetParams_426DC0` | 78 | game | `fx_move_set` | src/gscr_xx.c, src/gscr_xx.h |
| `0x426e10` | `StateObj168__CheckState_426E10` | 85 | game | `effect_check` | src/gdtor.c, src/gdtor.h |
| `0x426eb0` | `StateObj168__SetState_426EB0` | 23 | game | `fx_owner_set` | src/gxx2.c, src/gxx2.h |
| `0x426f80` | `PoolManager427070__Alloc_426F80` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x427070` | `PoolManager427070__Remove_427070` | 100 | game | `pool_free` | src/gobj.c |
| `0x4270e0` | `PoolManager4271D0__Alloc_4270E0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x4271d0` | `PoolManager4271D0__Remove_4271D0` | 100 | game | `pool_free` | src/gobj.c |
| `0x427240` | `PoolManager427240__Remove_427240` | 100 | game | `pool_free` | src/gobj.c |
| `0x427500` | `Color_PackAlpha_427500` | 38 | game |  | src/gxx.c, src/gxx.h |
| `0x427540` | `Color_ModulateAlpha_427540` | 76 | game | `rgba_alpha_mul` | src/gparticle.c, src/gparticle.h |
| `0x427590` | `Vertex48__Set_427590` | 74 | game | `seg_init` | src/gcast.c, src/gcast.h |
| `0x427600` | `D3D_SetVertexShaderConstantF_427600` | 32 | game |  | src/rmesh.c, src/ysf/gdraw.c, src/ysf/gdraw.h |
| `0x427620` | `rs_draw_indexed_427620` | 47 | game | `rs_draw_indexed` | src/rmesh.c, src/rmesh.h |
| `0x427720` | `rs_frustum_sphere_427720` | 74 | game | `rs_frustum_sphere` | src/rmesh.c, src/rmesh.h |
| `0x427770` | `D3D_SetVertexShaderConstantF_Reg2_427770` | 26 | game |  | src/ractor.c |
| `0x427790` | `billboard_at_427790` | 42 | game |  | src/ractor.c |
| `0x427830` | `OrthonormalBasis_427830` | 269 | game | `basis_from` | src/geffect.c, src/geffect.h |
| `0x427a20` | `BuildRotationMatrix_427A20` | 126 | game | `rot_axes` | src/geffect.c, src/geffect.h |
| `0x427b10` | `TransformVector_427B10` | 126 | game | `vec_turn` | src/geffect.c, src/geffect.h |
| `0x427b90` | `sub_427B90` | 187 | game | `ptcurve_at` | src/gparticle.c, src/gparticle.h |
| `0x427c80` | `sub_427C80` | 502 | game | `psys_ring` | src/geffect.c, src/geffect.h |
| `0x427ed0` | `sub_427ED0` | 558 | game | `eft_names_load` | src/gdata.c, src/gdata.h |
| `0x428110` | `GoEffect___GoEffect_428110` | 90 | game | `effect_dtor` | src/gdtor.c, src/gdtor.h |
| `0x4281f0` | `StateObj168__SetTransform_4281F0` | 215 | game | `fx_place` | src/geffect.c, src/geffect.h |
| `0x4283c0` | `StateObj168__SetTransform2_4283C0` | 230 | game | `fx_attach` | src/genemy_d.c, src/genemy_d.h |
| `0x4284b0` | `effect_update_4284B0` | 534 | game | `effect_update` | src/rfx.c, src/rfx.h |
| `0x4286d0` | `sub_4286D0` | 79 | game | `fx_end_owned` | src/genemy_c.c, src/genemy_c.h |
| `0x428720` | `Obj428720__CopyData_428720` | 92 | game | `d3dvbuf_put2` | src/d3dbuf.c, src/d3dbuf.h |
| `0x428790` | `actor_draw_428790` | 2047 | game |  | src/ractor.c, src/ractor.h |
| `0x428fa0` | `GoEffect__GoEffect_428FA0` | 129 | game | `effect_new` | src/geffect.c, src/geffect.h |
| `0x429030` | `GoEffect__VectorDeletingDestructor_429030` | 32 | game | `effect_delete` | src/gdtor.c, src/gdtor.h |
| `0x429050` | `RandomInt_429050` | 78 | game | `random_u32` | src/crandom.c, src/crandom.h |
| `0x4290a0` | `random_f_4290A0` | 112 | game |  | src/crandom.c, src/crandom.h |
| `0x429130` | `Lerp_429130` | 48 | game | `random_range` | src/crandom.c, src/crandom.h |
| `0x429160` | `sub_429160` | 189 | game | `ray_init` | src/gactmove.c, src/gactmove.h |
| `0x429240` | `sub_429240` | 48 | game |  | src/gboss8a.c, src/gboss8a.h |
| `0x429270` | `sub_429270` | 454 | game | `rand_cone` | src/geffect.c, src/geffect.h |
| `0x429440` | `sub_429440` | 114 | game | `fx_rscale` | src/geffect.c, src/geffect.h |
| `0x4294c0` | `sub_4294C0` | 1333 | game | `psys_init` | src/geffect.c, src/geffect.h |
| `0x429a00` | `actor_draw_cb_429A00` | 17 | game | `actor_draw` | src/ractor.c, src/ractor.h |
| `0x429a20` | `sub_429A20` | 915 | game | `fx_spawn` | src/geffect.c, src/geffect.h |
| `0x429dc0` | `sub_429DC0` | 688 | game |  | src/gdata.c, src/gdata.h |
| `0x42a070` | `sub_42A070` | 485 | game | `eft_table_load` | src/gdata.c, src/gdata.h |
| `0x42a260` | `sub_42A260` | 263 | game | `particle_hit_start` | src/gmisc2.c, src/gmisc2.h |
| `0x42a370` | `sub_42A370` | 782 | game |  | src/geffect.c, src/geffect.h |
| `0x42a680` | `StateObj168__Setup_42A680` | 209 | game |  | src/geffect.c, src/geffect.h |
| `0x42a760` | `sub_42A760` | 8284 | game | `particle_step` | src/gparticle.c, src/gparticle.h |
| `0x42c860` | `rf_sys_measure_42C860` | 263 | game | `rf_sys_measure` | src/rfont.c, src/rfont.h |
| `0x42c970` | `d3dvbuf_put_42C970` | 92 | game | `d3dvbuf_put` | src/d3dbuf.c, src/d3dbuf.h |
| `0x42c9d0` | `rf_sys_draw_42C9D0` | 1450 | game | `rf_sys_draw` | src/rfont.c, src/rfont.h |
| `0x42cfc0` | `State7BC__Init_42CFC0` | 53 | game | `rbmfont_ctor` | src/gminit.c, src/gminit.h |
| `0x42d000` | `Empty_42D000` | 1 | game |  | src/gteardown.c, src/gteardown.h |
| `0x42d010` | `sub_42D010` | 1189 | game | `menu_font_init` | src/gtables.c, src/gtables.h |
| `0x42d4c0` | `sub_42D4C0` | 1219 | game | `timer_font_init` | src/gtables.c, src/gtables.h |
| `0x42d990` | `markup_42D990` | 281 | game |  | src/rfont.c |
| `0x42dae0` | `rf_build_42DAE0` | 1818 | game | `rf_build` | src/rfont.c, src/rfont.h |
| `0x42e200` | `rf_measure_42E200` | 343 | game | `rf_measure` | src/rfont.c, src/rfont.h |
| `0x42e360` | `rf_draw_42E360` | 370 | game | `rf_draw` | src/rfont.c, src/rfont.h |
| `0x42e4f0` | `EffectMgr__CheckTriggerCondition_42E4F0` | 145 | game | `scr_warp` | src/gscr_scene.c, src/gscr_scene.h |
| `0x42e590` | `EffectMgr__FindActiveEffect_42E590` | 111 | game | `actors_fell` | src/gaistep.c, src/gaistep.h |
| `0x42e600` | `EffectMgr__ProcessEvents_42E600` | 281 | game | `ini_sukumizu` | src/gscrini.c, src/gscrini.h |
| `0x42e760` | `EffectMgr__IsEffectEnabled_42E760` | 112 | game | `ta_unlocked` | src/gwnddemo.c, src/gwnddemo.h |
| `0x42e7d0` | `EffectMgr__ComputeDecayCurve_42E7D0` | 56 | game | `stat_k_scale` | src/gboss1.c, src/gboss1.h |
| `0x42e810` | `SetMode_42E810` | 93 | game | `stats_tint` | src/gscr_act.c, src/gscr_act.h |
| `0x42e870` | `ps_equip_fx_42E870` | 605 | game | `ps_equip_fx` | src/pstats.c, src/pstats.h |
| `0x42eb20` | `PoolManager__Alloc_42EB20` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x42ec10` | `PoolManager__Remove_42EC10` | 100 | game | `pool_free` | src/gobj.c |
| `0x42eca0` | `ps_stats_with_42ECA0` | 71 | game | `ps_stats_with` | src/pstats.c, src/pstats.h |
| `0x42ecf0` | `ps_update_42ECF0` | 1568 | game | `ps_update` | src/pstats.c, src/pstats.h |
| `0x42f310` | `sub_42F310` | 197 | game | `pl_level_set` | src/gscr_actor.c, src/gscr_actor.h |
| `0x42f3e0` | `sub_42F3E0` | 29 | game | `sword_level` | src/gscr_sys.c, src/gscr_sys.h |
| `0x42f400` | `sub_42F400` | 479 | game | `game_reset` | src/gsave.c, src/gsave.h |
| `0x42f5e0` | `sub_42F5E0` | 1883 | game | `enemy_stats` | src/genemy_c.c, src/genemy_c.h |
| `0x42fe00` | `LoadEffects_42FE00` | 207 | game | `effects_sl2_load` | src/gmisc2.c, src/gmisc2.h, src/ysf/ggfx.c |
| `0x42fed0` | `sub_42FED0` | 26 | game |  | src/gquit.c, src/gquit.h |
| `0x42fff0` | `sub_42FFF0` | 168 | game |  | src/geffect.c, src/geffect.h |
| `0x4300a0` | `sub_4300A0` | 132 | game | `decal_to_local` | src/gshadow.c, src/gshadow.h |
| `0x430130` | `sub_430130` | 131 | game | `decal_set` | src/gshadow.c, src/gshadow.h |
| `0x430270` | `Monster_InitActionGlobalTable_430270` | 247 | game | `tex_rehook` | src/gmisc2.c, src/gmisc2.h, src/ysf/ggfx.c |
| `0x430370` | `Sound_StopAllEffects_430370` | 155 | game | `tex_lost` | src/gdevice.c, src/gdevice.h, src/ysf/ggfx.c |
| `0x430410` | `CaptureScreenshot_430410` | 975 | game |  | src/gshot.c, src/gshot.h |
| `0x4307e0` | `Monster_SetupActionInstance_4307E0` | 978 | game | `shadow_blob` | src/gshadow.c, src/gshadow.h |
| `0x430bc0` | `sub_430BC0` | 3508 | game | `decal_tris` | src/gshadow.c, src/gshadow.h |
| `0x431990` | `Monster_CreateActionTable_431990` | 606 | game | `shadow_decal` | src/gshadow.c, src/gshadow.h |
| `0x431c10` | `MonsterAxisTable_431C10__Build_431C10` | 177 | game |  | src/gobj.c, src/gobj.h |
| `0x431d30` | `AxisTable_431D30__Build_431D30` | 183 | game |  | src/gobj.c |
| `0x431e50` | `AxisTable_431E50__Build_431E50` | 183 | game |  | src/gobj.c |
| `0x431f70` | `AxisTable_431F70__Build_431F70` | 183 | game |  | src/gobj.c |
| `0x432090` | `AxisTable_432090__Build_432090` | 183 | game |  | src/gobj.c |
| `0x4321b0` | `AxisTable_4321B0__Build_4321B0` | 180 | game |  | src/gobj.c |
| `0x4322d0` | `AxisTable_4322D0__Build_4322D0` | 183 | game |  | src/gobj.c |
| `0x4323f0` | `AxisTable_4323F0__Build_4323F0` | 183 | game |  | src/gobj.c |
| `0x432510` | `AxisTable_432510__Build_432510` | 183 | game |  | src/gobj.c |
| `0x432630` | `AxisTable_432630__Build_432630` | 183 | game |  | src/gobj.c |
| `0x432750` | `AxisTable_432750__Build_432750` | 183 | game |  | src/gobj.c |
| `0x432870` | `AxisTable_432870__Build_432870` | 183 | game |  | src/gobj.c |
| `0x432990` | `AxisTable_432990__Build_432990` | 183 | game |  | src/gobj.c |
| `0x432ab0` | `AxisTable_432AB0__Build_432AB0` | 183 | game |  | src/gobj.c |
| `0x432bd0` | `AxisTable_432BD0__Build_432BD0` | 183 | game |  | src/gobj.c |
| `0x432cd0` | `Obj_432CD0__Obj_432CD0` | 32 | game |  | src/gminit.c, src/gminit.h |
| `0x432cf0` | `AxisTable_432CF0__Build_432CF0` | 180 | game |  | src/gobj.c |
| `0x432e10` | `AxisTable_432E10__Build_432E10` | 183 | game |  | src/gobj.c |
| `0x432f30` | `AxisTable_432F30__Build_432F30` | 183 | game |  | src/gobj.c |
| `0x433050` | `AxisTable_433050__Build_433050` | 183 | game |  | src/gobj.c |
| `0x433170` | `AxisTable_433170__Build_433170` | 183 | game |  | src/gobj.c |
| `0x433290` | `AxisTable_433290__Build_433290` | 183 | game |  | src/gobj.c |
| `0x4333b0` | `AxisTable_4333B0__Build_4333B0` | 181 | game |  | src/gobj.c |
| `0x4334d0` | `AxisTable_4334D0__Build_4334D0` | 183 | game |  | src/gobj.c |
| `0x4335f0` | `AxisTable_4335F0__Build_4335F0` | 183 | game |  | src/gobj.c |
| `0x433710` | `AxisTable_433710__Build_433710` | 181 | game |  | src/gobj.c |
| `0x433810` | `sub_433810` | 1631 | game |  | src/gquit.c, src/gquit.h |
| `0x434550` | `Teardown_434550` | 62 | game |  | src/gteardown.c, src/gteardown.h |
| `0x4347d0` | `sub_4347D0` | 811 | game | `pools_build` | src/gobj.c, src/gobj.h |
| `0x434b60` | `Ballistic_434B60` | 55 | game | `actor_fall_curve` | src/gactmove.c, src/gactmove.h |
| `0x434ba0` | `Atan2Wrapper_434BA0` | 22 | game | `atan2_f` | src/gaim.c, src/gaim.h |
| `0x434bd0` | `Math_Sin_434BD0` | 9 | game |  | src/gactnew.c, src/rcursor.c, src/rcursor.h |
| `0x434be0` | `Math_Cos_434BE0` | 9 | game |  | src/gactnew.c, src/rcursor.c, src/rcursor.h |
| `0x434c00` | `CWindowMgr__sub_434C00` | 49 | game | `cursor_warp` | src/gmovie.c, src/gmovie.h |
| `0x434c40` | `CWindowMgr__SetAngleAndScale_434C40` | 125 | game | `cursor_turn` | src/gactnew.c, src/gactnew.h, src/ysf/cursor.c |
| `0x434d00` | `cursor_place_434D00` | 209 | game | `cursor_place` | src/rcursor.c, src/rcursor.h |
| `0x434e50` | `cursor_stick_434E50` | 39 | game | `cursor_stick` | src/rcursor.c, src/rcursor.h |
| `0x434e80` | `CWindowMgr__sub_434E80` | 143 | game | `cursor_scale` | src/gboot.c, src/gboot.h |
| `0x435040` | `cursor_draw_435040` | 626 | game | `cursor_draw` | src/rcursor.c, src/rcursor.h |
| `0x4352c0` | `cursor_update_4352C0` | 1619 | game | `cursor_update` | src/rcursor.c, src/rcursor.h |
| `0x435920` | `fsin_435920` | 9 | game |  | src/gupdate.h |
| `0x435a30` | `genv_update_435A30` | 49 | game | `genv_update` | src/gregion.c, src/gregion.h |
| `0x435c70` | `GlobalObj55A074__Remove_435C70` | 100 | game | `pool_free` | src/gobj.c, src/gobj.h |
| `0x435d20` | `PoolManager435E10__Alloc_435D20` | 234 | game | `pool_alloc` | src/gobj.c, src/gobj.h |
| `0x435e10` | `PoolManager435E10__Remove_435E10` | 100 | game | `pool_free` | src/gobj.c |
| `0x435e90` | `StateObj__ComputeCentroid_435E90` | 102 | game | `tri_center` | src/gcast.c, src/gcast.h |
| `0x435f00` | `sub_435F00` | 132 | game | `ray_to_local` | src/gcast.c, src/gcast.h |
| `0x435f90` | `sub_435F90` | 131 | game | `ray_set` | src/gcast.c, src/gcast.h |
| `0x436040` | `sub_436040` | 132 | game | `sweep_to_local` | src/gcast.c, src/gcast.h |
| `0x4360d0` | `StateObj__TransformVectors_4360D0` | 86 | game | `sweep_to_world` | src/gcast.c, src/gcast.h |
| `0x436130` | `sub_436130` | 131 | game | `sweep_set` | src/gcast.c, src/gcast.h |
| `0x436200` | `sub_436200` | 31 | game |  | src/gframe.c, src/ysf/region.c |
| `0x436240` | `sub_436240` | 103 | game | `rs_light_set` | src/rscene.c, src/rscene.h |
| `0x4362f0` | `mesh_home_4362F0` | 353 | game | `mesh_home` | src/gupdate.c, src/gupdate.h |
| `0x436470` | `Forward_436470` | 16 | game |  | src/gsave.c, src/gsave.h |
| `0x436480` | `sub_436480` | 120 | game | `game_title` | src/gplitem.c, src/gplitem.h |
| `0x436500` | `objs_sweep_436500` | 1016 | game | `objs_sweep` | src/gobj.c, src/gobj.h |
| `0x436900` | `objs_reset_436900` | 1816 | game | `objs_reset` | src/gobj.c, src/gobj.h |
| `0x437020` | `sub_437020` | 502 | game | `sweep_meshes` | src/gcast.c, src/gcast.h |
| `0x437220` | `sub_437220` | 532 | game |  | src/gcast.c, src/gcast.h |
| `0x437440` | `sub_437440` | 244 | game | `fps_draw` | src/rhud.c, src/rhud.h, src/ysf/cast.c, src/ysf/cast.h |
| `0x437540` | `sub_437540` | 162 | game | `plane_set` | src/gcast.c, src/gcast.h |
| `0x4375f0` | `sub_4375F0` | 184 | game | `tri_finish` | src/gcast.c, src/gcast.h |
| `0x4376b0` | `BoundingVolume437__TransformBox_4376B0` | 84 | game | `ray_hit_to_world` | src/gcast.c, src/gcast.h |
| `0x437710` | `sub_437710` | 124 | game | `game_retry` | src/gplitem.c, src/gplitem.h |
| `0x437790` | `sub_437790` | 477 | game |  | src/gplitem.c, src/gplitem.h |
| `0x437970` | `sub_437970` | 293 | game | `ray_cast_b` | src/gcast.c, src/gcast.h |
| `0x437aa0` | `sub_437AA0` | 293 | game | `ray_cast_a` | src/gcast.c, src/gcast.h |
| `0x437bd0` | `sub_437BD0` | 342 | game | `ray_cast_c` | src/gcast.c, src/gcast.h |
| `0x437d30` | `hud_task_437D30` | 541 | game | `hud_task` | src/rhud.c, src/rhud.h |
| `0x437f50` | `sub_437F50` | 730 | game | `lantern_draw` | src/gupdate.c, src/gupdate.h |
| `0x438230` | `game_update_438230` | 3713 | game | `game_update` | src/gupdate.c, src/gupdate.h |
| `0x4390c0` | `Region_UpdateAndProcess_4390C0` | 66 | game | `gstep_update` | src/gframe.c, src/gframe.h |
| `0x439140` | `fsin_439140` | 9 | game |  | src/gmath.h |
| `0x439160` | `gcams_slot_439160` | 56 | game | `gcams_slot` | src/gregion.c, src/gregion.h |
| `0x4391e0` | `gcams_first_4391E0` | 21 | game | `gcams_first` | src/gregion.c, src/gregion.h |
| `0x439200` | `RegionPool__SpawnAt_439200` | 249 | game | `gcam_spawn` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4393e0` | `ease01_4393E0` | 49 | game | `ease01` | src/gmath.c, src/gmath.h |
| `0x4394c0` | `gshape_xform_4394C0` | 99 | game | `gshape_xform` | src/gregion.c, src/gregion.h |
| `0x439580` | `rv_follow_439580` | 597 | game | `rv_follow` | src/rview.c, src/rview.h |
| `0x4397e0` | `gcams_reset_4397E0` | 337 | game | `gcams_reset` | src/gregion.c, src/gregion.h |
| `0x439940` | `gcam_reset_439940` | 380 | game | `gcam_reset` | src/gregion.c, src/gregion.h |
| `0x439ac0` | `gcam_spec_eval_439AC0` | 703 | game | `gcam_spec_eval` | src/gregion.c, src/gregion.h |
| `0x439d80` | `gcam_terms_update_439D80` | 260 | game | `gcam_terms_update` | src/gregion.c, src/gregion.h |
| `0x439e90` | `gcams_pick_439E90` | 867 | game | `gcams_pick` | src/gregion.c, src/gregion.h |
| `0x43a220` | `Obj43A220__Cleanup_43A220` | 31 | game |  | src/gquit.c, src/gquit.h |
| `0x43a240` | `gcams_update_43A240` | 1732 | game | `gcams_update` | src/gregion.c, src/gregion.h |
| `0x43a920` | `sub_43A920` | 175 | game | `cams_init` | src/gtables.c, src/gtables.h |
| `0x43a9e0` | `Obj43A9E0__Free_43A9E0` | 26 | game |  | src/gquit.c, src/gquit.h |
| `0x43aaa0` | `gentries_reset_43AAA0` | 42 | game | `gentries_reset` | src/gregion.c, src/gregion.h |
| `0x43aad0` | `ItemFC_43A__Setup_43AAD0` | 118 | game | `gentry_setup` | src/gscr_scene.c, src/gscr_scene.h |
| `0x43ab50` | `PoolManager43AC40__Alloc_43AB50` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x43ac40` | `PoolManager43AC40__Remove_43AC40` | 100 | game | `pool_free` | src/gobj.c |
| `0x43acd0` | `gentry_exit_43ACD0` | 352 | game | `gentry_exit` | src/gregion.c, src/gregion.h |
| `0x43ae30` | `Obj43AE30__SetBounds_43AE30` | 125 | game | `region_bounds` | src/gscr_scene.c, src/gscr_scene.h |
| `0x43aeb0` | `gentries_update_43AEB0` | 441 | game | `gentries_update` | src/gregion.c, src/gregion.h |
| `0x43b070` | `Obj43B070__AllocEntry_43B070` | 132 | game | `gentries_add` | src/gscr_scene.c, src/gscr_scene.h |
| `0x43b110` | `gentry_reset_43B110` | 39 | game | `gentry_reset` | src/gregion.c, src/gregion.h |
| `0x43b140` | `sub_43B140` | 155 | game | `entries_init` | src/gtables.c, src/gtables.h |
| `0x43b1f0` | `Obj43B1F0__Free_43B1F0` | 28 | game |  | src/gquit.c, src/gquit.h |
| `0x43b210` | `fog_slot_43B210` | 58 | game | `fog_slot` | src/gregion.c, src/gregion.h |
| `0x43b290` | `fog_reset_43B290` | 57 | game | `fog_reset` | src/gregion.c, src/gregion.h |
| `0x43b2d0` | `fog_param_43B2D0` | 102 | game | `fog_param` | src/gregion.c, src/gregion.h |
| `0x43b340` | `fog_put_43B340` | 38 | game | `fog_put` | src/gregion.c, src/gregion.h |
| `0x43b370` | `Obj43B210__AllocEntry_43B370` | 141 | game | `fog_zone_new` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43b430` | `fog_color_43B430` | 154 | game | `fog_color` | src/gregion.c, src/gregion.h |
| `0x43b520` | `fog_blend_43B520` | 944 | game | `fog_blend` | src/gregion.c, src/gregion.h |
| `0x43b8e0` | `gzone_reset_43B8E0` | 33 | game | `gzone_reset` | src/gregion.c, src/gregion.h |
| `0x43b910` | `Manager43B__Init_43B910` | 125 | game | `fog_init` | src/gtables.c, src/gtables.h |
| `0x43b9e0` | `GlobalObj55A074__Alloc_43B9E0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x43bb30` | `rs_upload_camera_43BB30` | 110 | game | `rs_upload_camera` | src/rxform.c, src/rxform.h |
| `0x43bbc0` | `CreateObj32_43BBC0` | 205 | game | `ripple_spawn_turned` | src/gxx.c, src/gxx.h |
| `0x43bcf0` | `CreateObj32_43BCF0` | 135 | game | `ripple_spawn` | src/gxx.c, src/gxx.h |
| `0x43bd80` | `particles_draw_43BD80` | 1109 | game | `particles_draw` | src/rparticles.c, src/rparticles.h |
| `0x43c1e0` | `ripples_update_43C1E0` | 165 | game | `ripples_update` | src/rparticles.c, src/rparticles.h |
| `0x43c2c0` | `DeleteResource_43C2C0` | 250 | game | `sv_delete` | src/gsave.c, src/gsave.h |
| `0x43c3d0` | `sub_43C3D0` | 879 | game | `sv_save` | src/gsave.c, src/gsave.h |
| `0x43c740` | `sub_43C740` | 828 | game | `sv_info` | src/gsave.c, src/gsave.h |
| `0x43ca80` | `sub_43CA80` | 1221 | game | `sv_load` | src/gsave.c, src/gsave.h |
| `0x43d000` | `sub_43D000` | 27 | game | `label_set` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43d020` | `map_dir_43D020` | 85 | game | `map_dir` | src/gload.c, src/gload.h |
| `0x43d1d0` | `bgm_find_43D1D0` | 58 | game | `bgm_find` | src/gload.c, src/gload.h |
| `0x43d210` | `sub_43D210` | 504 | game | `scene_file_load` | src/gactnew.c, src/gactnew.h |
| `0x43d410` | `sub_43D410` | 20 | game | `set_57a118` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43d430` | `sub_43D430` | 25 | game | `bgm_stop` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43d450` | `sub_43D450` | 15 | game | `music_cmd` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43d460` | `SetScenePath_43D460` | 215 | game | `scene_chain` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43d540` | `sub_43D540` | 17 | game | `lantern_set` | src/gscr_env.c, src/gscr_env.h |
| `0x43d560` | `sub_43D560` | 39 | game | `clip_set` | src/gscr_env.c, src/gscr_env.h |
| `0x43d5f0` | `PoolManager43D6E0__Alloc_43D5F0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x43d6e0` | `PoolManager43D6E0__Remove_43D6E0` | 100 | game | `pool_free` | src/gobj.c |
| `0x43d750` | `PoolManager43D840__Alloc_43D750` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x43d840` | `PoolManager43D840__Remove_43D840` | 100 | game | `pool_free` | src/gobj.c |
| `0x43d8b0` | `PoolManager43D9A0__Alloc_43D8B0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x43d9a0` | `PoolManager43D9A0__Remove_43D9A0` | 100 | game | `pool_free` | src/gobj.c |
| `0x43da10` | `PoolManager43DB00__Alloc_43DA10` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x43db00` | `PoolManager43DB00__Remove_43DB00` | 100 | game | `pool_free` | src/gobj.c |
| `0x43dba0` | `rs_set_sampler_43DBA0` | 65 | game | `rs_set_sampler` | src/rstate.c, src/rstate.h |
| `0x43dcb0` | `sub_43DCB0` | 537 | game | `map_change_start` | src/gmisc.c, src/gmisc.h |
| `0x43ded0` | `fade_done_43DED0` | 45 | game | `fade_done` | src/gfade.c, src/gfade.h |
| `0x43df10` | `bgm_play_43DF10` | 240 | game | `bgm_play` | src/gload.c, src/gload.h |
| `0x43e070` | `script_start_43E070` | 2784 | game | `script_start` | src/gscript.c, src/gscript.h |
| `0x43eba0` | `sub_43EBA0` | 74 | game |  | src/gxx.c, src/gxx.h |
| `0x43ebf0` | `sub_43EBF0` | 58 | game | `actor_by_sid` | src/gscr_actor.c, src/gscr_actor.h |
| `0x43ec30` | `AllocateActorId_43EC30` | 106 | game | `actor_id` | src/gactnew.c, src/gactnew.h |
| `0x43ecd0` | `sub_43ECD0` | 1078 | game | `map_objs_load` | src/gscr_scene.c, src/gscr_scene.h |
| `0x43f110` | `LoadMapSEF_43F110` | 456 | game | `map_fx_load` | src/gscr_scene.c, src/gscr_scene.h |
| `0x43f2e0` | `LoadMapSFO_43F2E0` | 448 | game | `map_sfo` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43f4a0` | `sub_43F4A0` | 454 | game | `player_place` | src/gactnew.c, src/gactnew.h |
| `0x43f670` | `sub_43F670` | 784 | game | `map_place` | src/gactnew.c, src/gactnew.h |
| `0x43f980` | `sub_43F980` | 315 | game | `map_sbe` | src/gscr_sys.c, src/gscr_sys.h |
| `0x43fac0` | `map_load_43FAC0` | 2043 | game | `map_load` | src/gload.c, src/gload.h |
| `0x4402c0` | `sub_4402C0` | 756 | game | `map_exits_load` | src/gscr_scene.c, src/gscr_scene.h |
| `0x4405c0` | `gload_4405C0` | 868 | game | `gload` | src/gload.c, src/gload.h |
| `0x440940` | `sub_440940` | 337 | game | `map_scm` | src/gscr_sys.c, src/gscr_sys.h |
| `0x440ac0` | `FindEntry_440AC0` | 106 | game | `kind_find` | src/gactnew.c, src/gactnew.h |
| `0x440b30` | `sub_440B30` | 206 | game | `map_find` | src/gscr_scene.c, src/gscr_scene.h |
| `0x440c00` | `sub_440C00` | 607 | game | `scn_data_load` | src/gdata.c, src/gdata.h |
| `0x440e90` | `sub_440E90` | 671 | game | `ta_records_load` | src/gdata.c, src/gdata.h |
| `0x441130` | `sub_441130` | 674 | game | `ta_records_cat_load` | src/gdata.c, src/gdata.h |
| `0x4413e0` | `sub_4413E0` | 650 | game | `ta2_records_load` | src/gdata.c, src/gdata.h |
| `0x441670` | `sub_441670` | 639 | game | `ta2_records_cat_load` | src/gdata.c, src/gdata.h |
| `0x4418f0` | `sub_4418F0` | 577 | game | `scene_list_load` | src/gdata.c, src/gdata.h |
| `0x441b40` | `sub_441B40` | 708 | game | `ta_records_save` | src/gtarec.c, src/gtarec.h |
| `0x441e10` | `sub_441E10` | 717 | game | `ta_records_cat_save` | src/gtarec.c, src/gtarec.h |
| `0x4420e0` | `sub_4420E0` | 761 | game | `ta2_records_save` | src/gtarec.c, src/gtarec.h |
| `0x4426d0` | `Vec2__SetUnitX_4426D0` | 10 | game | `flash_unit` | src/gfade.c, src/gfade.h |
| `0x4426e0` | `Vec2__SetUnitY_4426E0` | 10 | game | `flash_out` | src/gplitem.c, src/gplitem.h |
| `0x442750` | `rs_set_tss_442750` | 59 | game | `rs_set_tss` | src/rstate.c, src/rstate.h |
| `0x442810` | `flash_layout_442810` | 102 | game | `flash_layout` | src/gfade.c, src/gfade.h |
| `0x442980` | `flash_reset_442980` | 74 | game | `flash_reset` | src/gfade.c, src/gfade.h |
| `0x4429d0` | `flash_draw_4429D0` | 285 | game | `flash_draw` | src/rfx.c, src/rfx.h |
| `0x442af0` | `sub_442AF0` | 1422 | game | `transition_draw` | src/rfx.c, src/rfx.h |
| `0x443080` | `fade_update_443080` | 240 | game | `fade_update` | src/gfade.c, src/gfade.h |
| `0x4431a0` | `LoadEffectWave_4431A0` | 203 | game | `gs_effect_load` | src/gsound.c, src/gsound.h |
| `0x443270` | `sub_443270` | 41 | game | `fx_preload` | src/gactnew.c, src/gactnew.h |
| `0x4432a0` | `sub_4432A0` | 69 | game | `gs_play` | src/gsound.c, src/gsound.h |
| `0x4432f0` | `sub_4432F0` | 69 | game | `gs_play_at` | src/gsound.c, src/gsound.h |
| `0x443340` | `ConditionalDispatch_443340` | 15 | game | `gs_fade_out` | src/gscr_env.c, src/gscr_env.h |
| `0x443350` | `ConditionalDispatch_443350` | 15 | game | `se_cmd7` | src/gscr_sys.c, src/gscr_sys.h |
| `0x443390` | `sub_443390` | 668 | game | `bgm_table_load` | src/gdata.c, src/gdata.h |
| `0x443630` | `sub_443630` | 1858 | game | `effect_table_load` | src/gtables.c, src/gtables.h |
| `0x443db0` | `sub_443DB0` | 84 | game | `effect_preload` | src/gtables.c, src/gtables.h |
| `0x443e10` | `sub_443E10` | 154 | game | `sa_se` | src/gscr_act.c, src/gscr_act.h |
| `0x443eb0` | `LoadResourceTable_443EB0` | 108 | game | `model_table_load` | src/gtables.c, src/gtables.h |
| `0x443f40` | `InitDebrisAndTextures_443F40` | 135 | game | `img_table_load` | src/gtables.c, src/gtables.h |
| `0x443fd0` | `ResourceTable_CleanupAll_443FD0` | 38 | game |  | src/gquit.c, src/gquit.h |
| `0x444000` | `sub_444000` | 42 | game |  | src/gquit.c, src/gquit.h |
| `0x444040` | `hud_text_444040` | 67 | game | `hud_text` | src/rhud.c, src/rhud.h |
| `0x444090` | `hud_time_444090` | 246 | game | `hud_time` | src/rhud.c, src/rhud.h |
| `0x444190` | `hud_color_444190` | 215 | game | `hud_color` | src/rhud.c, src/rhud.h |
| `0x444270` | `hud_set_444270` | 73 | game | `hud_set` | src/rhud.c, src/rhud.h |
| `0x4442c0` | `hud_update_4442C0` | 529 | game | `hud_update` | src/rhud.c, src/rhud.h |
| `0x4444e0` | `hud_quads_4444E0` | 1825 | game | `hud_quads` | src/rhud.c, src/rhud.h |
| `0x444c10` | `hud_gauge_444C10` | 335 | game | `hud_gauge` | src/rhud.c, src/rhud.h |
| `0x444d60` | `hud_bar_444D60` | 839 | game | `hud_bar` | src/rhud.c, src/rhud.h |
| `0x4450b0` | `hud_draw_4450B0` | 1301 | game | `hud_draw` | src/rhud.c, src/rhud.h |
| `0x445610` | `sub_445610` | 20 | game |  | src/gminit.c, src/gminit.h, src/ysf/gtabs.c |
| `0x445630` | `Fwd_445630` | 5 | game |  | src/gteardown.c, src/gteardown.h |
| `0x445650` | `sub_445650` | 20 | game |  | src/gminit.c, src/gminit.h |
| `0x445670` | `Fwd_445670` | 5 | game |  | src/gteardown.c, src/gteardown.h |
| `0x4456f0` | `SetGlobal_578bf4_4456F0` | 11 | game | `scene_flag_set` | src/gboot.c, src/gboot.h |
| `0x445700` | `NormalizeAngle_445700` | 77 | game | `deg_wrap_rad` | src/gscr_scene.c, src/gscr_scene.h |
| `0x445750` | `CheckEquip_445750` | 153 | game | `ps_equipped` | src/gmotion.c, src/gmotion.h |
| `0x4457f0` | `gload_ckpt_4457F0` | 167 | game | `gload_ckpt` | src/gload.c, src/gload.h |
| `0x4458a0` | `sub_4458A0` | 182 | game | `light_amb_set` | src/gscr_env.c, src/gscr_env.h |
| `0x445960` | `sub_445960` | 40 | game | `ps_item_price` | src/pstats.c, src/pstats.h |
| `0x445990` | `GetDifficultyMultiplier_445990` | 13 | game | `ps_item_cap` | src/pstats.h |
| `0x4459a0` | `fmt_time_4459A0` | 140 | game | `fmt_time` | src/rtitle.c, src/rtitle.h |
| `0x445a40` | `PoolManager445B30__Alloc_445A40` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x445b30` | `PoolManager445B30__Remove_445B30` | 100 | game | `pool_free` | src/gobj.c |
| `0x445ba0` | `PoolManager445C90__Alloc_445BA0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x445c90` | `PoolManager445C90__Remove_445C90` | 100 | game | `pool_free` | src/gobj.c |
| `0x445d40` | `sub_445D40` | 28 | game |  | src/gteardown.c, src/gteardown.h, src/ysf/gtabs.c |
| `0x445db0` | `sub_445DB0` | 707 | game | `game_tables_init` | src/gtables.c, src/gtables.h |
| `0x446080` | `sub_446080` | 335 | game |  | src/gquit.c, src/gquit.h |
| `0x4461d0` | `frame_pre_4461D0` | 354 | game | `frame_pre` | src/gframe.c, src/gframe.h |
| `0x446380` | `pause_toggle_446380` | 264 | game | `pause_toggle` | src/gframe.c, src/gframe.h |
| `0x446490` | `sub_446490` | 244 | game | `shop_toggle` | src/gshop.c, src/gshop.h |
| `0x446590` | `sub_446590` | 1365 | game | `item_use` | src/gplitem.c, src/gplitem.h |
| `0x446af0` | `sub_446AF0` | 480 | game | `stats_by_kind` | src/gboss1.c, src/gboss1.h |
| `0x446d10` | `sub_446D10` | 126 | game | `light_dir_set` | src/gscr_env.c, src/gscr_env.h |
| `0x446d90` | `ResetSwordMagic_446D90` | 192 | game | `pl_revive_all` | src/gscr_act.c, src/gscr_act.h |
| `0x446eb0` | `AngleToRadians_446EB0` | 151 | game | `ang_from_deg` | src/genemy_c.c, src/genemy_c.h |
| `0x446f50` | `str_subst_find_446F50` | 105 | game | `str_subst_find` | src/strutil.c, src/strutil.h |
| `0x446fc0` | `Delta_446FC0` | 15 | game |  | src/gtables.c |
| `0x446fd0` | `sub_446FD0` | 57 | game |  | src/gquit.c, src/gquit.h |
| `0x447270` | `str_subst_apply_447270` | 300 | game | `str_subst_apply` | src/strutil.c, src/strutil.h |
| `0x4476a0` | `sub_4476A0` | 135 | game |  | src/gtables.c |
| `0x4486f0` | `sub_4486F0` | 1364 | game | `text_subst_load` | src/gtables.c, src/gtables.h |
| `0x448ca0` | `ActorObj448__GetElementValue_448CA0` | 56 | game | `mot_value` | src/gactmove.c, src/gactmove.h |
| `0x448da0` | `obj_dec_counts_448DA0` | 47 | game | `obj_dec_counts` | src/gupdate.c, src/gupdate.h |
| `0x448de0` | `fsin_448DE0` | 9 | game |  | src/gacttick.c |
| `0x448df0` | `fcos_448DF0` | 9 | game |  | src/gacttick.c |
| `0x448e20` | `sub_448E20` | 165 | game | `actor_dtor` | src/gactnew.c, src/gactnew.h |
| `0x448ed0` | `actor_kill_448ED0` | 70 | game | `actor_kill` | src/gobj.c, src/gobj.h |
| `0x448f20` | `actor_update_448F20` | 15 | game | `actor_update` | src/gdispatch.c, src/gdispatch.h |
| `0x448f30` | `gcam_subject_448F30` | 126 | game | `gcam_subject` | src/gregion.c, src/gregion.h |
| `0x448fb0` | `ActorObj448__SetPositions_448FB0` | 110 | game | `actor_path_set` | src/gactnew.c, src/gactnew.h |
| `0x449020` | `Obj449020__Dispatch_449020` | 36 | game | `act_se` | src/gmotion.c, src/gmotion.h |
| `0x449050` | `sub_449050` | 1123 | game | `actor_preload` | src/gactnew.c, src/gactnew.h |
| `0x4495e0` | `PoolManager4496D0__Alloc_4495E0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x4496d0` | `PoolManager4496D0__Remove_4496D0` | 100 | game | `pool_free` | src/gobj.c |
| `0x449780` | `Vec3_Equal_449780` | 60 | game | `actor_vec3_eq` | src/gactmove.c, src/gactmove.h |
| `0x4497c0` | `sub_4497C0` | 186 | game | `sweep_init` | src/gactmove.c, src/gactmove.h |
| `0x4498a0` | `GoActor__VectorDeletingDestructor_4498A0` | 32 | game | `actor_delete` | src/gactnew.c, src/gactnew.h |
| `0x449a00` | `sub_449A00` | 186 | game | `emotion_new` | src/gscr_act.c, src/gscr_act.h |
| `0x449ac0` | `ActorObj449__AddDelta_449AC0` | 85 | game | `hit_stop` | src/gdamage.c, src/gdamage.h |
| `0x449b20` | `ActorObj448__InitAnimation_449B20` | 119 | game | `actor_anim_init` | src/gactnew.c, src/gactnew.h |
| `0x449bb0` | `sub_449BB0` | 128 | game | `rand_dir_xz` | src/gxxnew.c, src/gxxnew.h |
| `0x449c30` | `LerpDispatch_449C30` | 70 | game | `rand_ring_xz` | src/gxxnew.c, src/gxxnew.h |
| `0x449c80` | `sub_449C80` | 156 | game | `actor_new` | src/gactnew.c, src/gactnew.h |
| `0x449d20` | `sub_449D20` | 1825 | game | `actor_init` | src/gactnew.c, src/gactnew.h |
| `0x44a590` | `sub_44A590` | 633 | game | `actor_place` | src/genemy_c.c, src/genemy_c.h |
| `0x44a810` | `sub_44A810` | 3647 | game | `actor_move` | src/gactmove.c, src/gactmove.h |
| `0x44b650` | `sub_44B650` | 181 | game | `actor_path_pick` | src/gactnew.c, src/gactnew.h |
| `0x44b710` | `sub_44B710` | 244 | game | `act_step_se` | src/gacttick.c, src/gacttick.h |
| `0x44b810` | `sub_44B810` | 2955 | game | `act_tick` | src/gacttick.c, src/gacttick.h |
| `0x44c3a0` | `fsin_44C3A0` | 9 | game |  | src/gactpush.c |
| `0x44c3b0` | `fcos_44C3B0` | 9 | game |  | src/gactpush.c |
| `0x44c3c0` | `sub_44C3C0` | 228 | game | `hit_start` | src/ghit.c, src/ghit.h |
| `0x44c4b0` | `sub_44C4B0` | 2697 | game | `act_push` | src/gactpush.c, src/gactpush.h |
| `0x44cf40` | `fsin_44CF40` | 9 | game |  | src/gactidle.c |
| `0x44cf50` | `fcos_44CF50` | 9 | game |  | src/gactidle.c |
| `0x44cfc0` | `state2_of_448F20_44CFC0` | 1 | game | `actor_state2` | src/gdispatch.c, src/gdispatch.h |
| `0x44cfd0` | `sub_44CFD0` | 229 | game | `act_hover` | src/gactidle.c, src/gactidle.h |
| `0x44d0c0` | `sub_44D0C0` | 19 | game |  | src/gplstate.c |
| `0x44d0e0` | `sub_44D0E0` | 670 | game | `actor_die1` | src/gactpl.c, src/gactpl.h |
| `0x44d380` | `sub_44D380` | 2826 | game | `act_motion` | src/gactidle.c, src/gactidle.h |
| `0x44dea0` | `sub_44DEA0` | 1141 | game |  | src/gplstate.c, src/gplstate.h |
| `0x44e320` | `sub_44E320` | 416 | game | `act_wander` | src/gactidle.c, src/gactidle.h |
| `0x44e4c0` | `sub_44E4C0` | 82 | game | `act_idle` | src/gactidle.c, src/gactidle.h |
| `0x44e520` | `state73_of_448F20_44E520` | 847 | game | `actor_state73` | src/gactor.c, src/gactor.h |
| `0x44e870` | `state1_of_448F20_44E870` | 135 | game | `actor_state1` | src/gactor.c, src/gactor.h |
| `0x44e900` | `fsin_44E900` | 9 | game |  | src/gplstate.c |
| `0x44e910` | `fcos_44E910` | 9 | game |  | src/gplstate.c |
| `0x44e990` | `sub_44E990` | 40 | game | `status_cure` | src/gplitem.c, src/gplitem.h |
| `0x44e9c0` | `sub_44E9C0` | 139 | game | `pl_auras_off` | src/gscr_act.c, src/gscr_act.h |
| `0x44ea80` | `hud_gauge_set_44EA80` | 114 | game | `hud_gauge_set` | src/rhud.c, src/rhud.h |
| `0x44eb00` | `Obj44EB50__UpdateAnimation_44EB00` | 78 | game | `pl_skin` | src/gplstate.c, src/gplstate.h |
| `0x44eb50` | `Obj44EB50__Clear_44EB50` | 21 | game | `pl_combo_clear` | src/gplstate.c, src/gplstate.h |
| `0x44eb70` | `sub_44EB70` | 224 | game | `pl_sword_pick` | src/gplstate.c, src/gplstate.h |
| `0x44ec80` | `Matrix44E__SetRotationY_44EC80` | 97 | game | `act_rot_y` | src/gactidle.c, src/gactidle.h |
| `0x44ecf0` | `sub_44ECF0` | 225 | game | `player_die` | src/gactpl.c, src/gactpl.h |
| `0x44ede0` | `PoolManager44EED0__Alloc_44EDE0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x44eed0` | `PoolManager44EED0__Remove_44EED0` | 100 | game | `pool_free` | src/gobj.c |
| `0x44ef90` | `sub_44EF90` | 539 | game | `pl_revive` | src/gplitem.c, src/gplitem.h |
| `0x44f1b0` | `ps_auras_44F1B0` | 1131 | game | `ps_auras` | src/pstats.c, src/pstats.h |
| `0x44f620` | `sub_44F620` | 1317 | game | `status_add` | src/gplitem.c, src/gplitem.h |
| `0x44fb50` | `sub_44FB50` | 608 | game | `mot_locus` | src/gmotobj.c, src/gmotobj.h |
| `0x44fdb0` | `sub_44FDB0` | 235 | game | `act_near_ground` | src/gactidle.c, src/gactidle.h |
| `0x44fea0` | `sub_44FEA0` | 760 | game | `boost_add` | src/gdamage.c, src/gdamage.h |
| `0x4501a0` | `sub_4501A0` | 796 | game | `pl_attack` | src/gplstate.c, src/gplstate.h |
| `0x4504c0` | `sub_4504C0` | 481 | game | `pl_reset` | src/gscr_actor.c, src/gscr_actor.h |
| `0x4506b0` | `sub_4506B0` | 1041 | game | `pl_status` | src/gplstate.c, src/gplstate.h |
| `0x450ad0` | `sub_450AD0` | 6762 | game | `pl_state` | src/gplstate.c, src/gplstate.h |
| `0x452550` | `sub_452550` | 293 | game | `player_live` | src/gactpl.c, src/gactpl.h |
| `0x452680` | `sub_452680` | 163 | game | `player_live1` | src/gactpl.c, src/gactpl.h |
| `0x452730` | `state0_of_448F20_452730` | 801 | game | `actor_state0` | src/gactor.c, src/gactor.h |
| `0x452b00` | `sub_452B00` | 271 | game | `actor_gauge_draw` | src/gactdraw.c, src/gactdraw.h |
| `0x452c10` | `sub_452C10` | 2747 | game | `actor_draw_step` | src/gactdraw.c, src/gactdraw.h |
| `0x4536d0` | `fsin_4536D0` | 9 | game |  | src/gai.c |
| `0x4536e0` | `fcos_4536E0` | 9 | game |  | src/gai.c |
| `0x453700` | `Obj453700__InitFields_453700` | 43 | game | `ai_reset` | src/gai.c, src/gai.h |
| `0x453730` | `Obj453700__ResetMode2_453730` | 57 | game | `ai_reset2` | src/gai.c, src/gai.h |
| `0x453770` | `sub_453770` | 107 | game | `ai_face` | src/gai.c, src/gai.h |
| `0x4537e0` | `sub_4537E0` | 309 | game | `ai_hover` | src/gai.c, src/gai.h |
| `0x453920` | `sub_453920` | 195 | game | `ai_float` | src/gai.c, src/gai.h |
| `0x4539f0` | `Obj4539F0__sub_4539F0` | 39 | game | `ai_take_off` | src/genemy_c.c, src/genemy_c.h |
| `0x453a20` | `Obj453700__SetState_453A20` | 44 | game | `ai_stop` | src/gai.c, src/gai.h |
| `0x453a50` | `sub_453A50` | 162 | game | `ai_attack` | src/gai.c, src/gai.h |
| `0x453b00` | `Obj453700__CopyData744FromTable_453B00` | 43 | game | `ai_move_params` | src/gai.c, src/gai.h |
| `0x453b30` | `Obj453700__CopyData764FromTable_453B30` | 43 | game | `ai_hover_params` | src/gai.c, src/gai.h |
| `0x453b60` | `Obj453700__sub_453B60` | 98 | game | `act_ai_move` | src/gactidle.c, src/gactidle.h |
| `0x453bf0` | `sub_453BF0` | 336 | game | `actor_spawn` | src/gactnew.c, src/gactnew.h |
| `0x453d40` | `sub_453D40` | 297 | game | `ai_aim` | src/gai.c, src/gai.h |
| `0x453e80` | `sub_453E80` | 351 | game | `actor_spawn_child` | src/gactnew.c, src/gactnew.h |
| `0x453fe0` | `CountMatching_453FE0` | 205 | game | `ai_children` | src/genemy_c.c, src/genemy_c.h |
| `0x4540b0` | `sub_4540B0` | 258 | game | `ai_init` | src/gai.c, src/gai.h |
| `0x4541c0` | `sub_4541C0` | 321 | game | `ai_sees` | src/gai.c, src/gai.h |
| `0x454310` | `sub_454310` | 596 | game | `ai_chase` | src/gai.c, src/gai.h |
| `0x454570` | `sub_454570` | 390 | game | `ai_step_ahead` | src/gai.c, src/gai.h |
| `0x454700` | `sub_454700` | 292 | game | `ai_probe` | src/gai.c, src/gai.h |
| `0x454830` | `sub_454830` | 460 | game | `ai_walk` | src/gai.c, src/gai.h |
| `0x454a00` | `sub_454A00` | 1154 | game | `ai_hit` | src/gaistep.c, src/gaistep.h |
| `0x454e90` | `Obj453700__EventDispatch_454E90` | 114 | game | `ai_event` | src/gaistep.c, src/gaistep.h |
| `0x454f10` | `sub_454F10` | 1429 | game | `ai_prestep` | src/gaistep.c, src/gaistep.h |
| `0x4554b0` | `sub_4554B0` | 542 | game | `ai_wander` | src/gai.c, src/gai.h |
| `0x4556d0` | `sub_4556D0` | 1344 | game | `ai_die` | src/gaistep.c, src/gaistep.h |
| `0x455c10` | `sub_455C10` | 132 | game | `ai_idle` | src/gai.c, src/gai.h |
| `0x455cc0` | `fsin_455CC0` | 9 | game |  | src/genemy_b.c, src/genemy_c.c, src/genemy_d.c, src/genemy_e.c, src/genemy_f.c, src/genemy_h.c |
| `0x455cd0` | `fcos_455CD0` | 9 | game |  | src/genemy_b.c, src/genemy_c.c, src/genemy_d.c, src/genemy_e.c, src/genemy_f.c, src/genemy_h.c |
| `0x455d20` | `sub_455D20` | 519 | game | `enemy_ai33` | src/genemy_e.c, src/genemy_e.h |
| `0x455f70` | `sub_455F70` | 660 | game | `enemy_ai48` | src/genemy_e.c, src/genemy_e.h |
| `0x456210` | `sub_456210` | 282 | game | `view_cone` | src/rview.c, src/rview.h |
| `0x456380` | `sub_456380` | 54 | game | `view_sees` | src/rview.c, src/rview.h |
| `0x4563c0` | `sub_4563C0` | 579 | game | `enemy_ai71` | src/genemy_c.c, src/genemy_c.h |
| `0x456610` | `state71_of_448F20_456610` | 258 | game | `actor_shell` | src/gactor.c |
| `0x456720` | `sub_456720` | 579 | game | `enemy_ai72` | src/genemy_c.c, src/genemy_c.h |
| `0x456970` | `state72_of_448F20_456970` | 258 | game | `actor_shell` | src/gactor.c |
| `0x456a80` | `state6_of_448F20_456A80` | 236 | game | `actor_shell` | src/gactor.c |
| `0x456b70` | `state33_of_448F20_456B70` | 243 | game | `actor_shell` | src/gactor.c |
| `0x456c70` | `state34_of_448F20_456C70` | 236 | game | `actor_shell` | src/gactor.c |
| `0x456d60` | `state43_of_448F20_456D60` | 236 | game | `actor_shell` | src/gactor.c |
| `0x456e50` | `state48_of_448F20_456E50` | 243 | game | `actor_shell` | src/gactor.c |
| `0x456f50` | `state53_of_448F20_456F50` | 236 | game | `actor_shell` | src/gactor.c |
| `0x457040` | `state54_of_448F20_457040` | 236 | game | `actor_shell` | src/gactor.c |
| `0x457130` | `state56_of_448F20_457130` | 236 | game | `actor_shell` | src/gactor.c |
| `0x457220` | `state57_of_448F20_457220` | 236 | game | `actor_shell` | src/gactor.c |
| `0x457310` | `state58_of_448F20_457310` | 236 | game | `actor_shell` | src/gactor.c |
| `0x457400` | `sub_457400` | 975 | game | `enemy50_ai` | src/genemy_a.c, src/genemy_a.h |
| `0x4577f0` | `state50_of_448F20_4577F0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4578f0` | `sub_4578F0` | 262 | game | `enemy51_ai` | src/genemy_a.c, src/genemy_a.h |
| `0x457a00` | `state51_of_448F20_457A00` | 243 | game | `actor_shell` | src/gactor.c |
| `0x457b00` | `sub_457B00` | 611 | game | `enemy52_ai` | src/genemy_a.c, src/genemy_a.h |
| `0x457d70` | `state52_of_448F20_457D70` | 243 | game | `actor_shell` | src/gactor.c |
| `0x457e70` | `sub_457E70` | 509 | game | `enemy55_ai` | src/genemy_a.c, src/genemy_a.h |
| `0x458070` | `state55_of_448F20_458070` | 243 | game | `actor_shell` | src/gactor.c |
| `0x458170` | `sub_458170` | 1359 | game | `enemy_ai59` | src/genemy_f.c, src/genemy_f.h |
| `0x4586d0` | `state59_of_448F20_4586D0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4587d0` | `sub_4587D0` | 470 | game | `enemy60_ai` | src/genemy_a.c, src/genemy_a.h |
| `0x4589b0` | `state60_of_448F20_4589B0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x458ab0` | `sub_458AB0` | 8255 | game | `enemy_ai61` | src/genemy_h.c, src/genemy_h.h |
| `0x45ab10` | `state61_of_448F20_45AB10` | 395 | game | `actor_shell` | src/gactor.c |
| `0x45aca0` | `sub_45ACA0` | 1458 | game | `enemy_ai62` | src/genemy_c.c, src/genemy_c.h |
| `0x45b260` | `state62_of_448F20_45B260` | 258 | game | `actor_shell` | src/gactor.c |
| `0x45b370` | `sub_45B370` | 489 | game | `enemy_ai63` | src/genemy_c.c, src/genemy_c.h |
| `0x45b560` | `state63_of_448F20_45B560` | 258 | game | `actor_shell` | src/gactor.c |
| `0x45b670` | `sub_45B670` | 1819 | game | `enemy_ai64` | src/genemy_e.c, src/genemy_e.h |
| `0x45bdb0` | `state64_of_448F20_45BDB0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45beb0` | `sub_45BEB0` | 1413 | game | `enemy_ai65` | src/genemy_e.c, src/genemy_e.h |
| `0x45c450` | `state65_of_448F20_45C450` | 258 | game | `actor_shell` | src/gactor.c |
| `0x45c560` | `sub_45C560` | 1497 | game | `enemy_ai66` | src/genemy_e.c, src/genemy_e.h |
| `0x45cb50` | `state66_of_448F20_45CB50` | 258 | game | `actor_shell` | src/gactor.c |
| `0x45cc60` | `sub_45CC60` | 1610 | game | `enemy_ai67` | src/genemy_e.c, src/genemy_e.h |
| `0x45d2c0` | `state67_of_448F20_45D2C0` | 258 | game | `actor_shell` | src/gactor.c |
| `0x45d3d0` | `sub_45D3D0` | 1906 | game | `enemy_ai68` | src/genemy_f.c, src/genemy_f.h |
| `0x45db50` | `state68_of_448F20_45DB50` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45dc50` | `sub_45DC50` | 1472 | game | `enemy_ai69` | src/genemy_f.c, src/genemy_f.h |
| `0x45e210` | `state69_of_448F20_45E210` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45e310` | `sub_45E310` | 1383 | game | `enemy_ai70` | src/genemy_f.c, src/genemy_f.h |
| `0x45e890` | `state70_of_448F20_45E890` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45e990` | `sub_45E990` | 975 | game | `enemy_ai3` | src/genemy_d.c, src/genemy_d.h |
| `0x45ed60` | `state3_of_448F20_45ED60` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45ee60` | `sub_45EE60` | 777 | game | `enemy_ai4` | src/genemy_e.c, src/genemy_e.h |
| `0x45f170` | `state4_of_448F20_45F170` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45f270` | `sub_45F270` | 752 | game | `enemy5_ai` | src/genemy_a.c, src/genemy_a.h |
| `0x45f560` | `state5_of_448F20_45F560` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45f660` | `sub_45F660` | 697 | game | `enemy_ai7` | src/genemy_d.c, src/genemy_d.h |
| `0x45f920` | `state7_of_448F20_45F920` | 243 | game | `actor_shell` | src/gactor.c |
| `0x45fa20` | `sub_45FA20` | 1819 | game | `enemy_ai8` | src/genemy_e.c, src/genemy_e.h |
| `0x460160` | `state8_of_448F20_460160` | 243 | game | `actor_shell` | src/gactor.c |
| `0x460260` | `sub_460260` | 647 | game | `enemy_ai9` | src/genemy_d.c, src/genemy_d.h |
| `0x4604f0` | `state9_of_448F20_4604F0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4605f0` | `sub_4605F0` | 817 | game | `enemy_ai10` | src/genemy_d.c, src/genemy_d.h |
| `0x460930` | `state10_of_448F20_460930` | 243 | game | `actor_shell` | src/gactor.c |
| `0x460a30` | `sub_460A30` | 841 | game | `enemy11_ai` | src/genemy_a.c, src/genemy_a.h |
| `0x460d80` | `state11_of_448F20_460D80` | 243 | game | `actor_shell` | src/gactor.c |
| `0x460e80` | `sub_460E80` | 480 | game | `enemy_ai12` | src/genemy_c.c, src/genemy_c.h |
| `0x461060` | `state12_of_448F20_461060` | 243 | game | `actor_shell` | src/gactor.c |
| `0x461160` | `sub_461160` | 689 | game | `enemy_ai13` | src/genemy_c.c, src/genemy_c.h |
| `0x461420` | `state13_of_448F20_461420` | 243 | game | `actor_shell` | src/gactor.c |
| `0x461520` | `sub_461520` | 551 | game | `enemy_ai14` | src/genemy_b.c, src/genemy_b.h |
| `0x461750` | `state14_of_448F20_461750` | 243 | game | `actor_shell` | src/gactor.c |
| `0x461850` | `sub_461850` | 470 | game | `enemy_ai15` | src/genemy_b.c, src/genemy_b.h |
| `0x461a30` | `state15_of_448F20_461A30` | 243 | game | `actor_shell` | src/gactor.c |
| `0x461b30` | `sub_461B30` | 328 | game | `enemy_ai16` | src/genemy_b.c, src/genemy_b.h |
| `0x461c80` | `state16_of_448F20_461C80` | 243 | game | `actor_shell` | src/gactor.c |
| `0x461d80` | `sub_461D80` | 942 | game | `enemy_ai17` | src/genemy_b.c, src/genemy_b.h |
| `0x462150` | `state17_of_448F20_462150` | 243 | game | `actor_shell` | src/gactor.c |
| `0x462250` | `sub_462250` | 2403 | game | `enemy_ai18` | src/genemy_f.c, src/genemy_f.h |
| `0x462bd0` | `state18_of_448F20_462BD0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x462cd0` | `sub_462CD0` | 435 | game | `enemy_ai19` | src/genemy_c.c, src/genemy_c.h |
| `0x462e90` | `state19_of_448F20_462E90` | 243 | game | `actor_shell` | src/gactor.c |
| `0x462f90` | `sub_462F90` | 555 | game | `enemy_ai20` | src/genemy_g.c, src/genemy_g.h |
| `0x4631c0` | `state20_of_448F20_4631C0` | 278 | game | `actor_shell` | src/gactor.c |
| `0x4632e0` | `sub_4632E0` | 908 | game | `enemy_ai21` | src/genemy_d.c, src/genemy_d.h |
| `0x463670` | `state21_of_448F20_463670` | 243 | game | `actor_shell` | src/gactor.c |
| `0x463770` | `sub_463770` | 987 | game | `enemy_ai22` | src/genemy_e.c, src/genemy_e.h |
| `0x463b50` | `state22_of_448F20_463B50` | 243 | game | `actor_shell` | src/gactor.c |
| `0x463c50` | `sub_463C50` | 1546 | game | `enemy_ai23` | src/genemy_e.c, src/genemy_e.h |
| `0x464260` | `state23_of_448F20_464260` | 243 | game | `actor_shell` | src/gactor.c |
| `0x464360` | `sub_464360` | 543 | game | `enemy_ai24` | src/genemy_c.c, src/genemy_c.h |
| `0x464580` | `state24_of_448F20_464580` | 243 | game | `actor_shell` | src/gactor.c |
| `0x464680` | `sub_464680` | 1207 | game | `enemy_ai25` | src/genemy_c.c, src/genemy_c.h |
| `0x464b50` | `state25_of_448F20_464B50` | 243 | game | `actor_shell` | src/gactor.c |
| `0x464c50` | `sub_464C50` | 1040 | game | `enemy_ai26` | src/genemy_d.c, src/genemy_d.h |
| `0x465060` | `state26_of_448F20_465060` | 243 | game | `actor_shell` | src/gactor.c |
| `0x465160` | `sub_465160` | 1394 | game | `enemy_ai27` | src/genemy_f.c, src/genemy_f.h |
| `0x4656f0` | `state27_of_448F20_4656F0` | 250 | game | `actor_shell` | src/gactor.c |
| `0x4657f0` | `sub_4657F0` | 1472 | game | `enemy_ai28` | src/genemy_f.c, src/genemy_f.h |
| `0x465db0` | `state28_of_448F20_465DB0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x465eb0` | `sub_465EB0` | 1020 | game | `enemy_ai29` | src/genemy_f.c, src/genemy_f.h |
| `0x4662c0` | `state29_of_448F20_4662C0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4663c0` | `sub_4663C0` | 964 | game | `enemy_ai30` | src/genemy_d.c, src/genemy_d.h |
| `0x466790` | `state30_of_448F20_466790` | 243 | game | `actor_shell` | src/gactor.c |
| `0x466890` | `sub_466890` | 965 | game | `enemy_ai31` | src/genemy_b.c, src/genemy_b.h |
| `0x466c70` | `state31_of_448F20_466C70` | 243 | game | `actor_shell` | src/gactor.c |
| `0x466d70` | `sub_466D70` | 965 | game | `enemy_ai32` | src/genemy_b.c, src/genemy_b.h |
| `0x467150` | `state32_of_448F20_467150` | 243 | game | `actor_shell` | src/gactor.c |
| `0x467250` | `sub_467250` | 621 | game | `enemy_ai35` | src/genemy_d.c, src/genemy_d.h |
| `0x4674c0` | `state35_of_448F20_4674C0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4675c0` | `sub_4675C0` | 496 | game | `enemy_ai36` | src/genemy_b.c, src/genemy_b.h |
| `0x4677b0` | `state36_of_448F20_4677B0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4678b0` | `sub_4678B0` | 807 | game | `enemy_ai37` | src/genemy_f.c, src/genemy_f.h |
| `0x467be0` | `state37_of_448F20_467BE0` | 300 | game | `actor_shell` | src/gactor.c |
| `0x467d10` | `sub_467D10` | 687 | game | `enemy_ai38` | src/genemy_f.c, src/genemy_f.h |
| `0x467fe0` | `state38_of_448F20_467FE0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4680e0` | `sub_4680E0` | 623 | game | `enemy_ai39` | src/genemy_b.c, src/genemy_b.h |
| `0x468350` | `state39_of_448F20_468350` | 243 | game | `actor_shell` | src/gactor.c |
| `0x468450` | `sub_468450` | 903 | game | `enemy_ai40` | src/genemy_c.c, src/genemy_c.h |
| `0x468810` | `state40_of_448F20_468810` | 243 | game | `actor_shell` | src/gactor.c |
| `0x468910` | `sub_468910` | 1882 | game | `enemy_ai41` | src/genemy_f.c, src/genemy_f.h |
| `0x469070` | `state41_of_448F20_469070` | 409 | game | `actor_shell` | src/gactor.c |
| `0x469210` | `sub_469210` | 355 | game | `enemy_ai42` | src/genemy_d.c, src/genemy_d.h |
| `0x469380` | `state42_of_448F20_469380` | 243 | game | `actor_shell` | src/gactor.c |
| `0x469480` | `sub_469480` | 328 | game | `enemy_ai44` | src/genemy_b.c, src/genemy_b.h |
| `0x4695d0` | `state44_of_448F20_4695D0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x4696d0` | `sub_4696D0` | 964 | game | `enemy_ai45` | src/genemy_f.c, src/genemy_f.h |
| `0x469ab0` | `state45_of_448F20_469AB0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x469bb0` | `sub_469BB0` | 4648 | game | `enemy_ai46` | src/genemy_f.c, src/genemy_f.h |
| `0x46adf0` | `state46_of_448F20_46ADF0` | 275 | game | `actor_shell` | src/gactor.c |
| `0x46af10` | `sub_46AF10` | 1845 | game | `enemy_ai47` | src/genemy_f.c, src/genemy_f.h |
| `0x46b650` | `state47_of_448F20_46B650` | 703 | game | `actor_shell` | src/gactor.c |
| `0x46b910` | `sub_46B910` | 2268 | game | `enemy_ai49` | src/genemy_f.c, src/genemy_f.h |
| `0x46c1f0` | `state49_of_448F20_46C1F0` | 243 | game | `actor_shell` | src/gactor.c |
| `0x46c310` | `GoBase_426__GoBase_426_46C310` | 167 | game | `gobase_init` | src/geffect.c, src/geffect.h |
| `0x46c3c0` | `fsin_46C3C0` | 9 | game |  | src/gdamage.c |
| `0x46c3d0` | `fcos_46C3D0` | 9 | game |  | src/gactpush.c |
| `0x46c450` | `sub_46C450` | 775 | game | `coll_test` | src/gactpush.c, src/gactpush.h |
| `0x46c760` | `sub_46C760` | 59 | game | `hp_hud` | src/gdamage.c, src/gdamage.h |
| `0x46c7a0` | `AddVal_46C7A0` | 148 | game | `hp_add` | src/gdamage.c, src/gdamage.h |
| `0x46c840` | `AddVal_46C840` | 56 | game | `emel_add` | src/genemy_c.c, src/genemy_c.h |
| `0x46c880` | `AddVal_46C880` | 69 | game | `gold_add` | src/genemy_c.c, src/genemy_c.h |
| `0x46c8d0` | `sub_46C8D0` | 124 | game |  | src/gdamage.c |
| `0x46c980` | `sub_46C980` | 86 | game | `exp_award` | src/gdamage.c, src/gdamage.h |
| `0x46c9e0` | `sub_46C9E0` | 148 | game | `boss_award` | src/gboss2.c, src/gboss2.h |
| `0x46ca80` | `sub_46CA80` | 122 | game | `contact_seen` | src/gactpush.c, src/gactpush.h |
| `0x46cb00` | `sub_46CB00` | 177 | game |  | src/gdamage.c, src/gdamage.h |
| `0x46cbc0` | `sub_46CBC0` | 79 | game |  | src/gdamage.c |
| `0x46cc50` | `sub_46CC50` | 182 | game |  | src/gdamage.c, src/gdamage.h |
| `0x46cd10` | `ShowDamageNumberPopup_46CD10` | 234 | game | `dmg_number` | src/gdamage.c, src/gdamage.h |
| `0x46ce00` | `sub_46CE00` | 464 | game | `dmg_roll` | src/gdamage.c, src/gdamage.h |
| `0x46cfd0` | `sub_46CFD0` | 520 | game | `dmg_player` | src/gdamage.c, src/gdamage.h |
| `0x46d1e0` | `sub_46D1E0` | 398 | game | `dmg_ally` | src/gdamage.c, src/gdamage.h |
| `0x46d370` | `sub_46D370` | 2015 | game | `hit_object` | src/gboss5.h, src/ghit.c, src/ghit.h |
| `0x46db80` | `sub_46DB80` | 3494 | game | `hurt_actor` | src/gdamage.c, src/gdamage.h |
| `0x46e930` | `sub_46E930` | 1369 | game | `hurt_player` | src/gdamage.c, src/gdamage.h |
| `0x46ee90` | `sub_46EE90` | 282 | game | `hit_player` | src/ghit.c, src/ghit.h |
| `0x46efb0` | `sub_46EFB0` | 226 | game | `hit_actor` | src/ghit.c, src/ghit.h |
| `0x46f0a0` | `sub_46F0A0` | 908 | game | `hit_test` | src/ghit.c, src/ghit.h |
| `0x46f4c0` | `Obj46F4C0__GetItem_46F4C0` | 33 | game | `boss1_coll` | src/gboss1.c, src/gboss1.h |
| `0x46f500` | `GoBoss1__ReleaseResources_46F500` | 11 | game | `boss1_tex_lost` | src/gdevice.c, src/gdevice.h |
| `0x46f570` | `NormalizeAngle_46F570` | 125 | game | `ang_norm` | src/gmath.c, src/gmath.h |
| `0x46f650` | `GoBoss1__InitTexture_46F650` | 77 | game | `boss1_tex_reset` | src/gdevice.c, src/gdevice.h |
| `0x46f710` | `sub_46F710` | 346 | game | `boss1_dtor` | src/gboss1.c, src/gboss1.h |
| `0x46f870` | `PoolManager46F870__Remove_46F870` | 100 | game | `pool_free` | src/gobj.c |
| `0x46f900` | `boss1_draw_46F900` | 276 | game | `boss1_draw` | src/ractor.c, src/ractor.h |
| `0x46fa20` | `boss1_part_draw_46FA20` | 100 | game | `boss1_part_draw` | src/ractor.c, src/ractor.h |
| `0x46fa90` | `GoBoss1__VectorDeletingDestructor_46FA90` | 32 | game | `boss1_delete` | src/gboss1.c, src/gboss1.h |
| `0x46fab0` | `GoBoss1__GoBoss1_46FAB0` | 93 | game |  | src/gboss1.c, src/gboss1.h |
| `0x46fb10` | `sub_46FB10` | 174 | game | `boss1_new` | src/gboss1.c, src/gboss1.h |
| `0x46fbc0` | `sub_46FBC0` | 1236 | game | `boss1_think` | src/gboss1.c, src/gboss1.h |
| `0x4700a0` | `GoBoss1__vf8` | 8397 | game | `boss1_update` | src/gboss1.c, src/gboss1.h |
| `0x472170` | `sub_472170` | 2110 | game | `boss1_setup` | src/gboss1.c, src/gboss1.h |
| `0x472a10` | `GoBoss2__ReleaseResources_472A10` | 11 | game | `boss2_tex_lost` | src/gdevice.c, src/gdevice.h |
| `0x472a20` | `fsin_472A20` | 9 | game | `boss2_fsin` | src/gboss2.c, src/gboss2.h |
| `0x472a30` | `fcos_472A30` | 9 | game | `boss2_fcos` | src/gboss2.c, src/gboss2.h |
| `0x472a40` | `GoBoss2__InitTexture_472A40` | 77 | game | `boss2_tex_reset` | src/gdevice.c, src/gdevice.h |
| `0x472a90` | `sub_472A90` | 69 | game |  | src/gboss2.c, src/gboss2.h |
| `0x472ae0` | `sub_472AE0` | 253 | game | `boss2_dtor` | src/gboss2.c, src/gboss2.h |
| `0x472be0` | `PoolManager472BE0__Remove_472BE0` | 100 | game | `pool_free` | src/gobj.c |
| `0x472c60` | `sub_472C60` | 1068 | game | `boss2_setup` | src/gboss2.c, src/gboss2.h |
| `0x473090` | `sub_473090` | 120 | game | `boss2_draw` | src/gmisc2.c, src/gmisc2.h |
| `0x473110` | `GoBoss2__VectorDeletingDestructor_473110` | 32 | game | `boss2_delete` | src/gboss2.c, src/gboss2.h |
| `0x473180` | `sub_473180` | 183 | game | `boss2_new` | src/gboss2.c, src/gboss2.h |
| `0x473240` | `sub_473240` | 940 | game | `boss2_pick_target` | src/gboss2.c, src/gboss2.h |
| `0x473600` | `GoBoss2__vf8` | 7755 | game | `boss2_update` | src/gboss2.c, src/gboss2.h |
| `0x4754c0` | `GoBoss3__ReleaseResources_4754C0` | 11 | game | `boss3_tex_lost` | src/gdevice.c, src/gdevice.h |
| `0x4754d0` | `sub_4754D0` | 105 | game | `boss3_tile_x` | src/gboss3.c, src/gboss3.h |
| `0x475540` | `sub_475540` | 52 | game | `boss3_tile_z` | src/gboss3.c, src/gboss3.h |
| `0x475580` | `sub_475580` | 186 | game | `boss3_aim` | src/gboss3.c, src/gboss3.h |
| `0x475650` | `GoBoss3__InitTexture_475650` | 77 | game | `boss3_tex_reset` | src/gdevice.c, src/gdevice.h |
| `0x4756f0` | `sub_4756F0` | 442 | game | `boss3_dtor` | src/gboss3.c, src/gboss3.h |
| `0x4758b0` | `PoolManager4758B0__Remove_4758B0` | 100 | game | `pool_free` | src/gobj.c |
| `0x475930` | `sub_475930` | 1167 | game | `boss3_setup` | src/gboss3.c, src/gboss3.h |
| `0x475dc0` | `sub_475DC0` | 364 | game | `boss3_floor` | src/gboss3.c, src/gboss3.h |
| `0x475f30` | `sub_475F30` | 1759 | game | `boss3_crack` | src/gboss3.c, src/gboss3.h |
| `0x476610` | `sub_476610` | 115 | game | `boss3_draw` | src/gboss3.c, src/gboss3.h |
| `0x476690` | `GoBoss3__VectorDeletingDestructor_476690` | 32 | game | `boss3_delete` | src/gboss3.c, src/gboss3.h |
| `0x476700` | `sub_476700` | 183 | game | `boss3_new` | src/gboss3.c, src/gboss3.h |
| `0x4767c0` | `sub_4767C0` | 159 | game | `boss3_next` | src/gboss3.c, src/gboss3.h |
| `0x476860` | `sub_476860` | 4391 | game | `boss3_think` | src/gboss3.c, src/gboss3.h |
| `0x4779b0` | `method_GoBoss3_virtual_8_4779B0` | 3249 | game | `boss3_update` | src/gboss3.c, src/gboss3.h |
| `0x4786f0` | `sub_4786F0` | 107 | game | `boss4_guard` | src/gboss4.c, src/gboss4.h |
| `0x478760` | `GoBoss4__ReleaseResources_478760` | 11 | game | `boss4_tex_lost` | src/gboss4.c, src/gboss4.h |
| `0x478770` | `Boss478__Start_478770` | 58 | game | `boss4_summon` | src/gboss4.c, src/gboss4.h |
| `0x4787c0` | `GoBoss4__InitTexture_4787C0` | 77 | game | `boss4_tex_reset` | src/gboss4.c, src/gboss4.h |
| `0x478810` | `sub_478810` | 82 | game |  | src/gboss4.c, src/gboss4.h |
| `0x478870` | `sub_478870` | 373 | game | `boss4_dtor` | src/gboss4.c, src/gboss4.h |
| `0x4789f0` | `PoolManager4789F0__Remove_4789F0` | 100 | game | `pool_free` | src/gobj.c |
| `0x478a70` | `sub_478A70` | 1116 | game | `boss4_setup` | src/gboss4.c, src/gboss4.h |
| `0x478ee0` | `sub_478EE0` | 121 | game | `boss4_draw` | src/gboss4.c, src/gboss4.h |
| `0x478f60` | `GoBoss4__VectorDeletingDestructor_478F60` | 32 | game | `boss4_delete` | src/gboss4.c, src/gboss4.h |
| `0x478f80` | `GoBoss4__GoBoss4_478F80` | 93 | game |  | src/gboss4.c, src/gboss4.h |
| `0x478fe0` | `sub_478FE0` | 174 | game | `boss4_new` | src/gboss4.c, src/gboss4.h |
| `0x479090` | `sub_479090` | 685 | game | `boss4_summons` | src/gboss4.c, src/gboss4.h |
| `0x479360` | `sub_479360` | 605 | game | `boss4_rocks` | src/gboss4.c, src/gboss4.h |
| `0x4795c0` | `sub_4795C0` | 5759 | game | `boss4_think` | src/gboss4.c, src/gboss4.h |
| `0x47ac50` | `GoBoss4__vf8` | 11353 | game | `boss4_update` | src/gboss4.c, src/gboss4.h |
| `0x47d920` | `fsin_47D920` | 9 | game | `boss5_fsin` | src/gboss5.c, src/gboss5.h |
| `0x47d930` | `fcos_47D930` | 9 | game | `boss5_fcos` | src/gboss5.c, src/gboss5.h |
| `0x47d940` | `GoBoss5__ReleaseResources_47D940` | 11 | game | `boss5_tex_lost` | src/gdevice.c, src/gdevice.h |
| `0x47d960` | `sub_47D960` | 254 | game | `boss5_shell_burst` | src/gboss5.c, src/gboss5.h |
| `0x47da60` | `GoBoss5__InitTexture_47DA60` | 77 | game | `boss5_tex_reset` | src/gboss5.c, src/gboss5.h |
| `0x47dab0` | `sub_47DAB0` | 69 | game |  | src/gboss5.c, src/gboss5.h |
| `0x47db00` | `sub_47DB00` | 508 | game | `boss5_dtor` | src/gboss5.c, src/gboss5.h |
| `0x47dd00` | `PoolManager47DD00__Remove_47DD00` | 100 | game | `pool_free` | src/gobj.c |
| `0x47dd80` | `sub_47DD80` | 1340 | game | `boss5_setup` | src/gboss5.c, src/gboss5.h |
| `0x47e2e0` | `sub_47E2E0` | 1261 | game | `boss5_draw` | src/gboss5.c, src/gboss5.h |
| `0x47e7d0` | `GoBoss5__VectorDeletingDestructor_47E7D0` | 32 | game | `boss5_delete` | src/gboss5.c, src/gboss5.h |
| `0x47e7f0` | `GoBossCtor_47E7F0` | 75 | game |  | src/gboss5.c, src/gboss5.h |
| `0x47e840` | `RandomMod_47E840` | 88 | game | `random_mod` | src/gxxnew.c, src/gxxnew.h |
| `0x47e8a0` | `sub_47E8A0` | 183 | game | `boss5_new` | src/gboss5.c, src/gboss5.h |
| `0x47e960` | `sub_47E960` | 1599 | game | `boss5_summons` | src/gboss5.c, src/gboss5.h |
| `0x47efa0` | `sub_47EFA0` | 151 | game | `boss5_pick` | src/gboss5.c, src/gboss5.h |
| `0x47f040` | `sub_47F040` | 6789 | game | `boss5_think` | src/gboss5.c, src/gboss5.h |
| `0x480af0` | `rdata_ref_00480af0` | 4685 | game | `boss5_update` | src/gboss5.c, src/gboss5.h |
| `0x481db0` | `fsin_481DB0` | 9 | game |  | src/gboss7.c, src/gboss7.h |
| `0x481dc0` | `fcos_481DC0` | 9 | game |  | src/gboss7.c, src/gboss7.h |
| `0x481dd0` | `GoBoss8__ReleaseResources_481DD0` | 11 | game | `boss7_tex_lost` | src/gdevice.c, src/gdevice.h |
| `0x481de0` | `UpdateHierarchy_481DE0` | 110 | game |  | src/gboss7.c, src/gboss7.h |
| `0x481e50` | `sub_481E50` | 255 | game |  | src/gboss7.c, src/gboss7.h |
| `0x481f50` | `sub_481F50` | 308 | game |  | src/gboss7.c, src/gboss7.h |
| `0x482090` | `GoBoss8__InitTexture_482090` | 77 | game | `boss7_tex_reset` | src/gdevice.c, src/gdevice.h |
| `0x4820e0` | `sub_4820E0` | 72 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x482130` | `sub_482130` | 337 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x482290` | `PoolManager482290__Remove_482290` | 100 | game | `pool_free` | src/gobj.c |
| `0x482310` | `sub_482310` | 1564 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x482930` | `sub_482930` | 371 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x482ab0` | `sub_482AB0` | 161 | game |  | src/gboss7.c, src/gboss7.h |
| `0x482b60` | `GoBoss7__VectorDeletingDestructor_482B60` | 32 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x482b80` | `GoBoss7__GoBoss7_482B80` | 78 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x482bd0` | `sub_482BD0` | 174 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x482c80` | `sub_482C80` | 455 | game |  | src/gboss7.c, src/gboss7.h |
| `0x482e50` | `sub_482E50` | 866 | game |  | src/gboss7.c, src/gboss7.h |
| `0x4831c0` | `GoBoss7__virtual_8_4831C0` | 18550 | game |  | src/gboss7.c, src/gboss7.h |
| `0x487aa0` | `fsin_487AA0` | 9 | game |  | src/gboss8a.c, src/gboss8a.h |
| `0x487ab0` | `fcos_487AB0` | 9 | game |  | src/gboss8a.c, src/gboss8a.h |
| `0x487b00` | `sub_487B00` | 171 | game |  | src/gboss8.c, src/gboss8.h |
| `0x487bb0` | `Pool_487BB0__Walk_487BB0` | 103 | game |  | src/gboss8.c, src/gboss8.h |
| `0x487c90` | `sub_487C90` | 85 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x487cf0` | `sub_487CF0` | 242 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x487df0` | `PoolManager487DF0__Remove_487DF0` | 100 | game | `pool_free` | src/gobj.c |
| `0x487e70` | `sub_487E70` | 3260 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x488b30` | `sub_488B30` | 5727 | game |  | src/gboss8m.c, src/gboss8m.h |
| `0x48a1d0` | `sub_48A1D0` | 917 | game |  | src/gboss8.c, src/gboss8.h |
| `0x48a570` | `sub_48A570` | 418 | game |  | src/gboss8.c, src/gboss8.h |
| `0x48a720` | `sub_48A720` | 573 | game |  | src/gboss8.c, src/gboss8.h |
| `0x48a960` | `sub_48A960` | 854 | game |  | src/gboss8.c, src/gboss8.h |
| `0x48acc0` | `sub_48ACC0` | 636 | game |  | src/gboss8.c, src/gboss8.h |
| `0x48af40` | `sub_48AF40` | 303 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x48b070` | `GoBoss8__VectorDeletingDestructor_48B070` | 32 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x48b090` | `GoBoss8__GoBoss8_48B090` | 96 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x48b0f0` | `sub_48B0F0` | 146 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x48b190` | `sub_48B190` | 7206 | game |  | src/gboss8a.c, src/gboss8a.h |
| `0x48ce10` | `method_GoBoss8_virtual_8_48CE10` | 1783 | game |  | src/gboss8.c, src/gboss8.h |
| `0x48d520` | `sub_48D520` | 351 | game | `boss_script_cmd` | src/gmisc.c, src/gmisc.h |
| `0x48d730` | `Obj48D730__Clamp_48D730` | 30 | game | `emotion_expire` | src/gscr_act.c, src/gscr_act.h |
| `0x48d750` | `Obj48D750__SetFields_48D750` | 33 | game | `emotion_set` | src/gscr_act.c, src/gscr_act.h |
| `0x48d780` | `GoEmotion__VectorDeletingDestructor_48D780` | 99 | game | `emotion_delete` | src/gscr_act.c, src/gscr_act.h |
| `0x48d800` | `emotion_update_48D800` | 835 | game | `emotion_update` | src/gemotion.c, src/gemotion.h |
| `0x48db50` | `GoEmotion__GoEmotion_48DB50` | 132 | game | `emotion_ctor` | src/gscr_act.c, src/gscr_act.h |
| `0x48dc40` | `GoLocusSword___GoLocusSword_48DC40` | 89 | game | `locus_dtor` | src/gdtor.c, src/gdtor.h |
| `0x48dca0` | `sub_48DCA0` | 440 | game | `locus_setup` | src/gmotobj.c, src/gmotobj.h |
| `0x48de70` | `locus_draw_48DE70` | 114 | game | `locus_draw` | src/rlocus.c, src/rlocus.h |
| `0x48df00` | `GoLocusSword__VectorDeletingDestructor_48DF00` | 32 | game | `locus_delete` | src/gdtor.c, src/gdtor.h |
| `0x48df40` | `GoLocusSword__GoLocusSword_48DF40` | 132 | game | `locus_new` | src/gmotobj.c, src/gmotobj.h |
| `0x48dfd0` | `GoLocusSword__vf8` | 3174 | game | `locus_update` | src/glocus.c, src/glocus.h |
| `0x48ec70` | `Obj48EC__InitState_48EC70` | 83 | game | `mesh_coll_set` | src/gscr_scene.c, src/gscr_scene.h |
| `0x48ece0` | `Obj48EC__Dispatch_48ECE0` | 29 | game | `mesh_decal` | src/gshadow.c, src/gshadow.h |
| `0x48ed00` | `Obj48EC__Dispatch_48ED00` | 29 | game | `mesh_ray_b` | src/gcast.c, src/gcast.h |
| `0x48ed20` | `Obj48EC__Dispatch_48ED20` | 29 | game | `mesh_ray_a` | src/gcast.c, src/gcast.h |
| `0x48ed40` | `Obj48EC__Dispatch_48ED40` | 29 | game | `mesh_sweep_a` | src/gcast.c, src/gcast.h |
| `0x48ed60` | `Obj48EC__Dispatch_48ED60` | 29 | game | `mesh_ray_c` | src/gcast.c, src/gcast.h |
| `0x48ed80` | `Obj48EC__Dispatch_48ED80` | 29 | game |  | src/gcast.c, src/gcast.h |
| `0x48eda0` | `Obj48EDA0__GetOffsetPtr_48EDA0` | 31 | game | `mesh_node` | src/gscr_xx.c, src/gscr_xx.h |
| `0x48eee0` | `sub_48EEE0` | 230 | game | `mesh_dtor` | src/gdtor.c, src/gdtor.h |
| `0x48efd0` | `mesh_xform_48EFD0` | 115 | game | `mesh_xform` | src/gupdate.c, src/gupdate.h |
| `0x48f050` | `sub_48F050` | 59 | game | `mesh_draw` | src/gupdate.c, src/gupdate.h |
| `0x48f090` | `sub_48F090` | 257 | game | `mesh_new` | src/gscr_scene.c, src/gscr_scene.h |
| `0x48f1a0` | `GoMesh__VectorDeletingDestructor_48F1A0` | 32 | game | `mesh_delete` | src/gdtor.c, src/gdtor.h |
| `0x48f1c0` | `sub_48F1C0` | 1369 | game | `mesh_setup` | src/gwnddemo.c, src/gwnddemo.h |
| `0x48f720` | `mesh_queue1_48F720` | 218 | game |  | src/gupdate.c |
| `0x48f800` | `mesh_queue0_48F800` | 198 | game |  | src/gupdate.c |
| `0x48f8d0` | `mesh_update_48F8D0` | 457 | game | `mesh_update` | src/gupdate.c, src/gupdate.h |
| `0x48fb00` | `Obj48FB00__SetFloat_48FB00` | 20 | game |  | src/geffect.c, src/geffect.h |
| `0x48fb20` | `Obj48FB20__Init_48FB20` | 63 | game | `particle_hit` | src/gdamage.c, src/gdamage.h |
| `0x48fb60` | `MempoolAlloc_48FB60` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x48fc50` | `sub_48FC50` | 177 | game | `particle_dtor` | src/gdtor.c, src/gdtor.h |
| `0x48fd10` | `GoParticle__sub_48FD10` | 51 | game |  | src/geffect.c, src/geffect.h |
| `0x48fd50` | `sub_48FD50` | 58 | game |  | src/geffect.c, src/geffect.h |
| `0x48fd90` | `GoParticle__VectorDeletingDestructor_48FD90` | 32 | game | `particle_delete` | src/gdtor.c, src/gdtor.h |
| `0x48fdc0` | `GoParticle__GoParticle_48FDC0` | 132 | game | `particle_new` | src/geffect.c, src/geffect.h |
| `0x48fe50` | `sub_48FE50` | 277 | game |  | src/gupdate.c, src/gupdate.h |
| `0x48ff70` | `particle_update_48FF70` | 294 | game | `particle_update` | src/gupdate.c, src/gupdate.h |
| `0x490120` | `GoPopup___GoPopup_490120` | 114 | game | `popup_dtor` | src/gdtor.c, src/gdtor.h |
| `0x4901a0` | `fsin_4901A0` | 9 | game |  | src/gmath.h |
| `0x4901b0` | `fcos_4901B0` | 9 | game |  | src/gmath.h |
| `0x4901c0` | `GoPopup__VectorDeletingDestructor_4901C0` | 32 | game | `popup_delete` | src/gdtor.c, src/gdtor.h |
| `0x4901f0` | `sub_4901F0` | 806 | game | `popup_set` | src/gpopup.c, src/gpopup.h |
| `0x490520` | `GoPopup__GoPopup_490520` | 132 | game | `popup_new` | src/gpopup.c, src/gpopup.h |
| `0x4905b0` | `popup_draw_4905B0` | 580 | game | `popup_draw` | src/rfx.c, src/rfx.h |
| `0x490800` | `popup_update_490800` | 359 | game | `popup_update` | src/rfx.c, src/rfx.h |
| `0x490990` | `Obj490990__Set_490990` | 109 | game | `cams_lerp_set` | src/gscr_env.c, src/gscr_env.h |
| `0x490a50` | `Obj490A50__Compare_490A50` | 23 | game | `flash_at_target` | src/gscr_flow.c, src/gscr_flow.h |
| `0x490a80` | `Obj490__sub_490A80` | 49 | game | `xso_ptr` | src/gscr_flow.c, src/gscr_flow.h |
| `0x490af0` | `Obj490__GetSlot_490AF0` | 31 | game | `scr_var` | src/gscr_flow.c, src/gscr_flow.h |
| `0x490b30` | `GoScript__GoScript_490B30` | 137 | game | `script_new` | src/gmisc.c, src/gmisc.h |
| `0x490bc0` | `Obj490__InitDummy_490BC0` | 43 | game | `script_dummy` | src/gmisc.c, src/gmisc.h |
| `0x490bf0` | `sub_490BF0` | 433 | game | `script_setup` | src/gmisc.c, src/gmisc.h |
| `0x490db0` | `Obj490DB0__Release_490DB0` | 63 | game | `scr_unlock` | src/gscr_flow.c, src/gscr_flow.h |
| `0x490df0` | `sub_490DF0` | 36 | game | `map_goto` | src/gscr_sys.c, src/gscr_sys.h |
| `0x490e20` | `sub_490E20` | 55 | game | `cam_lerp_to` | src/gscr_env.c, src/gscr_env.h |
| `0x490e60` | `sub_490E60` | 104 | game | `cam_lerp_back` | src/gscr_env.c, src/gscr_env.h |
| `0x490ed0` | `sub_490ED0` | 46 | game | `set_5797b0` | src/gscr_sys.c, src/gscr_sys.h |
| `0x490f00` | `sub_490F00` | 47 | game | `cam_force_blend` | src/gscr_env.c, src/gscr_env.h |
| `0x490f40` | `Compare_490F40` | 109 | game | `mot_cmp` | src/gmotion.c, src/gmotion.h |
| `0x491020` | `sub_491020` | 277 | game | `scr_lock` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x491140` | `IsNameUnique_491140` | 77 | game | `scr_name_free` | src/gscr_flow.c, src/gscr_flow.h |
| `0x491190` | `sub_491190` | 166 | game | `fx_moving` | src/gscr_xx.c, src/gscr_xx.h |
| `0x491240` | `sub_491240` | 105 | game | `fx_at` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4912b0` | `sub_4912B0` | 494 | game | `sa_effect` | src/gscr_act.c, src/gscr_act.h |
| `0x4914a0` | `sub_4914A0` | 200 | game | `xx_banner_by_name` | src/gscr_xx.c, src/gscr_xx.h |
| `0x491570` | `GoScript___GoScript_491570` | 201 | game | `script_dtor` | src/gdtor.c, src/gdtor.h |
| `0x491640` | `GoScript__VectorDeletingDestructor_491640` | 32 | game | `script_delete` | src/gdtor.c, src/gdtor.h |
| `0x491660` | `GoScript_Dispatch_491660` | 11201 | game | `script_run` | src/gscript_vm.c, src/gscript_vm.h |
| `0x494700` | `script_update_494700` | 24 | game | `script_update` | src/gdispatch.c, src/gdispatch.h |
| `0x4947d0` | `sub_4947D0` | 27 | game | `scr_actor_kill` | src/gscr_actor.c, src/gscr_actor.h |
| `0x4947f0` | `sub_4947F0` | 45 | game | `scr_actor_talk` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494820` | `sub_494820` | 74 | game | `sa_look_obj` | src/gscr_act.c, src/gscr_act.h |
| `0x494870` | `sub_494870` | 58 | game | `sa_look_at` | src/gscr_act.c, src/gscr_act.h |
| `0x4948b0` | `sub_4948B0` | 65 | game | `sa_look_yaw` | src/gscr_act.c, src/gscr_act.h |
| `0x494900` | `sub_494900` | 55 | game | `sa_heading` | src/gscr_act.c, src/gscr_act.h |
| `0x494940` | `sub_494940` | 95 | game | `sa_head_to` | src/gscr_act.c, src/gscr_act.h |
| `0x4949a0` | `sub_4949A0` | 85 | game | `scr_actor_jump` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494a00` | `sub_494A00` | 42 | game | `sa_place` | src/gscr_act.c, src/gscr_act.h |
| `0x494a30` | `sub_494A30` | 49 | game | `sa_shadow` | src/gscr_act.c, src/gscr_act.h |
| `0x494a70` | `sub_494A70` | 92 | game | `sa_walk_to` | src/gscr_act.c, src/gscr_act.h |
| `0x494ad0` | `sub_494AD0` | 125 | game | `sa_walk3_to` | src/gscr_act.c, src/gscr_act.h |
| `0x494b50` | `sub_494B50` | 50 | game | `sa_alive` | src/gscr_act.c, src/gscr_act.h |
| `0x494b90` | `sub_494B90` | 58 | game | `scr_actor_walking` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494bd0` | `sub_494BD0` | 49 | game | `scr_actor_flag10` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494c10` | `sub_494C10` | 49 | game | `sa_exits` | src/gscr_act.c, src/gscr_act.h |
| `0x494c50` | `sub_494C50` | 113 | game | `sa_motion` | src/gscr_act.c, src/gscr_act.h |
| `0x494cd0` | `sub_494CD0` | 40 | game | `sa_emotion` | src/gscr_act.c, src/gscr_act.h |
| `0x494d00` | `sub_494D00` | 49 | game | `scr_actor_flag40` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494d40` | `sub_494D40` | 40 | game | `scr_actor_pose` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494d70` | `sub_494D70` | 33 | game | `sa_steps` | src/gscr_act.c, src/gscr_act.h |
| `0x494da0` | `sub_494DA0` | 36 | game | `scr_actor_attack` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494dd0` | `sub_494DD0` | 48 | game | `sa_no_hit` | src/gscr_act.c, src/gscr_act.h |
| `0x494e00` | `sub_494E00` | 103 | game | `sa_wander` | src/gscr_act.c, src/gscr_act.h |
| `0x494e70` | `sub_494E70` | 84 | game | `sa_solid` | src/gscr_act.c, src/gscr_act.h |
| `0x494ed0` | `sub_494ED0` | 30 | game | `scr_actor_turn` | src/gscr_actor.c, src/gscr_actor.h |
| `0x494ef0` | `sub_494EF0` | 190 | game | `sa_shot` | src/gscr_act.c, src/gscr_act.h |
| `0x494fb0` | `sub_494FB0` | 104 | game | `sa_fade` | src/gscr_act.c, src/gscr_act.h |
| `0x495020` | `sub_495020` | 55 | game | `scr_actor_mode400` | src/gscr_actor.c, src/gscr_actor.h |
| `0x495060` | `sub_495060` | 30 | game | `sa_unk394` | src/gscr_act.c, src/gscr_act.h |
| `0x495080` | `sub_495080` | 37 | game | `scr_actor_plain` | src/gscr_actor.c, src/gscr_actor.h |
| `0x4950b0` | `sub_4950B0` | 39 | game | `sa_tint` | src/gscr_act.c, src/gscr_act.h |
| `0x4950e0` | `sub_4950E0` | 112 | game | `scr_kind_preload` | src/gscr_actor.c, src/gscr_actor.h |
| `0x495150` | `box_test_495150` | 122 | game | `box_test` | src/gmath.c, src/gmath.h |
| `0x4951d0` | `sub_4951D0` | 200 | game | `sa_new` | src/gscr_act.c, src/gscr_act.h |
| `0x4952a0` | `sub_4952A0` | 321 | game | `scr_actor_new` | src/gscr_actor.c, src/gscr_actor.h |
| `0x495400` | `sub_495400` | 110 | game | `sa_near` | src/gscr_act.c, src/gscr_act.h |
| `0x495470` | `sub_495470` | 129 | game | `sa_near_cyl` | src/gscr_act.c, src/gscr_act.h |
| `0x495500` | `sub_495500` | 114 | game | `scr_actor_in_box` | src/gscr_actor.c, src/gscr_actor.h |
| `0x495580` | `sub_495580` | 193 | game | `scr_actor_popup` | src/gscr_actor.c, src/gscr_actor.h |
| `0x495650` | `sub_495650` | 195 | game | `img_bind` | src/gscr_obj.c, src/gscr_obj.h |
| `0x495730` | `sub_495730` | 388 | game | `xx_node_sprite` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4958c0` | `sub_4958C0` | 158 | game | `sx_sub9` | src/gscr_obj.c, src/gscr_obj.h |
| `0x495a50` | `Obj495__Method_495A50` | 25 | game | `boss3_cmd` | src/gboss3.c, src/gboss3.h |
| `0x495a90` | `Obj495__Method_495A90` | 25 | game | `boss4_cmd` | src/gboss4.c, src/gboss4.h |
| `0x495ab0` | `Obj495__Method_495AB0` | 25 | game | `boss5_cmd` | src/gboss5.c, src/gboss5.h |
| `0x495af0` | `Obj495__Method_495AF0` | 25 | game |  | src/gboss7s.c, src/gboss7s.h |
| `0x495b10` | `Obj495__sub_495B10` | 24 | game | `boss7_moving` | src/gscr_obj.c, src/gscr_obj.h |
| `0x495b30` | `Obj495__Method_495B30` | 25 | game |  | src/gboss8s.c, src/gboss8s.h |
| `0x495b50` | `sub_495B50` | 34 | game | `scr_mesh_kill` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495b80` | `sub_495B80` | 34 | game | `sm_collides` | src/gscr_obj.c, src/gscr_obj.h |
| `0x495bb0` | `sub_495BB0` | 65 | game | `scr_mesh_fade` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495c00` | `sub_495C00` | 30 | game | `scr_mesh_alpha` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495c20` | `sub_495C20` | 134 | game | `sm_anim` | src/gscr_obj.c, src/gscr_obj.h |
| `0x495cb0` | `sub_495CB0` | 95 | game | `scr_mesh_home` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495d10` | `sub_495D10` | 41 | game | `scr_mesh_move` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495d40` | `sub_495D40` | 42 | game | `scr_mesh_drop` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495d70` | `sub_495D70` | 34 | game | `scr_mesh_coll` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495da0` | `sub_495DA0` | 68 | game | `scr_mesh_still` | src/gscr_mesh.c, src/gscr_mesh.h |
| `0x495df0` | `MempoolAlloc_495DF0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x495ee0` | `MempoolAlloc_495EE0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x495fd0` | `MempoolAlloc_495FD0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x4960c0` | `MempoolAlloc_4960C0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x4961b0` | `MempoolAlloc_4961B0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x4962a0` | `MempoolAlloc_4962A0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x496390` | `MempoolAlloc_496390` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x496590` | `sub_496590` | 199 | game | `sm_node_fx` | src/gscr_obj.c, src/gscr_obj.h |
| `0x496660` | `sub_496660` | 153 | game | `boss_idle` | src/gscr_flow.c, src/gscr_flow.h |
| `0x496700` | `sub_496700` | 149 | game | `sb_idle` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4967a0` | `sub_4967A0` | 1239 | game | `sb_cmd` | src/gscr_obj.c, src/gscr_obj.h |
| `0x496d90` | `Manager496__ResetTarget_496D90` | 77 | game | `wnd_drop` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x496de0` | `Manager496__CheckTarget_496DE0` | 156 | game | `scr_wnd_opening` | src/gscr_win.c, src/gscr_win.h |
| `0x496e80` | `sub_496E80` | 40 | game | `se_done` | src/gscr_sys.c, src/gscr_sys.h |
| `0x496eb0` | `Manager496__Dispatch49A3D0_496EB0` | 44 | game | `wnd_choice` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x496ee0` | `Manager496__Dispatch49A500_496EE0` | 114 | game | `wnd_msg` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x496f60` | `Manager496__Dispatch49A0A0_496F60` | 33 | game | `scr_wnd_pick` | src/gscr_win.c, src/gscr_win.h |
| `0x496f90` | `Manager496__Dispatch49A360_496F90` | 39 | game | `scr_wnd_cancel` | src/gscr_win.c, src/gscr_win.h |
| `0x496fc0` | `Forward_496FC0` | 14 | game | `scr_shop` | src/gscr_win.c, src/gscr_win.h |
| `0x496fd0` | `Forward_496FD0` | 9 | game | `scr_menu` | src/gscr_win.c, src/gscr_win.h |
| `0x496fe0` | `sub_496FE0` | 37 | game | `menu_open` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x497010` | `PoolManager497100__Alloc_497010` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x497100` | `PoolManager497100__Remove_497100` | 100 | game | `pool_free` | src/gobj.c |
| `0x497190` | `sub_497190` | 559 | game | `wnd_text` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x4973c0` | `sub_4973C0` | 176 | game | `wnd_wait` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x497470` | `sub_497470` | 26 | game | `no_window` | src/gscr_flow.c, src/gscr_flow.h |
| `0x497490` | `sub_497490` | 246 | game | `scr_msg` | src/gscr_win.c, src/gscr_win.h |
| `0x497590` | `sub_497590` | 476 | game | `wnd_dialog` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x497770` | `sub_497770` | 229 | game | `scr_ask` | src/gscr_win.c, src/gscr_win.h |
| `0x497860` | `sub_497860` | 79 | game | `pic_find` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4978c0` | `sub_4978C0` | 30 | game | `sx_fade_out` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4978e0` | `sub_4978E0` | 122 | game | `pic_move` | src/gscr_xx.c, src/gscr_xx.h |
| `0x497960` | `sub_497960` | 59 | game | `sx_colors` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4979a0` | `sub_4979A0` | 30 | game | `pic_order` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4979c0` | `sub_4979C0` | 30 | game | `sx_fade_speed` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4979e0` | `sub_4979E0` | 230 | game | `sx_picture` | src/gscr_obj.c, src/gscr_obj.h |
| `0x497b50` | `GoSkyBox__VectorDeletingDestructor_497B50` | 99 | game | `sky_delete` | src/gdtor.c, src/gdtor.h |
| `0x497bd0` | `sub_497BD0` | 929 | game | `skybox_setup` | src/gmisc2.c, src/gmisc2.h |
| `0x497f80` | `GoSkyBox__GoSkyBox_497F80` | 132 | game | `sky_new` | src/gscr_scene.c, src/gscr_scene.h |
| `0x498010` | `sky_draw_498010` | 387 | game | `sky_draw` | src/rfx.c, src/rfx.h |
| `0x4981a0` | `sky_update_4981A0` | 231 | game | `sky_update` | src/rfx.c, src/rfx.h |
| `0x498350` | `GoWndDemo__GoWndDemo_498350` | 204 | game | `demo_new` | src/gwnddemo.c, src/gwnddemo.h, src/ysf/skybox.c |
| `0x498440` | `sub_498440` | 35 | game | `demo_map_set` | src/gmisc2.c, src/gmisc2.h, src/ysf/skybox.c |
| `0x498470` | `sub_498470` | 18 | game | `title_back` | src/gmisc2.c, src/gmisc2.h, src/ysf/skybox.c |
| `0x498490` | `sub_498490` | 25 | game | `title_pick_new` | src/gmisc2.c, src/gmisc2.h, src/ysf/skybox.c |
| `0x4984b0` | `sub_4984B0` | 32 | game | `title_pick_ta` | src/gmisc2.c, src/gmisc2.h, src/ysf/skybox.c |
| `0x4984d0` | `sub_4984D0` | 19 | game |  | src/gquit.c, src/gquit.h, src/ysf/skybox.c |
| `0x4984f0` | `PoolManager4985E0__Alloc_4984F0` | 234 | game | `pool_alloc` | src/gobj.c |
| `0x4985e0` | `PoolManager4985E0__Remove_4985E0` | 100 | game | `pool_free` | src/gobj.c |
| `0x498670` | `GetFieldC_498670` | 18 | game | `steam_stats` | src/gwnddemo.c, src/gwnddemo.h |
| `0x4986b0` | `GoWndDemo___GoWndDemo_4986B0` | 182 | game | `demo_dtor` | src/gdtor.c, src/gdtor.h, src/ysf/skybox.c |
| `0x4987d0` | `sub_4987D0` | 137 | game | `title_pick_load` | src/gmisc2.c, src/gmisc2.h |
| `0x498860` | `sub_498860` | 189 | game | `title_pick_opt` | src/gmisc2.c, src/gmisc2.h |
| `0x498920` | `GoWndDemo__VectorDeletingDestructor_498920` | 32 | game | `demo_delete` | src/gdtor.c, src/gdtor.h, src/ysf/skybox.c |
| `0x498940` | `sub_498940` | 158 | game | `demo_end` | src/gwnddemo.c, src/gwnddemo.h, src/ysf/skybox.c |
| `0x4989e0` | `sub_4989E0` | 54 | game | `ta_stage_begin` | src/gmisc2.c, src/gmisc2.h |
| `0x498a20` | `title_draw_498A20` | 888 | game | `title_draw` | src/rtitle.c, src/rtitle.h |
| `0x498da0` | `sub_498DA0` | 620 | game | `demo_start` | src/gwnddemo.c, src/gwnddemo.h |
| `0x499010` | `title_preview_draw_499010` | 491 | game | `title_preview_draw` | src/rtitle.c, src/rtitle.h |
| `0x499200` | `sub_499200` | 79 | game | `title_pick_standard` | src/gmisc2.c, src/gmisc2.h |
| `0x499250` | `sub_499250` | 79 | game | `title_pick_cata` | src/gmisc2.c, src/gmisc2.h |
| `0x4992a0` | `sub_4992A0` | 232 | game | `title_mode_pick2` | src/gmisc2.c, src/gmisc2.h |
| `0x4993b0` | `sub_4993B0` | 26 | game | `title_diff0` | src/gmisc2.c, src/gmisc2.h |
| `0x4993d0` | `sub_4993D0` | 25 | game | `title_diff1` | src/gmisc2.c, src/gmisc2.h |
| `0x4993f0` | `sub_4993F0` | 26 | game | `title_diff2` | src/gmisc2.c, src/gmisc2.h |
| `0x499410` | `sub_499410` | 272 | game | `title_diff_again` | src/gmisc2.c, src/gmisc2.h |
| `0x499520` | `sub_499520` | 1374 | game | `title_start` | src/gwnddemo.c, src/gwnddemo.h |
| `0x499a80` | `?` | 0 | game | `demo_movie_step` | src/gwnddemo.c, src/gwnddemo.h |
| `0x499bb0` | `sub_499BB0` | 255 | game | `title_mode_pick` | src/gwndzzz.c, src/gwndzzz.h |
| `0x499cb0` | `sub_499CB0` | 916 | game | `demo_title_step` | src/gwnddemo.c, src/gwnddemo.h |
| `0x49a050` | `demo_update_49A050` | 27 | game | `demo_update` | src/gdispatch.c, src/gdispatch.h |
| `0x49a0f0` | `sub_49A0F0` | 506 | game | `dialog_msg` | src/gmisc2.c, src/gmisc2.h |
| `0x49a2f0` | `GoWndDialog__Setup_49A2F0` | 106 | game | `dialog_setup` | src/gwnddialognew.c, src/gwnddialognew.h |
| `0x49a360` | `GoWndDialog__FindEntry_49A360` | 112 | game | `dialog_cancel_label` | src/gscr_win.c, src/gscr_win.h |
| `0x49a3d0` | `GoWndDialog__AddEntry_49A3D0` | 196 | game | `dialog_entry` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x49a4a0` | `GoWndDialog__sub_49A4A0` | 95 | game | `dialog_add` | src/gwnddialognew.c, src/gwnddialognew.h |
| `0x49a500` | `sub_49A500` | 578 | game | `dialog_layout` | src/gwnddialognew.c, src/gwnddialognew.h |
| `0x49a750` | `GoWndDialog__CallItem_49A750` | 62 | game | `dialog_pick` | src/gmisc2.c, src/gmisc2.h |
| `0x49a7b0` | `GoWndDialog__SetByte_49A7B0` | 36 | game | `dialog_input` | src/gwnddialognew.c, src/gwnddialognew.h |
| `0x49a7e0` | `sub_49A7E0` | 221 | game | `dialog_new` | src/gwnddialognew.c, src/gwnddialognew.h |
| `0x49a8c0` | `sub_49A8C0` | 144 | game | `dialog_dtor` | src/gdtor.c, src/gdtor.h |
| `0x49a950` | `GoWndDialog__sub_49A950` | 44 | game | `dialog_prompt` | src/gscr_win.c, src/gscr_win.h |
| `0x49a9d0` | `GoWndDialog__VectorDeletingDestructor_49A9D0` | 32 | game | `dialog_delete` | src/gdtor.c, src/gdtor.h |
| `0x49a9f0` | `dialog_draw_49A9F0` | 2450 | game | `dialog_draw` | src/rdialog.c, src/rdialog.h |
| `0x49b390` | `dialog_update_49B390` | 1374 | game | `dialog_update` | src/gwnddialog.c, src/gwnddialog.h |
| `0x49b950` | `Obj49B950__GetVal_49B950` | 23 | game | `rm_icon15` | src/rmenu.c, src/rmenu.h |
| `0x49b970` | `Obj49B950__GetVal2_49B970` | 23 | game | `rm_icon20` | src/rmenu.c, src/rmenu.h |
| `0x49ba10` | `GoWndMain2__GoWndMain2_49BA10` | 144 | game | `main2_new` | src/gmisc.c, src/gmisc.h |
| `0x49baa0` | `GoWndMain2___GoWndMain2_49BAA0` | 138 | game | `main2_dtor` | src/gdtor.c, src/gdtor.h |
| `0x49bb30` | `GoWndMain2__ClearFlag_49BB30` | 5 | game | `main2_clear0_a` | src/gmisc2.c, src/gmisc2.h |
| `0x49bb40` | `GoWndMain2__VectorDeletingDestructor_49BB40` | 32 | game | `main2_delete` | src/gdtor.c, src/gdtor.h |
| `0x49bb60` | `sub_49BB60` | 461 | game | `main2_open` | src/gmisc.c, src/gmisc.h |
| `0x49bd50` | `sub_49BD50` | 1787 | game | `rm_menu_step` | src/gmenu.c, src/gmenu.h |
| `0x49c450` | `rm_menu_draw_49C450` | 656 | game | `rm_menu_draw` | src/rmenu.c, src/rmenu.h |
| `0x49c730` | `main2_update_49C730` | 115 | game | `main2_update` | src/gwnd.c, src/gwnd.h |
| `0x49c890` | `GoWndMain2__ClearFlag_49C890` | 5 | game | `main2_clear0_b` | src/gmisc2.c, src/gmisc2.h |
| `0x49c8d0` | `GoWndShop2__GoWndShop2_49C8D0` | 180 | game | `sh_wnd_new` | src/gshop.c, src/gshop.h |
| `0x49c990` | `GoWndShop2___GoWndShop2_49C990` | 216 | game | `shop2_dtor` | src/gdtor.c, src/gdtor.h |
| `0x49ca70` | `sub_49CA70` | 1582 | game | `sh_open` | src/gshop.c, src/gshop.h |
| `0x49d0a0` | `sub_49D0A0` | 1147 | game | `sh_step` | src/gshop.c, src/gshop.h |
| `0x49d520` | `sh_draw_49D520` | 212 | game | `sh_draw` | src/rshop.c, src/rshop.h |
| `0x49d600` | `GoWndShop2__VectorDeletingDestructor_49D600` | 32 | game | `shop2_delete` | src/gdtor.c, src/gdtor.h |
| `0x49d620` | `shop2_update_49D620` | 162 | game | `shop2_update` | src/gwnd.c, src/gwnd.h |
| `0x49d700` | `GoWndText__Init_49D700` | 171 | game | `wndtext_init` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x49d800` | `GoWndText__GoWndText_49D800` | 181 | game | `wndtext_new` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x49d8c0` | `GoWndText___GoWndText_49D8C0` | 152 | game | `wndtext_dtor` | src/gdtor.c, src/gdtor.h |
| `0x49d960` | `sub_49D960` | 606 | game | `str_escapes` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x49dbc0` | `sub_49DBC0` | 508 | game | `wndtext_set` | src/gscr_wnd.c, src/gscr_wnd.h |
| `0x49ddc0` | `GoWndText__VectorDeletingDestructor_49DDC0` | 32 | game | `wndtext_delete` | src/gdtor.c, src/gdtor.h |
| `0x49dde0` | `dialog_cue_draw_49DDE0` | 595 | game | `dialog_cue_draw` | src/rdialog.c, src/rdialog.h |
| `0x49e040` | `wndtext_draw_49E040` | 1720 | game | `wndtext_draw` | src/rwndtext.c, src/rwndtext.h |
| `0x49e700` | `wndtext_update_49E700` | 829 | game | `wndtext_update` | src/gwndtext.c, src/gwndtext.h |
| `0x49ead0` | `GoWndZzz__GoWndZzz_49EAD0` | 144 | game | `wndzzz_new` | src/gwndzzz.c, src/gwndzzz.h |
| `0x49ebb0` | `GoWndZzz__Update_49EBB0` | 43 | game | `wndzzz_open` | src/gwndzzz.c, src/gwndzzz.h |
| `0x49ee00` | `sub_49EE00` | 161 | game |  | src/rtitle.c, src/rtitle.h |
| `0x49eeb0` | `sub_49EEB0` | 44 | game |  | src/gwndzzz.c, src/gwndzzz.h |
| `0x49eef0` | `sub_49EEF0` | 161 | game | `ta_rec_stage` | src/gwndzzz.c, src/gwndzzz.h |
| `0x49efa0` | `sub_49EFA0` | 148 | game | `ta_rec_run` | src/gwndzzz.c, src/gwndzzz.h |
| `0x49f040` | `GoWndZzz__VectorDeletingDestructor_49F040` | 99 | game | `wndzzz_delete` | src/gwndzzz.c, src/gwndzzz.h |
| `0x49f0b0` | `sub_49F0B0` | 579 | game | `wndzzz_draw` | src/gwndzzz.c, src/rtitle.c, src/rtitle.h |
| `0x49f300` | `sub_49F300` | 4751 | game | `title_extra` | src/rtitle.c, src/rtitle.h, src/ysf/tamenu.c |
| `0x4a0590` | `title_rank_4A0590` | 995 | game | `title_rank` | src/rtitle.c, src/rtitle.h, src/ysf/tamenu.c |
| `0x4a0980` | `sub_4A0980` | 150 | game |  | src/gwndzzz.c, src/gwndzzz.h |
| `0x4a0a20` | `sub_4A0A20` | 175 | game | `ta_start` | src/gupdate.c, src/gwndzzz.c, src/gwndzzz.h |
| `0x4a0ad0` | `method_GoWndZzz_virtual_8_4A0AD0` | 1943 | game | `wndzzz_update` | src/gwndzzz.c, src/gwndzzz.h |
| `0x4a12c0` | `fsin_4A12C0` | 9 | game |  | src/gxxnew.c |
| `0x4a12d0` | `fcos_4A12D0` | 9 | game |  | src/gxxnew.c |
| `0x4a12e0` | `GoXx__GoXx_4A12E0` | 132 | game | `xx_new` | src/gxxnew.c, src/gxxnew.h |
| `0x4a1390` | `sub_4A1390` | 415 | game | `xx_drift_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4a1530` | `sub_4A1530` | 13 | game |  | src/gxxnew.c, src/gxxnew.h |
| `0x4a1540` | `sub_4A1540` | 490 | game | `xx_trail_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4a1730` | `GoXx__sub_4A1730` | 131 | game | `xx_flare_setup` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4a17e0` | `LookupDdsImageId_4A17E0` | 137 | game | `img_kind` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4a1870` | `sub_4A1870` | 54 | game | `img_v2` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4a18b0` | `sub_4A18B0` | 263 | game | `xx_sub9_setup` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4a19c0` | `GoXx__Set12_4A19C0` | 16 | game |  | src/geffect.c, src/geffect.h |
| `0x4a19d0` | `state18_of_4AE610_4A19D0` | 849 | game | `xx_spring_update` | src/gxx.c, src/gxx.h |
| `0x4a1d30` | `sub_4A1D30` | 383 | game | `xx_puff_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4a1ec0` | `GoXx__Init_4A1EC0` | 64 | game |  | src/geffect.c, src/geffect.h |
| `0x4a1f30` | `GoXx__sub_4A1F30` | 96 | game | `xx_wakes_setup` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4a1f90` | `GoXx__sub_4A1F90` | 92 | game | `xx_s24_setup` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4a1ff0` | `GoXx__sub_4A1FF0` | 115 | game | `xx_shade_setup` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4a20c0` | `GoXx__ReleaseResources_4A20C0` | 11 | game | `xx_tex_lost` | src/gdevice.c, src/gdevice.h |
| `0x4a20d0` | `state26_of_4AE610_4A20D0` | 905 | game | `xx_mirror_update` | src/gxx.c, src/gxx.h |
| `0x4a2460` | `sub_4A2460` | 404 | game | `boss5_glob` | src/gboss5.c, src/gboss5.h |
| `0x4a2600` | `GoXx__SetState1C_4A2600` | 75 | game | `xx_ripples_setup` | src/gxx2.c, src/gxx2.h |
| `0x4a2650` | `GoXx__SetState1E_4A2650` | 71 | game |  | src/gxx17.c, src/gxx17.h |
| `0x4a26a0` | `GoXx__SetVal_4A26A0` | 28 | game | `xx_follow_set` | src/gplstate.c, src/gplstate.h |
| `0x4a26e0` | `state32_of_4AE610_4A26E0` | 33 | game | `xx_expire_update` | src/gxx2.c, src/gxx2.h |
| `0x4a2720` | `sub_4A2720` | 234 | game | `mat_axis_angle` | src/gxxnew.c, src/gxxnew.h |
| `0x4a2890` | `sub_4A2890` | 248 | game |  | src/gxx2.c, src/gxx2.h |
| `0x4a2990` | `rs_upload_camera2_4A2990` | 110 | game | `rs_upload_camera2` | src/rxform.c, src/rxform.h |
| `0x4a2a00` | `sub_4A2A00` | 572 | game | `xx_dtor` | src/gmisc.c, src/gmisc.h |
| `0x4a2c90` | `particle_quad_4A2C90` | 266 | game |  | src/rfx.c |
| `0x4a2dd0` | `sub_4A2DD0` | 1219 | game | `xx_decal_tris` | src/gxxnew.c, src/gxxnew.h |
| `0x4a32a0` | `state4_of_4AE610_4A32A0` | 1390 | game | `xx_floor_update` | src/gxx.c, src/gxx.h |
| `0x4a3810` | `sub_4A3810` | 358 | game | `xx_sprite_setup` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4a3980` | `state7_of_4AE610_4A3980` | 563 | game | `xx_sprite_update` | src/gxx2.c, src/gxx2.h |
| `0x4a3bc0` | `sub_4A3BC0` | 44 | game | `title_pics_free` | src/gwnddemo.c, src/gwnddemo.h |
| `0x4a3bf0` | `sub_4A3BF0` | 414 | game | `pic_setup` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4a3eb0` | `state20_of_4AE610_4A3EB0` | 429 | game | `xx_light_update` | src/gxx.c, src/gxx.h |
| `0x4a4070` | `sub_4A4070` | 137 | game | `xx_climb_setup` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4a4100` | `state22_of_4AE610_4A4100` | 992 | game | `xx_climb_update` | src/gxx.c, src/gxx.h |
| `0x4a44e0` | `sub_4A44E0` | 111 | game | `xx_shade_draw` | src/gxx2.c, src/gxx2.h |
| `0x4a4550` | `GoXx__InitTexture_4A4550` | 68 | game | `xx_tex_reset` | src/gdevice.c, src/gdevice.h |
| `0x4a45a0` | `state29_of_4AE610_4A45A0` | 432 | game | `xx_aura_update` | src/gxx2.c, src/gxx2.h |
| `0x4a4750` | `sub_4A4750` | 77 | game | `xx_fade_draw` | src/gxx2.c, src/gxx2.h |
| `0x4a47a0` | `GoXx__VectorDeletingDestructor_4A47A0` | 32 | game | `xx_delete` | src/gdtor.c, src/gdtor.h |
| `0x4a47c0` | `fx_particle_draw_4A47C0` | 572 | game | `fx_particle_draw` | src/rfx.c, src/rfx.h |
| `0x4a4a00` | `fx_bill_draw_4A4A00` | 540 | game | `fx_bill_draw` | src/rfx.c, src/rfx.h |
| `0x4a4c20` | `fx_bill_shadow_draw_4A4C20` | 419 | game | `fx_bill_shadow_draw` | src/rfx.c, src/rfx.h |
| `0x4a4dd0` | `sub_4A4DD0` | 1593 | game | `xx_homing_draw` | src/gxx2.c, src/gxx2.h |
| `0x4a5410` | `sub_4A5410` | 1351 | game | `goxx_trail_draw` | src/rgoxx.c, src/rgoxx.h |
| `0x4a5960` | `goxx_flare_draw_4A5960` | 1513 | game | `goxx_flare_draw` | src/rgoxx.c, src/rgoxx.h |
| `0x4a5f50` | `pic_draw_4A5F50` | 4851 | game | `pic_draw` | src/rpicture.c, src/rpicture.h |
| `0x4a7250` | `state19_of_4AE610_4A7250` | 443 | game | `xx_puff_update` | src/gxx.c, src/gxx.h |
| `0x4a7610` | `sub_4A7610` | 583 | game | `xx_ribbon_setup` | src/gactnew.c, src/gactnew.h |
| `0x4a7860` | `sub_4A7860` | 286 | game | `xx_ribbon_draw` | src/gxx21.c, src/gxx21.h |
| `0x4a7980` | `state25_of_4AE610_4A7980` | 174 | game | `xx_shade_update` | src/gxx2.c, src/gxx2.h |
| `0x4a7a30` | `Obj4A7A30__sub_4A7A30` | 96 | game | `xx_mirror_setup` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4a7a90` | `state30_of_4AE610_4A7A90` | 347 | game | `xx_fade_update` | src/gxx2.c, src/gxx2.h |
| `0x4a7bf0` | `state0_of_4AE610_4A7BF0` | 479 | game | `xx_drift_update` | src/gxx.c, src/gxx.h |
| `0x4a7dd0` | `sub_4A7DD0` | 723 | game | `xx_dust` | src/gxxnew.c, src/gxxnew.h |
| `0x4a80b0` | `sub_4A80B0` | 413 | game | `xx_sparkle` | src/gxxnew.c, src/gxxnew.h |
| `0x4a8250` | `sub_4A8250` | 524 | game | `xx_item_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4a8460` | `sub_4A8460` | 823 | game | `xx_items` | src/gxxnew.c, src/gxxnew.h |
| `0x4a87a0` | `sub_4A87A0` | 171 | game | `xx_pickups` | src/gxxnew.c, src/gxxnew.h |
| `0x4a8850` | `sub_4A8850` | 157 | game | `xx_pickups_rgb` | src/gxxnew.c, src/gxxnew.h |
| `0x4a88f0` | `sub_4A88F0` | 252 | game | `xx_item_drop` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4a89f0` | `sub_4A89F0` | 1702 | game |  | src/gxxnew.c, src/gxxnew.h |
| `0x4a90a0` | `state2_of_4AE610_4A90A0` | 1595 | game | `xx_homing_update` | src/gxx2.c, src/gxx2.h |
| `0x4a96e0` | `sub_4A96E0` | 827 | game | `xx_homing_shots` | src/gxxnew.c, src/gxxnew.h |
| `0x4a9a20` | `state3_of_4AE610_4A9A20` | 1392 | game | `xx_trail_update` | src/gxx.c, src/gxx.h |
| `0x4a9f90` | `sub_4A9F90` | 413 | game | `xx_bounce_burst` | src/gxxnew.c, src/gxxnew.h |
| `0x4aa130` | `sub_4AA130` | 399 | game | `spark_burst` | src/glocus.c, src/glocus.h |
| `0x4aa2c0` | `sub_4AA2C0` | 844 | game | `xx_floor_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4aa610` | `sub_4AA610` | 245 | game |  | src/gxx17.c, src/gxx17.h |
| `0x4aa710` | `sub_4AA710` | 838 | game | `xx_splash` | src/gxxnew.c, src/gxxnew.h |
| `0x4aaa60` | `sub_4AAA60` | 626 | game | `xx_blood` | src/gxxnew.c, src/gxxnew.h |
| `0x4aace0` | `sub_4AACE0` | 398 | game | `xx_drip` | src/gxxnew.c, src/gxxnew.h |
| `0x4aae70` | `sub_4AAE70` | 242 | game | `xx_footprint` | src/gxxnew.c, src/gxxnew.h |
| `0x4aaf70` | `state5_of_4AE610_4AAF70` | 688 | game | `xx_flare_update` | src/gxx.c, src/gxx.h |
| `0x4ab220` | `state8_of_4AE610_4AB220` | 507 | game | `xx_pic_update` | src/gxx.c, src/gxx.h |
| `0x4ab420` | `state9_of_4AE610_4AB420` | 1357 | game | `xx_glow_update` | src/gxx2.c, src/gxx2.h |
| `0x4ab970` | `sub_4AB970` | 1656 | game | `xx_puffs` | src/gxxnew.c, src/gxxnew.h |
| `0x4abff0` | `state21_of_4AE610_4ABFF0` | 1761 | game | `xx_ribbon_update` | src/gxx21.c, src/gxx21.h |
| `0x4ac700` | `state23_of_4AE610_4AC700` | 814 | game | `xx_wakes_update` | src/gxx.c, src/gxx.h |
| `0x4aca30` | `state24_of_4AE610_4ACA30` | 381 | game | `xx_line_update` | src/gxx2.c, src/gxx2.h |
| `0x4acbb0` | `state27_of_4AE610_4ACBB0` | 428 | game | `xx_glob_update` | src/gxx2.c, src/gxx2.h |
| `0x4acd60` | `state28_of_4AE610_4ACD60` | 1119 | game | `xx_ripples_update` | src/gxx2.c, src/gxx2.h |
| `0x4ad1c0` | `GoXx__InitTarget_4AD1C0` | 70 | game |  | src/geffect.c, src/geffect.h |
| `0x4ad210` | `state31_of_4AE610_4AD210` | 792 | game | `xx_plunge_update` | src/gmisc.c, src/gmisc.h |
| `0x4ad530` | `state1_of_4AE610_4AD530` | 4307 | game | `xx_item_update` | src/gxx.c, src/gxx.h |
| `0x4ae610` | `xx_update_4AE610` | 181 | game | `xx_update` | src/gdispatch.c, src/gdispatch.h |
| `0x4ae760` | `fsin_4AE760` | 9 | game |  | src/gxxnew.c |
| `0x4ae770` | `fcos_4AE770` | 9 | game |  | src/gxxnew.c |
| `0x4ae7a0` | `GoXx__GetTargetAngle_4AE7A0` | 80 | game |  | src/gdamage.c, src/gdamage.h |
| `0x4ae7f0` | `sub_4AE7F0` | 23 | game | `aim_rank` | src/glocus.c, src/glocus.h |
| `0x4ae810` | `sub_4AE810` | 442 | game | `xx_wade_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4ae9d0` | `sub_4AE9D0` | 561 | game | `xx_blow_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4aec40` | `sub_4AEC40` | 331 | game | `aim_sweep` | src/gbolt.c, src/gbolt.h |
| `0x4aed90` | `sub_4AED90` | 1062 | game | `xx_bolt_draw` | src/gbolt.c, src/gbolt.h |
| `0x4af1c0` | `state12_of_4AE610_4AF1C0` | 535 | game | `xx_wade_update` | src/gxx2.c, src/gxx2.h |
| `0x4af3e0` | `state10_of_4AE610_4AF3E0` | 1480 | game | `xx_blow_update` | src/gxx2.c, src/gxx2.h |
| `0x4af9b0` | `sub_4AF9B0` | 115 | game | `bolt_drift` | src/gbolt.c, src/gbolt.h |
| `0x4afa30` | `sub_4AFA30` | 247 | game | `aim_ground` | src/glocus.c, src/glocus.h |
| `0x4afb30` | `sub_4AFB30` | 1448 | game | `xx_bolt_setup` | src/gbolt.c, src/gbolt.h |
| `0x4b00e0` | `state13_of_4AE610_4B00E0` | 1061 | game | `xx_bolt_update` | src/gbolt.c, src/gbolt.h |
| `0x4b0510` | `sub_4B0510` | 359 | game | `bolt_push` | src/gbolt.c, src/gbolt.h |
| `0x4b0680` | `sub_4B0680` | 3277 | game | `xx_aim_setup` | src/glocus.c, src/glocus.h |
| `0x4b1350` | `state11_of_4AE610_4B1350` | 1602 | game | `xx_aim_update` | src/gbolt.c, src/gbolt.h |
| `0x4b1a10` | `sub_4B1A10` | 1165 | game | `xx_proj_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4b1ea0` | `sub_4B1EA0` | 298 | game |  | src/gxx17.c, src/gxx17.h |
| `0x4b1fd0` | `sub_4B1FD0` | 384 | game | `xx_projectile` | src/gxxnew.c, src/gxxnew.h, src/ysf/xx2.c |
| `0x4b2150` | `state17_of_4AE610_4B2150` | 20433 | game | `xx_proj_update` | src/gxx17.c, src/gxx17.h |
| `0x4b7180` | `sub_4B7180` | 553 | game | `banner_setup` | src/gplitem.c, src/gplitem.h |
| `0x4b73b0` | `fsin_4B73B0` | 9 | game |  | src/gmath.h |
| `0x4b73c0` | `fcos_4B73C0` | 9 | game |  | src/gmath.h |
| `0x4b73d0` | `state16_of_4AE610_4B73D0` | 137 | game | `xx_attack_update` | src/gxx.c, src/gxx.h |
| `0x4b7460` | `sub_4B7460` | 396 | game | `xx_spin_setup` | src/gboss1.c, src/gboss1.h |
| `0x4b75f0` | `sub_4B75F0` | 389 | game | `xx_attack_setup` | src/gxxnew.c, src/gxxnew.h |
| `0x4b7780` | `banner_draw_4B7780` | 905 | game | `banner_draw` | src/rhud.c, src/rhud.h |
| `0x4b7b10` | `fx_spin_draw_4B7B10` | 485 | game | `fx_spin_draw` | src/rfx.c, src/rfx.h |
| `0x4b7d00` | `state14_of_4AE610_4B7D00` | 120 | game | `xx_banner_update` | src/gxx.c, src/gxx.h |
| `0x4b7d80` | `state15_of_4AE610_4B7D80` | 652 | game | `xx_spin_update` | src/gxx.c, src/gxx.h |
| `0x4b9cc0` | `D3DManager4B9__ReleaseResources_4B9CC0` | 49 | game | `mirror_release` | src/gres.c, src/gres.h |
| `0x4b9d00` | `sub_4B9D00` | 54 | game | `mirror_fmt_ok` | src/gres.c, src/gres.h |
| `0x4b9e00` | `sub_4B9E00` | 355 | game | `mirror_target` | src/gres.c, src/gres.h |
| `0x4b9f70` | `sub_4B9F70` | 117 | game |  | src/gxx.c, src/gxx.h |
| `0x4b9ff0` | `sub_4B9FF0` | 30 | game |  | src/gxx.c, src/gxx.h |
| `0x4ba010` | `sub_4BA010` | 481 | game | `mirror_pass` | src/gboss2.c, src/gboss2.h |
| `0x4ba200` | `sub_4BA200` | 58 | game |  | src/gsstp.c, src/gsstp.h |
| `0x4ba240` | `sub_4BA240` | 688 | game |  | src/gsstp.c, src/gsstp.h |
| `0x4ba4f0` | `SSTPConnect_4BA4F0` | 307 | game |  | src/gsstp.c, src/gsstp.h |
| `0x4ba630` | `Obj4BA630__Free_4BA630` | 28 | game |  | src/gquit.c, src/gquit.h, src/ysf/gtabs.c |
| `0x4ba650` | `sub_4BA650` | 258 | game | `sl2_load` | src/gmisc2.c, src/gmisc2.h |
| `0x4ba760` | `sub_4BA760` | 252 | game | `locus_key` | src/glocus.c, src/glocus.h |
| `0x4ba860` | `locus_trail_4BA860` | 1520 | game | `locus_trail` | src/rlocus.c, src/rlocus.h |
| `0x4bae50` | `sub_4BAE50` | 265 | game | `ribbon_mesh` | src/gres.c, src/gres.h |
| `0x4baf60` | `sub_4BAF60` | 21 | game |  | src/gboss1.c, src/gboss1.h |
| `0x4baf80` | `Obj4BAF80__FreeBuffers_4BAF80` | 51 | game |  | src/gboss1.c, src/gboss1.h |
| `0x4bafc0` | `sub_4BAFC0` | 173 | game | `ribbon_init` | src/gres.c, src/gres.h |
| `0x4bb070` | `Obj4BB070__ShiftHistory_4BB070` | 165 | game | `ribbon_shift` | src/gboss1.c, src/gboss1.h |
| `0x4bb120` | `sub_4BB120` | 261 | game | `ribbon_head` | src/gboss1.c, src/gboss1.h |
| `0x4bb230` | `Obj4BB__ComputeScaleVector_4BB230` | 68 | game | `ribbon_center` | src/gboss1.c, src/gboss1.h |
| `0x4bb280` | `fx_ribbon_draw_4BB280` | 352 | game | `fx_ribbon_draw` | src/rfx.c, src/rfx.h |
| `0x4bb5b0` | `TrivialStub_4BB5B0` | 1 | game | `store_stub` | src/gwnddemo.c, src/gwnddemo.h |
| `0x4bef20` | `sub_4BEF20` | 162 | game |  | src/gteardown.c, src/gteardown.h |
| `0x4bfc80` | `sub_4BFC80` | 363 | game | `platform_ach_get` | src/gplatform.c, src/gplatform.h |
| `0x4bff70` | `sub_4BFF70` | 94 | game |  | src/gteardown.c, src/gteardown.h, src/ysf/statics.c |
| `0x4c0150` | `sub_4C0150` | 55 | game | `achv_rank` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4c01c0` | `sub_4C01C0` | 82 | game | `ach_hp` | src/gscr_env.c, src/gscr_env.h |
| `0x4c0220` | `sub_4C0220` | 36 | game | `achv_0` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4c0250` | `sub_4C0250` | 36 | game | `ach_1` | src/gscr_env.c, src/gscr_env.h |
| `0x4c0280` | `sub_4C0280` | 36 | game | `achv_2` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4c02b0` | `sub_4C02B0` | 36 | game | `ach_3` | src/gscr_env.c, src/gscr_env.h |
| `0x4c02e0` | `sub_4C02E0` | 36 | game | `achv_4` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4c0310` | `sub_4C0310` | 36 | game | `ach_5` | src/gscr_env.c, src/gscr_env.h |
| `0x4c0340` | `sub_4C0340` | 65 | game | `achv_6` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4c0390` | `sub_4C0390` | 36 | game | `achv_7` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4c03c0` | `sub_4C03C0` | 512 | game | `platform_stats` | src/gplatform.c, src/gplatform.h |
| `0x4c1840` | `sub_4C1840` | 42 | game | `io_yield` | src/gfile.c, src/gfile.h |
| `0x4c1870` | `File__Create_4C1870` | 120 | game | `file_create` | src/gfile.c, src/gfile.h |
| `0x4c18f0` | `File__OpenRead_4C18F0` | 98 | game | `file_open_read` | src/gfile.c, src/gfile.h |
| `0x4c1960` | `File__OpenWrite_4C1960` | 77 | game | `file_open_write` | src/gfile.c, src/gfile.h |
| `0x4c19b0` | `File__Close_4C19B0` | 37 | game | `file_close` | src/gfile.c, src/gfile.h |
| `0x4c19e0` | `File__GetPosition_4C19E0` | 30 | game | `file_tell` | src/gfile.c, src/gfile.h |
| `0x4c1a00` | `File__Seek_4C1A00` | 127 | game | `file_seek` | src/gfile.c, src/gfile.h |
| `0x4c1a80` | `CompletionRoutine` | 25 | game | `file_done` | src/gfile.c, src/gfile.h |
| `0x4c1aa0` | `File__Read_4C1AA0` | 252 | game | `file_read` | src/gfile.c, src/gfile.h |
| `0x4c1ba0` | `File__Write_4C1BA0` | 232 | game | `file_write` | src/gfile.c, src/gfile.h |
| `0x4c1c90` | `File__Flush_4C1C90` | 38 | game | `file_flush` | src/gfile.c, src/gfile.h |
| `0x4c1cc0` | `File__GetSize_4C1CC0` | 37 | game | `file_size` | src/gfile.c, src/gfile.h |
| `0x4c1cf0` | `file_exists_4C1CF0` | 49 | game | `gfile_exists` | src/gfile.c, src/gfile.h, src/unpack.h |
| `0x4c1d30` | `File__GetWriteTime_4C1D30` | 112 | game | `file_mtime` | src/gfile.c, src/gfile.h |
| `0x4c1da0` | `File__Dtor_4C1DA0` | 43 | game | `file_dtor` | src/gfile.c, src/gfile.h |
| `0x4c1de0` | `ResourceHandle__Release_4C1DE0` | 10 | game | `scene_file_free` | src/gactnew.c, src/gactnew.h |
| `0x4c1df0` | `unpack_inflate_4C1DF0` | 263 | game | `unpack_inflate` | src/inflate.h, src/unpack.c, src/unpack.h |
| `0x4c1f00` | `unpack_load_4C1F00` | 376 | game | `unpack_load` | src/unpack.c, src/unpack.h |
| `0x4c2120` | `rect_clip_4C2120` | 237 | game | `rect_clip` | src/image.c, src/image.h |
| `0x4c2210` | `Obj4C2270__Init_4C2210` | 90 | game |  | src/gshot.c, src/gshot.h |
| `0x4c2270` | `Obj4C2270__Reset_4C2270` | 40 | game | `img_reset` | src/gmovie.c, src/gmovie.h |
| `0x4c24c0` | `img32_clear_4C24C0` | 96 | game | `img32_clear` | src/image.c, src/image.h |
| `0x4c2520` | `sub_4C2520` | 232 | game | `img32_blit` | src/gmovie.c, src/gmovie.h |
| `0x4c34c0` | `ini_strncpy_mb_4C34C0` | 96 | game |  | src/ini.c, src/ini.h |
| `0x4c3520` | `SafeStrCat_4C3520` | 61 | game |  | src/gdata.c, src/gdata.h |
| `0x4c3560` | `str_prefix_nocase_4C3560` | 79 | game | `str_prefix_nocase` | src/strutil.c, src/strutil.h |
| `0x4c35b0` | `str_hexdigit_4C35B0` | 29 | game | `str_hexdigit` | src/strutil.c, src/strutil.h |
| `0x4c35d0` | `str_skip_blanks_4C35D0` | 37 | game |  | src/strutil.c, src/strutil.h |
| `0x4c3640` | `NormalizePathSlashes_4C3640` | 64 | game | `path_slashes` | src/gscr_scene.c, src/gscr_scene.h |
| `0x4c3680` | `StripWhitespace_4C3680` | 75 | game | `str_strip_ws` | src/gengine.c, src/gengine.h |
| `0x4c36d0` | `sub_4C36D0` | 24 | game | `path_z` | src/unpack.c, src/unpack.h |
| `0x4c37a0` | `str_parse_ints_4C37A0` | 1146 | game | `str_parse_ints` | src/strutil.c, src/strutil.h |
| `0x4c3c20` | `sub_4C3C20` | 102 | game | `path_dir` | src/gscr_scene.c, src/gscr_scene.h |
| `0x4c3c90` | `sub_4C3C90` | 335 | game | `path_compose` | src/strutil.c, src/strutil.h |
| `0x4c3de0` | `SetFileExtension_4C3DE0` | 76 | game | `path_set_ext` | src/strutil.c, src/strutil.h |
| `0x4c3f70` | `sub_4C3F70` | 832 | game | `rt_format` | src/rterror.c, src/rterror.h |
| `0x4c42b0` | `sub_4C42B0` | 353 | game | `rt_error_text` | src/rterror.c, src/rterror.h |
| `0x4c4420` | `Obj4C4__sub_4C4420` | 33 | game | `rt_error` | src/rterror.c, src/rterror.h |
| `0x4c4660` | `sub_4C4660` | 228 | game | `img16_blit` | src/gmovie.c, src/gmovie.h |
| `0x4c4750` | `img16_clear_4C4750` | 92 | game | `img16_clear` | src/image.c, src/image.h |
| `0x4c47b0` | `sub_4C47B0` | 170 | game | `img16_from32` | src/gmovie.c, src/gmovie.h |
| `0x4c50f0` | `TrivialStub_4C50F0` | 1 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4c5100` | `rv_clip_4C5100` | 57 | game | `rv_clip` | src/rview.c, src/rview.h |
| `0x4c5140` | `sub_4C5140` | 251 | game | `view_vp_matrix` | src/gdevice.c, src/gdevice.h |
| `0x4c5290` | `rv_planes_4C5290` | 521 | game | `rv_planes` | src/rview.c, src/rview.h |
| `0x4c5720` | `sub_4C5720` | 158 | game | `rv_depth_in` | src/rview.c, src/rview.h |
| `0x4c5850` | `sub_4C5850` | 1397 | game | `view_defaults` | src/gboot.c, src/gboot.h |
| `0x4c5dd0` | `rv_build_4C5DD0` | 655 | game | `rv_build` | src/rview.c, src/rview.h |
| `0x4c6150` | `rv_look_4C6150` | 335 | game | `rv_look` | src/rview.c, src/rview.h |
| `0x4c63e0` | `add_clamp01_4C63E0` | 58 | game | `add_clamp01` | src/rcursor.c, src/rcursor.h |
| `0x4c6460` | `approach_4C6460` | 97 | game | `approach` | src/gmath.c, src/gmath.h |
| `0x4c64d0` | `box_clamp_4C64D0` | 173 | game | `box_clamp` | src/gmath.c, src/gmath.h |
| `0x4c6580` | `NormalizeBox_4C6580` | 107 | game | `box_order` | src/gscr_scene.c, src/gscr_scene.h |
| `0x4c6d50` | `box_test_rot_4C6D50` | 183 | game | `box_test_rot` | src/gmath.c, src/gmath.h |
| `0x4c6e10` | `box_clamp_rot_4C6E10` | 304 | game | `box_clamp_rot` | src/gmath.c, src/gmath.h |
| `0x4c6fd0` | `sub_4C6FD0` | 371 | game | `ray_sphere` | src/gbolt.c, src/gbolt.h |
| `0x4c72b0` | `GetUserSavePath_4C72B0` | 179 | game | `user_save_path` | src/gpath.c, src/gpath.h |
| `0x4c7370` | `ForceSetForegroundWindow_4C7370` | 119 | game |  | src/gsstp.c, src/gsstp.h |
| `0x4c7520` | `sub_4C7520` | 52 | game | `ta_key_decode` | src/gtarec.c, src/gtarec.h |
| `0x4c7560` | `ColorToVec4_4C7560` | 106 | game | `rgba_unpack` | src/gscr_env.c, src/gscr_env.h |
| `0x4c76e0` | `SetCurrentDirFromAppPath_4C76E0` | 94 | game | `exe_dir_cwd` | src/gboot.c, src/gboot.h |
| `0x4c7740` | `MakePathDirectories_4C7740` | 191 | game | `path_mkdirs` | src/gfile.c, src/gfile.h |
| `0x4c7a00` | `ini_tokenize_4C7A00` | 413 | game |  | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c7e90` | `std___Vector_const_iterator_Item56_447___operator___4C7E90` | 86 | game |  | src/ginifile.c |
| `0x4c7f00` | `____Allocate_UAllocationUnit56____YAPAUAllocationUnit56__IPAU0__Z_4C7F00` | 98 | game |  | src/ginifile.c |
| `0x4c7f80` | `____Allocate_UAllocationUnit52____YAPAUAllocationUnit52__IPAU0__Z_4C7F80` | 86 | game |  | src/ginifile.c |
| `0x4c88b0` | `sub_4C88B0` | 251 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4c89b0` | `sub_4C89B0` | 264 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4c8ac0` | `sub_4C8AC0` | 207 | game |  | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c8b90` | `ini_find_4C8B90` | 268 | game | `gini_find` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c8ca0` | `ini_get_str_4C8CA0` | 297 | game | `ini_str` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c8f10` | `ini_get_int_4C8F10` | 110 | game | `ini_int` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c8f80` | `ini_get_float_4C8F80` | 74 | game | `ini_float` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c9040` | `sub_4C9040` | 19 | game |  | src/gquit.c, src/gquit.h |
| `0x4c9060` | `ini_get_guid_4C9060` | 354 | game | `gini_guid` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c91d0` | `ini_get_byte_4C91D0` | 40 | game | `gini_byte` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4c9250` | `sub_4C9250` | 125 | game |  | src/ginifile.c |
| `0x4c92d0` | `sub_4C92D0` | 184 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4c9420` | `sub_4C9420` | 170 | game |  | src/ginifile.c |
| `0x4c94d0` | `sub_4C94D0` | 117 | game |  | src/ysf/stl.c |
| `0x4c95d0` | `sub_4C95D0` | 177 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4c96e0` | `sub_4C96E0` | 162 | game |  | src/ginifile.c |
| `0x4c9790` | `CopyBackwardItem56Array_4C9790` | 70 | game |  | src/ginifile.c |
| `0x4c97e0` | `sub_4C97E0` | 162 | game |  | src/ginifile.c |
| `0x4c9890` | `CopyItem56Array_4C9890` | 70 | game |  | src/ginifile.c |
| `0x4c98e0` | `sub_4C98E0` | 1499 | game | `gini_save` | src/ginifile.c, src/ginifile.h |
| `0x4c9ec0` | `Vector_Item56___Buy_4C9EC0` | 81 | game |  | src/ginifile.c |
| `0x4c9f70` | `sub_4C9F70` | 160 | game |  | src/ginifile.c |
| `0x4ca010` | `FillItem56Array_4CA010` | 60 | game |  | src/ginifile.c |
| `0x4ca080` | `CopyBackwardItem56_4CA080` | 101 | game |  | src/ginifile.c |
| `0x4ca120` | `CopyItem56_4CA120` | 94 | game |  | src/ginifile.c |
| `0x4ca180` | `sub_4CA180` | 88 | game |  | src/ginifile.c |
| `0x4ca1e0` | `sub_4CA1E0` | 88 | game |  | src/ginifile.c |
| `0x4ca310` | `Item56_447___Unchecked_copy_4CA310` | 43 | game |  | src/ginifile.c |
| `0x4ca340` | `Item56_447___Umove_4CA340` | 44 | game |  | src/ginifile.c |
| `0x4ca370` | `Item56_447___Ufill_4CA370` | 63 | game |  | src/ginifile.c |
| `0x4ca3b0` | `sub_4CA3B0` | 225 | game |  | src/ginifile.c |
| `0x4ca4a0` | `____Unchecked_move_backward_PAUItem56_447__PAU1__stdext__YAPAUItem56_447__PAU1_00_Z_4CA4A0` | 43 | game |  | src/ginifile.c |
| `0x4ca500` | `sub_4CA500` | 162 | game |  | src/ginifile.c |
| `0x4ca5b0` | `sub_4CA5B0` | 115 | game |  | src/ginifile.c |
| `0x4ca630` | `Item56_447___Ucopy_4CA630` | 44 | game |  | src/ginifile.c |
| `0x4ca660` | `sub_4CA660` | 63 | game |  | src/ginifile.c |
| `0x4ca700` | `sub_4CA700` | 136 | game |  | src/ginifile.c |
| `0x4ca790` | `sub_4CA790` | 981 | game |  | src/ginifile.c |
| `0x4cab70` | `sub_4CAB70` | 393 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4cad20` | `sub_4CAD20` | 179 | game |  | src/ginifile.c |
| `0x4cae10` | `CopyElem52Array_4CAE10` | 66 | game |  | src/ginifile.c |
| `0x4cae60` | `CopyBackwardElem52Array_4CAE60` | 66 | game |  | src/ginifile.c |
| `0x4caeb0` | `sub_4CAEB0` | 165 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4cafc0` | `FillElem52Array_4CAFC0` | 56 | game |  | src/ginifile.c |
| `0x4cb000` | `CopyBackwardElem52_4CB000` | 89 | game |  | src/ginifile.c |
| `0x4cb060` | `sub_4CB060` | 162 | game |  | src/ginifile.c |
| `0x4cb110` | `sub_4CB110` | 297 | game | `gini_item` | src/ginifile.c, src/ginifile.h |
| `0x4cb2f0` | `sub_4CB2F0` | 278 | game | `gini_set_str` | src/ginifile.c, src/ginifile.h |
| `0x4cb410` | `sub_4CB410` | 111 | game |  | src/gquit.c, src/gquit.h |
| `0x4cb480` | `sub_4CB480` | 277 | game | `gini_set_int` | src/ginifile.c, src/ginifile.h |
| `0x4cb690` | `CopyElem52_4CB690` | 85 | game |  | src/ginifile.c |
| `0x4cb700` | `sub_4CB700` | 160 | game |  | src/ginifile.c |
| `0x4cb8a0` | `Config4C8__SetByte_4CB8A0` | 14 | game |  | src/gquit.c, src/gquit.h |
| `0x4cb8e0` | `Elem52_4CA___Unchecked_move_backward_4CB8E0` | 43 | game |  | src/ginifile.c |
| `0x4cb940` | `Elem52_4CA___Ufill_4CB940` | 58 | game |  | src/ginifile.c |
| `0x4cb9b0` | `sub_4CB9B0` | 142 | game |  | src/ginifile.c |
| `0x4cba40` | `__Ucopy___VectorHelper_UElem52_4CA____QAEPAUElem52_4CA__PAU2_00_Z_4CBA40` | 44 | game |  | src/ginifile.c |
| `0x4cba70` | `sub_4CBA70` | 63 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4cbab0` | `sub_4CBAB0` | 863 | game |  | src/ginifile.c |
| `0x4cbe10` | `sub_4CBE10` | 85 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4cbe70` | `sub_4CBE70` | 202 | game |  | src/ginifile.c |
| `0x4cbf40` | `sub_4CBF40` | 158 | game |  | src/ginifile.c, src/ginifile.h |
| `0x4cbfe0` | `ini_init_4CBFE0` | 197 | game | `gini_init` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4cc0b0` | `sub_4CC0B0` | 201 | game |  | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4cc180` | `ini_line_4CC180` | 362 | game |  | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4cc2f0` | `CIniFile__sub_4CC2F0` | 22 | game | `gini_select` | src/ginifile.c, src/ginifile.h, src/ini.h |
| `0x4cc310` | `ini_load_4CC310` | 319 | game | `gini_load` | src/ginifile.c, src/ginifile.h, src/ini.c, src/ini.h |
| `0x4cc4d0` | `sub_4CC4D0` | 101 | game |  | src/gquit.c, src/gquit.h |
| `0x4cc540` | `sub_4CC540` | 92 | game | `cpairs_grow` | src/gcast.c, src/gcast.h |
| `0x4cc5a0` | `sub_4CC5A0` | 139 | game | `skip_push` | src/gcast.c, src/gcast.h |
| `0x4cc660` | `sub_4CC660` | 133 | game | `seg_within` | src/gcast.c, src/gcast.h |
| `0x4cc6f0` | `sub_4CC6F0` | 325 | game | `seg_near` | src/gcast.c, src/gcast.h |
| `0x4cc840` | `sub_4CC840` | 221 | game | `line_near` | src/gcast.c, src/gcast.h |
| `0x4cc950` | `Obj4CC950__Update_4CC950` | 36 | game | `seg_unit` | src/gcast.c, src/gcast.h |
| `0x4cc9e0` | `sub_4CC9E0` | 144 | game | `plane_ray` | src/gcast.c, src/gcast.h |
| `0x4cca70` | `sub_4CCA70` | 257 | game | `tri_scale` | src/gcast.c, src/gcast.h |
| `0x4ccb80` | `sub_4CCB80` | 559 | game | `tri_has_point` | src/gcast.c, src/gcast.h |
| `0x4ccdb0` | `sub_4CCDB0` | 399 | game | `tri_edge_near` | src/gcast.c, src/gcast.h |
| `0x4ccf50` | `sub_4CCF50` | 131 | game | `hits_push` | src/gcast.c, src/gcast.h |
| `0x4ccfe0` | `sub_4CCFE0` | 245 | game | `seg_sphere` | src/gcast.c, src/gcast.h |
| `0x4cd0e0` | `sub_4CD0E0` | 472 | game | `cpairs_ray` | src/gcast.c, src/gcast.h |
| `0x4cd2c0` | `Plane4CD__ComputeD_4CD2C0` | 82 | game | `seg_ud` | src/gcast.c, src/gcast.h |
| `0x4cd350` | `sub_4CD350` | 137 | game | `plane_dist` | src/gcast.c, src/gcast.h |
| `0x4cd3e0` | `Plane4CD__ProjectPoint_4CD3E0` | 118 | game | `plane_project` | src/gcast.c, src/gcast.h |
| `0x4cd460` | `InitTables_4CD460` | 125 | game | `cast_tables_init` | src/gengine.c, src/gengine.h |
| `0x4cd4e0` | `sub_4CD4E0` | 267 | game | `tri_sphere_near` | src/gcast.c, src/gcast.h |
| `0x4cd5f0` | `sub_4CD5F0` | 201 | game | `seg_plane_ray` | src/gcast.c, src/gcast.h |
| `0x4cd6c0` | `sub_4CD6C0` | 174 | game | `seg_plane_dist` | src/gcast.c, src/gcast.h |
| `0x4cd770` | `sub_4CD770` | 146 | game | `seg_plane_project` | src/gcast.c, src/gcast.h |
| `0x4cd810` | `sub_4CD810` | 3260 | game | `sweep_contacts` | src/gcast.c, src/gcast.h |
| `0x4ce4d0` | `sub_4CE4D0` | 3292 | game | `sweep_slide` | src/gcast.c, src/gcast.h |
| `0x4cf1e0` | `Time_InitPeriod_4CF1E0` | 41 | game | `time_init_period` | src/system.c, src/system.h |
| `0x4cf230` | `sub_4CF230` | 199 | game | `window_origin` | src/gboot.c, src/gboot.h |
| `0x4cf300` | `os_identify_4CF300` | 1519 | game | `os_identify` | src/system.c, src/system.h |
| `0x4cf8f0` | `scratch_take_4CF8F0` | 40 | game | `scratch_take` | src/system.c, src/system.h |
| `0x4cf920` | `scratch_give_4CF920` | 31 | game | `scratch_give` | src/system.c, src/system.h |
| `0x4cfa60` | `sub_4CFA60` | 119 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4cfae0` | `sub_4CFAE0` | 48 | game | `frame_quantum` | src/gboot.c, src/gboot.h |
| `0x4cfb10` | `sub_4CFB10` | 95 | game | `eng_mode_set` | src/gdevice.c, src/gdevice.h |
| `0x4cfb70` | `sub_4CFB70` | 36 | game | `app_pause` | src/gwndproc.c, src/gwndproc.h |
| `0x4cfc00` | `sub_4CFC00` | 21 | game | `sys_handlers` | src/system.c, src/system.h |
| `0x4cfc60` | `sub_4CFC60` | 130 | game | `mem_trim` | src/gboot.c, src/gboot.h |
| `0x4cfcf0` | `system_startup_4CFCF0` | 516 | game | `system_startup` | src/crandom.h, src/system.c, src/system.h |
| `0x4cff00` | `subsys_startup_4CFF00` | 946 | game | `subsys_startup` | src/gengine.c, src/gengine.h |
| `0x4d02f0` | `CreateMouseDevice_4D02F0` | 187 | game | `mouse_open` | src/gboot.c, src/gboot.h |
| `0x4d03b0` | `CreateKeyboardDevice_4D03B0` | 108 | game | `kbd_open` | src/gboot.c, src/gboot.h |
| `0x4d0420` | `sub_4D0420` | 67 | game | `pad_enum_dev` | src/gboot.c, src/gboot.h |
| `0x4d0470` | `SetGlobal_5daddc_4D0470` | 10 | game | `pad_want_set` | src/gengine.c, src/gengine.h |
| `0x4d0490` | `sub_4D0490` | 100 | game | `pad_enum_axis` | src/gboot.c, src/gboot.h |
| `0x4d0500` | `sub_4D0500` | 358 | game | `pad_open` | src/gboot.c, src/gboot.h |
| `0x4d0670` | `sub_4D0670` | 139 | game | `dinput_init` | src/gboot.c, src/gboot.h |
| `0x4d0770` | `ReleaseAll_4D0770` | 188 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d0890` | `input_mouse_4D0890` | 80 | game |  | src/rinput.c, src/rinput.h |
| `0x4d08e0` | `input_kbd_4D08E0` | 89 | game |  | src/rinput.c, src/rinput.h |
| `0x4d0940` | `input_pad_4D0940` | 138 | game |  | src/rinput.c, src/rinput.h |
| `0x4d09d0` | `input_devices_4D09D0` | 89 | game |  | src/rinput.c, src/rinput.h |
| `0x4d0a30` | `GetConstant_83_4D0A30` | 6 | game | `key_count` | src/gengine.c, src/gengine.h |
| `0x4d2c90` | `rd_cfg_defaults_4D2C90` | 72 | game |  | src/rdevice.c, src/rdevice.h |
| `0x4d2d30` | `nnk_hash_4D2D30` | 69 | game | `nnk_hash` | src/nnk.c, src/nnk.h |
| `0x4d2d80` | `nnk_load_index_4D2D80` | 433 | game | `nnk_load_index` | src/nnk.c, src/nnk.h |
| `0x4d2f40` | `get_4d2f40` | 13 | game | `nnk_cmp_hash` | src/nnk.c, src/nnk.h |
| `0x4d2f50` | `grow_4D2F50` | 196 | game | `nnk_grow` | src/nnk.c, src/nnk.h |
| `0x4d3020` | `nnk_slot_open_4D3020` | 127 | game | `nnk_slot_open` | src/nnk.c, src/nnk.h |
| `0x4d30f0` | `nnk_release_4D30F0` | 173 | game | `nnk_release` | src/gminit.c, src/nnk.c, src/nnk.h |
| `0x4d31e0` | `Class_4D31E0__Reset_4D31E0` | 7 | lib |  | src/crt_core.c, src/crt_core.h, src/gsound.c, src/nnk.h |
| `0x4d3240` | `nnk_read_4D3240` | 351 | game | `nnk_read` | src/nnk.c, src/nnk.h |
| `0x4d33a0` | `sub_4D33A0` | 146 | game | `nnk_vfs_ctor` | src/gminit.c, src/gminit.h |
| `0x4d3440` | `TailRec_4D3440` | 5 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d3450` | `nnk_mount_base_4D3450` | 527 | game | `nnk_mount_base` | src/nnk.c, src/nnk.h |
| `0x4d3660` | `nnk_collapse_4D3660` | 125 | game |  | src/nnk.c, src/nnk.h |
| `0x4d36e0` | `nnk_find_4D36E0` | 306 | game | `nnk_find` | src/nnk.c, src/nnk.h |
| `0x4d3820` | `nnk_open_4D3820` | 39 | game | `nnk_open` | src/nnk.c, src/nnk.h |
| `0x4d3850` | `nnk_mount_overlay_4D3850` | 654 | game | `nnk_mount_overlay` | src/nnk.c, src/nnk.h |
| `0x4d3b20` | `TrivialStub_4D3B20` | 1 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d3b30` | `sub_4D3B30` | 141 | game | `stick_deadzone` | src/gboot.c, src/gboot.h |
| `0x4d3bc0` | `input_clear_4D3BC0` | 39 | game | `input_clear` | src/rinput.c, src/rinput.h |
| `0x4d3bf0` | `sub_4D3BF0` | 45 | game | `input_lag_reset` | src/rinput.c, src/rinput.h |
| `0x4d3c20` | `sub_4D3C20` | 19 | game | `swap_btn_poll` | src/gdevice.c, src/gdevice.h |
| `0x4d3c40` | `sub_4D3C40` | 321 | game | `cursor_set_pos` | src/gmovie.c, src/gmovie.h |
| `0x4d3dc0` | `sub_4D3DC0` | 115 | game | `pad_cue` | src/gdamage.c, src/gdamage.h |
| `0x4d3e40` | `fsin_4D3E40` | 9 | game |  | src/rinput.c, src/rinput.h |
| `0x4d3e50` | `fcos_4D3E50` | 9 | game |  | src/rinput.c, src/rinput.h |
| `0x4d3e60` | `sub_4D3E60` | 145 | game | `input_config` | src/gboot.c, src/gboot.h |
| `0x4d3f00` | `stick_angle_4D3F00` | 221 | game | `stick_angle` | src/rinput.c, src/rinput.h |
| `0x4d3fe0` | `input_poll_4D3FE0` | 2133 | game | `input_poll` | src/gframe.h, src/rinput.c, src/rinput.h |
| `0x4d49e0` | `Forward_4D49E0` | 5 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d4a40` | `ScalePitch_4D4A40` | 28 | game | `ga_vol_mb` | src/gaudio.c, src/gaudio.h |
| `0x4d4a60` | `sub_4D4A60` | 188 | game | `ga_snd_pause` | src/gaudpause.c, src/gaudpause.h |
| `0x4d4b20` | `sub_4D4B20` | 243 | game | `ga_init_streams` | src/gaudio.c, src/gaudio.h |
| `0x4d4c80` | `CleanupSound_4D4C80` | 87 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d4ce0` | `AllocSoundSlot_4D4CE0` | 87 | game | `gs_slot_alloc` | src/gsound.c, src/gsound.h |
| `0x4d4e30` | `sub_4D4E30` | 106 | game | `music_fade` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4d50a0` | `sub_4D50A0` | 617 | game | `ga_music_play` | src/gaudio.c, src/gaudio.h |
| `0x4d5370` | `sub_4D5370` | 127 | game | `gs_queue_play` | src/gsound.c, src/gsound.h |
| `0x4d53f0` | `sub_4D53F0` | 145 | game | `gs_queue_play_at` | src/gsound.c, src/gsound.h |
| `0x4d54f0` | `sub_4D54F0` | 135 | game | `ga_fade_all` | src/gaudio.c, src/gaudio.h |
| `0x4d55e0` | `sub_4D55E0` | 37 | game | `se_playing` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4d5610` | `sub_4D5610` | 42 | game | `gs_bank_load` | src/gsound.c, src/gsound.h |
| `0x4d56f0` | `sub_4D56F0` | 44 | game | `ga_vol_music` | src/gaudio.c, src/gaudio.h |
| `0x4d5720` | `sub_4D5720` | 56 | game | `ga_vol_se` | src/gaudio.c, src/gaudio.h |
| `0x4d57b0` | `sub_4D57B0` | 103 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d5820` | `SoundChannel4D5__SetVolume_4D5820` | 73 | game | `ga_chan_set` | src/gaudio.c, src/gaudio.h |
| `0x4d5870` | `SoundChannel4D5__UpdateFade_4D5870` | 123 | game | `ga_chan_fade` | src/gaudio.c, src/gaudio.h |
| `0x4d5910` | `PlayChannel_4D5910` | 77 | game | `ga_cmd_play` | src/gaudio.c, src/gaudio.h |
| `0x4d5960` | `SetChannelVolume_4D5960` | 77 | game | `ga_cmd_volume` | src/gaudio.c, src/gaudio.h |
| `0x4d59b0` | `StartAddress` | 437 | game | `ga_thread` | src/gaudio.c, src/gaudio.h |
| `0x4d5b90` | `InitSoundSystem_4D5B90` | 140 | game | `gam_init` | src/gaudmgr.c, src/gaudmgr.h |
| `0x4d5c40` | `EAXInterface__Release_4D5C40` | 27 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d5d00` | `pDSEnumCallback` | 50 | game | `ds_enum_dev` | src/gengine.c, src/gengine.h |
| `0x4d5d40` | `sub_4D5D40` | 65 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d5d90` | `sub_4D5D90` | 25 | game | `snd_env_set` | src/gplstate.c, src/gplstate.h |
| `0x4d5db0` | `sub_4D5DB0` | 30 | game | `ga_commit` | src/gaudio.c, src/gaudio.h |
| `0x4d5dd0` | `sub_4D5DD0` | 13 | game | `ga_bank_ctor` | src/gaudio.c, src/gaudio.h |
| `0x4d5de0` | `sub_4D5DE0` | 196 | game | `ga_voice_pick` | src/gaudio.c, src/gaudio.h |
| `0x4d5eb0` | `sub_4D5EB0` | 327 | game | `gs_bank_restore` | src/gsound.c, src/gsound.h |
| `0x4d6000` | `sub_4D6000` | 141 | game | `bank_busy` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4d6090` | `sub_4D6090` | 277 | game | `ga_bank_play` | src/gaudio.c, src/gaudio.h |
| `0x4d61b0` | `sub_4D61B0` | 120 | game | `ga_bank_fade` | src/gaudio.c, src/gaudio.h |
| `0x4d6230` | `sub_4D6230` | 93 | game | `ga_bank_volume` | src/gaudio.c, src/gaudio.h |
| `0x4d6290` | `sub_4D6290` | 373 | game | `ga_bank_tick` | src/gaudio.c, src/gaudio.h |
| `0x4d6480` | `sub_4D6480` | 112 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d6570` | `sub_4D6570` | 581 | game | `ds_init` | src/gengine.c, src/gengine.h |
| `0x4d67c0` | `sub_4D67C0` | 114 | game | `snd_listener` | src/gsound.c, src/gsound.h |
| `0x4d6840` | `sub_4D6840` | 137 | game | `gs_voice_init` | src/gsound.c, src/gsound.h |
| `0x4d68d0` | `sub_4D68D0` | 37 | game | `gs_voice_ctor` | src/gsound.c, src/gsound.h |
| `0x4d6900` | `sub_4D6900` | 34 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d69b0` | `sub_4D69B0` | 940 | game | `gs_bank_create` | src/gsound.c, src/gsound.h |
| `0x4d6dd0` | `sub_4D6DD0` | 161 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d6ed0` | `rd_cfg_caps_4D6ED0` | 221 | game | `rd_cfg_caps` | src/rdevice.c, src/rdevice.h |
| `0x4d6fd0` | `IsGlobal_5da340_Zero_4D6FD0` | 12 | game | `rd_stretch_off` | src/gboot.c, src/gboot.h |
| `0x4d6fe0` | `GetGlobal_5da36d_4D6FE0` | 6 | game | `rd_no_video` | src/rdevice.c, src/rdevice.h |
| `0x4d6ff0` | `sub_4D6FF0` | 273 | game | `rd_aspect` | src/gboot.c, src/gboot.h |
| `0x4d7110` | `sub_4D7110` | 21 | game | `rs_aspect_x` | src/rsprite.c, src/rsprite.h |
| `0x4d7130` | `sub_4D7130` | 21 | game | `rs_aspect_y` | src/rsprite.c, src/rsprite.h |
| `0x4d7170` | `sub_4D7170` | 86 | game | `rd_aspect_w` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4d71d0` | `GetGlobal_5da370_4D71D0` | 7 | game | `rd_aspect0` | src/gscr_sys.c, src/gscr_sys.h |
| `0x4d71e0` | `rs_fit_4D71E0` | 740 | game | `rs_fit` | src/rsprite.c, src/rsprite.h |
| `0x4d74d0` | `sub_4D74D0` | 31 | game | `rs_fit_x` | src/rsprite.c, src/rsprite.h |
| `0x4d74f0` | `sub_4D74F0` | 31 | game | `rs_fit_y` | src/rsprite.c, src/rsprite.h |
| `0x4d7570` | `rs_fit_wide_4D7570` | 699 | game | `rs_fit_wide` | src/rsprite.c, src/rsprite.h |
| `0x4d7850` | `sub_4D7850` | 31 | game | `rs_fit_wide_y` | src/rsprite.c, src/rsprite.h |
| `0x4d78d0` | `rd_describe_4D78D0` | 619 | game |  | src/rdevice.c, src/rdevice.h |
| `0x4d7bc0` | `rs_clear_4D7BC0` | 59 | game | `rs_clear` | src/rscene.c, src/rscene.h |
| `0x4d7c40` | `rd_gamma_4D7C40` | 420 | game |  | src/rdevice.c, src/rdevice.h |
| `0x4d7df0` | `rd_cfg_reset_4D7DF0` | 281 | game |  | src/rdevice.c, src/rdevice.h |
| `0x4d80b0` | `ReleaseD3D_4D80B0` | 70 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d8100` | `rd_validate_4D8100` | 1117 | game |  | src/rdevice.c, src/rdevice.h |
| `0x4d8560` | `sub_4D8560` | 432 | game | `rd_reset` | src/gdevice.c, src/gdevice.h |
| `0x4d8710` | `rd_params_4D8710` | 228 | game |  | src/rdevice.c, src/rdevice.h |
| `0x4d8800` | `rd_init_4D8800` | 820 | game | `rd_init` | src/rdevice.c, src/rdevice.h |
| `0x4d8b40` | `sub_4D8B40` | 243 | game | `app_data_dir` | src/gpath.c, src/gpath.h |
| `0x4d8c40` | `sub_4D8C40` | 188 | game | `make_dirs` | src/gboot.c, src/gboot.h |
| `0x4d8db0` | `sub_4D8DB0` | 32 | game |  | src/rmesh.c |
| `0x4d8e40` | `rs_set_stream_4D8E40` | 55 | game | `rs_set_stream` | src/rstate.c, src/rstate.h |
| `0x4d8ec0` | `sub_4D8EC0` | 23 | game |  | src/gminit.c, src/gminit.h |
| `0x4d8ee0` | `j_Obj4F12B0__FreeBuffer_4F12B0` | 5 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d8fc0` | `rs_upload_glow_4D8FC0` | 148 | game | `rs_upload_glow` | src/rxform.c, src/rxform.h |
| `0x4d9060` | `FreeStreamBuffers_4D9060` | 74 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4d9110` | `rs_scene_reset_4D9110` | 195 | game | `rs_scene_reset` | src/rscene.c, src/rscene.h |
| `0x4d91e0` | `rs_c3_reset_4D91E0` | 39 | game | `rs_c3_reset` | src/rscene.c, src/rscene.h |
| `0x4d9210` | `sub_4D9210` | 225 | game | `rs_screen_scales` | src/gdevice.c, src/gdevice.h |
| `0x4d9300` | `sub_4D9300` | 192 | game | `rs_screen_unscale` | src/gactdraw.c, src/gactdraw.h |
| `0x4d93c0` | `rt_snap_4D93C0` | 152 | game | `rt_snap` | src/rtext.c, src/rtext.h |
| `0x4d9460` | `rs_screen_scale_4D9460` | 192 | game | `rs_screen_scale` | src/rsprite.c, src/rsprite.h |
| `0x4d9600` | `sub_4D9600` | 119 | game | `rs_bind_vb_tl_ds` | src/rstate.c, src/rstate.h |
| `0x4d9680` | `sub_4D9680` | 119 | game | `rs_bind_vb_tl_d_t1` | src/rstate.c, src/rstate.h |
| `0x4d9700` | `sub_4D9700` | 119 | game | `rs_bind_vb_tl_ds_t1` | src/rstate.c, src/rstate.h |
| `0x4d9780` | `sub_4D9780` | 119 | game | `rs_bind_vb_tl_ds_t2` | src/rstate.c, src/rstate.h |
| `0x4d9860` | `rs_bind_vb_quads_4D9860` | 48 | game | `rs_bind_vb_quads` | src/rstate.c, src/rstate.h |
| `0x4d9980` | `D3D_SetIndices_5E289C_4D9980` | 29 | game | `rs_set_indices_0` | src/rstate.c, src/rstate.h |
| `0x4d99a0` | `D3D_SetIndices_5E28C0_4D99A0` | 29 | game | `rs_set_indices_1` | src/rstate.c, src/rstate.h |
| `0x4d99c0` | `D3D_SetIndices_5E28E4_4D99C0` | 29 | game | `rs_set_indices_2` | src/rstate.c, src/rstate.h |
| `0x4d99e0` | `D3D_SetIndices_5E2908_4D99E0` | 29 | game | `rs_set_indices_3` | src/rstate.c, src/rstate.h |
| `0x4d9e10` | `rs_bind_shader_4D9E10` | 79 | game | `rs_bind_shader` | src/rstate.c, src/rstate.h |
| `0x4d9e80` | `rs_upload_world_4D9E80` | 190 | game | `rs_upload_world` | src/rxform.c, src/rxform.h |
| `0x4da020` | `rs_upload_lights_4DA020` | 150 | game | `rs_upload_lights` | src/rxform.c, src/rxform.h |
| `0x4da0c0` | `rs_upload_light_world_4DA0C0` | 53 | game | `rs_upload_light_world` | src/rxform.c, src/rxform.h |
| `0x4da100` | `sub_4DA100` | 935 | game | `renderer_init` | src/gboot.c, src/gboot.h |
| `0x4da4b0` | `sub_4DA4B0` | 1449 | game | `rs_buffers_create` | src/gdevice.c, src/gdevice.h |
| `0x4daa60` | `sub_4DAA60` | 200 | game | `rs_buffers_release` | src/gdevice.c, src/gdevice.h |
| `0x4dab30` | `rs_lights_reset_4DAB30` | 336 | game | `rs_lights_reset` | src/rscene.c, src/rscene.h |
| `0x4dad00` | `rs_bind_vb_tris_vs17_4DAD00` | 120 | game | `rs_bind_vb_tris_vs17` | src/rstate.c, src/rstate.h |
| `0x4dad80` | `rs_bind_vb_quads_vs3_4DAD80` | 120 | game | `rs_bind_vb_quads_vs3` | src/rstate.c, src/rstate.h |
| `0x4dae80` | `rs_material_shader_4DAE80` | 181 | game | `rs_material_shader` | src/rxform.c, src/rxform.h |
| `0x4daf50` | `rs_lights_upload_4DAF50` | 465 | game | `rs_lights_upload` | src/rscene.c, src/rscene.h |
| `0x4db310` | `CopyBackwardStruct88Array_4DB310` | 62 | game |  | src/gcache.c, src/gcache.h |
| `0x4db510` | `____Allocate_UAllocationUnit136____YAPAUAllocationUnit136__IPAU0__Z_4DB510` | 91 | game |  | src/gcache.c, src/gcache.h |
| `0x4db580` | `CopyStruct88_4DB580` | 80 | game |  | src/gcache.c, src/gcache.h |
| `0x4db600` | `CopyBackwardStruct88_4DB600` | 92 | game |  | src/gcache.c, src/gcache.h |
| `0x4db670` | `CopyStruct88Array_4DB670` | 53 | game |  | src/gcache.c, src/gcache.h |
| `0x4db6b0` | `VectorIterator8__CheckBounds_4DB6B0` | 48 | game |  | src/gcache.c, src/gcache.h |
| `0x4db810` | `sub_4DB810` | 43 | game |  | src/gcache.c, src/gcache.h |
| `0x4db850` | `sub_4DB850` | 48 | game |  | src/gcache.c, src/gcache.h |
| `0x4db9f0` | `____Unchecked_move_backward_PAUStruct88__PAU1__stdext__YAPAUStruct88__PAU1_00_Z_4DB9F0` | 43 | game |  | src/gcache.c, src/gcache.h |
| `0x4dba90` | `Struct88___Ufill_4DBA90` | 61 | game |  | src/gcache.c, src/gcache.h |
| `0x4dbba0` | `Release_4DBBA0` | 53 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4dbcb0` | `Struct88___Umove_4DBCB0` | 44 | game |  | src/gcache.c, src/gcache.h |
| `0x4dbd60` | `sub_4DBD60` | 193 | game | `rc_tex_restore_all` | src/gdevice.c, src/gdevice.h |
| `0x4dbe30` | `sub_4DBE30` | 184 | game | `rc_tex_lose_all` | src/gdevice.c, src/gdevice.h |
| `0x4dbef0` | `sub_4DBEF0` | 260 | game |  | src/gcache.c, src/gcache.h |
| `0x4dc000` | `sub_4DC000` | 184 | game | `rc_find` | src/gcache.c, src/gcache.h |
| `0x4dc0c0` | `sub_4DC0C0` | 42 | game | `rc_res` | src/gcache.c, src/gcache.h |
| `0x4dc0f0` | `sub_4DC0F0` | 105 | game |  | src/gcache.c, src/gcache.h |
| `0x4dc160` | `sub_4DC160` | 231 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4dc250` | `sub_4DC250` | 296 | game | `rc_purge` | src/gmisc2.c, src/gmisc2.h |
| `0x4dc450` | `sub_4DC450` | 222 | game | `rc_release` | src/gcache.c, src/gcache.h |
| `0x4dc5b0` | `sub_4DC5B0` | 719 | game |  | src/gcache.c, src/gcache.h |
| `0x4dc880` | `Cleanup_4DC880` | 80 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4dc8d0` | `sub_4DC8D0` | 285 | game | `rc_list_reserve` | src/gboot.c, src/gboot.h |
| `0x4dc9f0` | `sub_4DC9F0` | 205 | game |  | src/gcache.c, src/gcache.h |
| `0x4dcb10` | `sub_4DCB10` | 88 | game | `rc_list_init` | src/gboot.c, src/gboot.h |
| `0x4dcb70` | `sub_4DCB70` | 161 | game |  | src/gcache.c, src/gcache.h |
| `0x4dcc20` | `sub_4DCC20` | 161 | game | `rc_init` | src/gboot.c, src/gboot.h |
| `0x4dccd0` | `sub_4DCCD0` | 487 | game | `rc_load` | src/gcache.c, src/gcache.h |
| `0x4dcec0` | `SetFadeRate_4DCEC0` | 69 | game | `pacer_quantum` | src/gboot.c, src/gboot.h |
| `0x4dcf10` | `pacer_substep_4DCF10` | 96 | game | `pacer_substep` | src/pacer.c, src/pacer.h |
| `0x4dcf70` | `pacer_stamp_4DCF70` | 70 | game |  | src/pacer.c, src/pacer.h |
| `0x4dcfc0` | `pacer_elapsed_ms_4DCFC0` | 121 | game | `pacer_elapsed_ms` | src/pacer.c, src/pacer.h |
| `0x4dd060` | `pacer_measure_4DD060` | 561 | game | `pacer_measure` | src/pacer.c, src/pacer.h |
| `0x4dd2a0` | `pacer_init_4DD2A0` | 205 | game | `pacer_init` | src/pacer.c, src/pacer.h |
| `0x4dd3d0` | `sub_4DD3D0` | 113 | game |  | src/drawlist.c |
| `0x4dd450` | `sub_4DD450` | 113 | game |  | src/drawlist.c |
| `0x4dd4d0` | `sub_4DD4D0` | 195 | game | `draw_sort_depth` | src/drawlist.c, src/drawlist.h |
| `0x4dd5a0` | `sub_4DD5A0` | 19 | game |  | src/rflush.c, src/rflush.h |
| `0x4dd5c0` | `sub_4DD5C0` | 195 | game | `draw_sort_batch` | src/drawlist.c, src/drawlist.h |
| `0x4dd690` | `sub_4DD690` | 19 | game |  | src/rflush.c, src/rflush.h |
| `0x4dd6b0` | `draw_alloc_4DD6B0` | 64 | game | `draw_alloc` | src/drawlist.c, src/drawlist.h |
| `0x4dd6f0` | `draw_alloc_n_4DD6F0` | 127 | game | `draw_alloc_n` | src/drawlist.c, src/drawlist.h |
| `0x4dd770` | `rs_render_setup_4DD770` | 202 | game | `rs_render_setup` | src/rscene.c, src/rscene.h |
| `0x4dd840` | `BindDeviceState_4DD840` | 142 | game |  | src/gxx.c, src/gxx.h |
| `0x4dd8d0` | `sub_4DD8D0` | 212 | game | `blur_centre_at` | src/gboss2.c, src/gboss2.h |
| `0x4dd9b0` | `rs_flush_4DD9B0` | 2964 | game | `rs_flush` | src/rflush.c, src/rflush.h |
| `0x4de5f0` | `Obj4DE5F0__ReleaseAll_4DE5F0` | 36 | game | `rc_tex_lose` | src/gdevice.c, src/gdevice.h |
| `0x4de620` | `Obj4DE620__Release_4DE620` | 27 | game | `rc_tex_free` | src/gcache.c, src/gcache.h |
| `0x4de640` | `sub_4DE640` | 148 | game | `rc_tex_load` | src/gcache.c, src/gcache.h |
| `0x4de6e0` | `sub_4DE6E0` | 1658 | game |  | src/gcache.c, src/gcache.h |
| `0x4ded60` | `Obj4DE5F0__Method4DED60` | 71 | game | `rc_tex_restore` | src/gdevice.c, src/gdevice.h |
| `0x4dedf0` | `crandom_init_4DEDF0` | 69 | game | `crandom_init` | src/crandom.c, src/crandom.h |
| `0x4dee40` | `random_discard_4DEE40` | 51 | game | `random_discard` | src/crandom.c, src/crandom.h |
| `0x4def10` | `sub_4DEF10` | 333 | game | `rand_chord` | src/glocus.c, src/glocus.h |
| `0x4df100` | `rt_mat2_4DF100` | 137 | game |  | src/rtext.c, src/rtext.h |
| `0x4df190` | `rt_fixed_4DF190` | 21 | game |  | src/rtext.c, src/rtext.h |
| `0x4df1b0` | `rt_measure_spaces_4DF1B0` | 106 | game | `rt_measure_spaces` | src/rtext.c, src/rtext.h |
| `0x4df220` | `Obj4DF270__Obj4DF270_4DF220` | 67 | game | `rt_init` | src/gwnddialognew.c, src/gwnddialognew.h |
| `0x4df270` | `Obj4DF270__Release_4DF270` | 48 | game | `rt_release` | src/gdtor.c, src/gdtor.h |
| `0x4df2a0` | `Obj4DF270__ClearTexture_4DF2A0` | 72 | game | `rt_tex_clear` | src/gres.c, src/gres.h |
| `0x4df2f0` | `rt_blit_4DF2F0` | 377 | game | `rt_blit` | src/rtext.c, src/rtext.h |
| `0x4df470` | `rt_tag_4DF470` | 175 | game | `rt_tag` | src/rtext.c, src/rtext.h |
| `0x4df550` | `rt_set_font_4DF550` | 56 | game | `rt_set_font` | src/rtext.c, src/rtext.h |
| `0x4df590` | `FontObj4DF__sub_4DF590` | 230 | game | `rt_setup` | src/gres.c, src/gres.h |
| `0x4df680` | `rt_measure_4DF680` | 1561 | game | `rt_measure` | src/rtext.c, src/rtext.h |
| `0x4dfcd0` | `rt_layout_4DFCD0` | 2587 | game | `rt_layout` | src/rtext.c, src/rtext.h |
| `0x4e0720` | `rt_draw_4E0720` | 1716 | game | `rt_draw` | src/rtext.c, src/rtext.h |
| `0x4e0df0` | `d3dvbuf_unlock_4E0DF0` | 29 | game | `d3dvbuf_unlock` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0e10` | `d3dvbuf_create_4E0E10` | 116 | game | `d3dvbuf_create` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0ee0` | `d3dvbuf_lock_ring_4E0EE0` | 106 | game | `d3dvbuf_lock_ring` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0f50` | `d3dibuf_unlock_4E0F50` | 29 | game | `d3dibuf_unlock` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0f70` | `d3dibuf_create_4E0F70` | 108 | game | `d3dibuf_create` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0fe0` | `d3dibuf_lock_4E0FE0` | 72 | game | `d3dibuf_lock` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e1030` | `d3dibuf_lock_ring_4E1030` | 106 | game | `d3dibuf_lock_ring` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e10a0` | `d3dvbuf_release_4E10A0` | 49 | game | `d3dvbuf_release` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e10e0` | `d3dibuf_release_4E10E0` | 49 | game | `d3dibuf_release` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e1220` | `sub_4E1220` | 1626 | game | `rs_defaults` | src/rstate.c, src/rstate.h |
| `0x4e1880` | `rs_select_4E1880` | 4069 | game | `rs_select` | src/rstate.c, src/rstate.h |
| `0x4e2890` | `CopyBlockByIndex_4E2890` | 241 | game |  | src/rstate.c, src/rstate.h |
| `0x4e29a0` | `sub_4E29A0` | 791 | game |  | src/rstate.c, src/rstate.h |
| `0x4e2cd0` | `rs_invalidate_4E2CD0` | 223 | game | `rs_invalidate` | src/rstate.c, src/rstate.h |
| `0x4e2e10` | `inv_sqrt_4E2E10` | 64 | game | `inv_sqrt` | src/gmath.c, src/gmath.h |
| `0x4e2f30` | `rs_rec_tri_4E2F30` | 69 | game |  | src/rmesh.c, src/rmesh.h |
| `0x4e2f80` | `rs_rec_mesh_4E2F80` | 45 | game |  | src/rmesh.c, src/rmesh.h |
| `0x4e2fd0` | `Skeleton4E2__CopyPositions_4E2FD0` | 58 | game | `anim_points_out` | src/ranimstep.c, src/ranimstep.h |
| `0x4e3050` | `Skeleton4E2__CopyAnimationData_4E3050` | 90 | game | `anim_copy` | src/ranimstep.c, src/ranimstep.h |
| `0x4e3100` | `sub_4E3100` | 182 | game | `anim_snap_blend` | src/ranimstep.c, src/ranimstep.h |
| `0x4e31c0` | `anim_node_world_4E31C0` | 65 | game |  | src/ranim.c, src/ranim.h |
| `0x4e3250` | `anim_track_sample_4E3250` | 2349 | game |  | src/ranim.c, src/ranim.h |
| `0x4e3b80` | `anim_pose_4E3B80` | 170 | game | `anim_pose` | src/ranim.c, src/ranim.h |
| `0x4e3c30` | `sub_4E3C30` | 294 | game | `anim_points` | src/ranimstep.c, src/ranimstep.h |
| `0x4e3d60` | `sub_4E3D60` | 173 | game |  | src/gboss8m.c, src/gboss8m.h |
| `0x4e3e10` | `rs_mesh_end_4E3E10` | 105 | game | `rs_mesh_end` | src/rmesh.c, src/rmesh.h |
| `0x4e3e80` | `rs_mesh_material_4E3E80` | 2397 | game | `rs_mesh_material` | src/rmesh.c, src/rmesh.h |
| `0x4e4800` | `rs_draw_model_culled_4E4800` | 657 | game | `rs_draw_model_culled` | src/rmesh.c, src/rmesh.h |
| `0x4e4aa0` | `rs_draw_mesh_rec_4E4AA0` | 108 | game | `rs_draw_mesh_rec` | src/rflush.c, src/rflush.h |
| `0x4e4b10` | `rs_draw_model_4E4B10` | 770 | game | `rs_draw_model` | src/rmesh.c, src/rmesh.h |
| `0x4e4e20` | `Obj4E4E__TraverseAndDispatch4B10_4E4E20` | 73 | game | `rs_walk_models` | src/rmesh.c, src/rmesh.h |
| `0x4e4e70` | `Obj4E4E__sub_4E4E70` | 20 | game | `rs_draw_tree` | src/rmesh.c, src/rmesh.h |
| `0x4e4e90` | `Obj4E4E__TraverseAndDispatch4800_4E4E90` | 73 | game | `rs_walk_models_culled` | src/rmesh.c, src/rmesh.h |
| `0x4e4ee0` | `rs_draw_tree_morphed_4E4EE0` | 128 | game | `rs_draw_tree_morphed` | src/rmesh.c, src/rmesh.h |
| `0x4e4f60` | `sub_4E4F60` | 142 | game | `crc32_table` | src/gsave.c, src/gsave.h |
| `0x4e4ff0` | `CalculateCRC32_4E4FF0` | 59 | game | `crc32_with` | src/gsave.c, src/gsave.h |
| `0x4e5030` | `sub_4E5030` | 52 | game | `crc32_of` | src/gsave.c, src/gsave.h |
| `0x4e5070` | `nnk_encrypt_4E5070` | 41 | game | `nnk_encrypt` | src/nnk.c, src/nnk.h |
| `0x4e5480` | `rs_quad_4E5480` | 449 | game | `rs_quad` | src/rsprite.c, src/rsprite.h |
| `0x4e5650` | `ease_4E5650` | 113 | game | `ease` | src/gmath.c, src/gmath.h |
| `0x4e5a30` | `sub_4E5A30` | 193 | game | `random_bits` | src/gsave.c, src/gsave.h |
| `0x4e5b00` | `nnk_decrypt_4E5B00` | 41 | game | `nnk_decrypt` | src/nnk.c, src/nnk.h |
| `0x4e5b30` | `NormalizeRadian_4E5B30` | 83 | game | `ang_wrap` | src/gmath.c, src/gmath.h |
| `0x4e5b90` | `sub_4E5B90` | 110 | game | `ang_delta` | src/gmath.c, src/gmath.h |
| `0x4e5c00` | `sub_4E5C00` | 770 | game | `ang_turn` | src/gmath.c, src/gmath.h |
| `0x4e5f10` | `sub_4E5F10` | 304 | game | `ang_toward` | src/gactidle.c, src/gactidle.h |
| `0x4e6170` | `Obj4E6170__Release_4E6170` | 104 | game | `mdl_track_dtor` | src/gmodel.c, src/gmodel.h |
| `0x4e62a0` | `sub_4E62A0` | 348 | game | `mdl_model_dtor` | src/gmodel.c, src/gmodel.h |
| `0x4e6400` | `sub_4E6400` | 286 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e6520` | `sub_4E6520` | 449 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e6760` | `sub_4E6760` | 110 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e67d0` | `Obj4E6__Find170_4E67D0` | 118 | game | `model_node` | src/gscr_xx.c, src/gscr_xx.h |
| `0x4e6850` | `sub_4E6850` | 23 | game | `model_node_world` | src/gboss1.c, src/gboss1.h |
| `0x4e6870` | `Container4E6__SetFlags_4E6870` | 48 | game | `mdl_mats_flag` | src/gmodel.c, src/gmodel.h |
| `0x4e68c0` | `sub_4E68C0` | 23 | game |  | src/ysf/model.c, src/ysf/model.h |
| `0x4e68e0` | `sub_4E68E0` | 5 | game |  | src/ysf/model.c, src/ysf/model.h |
| `0x4e68f0` | `sub_4E68F0` | 302 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e6b00` | `Obj4E6__Load_4E6B00` | 94 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e6b60` | `sub_4E6B60` | 2607 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e7590` | `Struct1F0__Init_4E7590` | 23 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e75b0` | `sub_4E75B0` | 409 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e7750` | `sub_4E7750` | 419 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e7900` | `Forward_4E7900` | 5 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e7910` | `sub_4E7910` | 960 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e7cd0` | `sub_4E7CD0` | 559 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e7f50` | `Forward_4E7F50` | 5 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e7f80` | `sub_4E7F80` | 50 | game | `mdl_get` | src/gmodel.c, src/gmodel.h |
| `0x4e7fc0` | `Parent4E7__ReleaseChild_4E7FC0` | 37 | game | `mdl_entry_free` | src/gmodel.c, src/gmodel.h |
| `0x4e7ff0` | `sub_4E7FF0` | 290 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4e8140` | `sub_4E8140` | 573 | game | `ray_tri` | src/gcast.c, src/gcast.h |
| `0x4e85a0` | `Obj4E85A0__Reset4E85A0` | 103 | game | `anim_ctl_reset` | src/gres.c, src/gres.h |
| `0x4e8610` | `ClampedFloatObj__SetClamped_4E8610` | 60 | game | `anim_seek` | src/gscr_obj.c, src/gscr_obj.h |
| `0x4e8650` | `sub_4E8650` | 232 | game | `anim_set` | src/ranimstep.c, src/ranimstep.h |
| `0x4e8850` | `sub_4E8850` | 424 | game | `anim_step` | src/ranimstep.c, src/ranimstep.h |
| `0x4e8a00` | `sub_4E8A00` | 209 | game | `anim_ctl_pose` | src/ranimstep.c, src/ranimstep.h |
| `0x4e8ae0` | `MatrixA0__Init_4E8AE0` | 36 | game | `anim_ctl_new` | src/gscr_scene.c, src/gscr_scene.h |
| `0x4e8b10` | `sub_4E8B10` | 215 | game | `anim_ctl_init` | src/gres.c, src/gres.h |
| `0x4e8c00` | `PushPair_4E8C00` | 62 | game | `cpairs_push` | src/gcast.c, src/gcast.h |
| `0x4e8c60` | `OctreeNode__Destroy_4E8C60` | 76 | game | `coct_free` | src/gres.c, src/gres.h |
| `0x4e8cd0` | `Class_4E8CD0__Init_4E8CD0` | 9 | lib |  | src/crt_core.c, src/crt_core.h, src/gres.c, src/gres.h |
| `0x4e8d10` | `Table_4E9A50__sub_4E8D10` | 192 | game | `cbox_ends_in` | src/gcast.c, src/gcast.h |
| `0x4e9090` | `sub_4E9090` | 911 | game | `cbox_seg` | src/gcast.c, src/gcast.h |
| `0x4e9560` | `Parent4E9__ReleaseChild_4E9560` | 35 | game | `coct_tree_free` | src/gres.c, src/gres.h |
| `0x4e9620` | `sub_4E9620` | 288 | game | `cbox_ends_in_r` | src/gcast.c, src/gcast.h |
| `0x4e9740` | `sub_4E9740` | 92 | game | `cnode_sweep` | src/gcast.c, src/gcast.h |
| `0x4e9810` | `Table_4E9A50__M_4E9810` | 103 | game | `cnode_ray` | src/gcast.c, src/gcast.h |
| `0x4e98b0` | `Table_4E9A50__Sub_4E98B0` | 308 | game | `cbox_grown` | src/gshadow.c, src/gshadow.h |
| `0x4e99f0` | `Table_4E9A50__Flush_4E99F0` | 93 | game | `cnode_decal` | src/gshadow.c, src/gshadow.h |
| `0x4ead20` | `Obj4EAD20__Cleanup_4EAD20` | 60 | game | `cpart_free` | src/gres.c, src/gres.h |
| `0x4eaef0` | `sub_4EAEF0` | 202 | game | `coct_load` | src/gres.c, src/gres.h |
| `0x4eb110` | `sub_4EB110` | 418 | game | `col_parse` | src/gres.c, src/gres.h |
| `0x4eb2c0` | `sub_4EB2C0` | 347 | game | `col_load` | src/gres.c, src/gres.h |
| `0x4ec910` | `cmp_hash_4EC910` | 15 | game |  | src/rtext.c |
| `0x4ec920` | `rt_glyph_hash_4EC920` | 78 | game |  | src/rtext.c, src/rtext.h |
| `0x4ec970` | `sub_4EC970` | 192 | game | `glyph_init` | src/gboot.c, src/gboot.h |
| `0x4eca30` | `FreeGlobalBuffers_4ECA30` | 57 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4ecab0` | `rt_glyph_find_4ECAB0` | 245 | game | `rt_glyph_find` | src/rtext.c, src/rtext.h |
| `0x4ecbb0` | `rt_glyph_slot_4ECBB0` | 93 | game | `rt_glyph_slot` | src/rtext.c, src/rtext.h |
| `0x4ecc10` | `rt_glyph_compact_4ECC10` | 124 | game | `rt_glyph_compact` | src/rtext.c, src/rtext.h |
| `0x4ecc90` | `rt_glyph_4ECC90` | 341 | game | `rt_glyph` | src/rtext.c, src/rtext.h |
| `0x4ecdf0` | `sub_4ECDF0` | 45 | game | `cpu_has_cpuid` | src/gcpu.c, src/gcpu.h |
| `0x4ece20` | `sub_4ECE20` | 26 | game | `cpu_cpuid` | src/gcpu.c, src/gcpu.h |
| `0x4ecea0` | `sub_4ECEA0` | 1342 | game | `cpu_caches` | src/gcpu.c, src/gcpu.h |
| `0x4ed520` | `sub_4ED520` | 535 | game | `cpu_brand` | src/gcpu.c, src/gcpu.h |
| `0x4ed790` | `sub_4ED790` | 692 | game | `cpu_detect` | src/gcpu.c, src/gcpu.h |
| `0x4eda50` | `sub_4EDA50` | 186 | game | `pad_fx_desc` | src/gboot.c, src/gboot.h |
| `0x4edb50` | `Obj4EDB70__Dispatch1C_4EDB50` | 22 | game |  | src/gdamage.c |
| `0x4edb70` | `Obj4EDB70__Dispatch20_4EDB70` | 18 | game |  | src/gdamage.c |
| `0x4edbe0` | `sub_4EDBE0` | 88 | game | `pad_fx_create` | src/gboot.c, src/gboot.h |
| `0x4edc50` | `Obj4EDC50__Reset_4EDC50` | 19 | game | `gm_thread_ctor` | src/gminit.c, src/gminit.h |
| `0x4edc70` | `ThreadObj4ED__Start_4EDC70` | 78 | game | `gam_thread_start` | src/gaudmgr.c, src/gaudmgr.h |
| `0x4edcc0` | `ThreadObj4ED__CheckState_4EDCC0` | 48 | game | `ga_thread_check` | src/gaudio.c, src/gaudio.h |
| `0x4edd10` | `ThreadObj4ED__SetPriority_4EDD10` | 24 | game | `gam_thread_prio` | src/gaudmgr.c, src/gaudmgr.h |
| `0x4edd70` | `ThreadObj4ED__Stop_4EDD70` | 86 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4eddd0` | `StopInfinite_4EDDD0` | 8 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4ede50` | `sub_4EDE50` | 486 | game | `gam_vorbis_load` | src/gaudmgr.c, src/gaudmgr.h |
| `0x4ee040` | `?` | 0 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4ee070` | `j__fread` | 5 | game | `ga_cb_read` | src/gaudio.c, src/gaudio.h |
| `0x4ee080` | `Forward_4EE080` | 24 | game | `ga_cb_seek` | src/gaudio.c, src/gaudio.h |
| `0x4ee0a0` | `j__fclose` | 5 | game | `ga_cb_close` | src/gaudio.c, src/gaudio.h |
| `0x4ee0b0` | `j__ftell` | 5 | game | `ga_cb_tell` | src/gaudio.c, src/gaudio.h |
| `0x4ee0c0` | `SoundStream_OggVorbis__ParseLoopOptions_4EE0C0` | 164 | game | `ga_ogg_tag` | src/gaudio.c, src/gaudio.h |
| `0x4ee170` | `SoundStream_OggVorbis__virtual_1c_4EE170` | 15 | game | `ga_ogg_volume` | src/gaudio.c, src/gaudio.h |
| `0x4ee180` | `SoundStream_OggVorbis__virtual_18_4EE180` | 131 | game | `ga_ogg_close` | src/gaudio.c, src/gaudio.h |
| `0x4ee210` | `sub_4EE210` | 138 | game | `ga_ogg_decode` | src/gaudio.c, src/gaudio.h |
| `0x4ee2a0` | `SoundStream_OggVorbis__Play_4EE2A0` | 39 | game | `ga_ogg_play` | src/gaudio.c, src/gaudio.h |
| `0x4ee2d0` | `SoundStream_OggVorbis__Stop_4EE2D0` | 24 | game | `ga_ogg_stop` | src/gaudio.c, src/gaudio.h |
| `0x4ee2f0` | `SoundStream_OggVorbis__Resume_4EE2F0` | 37 | game | `ga_ogg_resume` | src/gaudpause.c, src/gaudpause.h |
| `0x4ee320` | `method_SoundStream_OggVorbis_virtual_24_4EE320` | 672 | game | `ga_ogg_refill` | src/gaudio.c, src/gaudio.h |
| `0x4ee5e0` | `sub_4EE5E0` | 89 | game | `ga_stream_ctor` | src/gaudio.c, src/gaudio.h |
| `0x4ee640` | `sub_4EE640` | 123 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4ee6e0` | `SoundStream_OggVorbis__SoundStream_OggVorbis_4EE6E0` | 38 | game | `ga_ogg_ctor` | src/gaudio.c, src/gaudio.h |
| `0x4ee710` | `SoundStream_GetExtension_4EE710` | 6 | game | `ga_ogg_ext` | src/gaudio.c, src/gaudio.h |
| `0x4ee720` | `sub_4EE720` | 91 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4ee780` | `method_SoundStream_OggVorbis_virtual_4_4EE780` | 878 | game | `ga_ogg_open` | src/gaudio.c, src/gaudio.h |
| `0x4eeaf0` | `SoundStream_OggVorbis__VectorDeletingDestructor_4EEAF0` | 30 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4eeb10` | `sub_4EEB10` | 512 | game |  | src/geax.c, src/geax.h |
| `0x4eed90` | `Obj4EEE__sub_4EED90` | 99 | game |  | src/geax.c, src/geax.h |
| `0x4eee00` | `Obj4EEE__InitAll_4EEE00` | 63 | game |  | src/geax.c, src/geax.h |
| `0x4eee40` | `Obj4EEE__Init_4EEE40` | 67 | game |  | src/geax.c, src/geax.h |
| `0x4eee90` | `Obj4EEE__sub_4EEE90` | 167 | game |  | src/geax.c, src/geax.h |
| `0x4eef40` | `Obj4EEE__QueryAudioInterface_4EEF40` | 89 | game | `gs_eax_query` | src/gsound.c, src/gsound.h |
| `0x4eefa0` | `Obj4EEE__Obj4EEE_4EEFA0` | 52 | game | `gm_eaxl_ctor` | src/gminit.c, src/gminit.h |
| `0x4eefe0` | `Obj4EEE__Cleanup_4EEFE0` | 94 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4ef040` | `sub_4EF040` | 205 | game |  | src/gsound.c, src/gsound.h |
| `0x4ef110` | `sub_4EF110` | 281 | game | `gs_wave_load` | src/gsound.c, src/gsound.h |
| `0x4ef230` | `Obj4EF230__Free24_4EF230` | 28 | game | `gs_wave_free` | src/gsound.c, src/gsound.h |
| `0x4ef250` | `Obj4EF230__WriteSoundBuffer_4EF250` | 213 | game | `gs_wave_upload` | src/gsound.c, src/gsound.h |
| `0x4ef610` | `reg_open_4EF610` | 59 | game |  | src/rdevice.c |
| `0x4ef650` | `rs_release_shaders_4EF650` | 167 | game | `rs_release_shaders` | src/rshader.c, src/rshader.h |
| `0x4ef700` | `rs_load_shaders_4EF700` | 816 | game | `rs_load_shaders` | src/rshader.c, src/rshader.h |
| `0x4efa50` | `rd_enum_init_4EFA50` | 43 | game |  | src/d3denum.c, src/d3denum.h |
| `0x4efa80` | `rd_enum_clamp_4EFA80` | 79 | game | `rd_enum_clamp` | src/d3denum.c, src/d3denum.h |
| `0x4efad0` | `rd_mode_cmp_4EFAD0` | 59 | game |  | src/d3denum.c, src/d3denum.h |
| `0x4efb10` | `depth_ok_4EFB10` | 61 | game |  | src/d3denum.c |
| `0x4efb50` | `rd_enum_depth_4EFB50` | 436 | game |  | src/d3denum.c, src/d3denum.h |
| `0x4f0500` | `rd_enum_devices_4F0500` | 2501 | game | `rd_enum_devices` | src/d3denum.c, src/d3denum.h |
| `0x4f0ed0` | `rd_enum_build_4F0ED0` | 104 | game |  | src/d3denum.c, src/d3denum.h |
| `0x4f1050` | `GetRoamingAppDataPath_4F1050` | 172 | game | `roaming_app_data` | src/gpath.c, src/gpath.h |
| `0x4f12b0` | `Obj4F12B0__FreeBuffer_4F12B0` | 33 | game |  | src/gquitdev.c, src/gquitdev.h |
| `0x4f12e0` | `Mesh4F1__AllocTriangles_4F12E0` | 56 | game | `trilist_alloc` | src/gboot.c, src/gboot.h |
| `0x4f1330` | `sub_4F1330` | 1189 | game | `rs_resolve_flush` | src/rflush.c, src/rflush.h |
| `0x4f17f0` | `sub_4F17F0` | 124 | game | `rs_resolve` | src/rflush.c, src/rflush.h |
| `0x4f1870` | `Obj4F1870__FreeItems_4F1870` | 97 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4f18e0` | `sub_4F18E0` | 741 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4f1bd0` | `sub_4F1BD0` | 1915 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4f2350` | `sub_4F2350` | 232 | game |  | src/gmodel.c, src/gmodel.h |
| `0x4f2440` | `sub_4F2440` | 237 | game | `gam_wu_unload` | src/gaudmgr.c, src/gaudmgr.h |
| `0x4f2530` | `sub_4F2530` | 968 | game | `gam_wu_load` | src/gaudmgr.c, src/gaudmgr.h |
| `0x4f2900` | `sub_4F2900` | 63 | game | `z_inflate_reset` | src/zinflate.c, src/zinflate.h |
| `0x4f2940` | `sub_4F2940` | 72 | game | `z_inflate_end` | src/zinflate.c, src/zinflate.h |
| `0x4f2990` | `sub_4F2990` | 250 | game | `z_inflate_init2` | src/zinflate.c, src/zinflate.h |
| `0x4f2a90` | `sub_4F2A90` | 26 | game | `z_inflate_init` | src/zinflate.c, src/zinflate.h |
| `0x4f2ab0` | `sub_4F2AB0` | 875 | game | `z_inflate` | src/zinflate.c, src/zinflate.h |
| `0x4f2fe0` | `sub_4F2FE0` | 125 | game | `z_blocks_reset` | src/zinflate.c, src/zinflate.h |
| `0x4f3060` | `sub_4F3060` | 160 | game | `z_blocks_new` | src/zinflate.c, src/zinflate.h |
| `0x4f3100` | `sub_4F3100` | 3055 | game | `z_blocks` | src/zinflate.c, src/zinflate.h |
| `0x4f3d30` | `sub_4F3D30` | 53 | game | `z_blocks_free` | src/zinflate.c, src/zinflate.h |
| `0x4f3dc0` | `sub_4F3DC0` | 286 | game | `z_adler32` | src/zinflate.c, src/zinflate.h |
| `0x4f3f10` | `sub_4F3F10` | 19 | game | `z_zcalloc` | src/zinflate.c, src/zinflate.h |
| `0x4f3f30` | `sub_4F3F30` | 12 | game | `z_zcfree` | src/zinflate.c, src/zinflate.h |
| `0x4f3f40` | `sub_4F3F40` | 57 | game | `z_codes_new` | src/zinflate.c, src/zinflate.h |
| `0x4f3f80` | `sub_4F3F80` | 1703 | game | `z_codes` | src/zinflate.c, src/zinflate.h |
| `0x4f4650` | `Forward_4F4650` | 20 | game | `z_codes_free` | src/zinflate.c, src/zinflate.h |
| `0x4f4670` | `sub_4F4670` | 163 | game | `z_trees_bits` | src/zinflate.c, src/zinflate.h |
| `0x4f4720` | `sub_4F4720` | 1192 | game | `z_huft_build` | src/zinflate.c, src/zinflate.h |
| `0x4f4bd0` | `sub_4F4BD0` | 338 | game | `z_trees_dynamic` | src/zinflate.c, src/zinflate.h |
| `0x4f4d30` | `sub_4F4D30` | 46 | game | `z_trees_fixed` | src/zinflate.c, src/zinflate.h |
| `0x4f4d60` | `sub_4F4D60` | 302 | game | `z_flush` | src/zinflate.c, src/zinflate.h |
| `0x4f4e90` | `sub_4F4E90` | 970 | game | `z_fast` | src/zinflate.c, src/zinflate.h |
| `0x4f5c68` | `??_U@YAPAXI@Z` | 11 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4f5d11` | `sub_4F5D11` | 55 | game |  | src/ysf/stl.c |
| `0x4f5d49` | `std___Xran_4F5D49` | 55 | game |  | src/ysf/stl.c |
| `0x4f5e66` | `??_V@YAXPAX@Z` | 11 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4f5f4d` | `??3@YAXPAX@Z` | 11 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4f6444` | `_sprintf` | 125 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f6600` | `_memcpy` | 869 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4f6966` | `__cfltcvt_init` | 96 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f69db` | `__fpmath` | 35 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x4f69fe` | `__CxxThrowException@8` | 76 | lib |  | src/rterror.c, src/rterror.h |
| `0x4f6a50` | `_memset` | 122 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4f6ad0` | `__ftol2_sse` | 171 | lib |  | src/crt.h |
| `0x4f6bab` | `_atol` | 22 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4f6c1f` | `__crt_waiting_on_module_handle` | 48 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6c4f` | `__amsg_exit` | 41 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6c78` | `___crtCorExitProcess` | 43 | lib |  | src/crt_core.c |
| `0x4f6ca3` | `___crtExitProcess` | 23 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6cbb` | `__lockexit` | 9 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6cc4` | `__unlockexit` | 9 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6ccd` | `__initterm` | 29 | lib |  | src/crt_core.c, src/crt_core.h, src/crt_start.c |
| `0x4f6cea` | `initterm_e_4F6CEA` | 36 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x4f6d86` | `__cinit` | 133 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x4f6e0b` | `_doexit` | 300 | lib |  | src/crt_core.c |
| `0x4f6f37` | `_exit` | 22 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6f4d` | `__exit` | 22 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6f63` | `__cexit` | 15 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6f72` | `__c_exit` | 15 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6f81` | `__init_pointers` | 78 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f6fcf` | `LocaleUpdate4F6FCF` | 135 | lib |  | src/crt_locale.c, src/crt_locale.h, src/crt_stdio.h |
| `0x4f7067` | `__mbschr_l` | 188 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x4f7123` | `__mbschr` | 23 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x4f713a` | `__mbsrchr_l` | 188 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x4f71f6` | `__mbsrchr` | 23 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x4f720d` | `memcpy_s_4F720D` | 125 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4f76e2` | `__hw_cw` | 142 | lib |  | src/crt_start.c |
| `0x4f7853` | `___hw_cw_sse2` | 160 | lib |  | src/crt_start.c |
| `0x4f8054` | `__control87` | 783 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x4f87c9` | `__get_printf_count_output` | 22 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f87fa` | `??2@YAPAXI@Z` | 100 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4f8b30` | `___initstdio` | 177 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8be1` | `?` | 0 | game |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8c01` | `LockBlockByPtr_4F8C01` | 65 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8c42` | `__lock_file2` | 50 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8c74` | `UnlockBlockByPtr_4F8C74` | 60 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8cb0` | `__unlock_file2` | 47 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8cdf` | `___ascii_stricmp` | 57 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4f8d18` | `__stricmp_l` | 213 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4f8ded` | `crt_stricmp_4F8DED` | 82 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4f8e3f` | `__fclose_nolock` | 119 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8eb6` | `_fclose` | 124 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8f32` | `__fsopen` | 196 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f8ff6` | `_fopen` | 23 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4f90ae` | `?_set_se_translator@@YAP6AXIPAU_EXCEPTION_POINTERS@@@ZP6AXI0@Z@Z` | 36 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4f9150` | `___freetlocinfo` | 329 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9299` | `___addlocaleref` | 143 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9328` | `___removelocaleref` | 153 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f93c1` | `__copytlocinfo_nolock` | 38 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f93e7` | `__updatetlocinfoEx_nolock` | 62 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9425` | `___updatetlocinfo` | 118 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9505` | `_sync_legacy_variables_lk` | 83 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f96d9` | `sub_4F96D9` | 3 | game |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f96dc` | `__strcats` | 64 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f971c` | `___lc_strtolc` | 297 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9845` | `ApplyBlockArgs_4F9845` | 109 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f98b2` | `__setlocale_get_all` | 381 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9a2f` | `__expandlocale` | 561 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9c60` | `__setlocale_set_cat` | 770 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4f9f62` | `__setlocale_nolock` | 539 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4fa27d` | `_setlocale` | 323 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4fa3ed` | `__onexit_nolock` | 186 | lib |  | src/crt_core.c |
| `0x4fa4a7` | `InitRuntimeState_4FA4A7` | 49 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fa4d8` | `__onexit` | 60 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fa514` | `_atexit` | 23 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fa710` | `__CIacos` | 79 | lib |  | src/crtm.c, src/crtm.h |
| `0x4fa860` | `__CIasin` | 79 | lib |  | src/crtm.c, src/crtm.h |
| `0x4fa970` | `_strrchr` | 45 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4fa9e0` | `__CIpow` | 84 | lib |  | src/crtm.c, src/crtm.h |
| `0x4fac2a` | `sub_4FAC2A` | 174 | game |  | src/crt_core.h, src/crt_heap.c |
| `0x4fad2d` | `__aligned_free` | 26 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4fad47` | `sub_4FAD47` | 23 | game |  | src/crt_core.h, src/crt_heap.c |
| `0x4fb061` | `_malloc` | 202 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4fb12b` | `_srand` | 18 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fb13d` | `NextRandom_4FB13D` | 34 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fb15f` | `_free` | 142 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4fb1ed` | `StridedIterate_4FB1ED` | 101 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4fb2c2` | `??_M@YGXPAXIHP6EX0@Z@Z` | 99 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4fb33a` | `crt_atan2_4FB33A` | 10 | game |  | src/crt.c, src/crt.h |
| `0x4fb86c` | `_itoa_4FB86C` | 42 | lib |  | src/gplitem.c, src/gplitem.h |
| `0x4fb9b0` | `_strchr` | 190 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4fbb5d` | `__atof_l` | 171 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4fbc08` | `_atof` | 19 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4fbd4a` | `__CIfmod` | 10 | lib |  | src/crt.c, src/crt.h |
| `0x4fbd72` | `sub_4FBD72` | 15 | game |  | src/crt_core.c |
| `0x4fbd81` | `ReportStackFailure_4FBD81` | 296 | lib |  | src/crt_core.c, src/crt_core.h, src/crt_locale.h |
| `0x4fbee8` | `__invalid_parameter` | 38 | lib |  | src/crt_core.c, src/crt_core.h, src/crt_fltin.c |
| `0x4fbf30` | `swap_4FBF30` | 34 | lib |  | src/crt.c |
| `0x4fbf60` | `shortsort_4FBF60` | 131 | lib |  | src/crt.c |
| `0x4fbff0` | `crt_qsort_4FBFF0` | 589 | lib | `crt_qsort` | src/crt.c, src/crt.h |
| `0x4fc23d` | `ContextSlot32Forward_4FC23D` | 33 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x4fc25e` | `__mbstok` | 23 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x4fc280` | `_atan` | 282 | lib |  | src/crtm.c, src/crtm.h |
| `0x4fc56d` | `RuntimeGuard_4FC56D` | 37 | lib |  | src/crt_start.c |
| `0x4fc5dd` | `___tmainCRTStartup` | 382 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x4fc75b` | `EntryPoint_4FC75B` | 10 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x4fca3e` | `?strtoxl@@YAKPAUlocaleinfo_struct@@PBDPAPBDHH@Z` | 559 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4fcc6d` | `LocaleHandlerDispatch_4FCC6D` | 43 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4fccfe` | `InvalidParameterDispatch_4FCCFE` | 63 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fcd43` | `sub_4FCD43` | 15 | game |  | src/crt_core.c |
| `0x4fcd52` | `?_set_new_handler@@YAP6AHI@ZP6AHI@Z@Z` | 54 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fcd9e` | `InvokeResolvedCallback_4FCD9E` | 40 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4fcf08` | `ValidateMask_4FCF08` | 37 | lib |  | src/mbcs.h, src/nnk.c |
| `0x4fcf70` | `__CIlog` | 59 | lib |  | src/crtm.c, src/crtm.h |
| `0x4fd08d` | `__tolower_l` | 277 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4fd1a2` | `_tolower` | 44 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x4fd28a` | `RuntimeExit_4FD28A` | 60 | lib |  | src/crt_core.h, src/crt_thread.c |
| `0x4fd2c7` | `DispatchThenExit_4FD2C7` | 65 | lib |  | src/crt_thread.c |
| `0x4fd308` | `__threadstartex@4` | 130 | lib |  | src/crt_core.h, src/crt_thread.c |
| `0x4fd38b` | `__beginthreadex` | 176 | lib |  | src/crt_core.h, src/crt_thread.c |
| `0x4fd4c6` | `__fread_nolock_s` | 522 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4fd6ed` | `_fread_s` | 150 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4fd783` | `_fread` | 29 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4fd7a0` | `__fseek_nolock` | 138 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4fd82a` | `_fseek` | 133 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4fd8af` | `__ftell_nolock` | 413 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4fda4c` | `_ftell` | 110 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x4fdad0` | `__freea` | 32 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4fde24` | `__strnicmp_l` | 242 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4fdf16` | `StreamGuard_4FDF16` | 94 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x4fdf74` | `AllocationFailureWrapper_4FDF74` | 64 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x4fdfc0` | `_strlen` | 139 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4fe4c0` | `_strcmp` | 136 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x4fe680` | `__NMSG_WRITE` | 427 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fe851` | `EnsureRuntimeFlags_4FE851` | 57 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fe8a4` | `__encode_pointer` | 114 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fe916` | `__encoded_null` | 9 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fe91f` | `__decode_pointer` | 114 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fe991` | `___crtTlsAlloc@4` | 9 | lib |  | src/crt_core.c |
| `0x4fe99a` | `InvokeTlsCallback_4FE99A` | 26 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fe9b4` | `sub_4FE9B4` | 6 | game |  | src/crt_core.c, src/crt_core.h |
| `0x4fe9ba` | `___set_flsgetvalue` | 52 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fe9ee` | `InvokeTlsFallback_4FE9EE` | 29 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fea0b` | `TlsCleanup_4FEA0B` | 61 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fea48` | `__initptd` | 231 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4feb2f` | `__getptd_noexit` | 121 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4feba8` | `__getptd` | 26 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4febc2` | `__freefls@4` | 303 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fecf1` | `__freeptd` | 110 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4fed6b` | `__mtinit` | 397 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x4feef8` | `___getlocaleinfo` | 383 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x4ff077` | `sub_4FF077` | 15 | game |  | src/crt_core.c |
| `0x5002f1` | `__initp_eh_hooks` | 17 | lib |  | src/crt_core.c |
| `0x5005c6` | `_write_char` | 51 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x5005f9` | `_write_multi_char` | 38 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x50061f` | `_write_string` | 77 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x5006a6` | `__output_l` | 2935 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x50123e` | `__get_errno_from_oserr` | 66 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x501280` | `__errno` | 19 | lib |  | src/crt_core.c, src/crt_core.h, src/crt_fltin.c |
| `0x501293` | `___doserrno` | 19 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x5012a6` | `__dosmaperr` | 35 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x501808` | `_fastcopy_I` | 135 | lib |  | src/crt_mem.c |
| `0x50188f` | `__VEC_memcpy` | 227 | lib |  | src/crt_mem.c |
| `0x501972` | `_has_osfxsr_set` | 80 | lib |  | src/crt_start.c |
| `0x5019c2` | `__get_sse2_info_5019C2` | 98 | lib |  | src/crt_core.h, src/crt_start.c, src/crtm.c |
| `0x501a24` | `sub_501A24` | 13 | game |  | src/crt_core.h, src/crt_start.c |
| `0x501a31` | `__forcdecpt_l` | 115 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x501aa4` | `__cropzeros_l` | 130 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x501b26` | `_NonNegative_501B26__YAHPBN_Z_501B26` | 28 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x501b9e` | `__shift` | 31 | lib |  | src/crt_fltcvt.c |
| `0x501bbd` | `LiteralArgWrapper_501BBD` | 19 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x501bd0` | `LiteralArgWrapper_501BD0` | 19 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x501be3` | `__cftoe2_l` | 367 | lib |  | src/crt_fltcvt.c |
| `0x501d52` | `__cftoe_l` | 208 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x501e22` | `__cftoe` | 32 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x501e42` | `__cftoa_l` | 883 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x5021b5` | `PostParse_5021B5` | 32 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x5021d5` | `__cftof2_l` | 247 | lib |  | src/crt_fltcvt.c |
| `0x5022cc` | `__cftof_l` | 187 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x502387` | `__cftof` | 29 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x5023a4` | `__cftog_l` | 250 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x50249e` | `PostParse_50249E` | 32 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x5024be` | `FormatDispatch_5024BE` | 136 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x502546` | `Format_502546` | 35 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x502569` | `ResolveTable_502569` | 33 | lib |  | src/crt_start.c |
| `0x50258a` | `StackCheck_50258A` | 43 | lib |  | src/crt_start.c |
| `0x5025f3` | `ProcessorFeatureDispatch_5025F3` | 41 | lib |  | src/crt_start.c |
| `0x50261c` | `_fastzero_I` | 87 | lib |  | src/crt_mem.c |
| `0x502673` | `__VEC_memzero` | 143 | lib |  | src/crt_mem.c |
| `0x502a2a` | `__mtinitlocks` | 75 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x502a75` | `__mtdeletelocks` | 87 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x502acc` | `__unlock` | 23 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x502afb` | `__mtinitlocknum` | 195 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x502bbe` | `EnterLockSlot_502BBE` | 51 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x502bf1` | `InitTableDispatch_502BF1` | 38 | game |  | src/crt_start.c |
| `0x502c17` | `sub_502C17` | 38 | game |  | src/crt_core.c, src/crt_core.h, src/crt_start.c |
| `0x502c40` | `__ValidateImageBase` | 53 | lib |  | src/crt_start.c |
| `0x502c80` | `__FindPESection` | 68 | lib |  | src/crt_start.c |
| `0x502cd0` | `__IsNonwritableInCurrentImage` | 189 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x503162` | `SetRuntimeState_503162` | 30 | lib |  | src/crt_core.c |
| `0x50365e` | `sub_50365E` | 15 | game |  | src/crt_core.c |
| `0x503775` | `sub_503775` | 15 | game |  | src/crt_core.c |
| `0x503784` | `GuardedNoMemoryCall_503784` | 96 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x5037e4` | `CPtoLCID_5037E4` | 47 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x503813` | `setSBCS_503813` | 100 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x503877` | `setSBUpLow_503877` | 403 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x503a0a` | `___updatetmbcinfo_503A0A` | 164 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x503aae` | `getSystemCP_503AAE` | 124 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x503b2a` | `__setmbcp_nolock_503B2A` | 485 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x503d4d` | `_setmbcp_503D4D` | 362 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x503ee7` | `EnsureRuntimeInitialized_503EE7` | 30 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x504275` | `_strcpy_s` | 104 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x5042dd` | `__controlfp_s` | 108 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x50436a` | `__ctrlfp` | 41 | lib |  | src/crt.c |
| `0x504393` | `__set_statfp` | 88 | lib |  | src/crt.c |
| `0x504409` | `___set_fpsr_sse2` | 114 | lib |  | src/crt_start.c |
| `0x504720` | `__ioinit` | 596 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x5049c2` | `InvalidParameterDispatch_5049C2` | 50 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x504c07` | `__malloc_crt` | 69 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x504c4c` | `__calloc_crt` | 76 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x504c98` | `__realloc_crt` | 78 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x504d38` | `__fcloseall` | 159 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x504dd7` | `cleanup_504DD7` | 104 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x504e3f` | `CloseSlot_504E3F` | 72 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x504e87` | `_flsall` | 218 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x504fb4` | `sub_504FB4` | 9 | game |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x504fbd` | `ReleaseSlot_504FBD` | 156 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x505059` | `__close` | 205 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x505126` | `ClearRuntimeFlags_505126` | 49 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x505157` | `__openfile` | 713 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x505420` | `__getstream` | 312 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x5056da` | `__get_lc_time` | 1051 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x505af5` | `___free_lc_time` | 405 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x505c8a` | `___init_time` | 121 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x505d36` | `___free_lconv_num` | 69 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x505d7b` | `___init_numeric` | 458 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x505f78` | `___free_lconv_mon` | 142 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x506006` | `___init_monetary` | 710 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x5062cc` | `___init_ctype` | 930 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x5077dd` | `_strcat_s` | 116 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x507860` | `_strcspn` | 70 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x5078a6` | `_strncpy_s` | 181 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x50795b` | `TranslateName_50795B` | 98 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x5079d1` | `_ProcessCodePage_5079D1` | 164 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507a75` | `TestDefaultCountry_507A75` | 36 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507a99` | `LcidFromHexString_507A99` | 52 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507acd` | `GetPrimaryLen_507ACD` | 27 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507ae8` | `CountryEnumProc_507AE8` | 152 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507b80` | `TestDefaultLanguage_507B80` | 116 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507bf4` | `LangCountryEnumProc_507BF4` | 466 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507dc6` | `LanguageEnumProc_507DC6` | 193 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507eb3` | `GetLcidFromLangCountry_507EB3` | 103 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507f1a` | `GetLcidFromLanguage_507F1A` | 60 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x507f56` | `___get_qualified_locale_507F56` | 497 | lib |  | src/crt_locale.c, src/crt_locale.h |
| `0x5096bd` | `_memcmp` | 5632 | lib |  | src/crt_core.h, src/crt_mem.c |
| `0x50ad3d` | `__crtGetStringTypeA_stat_50AD3D` | 442 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x50aef7` | `__crtGetStringTypeA_50AEF7` | 66 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x50af39` | `_strncmp` | 192 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x50b000` | `_strpbrk` | 64 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x50b040` | `__msize` | 163 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x50b111` | `___libm_error_support` | 636 | lib |  | src/crtm.c |
| `0x50b3c1` | `__sse2_mathfcns_init` | 20 | lib |  | src/crt_core.h, src/crt_start.c, src/crtm.c |
| `0x50b4d0` | `__CIacos_pentium4` | 24 | lib |  | src/crtm.c, src/crtm.h |
| `0x50b4ee` | `start_6` | 1334 | lib |  | src/crtm.c, src/crtm.h |
| `0x50ba97` | `__trandisp2` | 140 | lib |  | src/crt.c |
| `0x50bdf0` | `__CIasin_pentium4` | 24 | lib |  | src/crtm.c, src/crtm.h |
| `0x50be0e` | `start_7` | 1378 | lib |  | src/crtm.c, src/crtm.h |
| `0x50c370` | `__CIpow_pentium4` | 25 | lib |  | src/crtm.c, src/crtm.h |
| `0x50c389` | `__pow_pentium4` | 2872 | lib |  | src/crtm.c, src/crtm.h |
| `0x50e45f` | `__heap_init` | 48 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x50e5c0` | `__cintrindisp2` | 62 | lib |  | src/crt.c |
| `0x50e68a` | `cintrinexit` | 327 | lib |  | src/crt.c |
| `0x50e9f2` | `_set_exp_50E9F2` | 44 | lib |  | src/crt.c |
| `0x50eaea` | `__decomp` | 185 | lib |  | src/crt.c |
| `0x50eec5` | `__handle_exc` | 482 | lib |  | src/crt.c |
| `0x50f0a7` | `__set_errno_from_matherr` | 45 | lib |  | src/crt.c |
| `0x50f425` | `__fltin2` | 167 | lib |  | src/crt_fltin.c, src/crt_fltin.h |
| `0x50f4cc` | `__isctype_l` | 184 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x50fbbf` | `___strgtold12_l` | 1736 | lib |  | src/crt_fltin.c, src/crt_fltin.h |
| `0x5110ab` | `sub_5110AB` | 8 | game |  | src/crt_core.c |
| `0x5110b3` | `__mbstok_s_l` | 463 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x5112a0` | `__CIatan_pentium4` | 24 | lib |  | src/crtm.c, src/crtm.h |
| `0x5112be` | `start_8` | 717 | lib |  | src/crtm.c, src/crtm.h |
| `0x5116a3` | `sub_5116A3` | 14 | game |  | src/crt_core.h, src/crt_start.c |
| `0x5116b1` | `ScanLeadAndQuote_5116B1` | 95 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x511710` | `__setenvp` | 222 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x5117fd` | `ParseCmdline_5117FD` | 410 | lib |  | src/crt_start.c |
| `0x511997` | `_setargv_511997` | 187 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x511a52` | `__crtGetEnvironmentStringsA_511A52` | 311 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x511b89` | `___security_init_cookie` | 150 | lib |  | src/crt_core.h, src/crt_start.c |
| `0x511e43` | `__crtLCMapStringA_stat_511E43` | 933 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x5121e8` | `__crtLCMapStringA_5121E8` | 69 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x512250` | `__CIlog_pentium4` | 24 | lib |  | src/crtm.c, src/crtm.h |
| `0x51226e` | `start_9` | 590 | lib |  | src/crtm.c, src/crtm.h |
| `0x5124c0` | `CtypeFlagQuery_5124C0` | 56 | lib |  | src/crt_ctype.c, src/crt_locale.h, src/crt_stdio.h |
| `0x5127ab` | `__filbuf` | 299 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x5128d6` | `__read_nolock` | 1474 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x512e98` | `__read` | 253 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x512f95` | `SeekSlotClear_512F95` | 117 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51300a` | `__lseek` | 220 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x5130f0` | `___ascii_strnicmp` | 97 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x513151` | `__calloc_impl` | 286 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x51874a` | `__set_error_mode` | 75 | lib |  | src/crt_core.c, src/crt_core.h |
| `0x51892e` | `CtypeMaskQuery_51892E` | 81 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x51897f` | `CtypeFastQuery_51897F` | 46 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x518e00` | `LocaleInfoQuery_518E00` | 52 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x518e34` | `?__crtGetLocaleInfoA_stat@@YAHPAUlocaleinfo_struct@@KKPADHH@Z` | 319 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x518f73` | `GuardedCall_518F73` | 61 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x51911f` | `SeekSlot_51911F` | 133 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x519acc` | `StreamBufferInit_519ACC` | 73 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x51c121` | `__fptostr` | 191 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x51c1e0` | `sub_51C1E0` | 184 | game |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x51c298` | `__fltout2` | 144 | lib |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x51c438` | `_realloc` | 539 | lib |  | src/crt_core.h, src/crt_heap.c |
| `0x51c6ce` | `__commit` | 225 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51c7af` | `AdoptStdHandle_51C7AF` | 129 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51c830` | `__free_osfhnd` | 134 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51c8b6` | `__get_osfhandle` | 119 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51c92d` | `___lock_fhandle` | 160 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51c9cd` | `__unlock_fhandle` | 39 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51c9f4` | `__alloc_osfhnd` | 410 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51cca4` | `__tsopen_nolock` | 1823 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51d479` | `__sopen_helper` | 204 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51d577` | `__sopen_s` | 32 | lib |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x51e2d7` | `xtoa_s_51E2D7` | 221 | lib |  | src/crt_stdio.c, src/crt_stdio.h |
| `0x51e3b4` | `_itoa_s_51E3B4` | 42 | lib |  | src/crt_locale.h, src/crt_stdio.c, src/crt_stdio.h |
| `0x51e56b` | `GetLocaleAnsiCodePage_51E56B` | 73 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x51e5b4` | `ConvertCodePage_51E5B4` | 436 | lib |  | src/crt_ctype.c, src/crt_locale.h |
| `0x51e77f` | `__87except` | 319 | lib |  | src/crt.c |
| `0x51f078` | `sub_51F078` | 1348 | game |  | src/crt_fltin.c, src/crt_fltin.h |
| `0x51fc33` | `___mtold12` | 462 | lib |  | src/crt_fltin.c, src/crt_fltin.h |
| `0x51fe01` | `?x_ismbbtype_l@@YAHPAUlocaleinfo_struct@@IHH@Z` | 83 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x51fff4` | `__ismbblead_l` | 25 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x52000d` | `__ismbblead` | 24 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x5200be` | `_strtok_s` | 238 | lib |  | src/crt_locale.h, src/crt_mbcs.c |
| `0x520592` | `sub_520592` | 2343 | game |  | src/crt_fltcvt.c, src/crt_stdio.h |
| `0x521280` | `InvalidParameterDispatch_521280` | 57 | game |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x521850` | `?` | 0 | game |  | src/crt_lowio.c, src/crt_stdio.h |
| `0x5296d0` | `rdata_ref_005296d0` | 79 | game |  | src/gminit.c, src/gminit.h |
| `0x529720` | `rdata_ref_00529720` | 37 | game |  | src/gminit.c, src/gminit.h |
| `0x529750` | `rdata_ref_00529750` | 12 | game |  | src/gminit.c, src/gminit.h |
| `0x529760` | `rdata_ref_00529760` | 22 | game |  | src/gminit.c, src/gminit.h |
| `0x529780` | `rdata_ref_00529780` | 12 | game |  | src/gminit.c |
| `0x529790` | `rdata_ref_00529790` | 12 | game |  | src/gminit.c |
| `0x5297a0` | `rdata_ref_005297a0` | 12 | game |  | src/gminit.c |
| `0x5297b0` | `rdata_ref_005297b0` | 12 | game |  | src/gminit.c |
| `0x5297c0` | `rdata_ref_005297c0` | 12 | game |  | src/gminit.c |
| `0x5297d0` | `rdata_ref_005297d0` | 12 | game |  | src/gminit.c |
| `0x5297e0` | `rdata_ref_005297e0` | 12 | game |  | src/gminit.c |
| `0x5297f0` | `rdata_ref_005297f0` | 12 | game |  | src/gminit.c |
| `0x529800` | `rdata_ref_00529800` | 12 | game |  | src/gminit.c |
| `0x529810` | `rdata_ref_00529810` | 12 | game |  | src/gminit.c |
| `0x529820` | `rdata_ref_00529820` | 12 | game |  | src/gminit.c |
| `0x529830` | `rdata_ref_00529830` | 12 | game |  | src/gminit.c |
| `0x529840` | `rdata_ref_00529840` | 12 | game |  | src/gminit.c |
| `0x529850` | `rdata_ref_00529850` | 12 | game |  | src/gminit.c |
| `0x529860` | `rdata_ref_00529860` | 12 | game |  | src/gminit.c |
| `0x529870` | `rdata_ref_00529870` | 12 | game |  | src/gminit.c |
| `0x529880` | `rdata_ref_00529880` | 12 | game |  | src/gminit.c |
| `0x529890` | `rdata_ref_00529890` | 12 | game |  | src/gminit.c |
| `0x5298a0` | `rdata_ref_005298a0` | 12 | game |  | src/gminit.c |
| `0x5298b0` | `rdata_ref_005298b0` | 12 | game |  | src/gminit.c |
| `0x5298c0` | `rdata_ref_005298c0` | 12 | game |  | src/gminit.c |
| `0x5298d0` | `rdata_ref_005298d0` | 12 | game |  | src/gminit.c |
| `0x5298e0` | `rdata_ref_005298e0` | 12 | game |  | src/gminit.c |
| `0x5298f0` | `rdata_ref_005298f0` | 12 | game |  | src/gminit.c |
| `0x529900` | `Reg5_529900` | 36 | game |  | src/gminit.c, src/gminit.h |
| `0x529930` | `rdata_ref_00529930` | 10 | game |  | src/gminit.c, src/gminit.h, src/rcursor.c, src/rcursor.h |
| `0x529940` | `rdata_ref_00529940` | 12 | game |  | src/gminit.c |
| `0x529950` | `rdata_ref_00529950` | 12 | game |  | src/gminit.c |
| `0x529960` | `rdata_ref_00529960` | 12 | game |  | src/gminit.c |
| `0x529970` | `Reg5_529970` | 39 | game |  | src/gminit.c, src/gminit.h |
| `0x5299a0` | `Reg5_5299A0` | 39 | game |  | src/gminit.c, src/gminit.h |
| `0x5299d0` | `Reg5_5299D0` | 36 | game |  | src/gminit.c, src/gminit.h |
| `0x529a00` | `rdata_ref_00529a00` | 22 | game | `timer_font_static_init` | src/gminit.c, src/gminit.h |
| `0x529a20` | `rdata_ref_00529a20` | 22 | game | `menu_font_static_init` | src/gminit.c, src/gminit.h |
| `0x529a40` | `rdata_ref_00529a40` | 22 | game |  | src/gminit.c, src/gminit.h |
| `0x529a60` | `rdata_ref_00529a60` | 10 | game |  | src/gminit.c, src/gminit.h |
| `0x529a70` | `rdata_ref_00529a70` | 10 | game |  | src/gminit.c |
| `0x529a80` | `rdata_ref_00529a80` | 10 | game |  | src/gminit.c |
| `0x529a90` | `rdata_ref_00529a90` | 10 | game |  | src/gminit.c |
| `0x529aa0` | `rdata_ref_00529aa0` | 10 | game |  | src/gminit.c |
| `0x529ab0` | `rdata_ref_00529ab0` | 10 | game |  | src/gminit.c |
| `0x529ac0` | `rdata_ref_00529ac0` | 10 | game |  | src/gminit.c |
| `0x529ad0` | `rdata_ref_00529ad0` | 10 | game |  | src/gminit.c |
| `0x529ae0` | `rdata_ref_00529ae0` | 10 | game |  | src/gminit.c |
| `0x529af0` | `rdata_ref_00529af0` | 10 | game |  | src/gminit.c |
| `0x529b00` | `rdata_ref_00529b00` | 10 | game |  | src/gminit.c |
| `0x529b10` | `rdata_ref_00529b10` | 10 | game |  | src/gminit.c |
| `0x529b20` | `rdata_ref_00529b20` | 10 | game |  | src/gminit.c |
| `0x529b30` | `rdata_ref_00529b30` | 10 | game |  | src/gminit.c |
| `0x529b40` | `rdata_ref_00529b40` | 10 | game |  | src/gminit.c, src/gminit.h |
| `0x529b50` | `rdata_ref_00529b50` | 10 | game |  | src/gminit.c |
| `0x529b60` | `rdata_ref_00529b60` | 10 | game |  | src/gminit.c, src/gminit.h |
| `0x529b70` | `rdata_ref_00529b70` | 10 | game |  | src/gminit.c |
| `0x529b80` | `rdata_ref_00529b80` | 10 | game |  | src/gminit.c |
| `0x529b90` | `rdata_ref_00529b90` | 10 | game |  | src/gminit.c |
| `0x529ba0` | `rdata_ref_00529ba0` | 10 | game |  | src/gminit.c |
| `0x529bb0` | `rdata_ref_00529bb0` | 10 | game |  | src/gminit.c |
| `0x529bc0` | `rdata_ref_00529bc0` | 10 | game |  | src/gminit.c |
| `0x529bd0` | `rdata_ref_00529bd0` | 10 | game |  | src/gminit.c |
| `0x529be0` | `rdata_ref_00529be0` | 10 | game |  | src/gminit.c |
| `0x529bf0` | `rdata_ref_00529bf0` | 10 | game |  | src/gminit.c |
| `0x529c00` | `rdata_ref_00529c00` | 10 | game |  | src/gminit.c |
| `0x529c10` | `rdata_ref_00529c10` | 10 | game |  | src/gminit.c |
| `0x529c20` | `rdata_ref_00529c20` | 12 | game |  | src/gminit.c |
| `0x529c30` | `rdata_ref_00529c30` | 22 | game | `vfs_static_init` | src/gminit.c, src/gminit.h |
| `0x529c50` | `rdata_ref_00529c50` | 33 | game |  | src/gminit.c, src/gminit.h, src/ysf/statics.c |
| `0x529c80` | `rdata_ref_00529c80` | 110 | game |  | src/gminit.c, src/gminit.h |
| `0x529cf0` | `rdata_ref_00529cf0` | 110 | game |  | src/gminit.c, src/gminit.h |
| `0x529d60` | `rdata_ref_00529d60` | 22 | game | `thread_static_init` | src/gminit.c, src/gminit.h |
| `0x529d80` | `rdata_ref_00529d80` | 23 | game |  | src/gminit.c, src/gminit.h |
| `0x529da0` | `rdata_ref_00529da0` | 22 | game | `eaxl_static_init` | src/gminit.c, src/gminit.h |
| `0x529dc0` | `rdata_ref_00529dc0` | 12 | game |  | src/gminit.c |
| `0x529dd0` | `rdata_ref_00529dd0` | 12 | game |  | src/gminit.c |
| `0x529de0` | `rdata_ref_00529de0` | 12 | game |  | src/gminit.c |
| `0x529df0` | `rdata_ref_00529df0` | 12 | game |  | src/gminit.c |
| `0x529e00` | `rdata_ref_00529e00` | 12 | game |  | src/gminit.c |
| `0x529e10` | `rdata_ref_00529e10` | 12 | game |  | src/gminit.c |
| `0x529e20` | `rdata_ref_00529e20` | 12 | game |  | src/gminit.c |
| `0x529e30` | `rdata_ref_00529e30` | 12 | game |  | src/gminit.c |
| `0x529e40` | `rdata_ref_00529e40` | 12 | game |  | src/gminit.c |
| `0x529e50` | `rdata_ref_00529e50` | 12 | game |  | src/gminit.c |
| `0x529e60` | `rdata_ref_00529e60` | 12 | game |  | src/gminit.c |
| `0x529e70` | `rdata_ref_00529e70` | 12 | game |  | src/gminit.c |
| `0x529e80` | `Reg5_529E80` | 36 | game |  | src/gminit.c, src/gminit.h |
| `0x529eb0` | `Forward_529EB0` | 16 | game |  | src/gminit.c, src/gminit.h |
| `0x529ec0` | `TC_529EC0` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x529ed0` | `SoundTimer_Kill_529ED0` | 57 | game |  | src/gteardown.c, src/gteardown.h |
| `0x529f10` | `TC_529F10` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x529f20` | `teardown_00_529F20` | 75 | game |  | src/gteardown.c, src/gteardown.h |
| `0x529f70` | `teardown_01_529F70` | 75 | game |  | src/gteardown.c |
| `0x529fc0` | `teardown_02_529FC0` | 75 | game |  | src/gteardown.c |
| `0x52a010` | `teardown_03_52A010` | 75 | game |  | src/gteardown.c |
| `0x52a060` | `teardown_04_52A060` | 75 | game |  | src/gteardown.c |
| `0x52a0b0` | `teardown_05_52A0B0` | 75 | game |  | src/gteardown.c |
| `0x52a100` | `teardown_06_52A100` | 75 | game |  | src/gteardown.c |
| `0x52a150` | `teardown_07_52A150` | 75 | game |  | src/gteardown.c |
| `0x52a1a0` | `teardown_08_52A1A0` | 75 | game |  | src/gteardown.c |
| `0x52a1f0` | `teardown_09_52A1F0` | 75 | game |  | src/gteardown.c |
| `0x52a240` | `teardown_10_52A240` | 75 | game |  | src/gteardown.c |
| `0x52a290` | `teardown_11_52A290` | 75 | game |  | src/gteardown.c |
| `0x52a2e0` | `teardown_12_52A2E0` | 75 | game |  | src/gteardown.c |
| `0x52a330` | `teardown_13_52A330` | 75 | game |  | src/gteardown.c |
| `0x52a380` | `teardown_14_52A380` | 75 | game |  | src/gteardown.c |
| `0x52a3d0` | `teardown_15_52A3D0` | 75 | game |  | src/gteardown.c |
| `0x52a420` | `teardown_16_52A420` | 75 | game |  | src/gteardown.c |
| `0x52a470` | `teardown_17_52A470` | 75 | game |  | src/gteardown.c |
| `0x52a4c0` | `teardown_18_52A4C0` | 75 | game |  | src/gteardown.c |
| `0x52a510` | `teardown_19_52A510` | 75 | game |  | src/gteardown.c |
| `0x52a560` | `teardown_20_52A560` | 75 | game |  | src/gteardown.c |
| `0x52a5b0` | `teardown_21_52A5B0` | 75 | game |  | src/gteardown.c |
| `0x52a600` | `teardown_22_52A600` | 75 | game |  | src/gteardown.c |
| `0x52a650` | `teardown_23_52A650` | 75 | game |  | src/gteardown.c |
| `0x52a6a0` | `sub_52A6A0` | 20 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a6c0` | `TC2_52A6C0` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a6d0` | `TC2_52A6D0` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a6e0` | `TC2_52A6E0` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a6f0` | `sub_52A6F0` | 23 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a710` | `sub_52A710` | 20 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a730` | `TC2_52A730` | 10 | game |  | src/gminit.c, src/gminit.h, src/gteardown.c, src/gteardown.h |
| `0x52a740` | `TC2_52A740` | 10 | game |  | src/gminit.c, src/gminit.h, src/gteardown.c, src/gteardown.h |
| `0x52a750` | `sub_52A750` | 23 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a770` | `TC2_52A770` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a780` | `Teardown_52A780` | 29 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a7a0` | `TC2_52A7A0` | 10 | game |  | src/gminit.c, src/gminit.h, src/gteardown.c, src/gteardown.h |
| `0x52a7b0` | `DeallocInstance_52A7B0` | 61 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a7f0` | `DeallocInstance_52A7F0` | 61 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a830` | `TC2_52A830` | 10 | game |  | src/gminit.c, src/gminit.h, src/gteardown.c, src/gteardown.h |
| `0x52a840` | `ShutdownGlobalLock_52A840` | 42 | game |  | src/gteardown.c, src/gteardown.h, src/ysf/statics.c |
| `0x52a870` | `TC2_52A870` | 10 | game |  | src/gminit.c, src/gminit.h, src/gteardown.c, src/gteardown.h |
| `0x52a880` | `TC2_52A880` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a890` | `TC2_52A890` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a8a0` | `sub_52A8A0` | 20 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a8c0` | `TC2_52A8C0` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a8d0` | `TC2_52A8D0` | 10 | game |  | src/gteardown.c |
| `0x52a8e0` | `TC2_52A8E0` | 10 | game |  | src/gteardown.c |
| `0x52a8f0` | `TC2_52A8F0` | 10 | game |  | src/gteardown.c |
| `0x52a900` | `TC2_52A900` | 10 | game |  | src/gteardown.c |
| `0x52a910` | `TC2_52A910` | 10 | game |  | src/gteardown.c |
| `0x52a920` | `TC2_52A920` | 10 | game |  | src/gteardown.c |
| `0x52a930` | `TC2_52A930` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a940` | `TC2_52A940` | 10 | game |  | src/gteardown.c, src/gteardown.h |
| `0x52a950` | `TC2_52A950` | 10 | game |  | src/gteardown.c, src/gteardown.h |
