# Port ledger

> **DERIVED** by `tools/gen_port_ledger.py` (pre-commit hook) — do not edit.

Retail functions the port cites as `FUN_<va>` (src/). *rhost hook* = the function has a shadow /
replace hook in `tools/rhost/rh_hooks.c` (`rhost.py verify` is the evidence run).

<!-- game: 4175 functions, 938608 bytes -->
**453 functions / 164,273 bytes** cited, of 4,175 non-library functions / 938,608 bytes in `ys6_win_dx9.exe` (17.50% of bytes); 350 with an rhost hook.

| VA | IDA name | bytes | rhost hook | port source |
|---|---|---|---|---|
| `0x4010c0` | `ArchiveFile__Free_4010C0` | 32 | `ani_free` | src/ani.c, src/ani.h |
| `0x4010e0` | `ArchiveFile__FindEntry_4010E0` | 62 | `ani_find` | src/ani.c, src/ani.h |
| `0x401120` | `ArchiveFile__GetEntryData_401120` | 80 | `ani_frame_index` | src/ani.c, src/ani.h |
| `0x401540` | `ArchiveFile__Load_401540` | 622 | `ani_load` | src/ani.c, src/ani.h |
| `0x4018f0` | `TextureObj__Create_4018F0` | 108 | `anitex_create` | src/rani.c, src/rani.h |
| `0x401960` | `Image32__DecompressRLE_401960` | 330 | `img32_rle` | src/image.c, src/image.h |
| `0x401ab0` | `Image16__DecompressRLE_401AB0` | 340 | `img16_rle` | src/image.c, src/image.h |
| `0x401cd0` | `sub_401CD0` | 443 | `ani_get` | src/ani.c, src/ani.h |
| `0x401ef0` | `TextureObj__LockAndUpdate_401EF0` | 432 | `anitex_upload` | src/rani.c, src/rani.h |
| `0x403680` | `ItemQueue__Alloc_403680` | 234 | `pool_alloc` | src/gobj.c |
| `0x403770` | `ItemQueue__MoveToOther_403770` | 100 | `pool_free` | src/gobj.c |
| `0x403940` | `Vec3Length_403940` | 93 | `vec3_length` | src/rgoxx.c, src/rgoxx.h |
| `0x4039a0` | `Vec3Normalize_4039A0` | 98 | `vec3_normalize` | src/rgoxx.c, src/rgoxx.h |
| `0x406760` | `sub_406760` | 70 | `fpu_setup` | src/gload.c, src/gload.h |
| `0x4068e0` | `LoadEngineConfigFromIni_4068E0` | 118 |  | src/app.c |
| `0x406960` | `sub_406960` | 2466 |  | src/app.c, src/rdevice.h |
| `0x408720` | `SetFullscreenMode_408720` | 248 |  | src/app.c |
| `0x408820` | `sub_408820` | 1039 |  | src/app.c |
| `0x408f40` | `std__string___Copy_408F40` | 676 |  | src/app.c |
| `0x40a320` | `sub_40A320` | 1274 |  | src/app.c |
| `0x40aa50` | `sub_40AA50` | 377 |  | src/app.c |
| `0x40abe0` | `WinMain_40ABE0` | 195 |  | src/app.c |
| `0x40ad60` | `sub_40AD60` | 14 |  | src/gframe.c |
| `0x40ae90` | `sub_40AE90` | 515 | `pump_frame` | src/app.c, src/gframe.c, src/gframe.h |
| `0x40b0a0` | `sub_40B0A0` | 171 |  | src/app.c |
| `0x40bce0` | `sub_40BCE0` | 27 |  | src/gframe.c, src/gframe.h |
| `0x40bd00` | `sub_40BD00` | 27 |  | src/gframe.c, src/gframe.h |
| `0x40bd20` | `sub_40BD20` | 39 | `credits_draw` | src/rcredits.c, src/rcredits.h |
| `0x40c550` | `CRandom__Reload_40C550` | 670 | `crandom_reload` | src/crandom.c, src/crandom.h |
| `0x40cc20` | `CEmprAnimeCtrl__UpdateStatusHUD_40CC20` | 810 | `sh_uresult` | src/rshop.c, src/rshop.h |
| `0x40cf50` | `CRandom__Next_40CF50` | 75 |  | src/crandom.c, src/crandom.h |
| `0x40cfa0` | `sub_40CFA0` | 76 | `random_u15` | src/crandom.c, src/crandom.h |
| `0x40d570` | `ChannelObj2__Update_40D570` | 67 | `sh_upanel` | src/rshop.c, src/rshop.h |
| `0x40e9b0` | `ChannelBoundsObj__Update_40E9B0` | 955 | `sh_upgrade` | src/rshop.c, src/rshop.h |
| `0x40ee70` | `ChannelObj3__Update_40EE70` | 67 | `rm_panel_2rows` | src/rmenu.c, src/rmenu.h |
| `0x40f680` | `ChannelObj4__Update_40F680` | 67 | `rm_panel_3rows_a` | src/rmenu.c, src/rmenu.h |
| `0x40ff60` | `ChannelObj5__Update_40FF60` | 67 | `rm_panel_3rows_b` | src/rmenu.c, src/rmenu.h |
| `0x4107e0` | `sub_4107E0` | 203 | `rm_flag_group` | src/rmenu.c, src/rmenu.h |
| `0x410980` | `sub_410980` | 562 | `rm_flags_panel` | src/rmenu.c, src/rmenu.h |
| `0x412c90` | `ChannelObj7__Update_412C90` | 110 | `rm_grid20` | src/rmenu.c, src/rmenu.h |
| `0x4142b0` | `sub_4142B0` | 411 | `rm_cgrid12` | src/rmenu.c, src/rmenu.h |
| `0x414590` | `ChannelObj8__Update_414590` | 91 | `rm_grid9` | src/rmenu.c, src/rmenu.h |
| `0x415200` | `ChannelObj9__Update_415200` | 91 | `rm_grid8` | src/rmenu.c, src/rmenu.h |
| `0x416040` | `ChannelObj10__Update_416040` | 110 | `rm_grid15` | src/rmenu.c, src/rmenu.h |
| `0x416da0` | `sub_416DA0` | 385 | `rs_color_mul` | src/rsprite.c, src/rsprite.h |
| `0x417200` | `sub_417200` | 868 | `rm_infobar_draw` | src/rmenu.c, src/rmenu.h |
| `0x418f60` | `sub_418F60` | 466 | `rm_cgrid32` | src/rmenu.c, src/rmenu.h |
| `0x41a7d0` | `sub_41A7D0` | 482 | `rm_cgrid24` | src/rmenu.c, src/rmenu.h |
| `0x41ab30` | `ChannelObj11__Update_41AB30` | 73 | `rm_gauge` | src/rmenu.c, src/rmenu.h |
| `0x41b340` | `ChannelObj12__Update_41B340` | 143 | `rm_status` | src/rmenu.c, src/rmenu.h |
| `0x41c330` | `sub_41C330` | 2925 | `rm_stats_panel` | src/rmenu.c, src/rmenu.h |
| `0x41cea0` | `sub_41CEA0` | 443 | `rm_stats_preview` | src/rmenu.c, src/rmenu.h |
| `0x41d080` | `sub_41D080` | 200 | `rm_stats_preview_equip` | src/rmenu.c, src/rmenu.h |
| `0x41d700` | `sub_41D700` | 1312 | `rm_save_list` | src/rmenu.c, src/rmenu.h |
| `0x41e550` | `Obj_41E550__ResetAll_41E550` | 140 | `rm_tabs` | src/rmenu.c, src/rmenu.h |
| `0x41f310` | `ChannelObj_174__Update_41F310` | 23 | `rm_pair` | src/rmenu.c, src/rmenu.h |
| `0x420da0` | `sub_420DA0` | 603 | `sh_qty` | src/rshop.c, src/rshop.h |
| `0x4210b0` | `Obj4210B0__Update_4210B0` | 67 | `sh_panel2` | src/rshop.c, src/rshop.h |
| `0x421ef0` | `sub_421EF0` | 661 | `sh_list` | src/rshop.c, src/rshop.h |
| `0x4230e0` | `sub_4230E0` | 328 | `sh_cgrid12` | src/rshop.c, src/rshop.h |
| `0x423b70` | `sub_423B70` | 328 | `sh_cgrid4` | src/rshop.c, src/rshop.h |
| `0x4243f0` | `Obj424460__Update_4243F0` | 100 | `sh_panel` | src/rshop.c, src/rshop.h |
| `0x4245d0` | `Channel172__Reset_4245D0` | 92 | `rs_channel_reset` | src/rsprite.c, src/rsprite.h |
| `0x424630` | `Channel172__sub_424630` | 62 | `rs_channel_rect` | src/rsprite.c, src/rsprite.h |
| `0x4247c0` | `Channel172__sub_4247C0` | 23 | `rs_channel_colors` | src/rsprite.c, src/rsprite.h |
| `0x4247e0` | `Channel172__sub_4247E0` | 24 | `rs_channel_fade` | src/rsprite.c, src/rsprite.h |
| `0x424860` | `Channel172__sub_424860` | 31 | `rs_channel_uv` | src/rsprite.c, src/rsprite.h |
| `0x424880` | `Channel172__sub_424880` | 32 | `rs_channel_tex_id` | src/rsprite.c, src/rsprite.h |
| `0x4248a0` | `Channel172__sub_4248A0` | 10 | `rs_channel_tex` | src/rsprite.c, src/rsprite.h |
| `0x4248b0` | `Channel172__sub_4248B0` | 10 | `rs_channel_mode` | src/rsprite.c, src/rsprite.h |
| `0x4248c0` | `Channel172__sub_4248C0` | 119 | `rs_channel_text` | src/rsprite.c, src/rsprite.h |
| `0x424a60` | `D3D_DrawPrimitive_424A60` | 32 |  | src/ractor.c |
| `0x424a80` | `SetRenderStateCached_424A80` | 22 | `rs_select_cached` | src/rstate.c, src/rstate.h |
| `0x424aa0` | `D3D_SetTextureCached_424AA0` | 46 | `rs_set_texture` | src/rstate.c, src/rstate.h |
| `0x425500` | `Channel172__sub_425500` | 1050 | `rs_channel_draw` | src/rsprite.c, src/rsprite.h |
| `0x426f80` | `PoolManager427070__Alloc_426F80` | 234 | `pool_alloc` | src/gobj.c |
| `0x427070` | `PoolManager427070__Remove_427070` | 100 | `pool_free` | src/gobj.c |
| `0x4270e0` | `PoolManager4271D0__Alloc_4270E0` | 234 | `pool_alloc` | src/gobj.c |
| `0x4271d0` | `PoolManager4271D0__Remove_4271D0` | 100 | `pool_free` | src/gobj.c |
| `0x427240` | `PoolManager427240__Remove_427240` | 100 | `pool_free` | src/gobj.c |
| `0x427600` | `D3D_SetVertexShaderConstantF_427600` | 32 |  | src/rmesh.c |
| `0x427620` | `D3D_DrawIndexedPrimitive_427620` | 47 | `rs_draw_indexed` | src/rmesh.c, src/rmesh.h |
| `0x427720` | `Frustum_CheckSphere_427720` | 74 | `rs_frustum_sphere` | src/rmesh.c, src/rmesh.h |
| `0x427770` | `D3D_SetVertexShaderConstantF_Reg2_427770` | 26 |  | src/ractor.c |
| `0x427790` | `SetCameraVectorAndDispatch_427790` | 42 |  | src/ractor.c |
| `0x4284b0` | `method_GoEffect_virtual_8_4284B0` | 534 | `effect_update` | src/rfx.c, src/rfx.h |
| `0x428720` | `Obj428720__CopyData_428720` | 92 | `d3dvbuf_put2` | src/d3dbuf.c, src/d3dbuf.h |
| `0x428790` | `sub_428790` | 2047 |  | src/ractor.c, src/ractor.h |
| `0x429050` | `RandomInt_429050` | 78 | `random_u32` | src/crandom.c, src/crandom.h |
| `0x4290a0` | `sub_4290A0` | 112 |  | src/crandom.c, src/crandom.h |
| `0x429a00` | `sub_429A00` | 17 | `actor_draw` | src/ractor.c, src/ractor.h |
| `0x42c860` | `sub_42C860` | 263 | `rf_sys_measure` | src/rfont.c, src/rfont.h |
| `0x42c970` | `Obj42C970__CopyData_42C970` | 92 | `d3dvbuf_put` | src/d3dbuf.c, src/d3dbuf.h |
| `0x42c9d0` | `sub_42C9D0` | 1450 | `rf_sys_draw` | src/rfont.c, src/rfont.h |
| `0x42d990` | `sub_42D990` | 281 |  | src/rfont.c |
| `0x42dae0` | `sub_42DAE0` | 1818 | `rf_build` | src/rfont.c, src/rfont.h |
| `0x42e200` | `EffectMgr__FormatTextParticle_42E200` | 343 | `rf_measure` | src/rfont.c, src/rfont.h |
| `0x42e360` | `EffectMgr__SpawnTextParticle_42E360` | 370 | `rf_draw` | src/rfont.c, src/rfont.h |
| `0x42e870` | `sub_42E870` | 605 | `ps_equip_fx` | src/pstats.c, src/pstats.h |
| `0x42eb20` | `PoolManager__Alloc_42EB20` | 234 | `pool_alloc` | src/gobj.c |
| `0x42ec10` | `PoolManager__Remove_42EC10` | 100 | `pool_free` | src/gobj.c |
| `0x42eca0` | `sub_42ECA0` | 71 | `ps_stats_with` | src/pstats.c, src/pstats.h |
| `0x42ecf0` | `sub_42ECF0` | 1568 | `ps_update` | src/pstats.c, src/pstats.h |
| `0x434bd0` | `Math_Sin_434BD0` | 9 |  | src/rcursor.c, src/rcursor.h |
| `0x434be0` | `Math_Cos_434BE0` | 9 |  | src/rcursor.c, src/rcursor.h |
| `0x434d00` | `CWindowMgr__Update_434D00` | 209 | `cursor_place` | src/rcursor.c, src/rcursor.h |
| `0x434e50` | `sub_434E50` | 39 | `cursor_stick` | src/rcursor.c, src/rcursor.h |
| `0x435040` | `sub_435040` | 626 | `cursor_draw` | src/rcursor.c, src/rcursor.h |
| `0x4352c0` | `sub_4352C0` | 1619 | `cursor_update` | src/rcursor.c, src/rcursor.h |
| `0x435a30` | `sub_435A30` | 49 | `genv_update` | src/gregion.c, src/gregion.h |
| `0x435c70` | `GlobalObj55A074__Remove_435C70` | 100 | `pool_free` | src/gobj.c, src/gobj.h |
| `0x435d20` | `PoolManager435E10__Alloc_435D20` | 234 | `pool_alloc` | src/gobj.c, src/gobj.h |
| `0x435e10` | `PoolManager435E10__Remove_435E10` | 100 | `pool_free` | src/gobj.c |
| `0x436200` | `sub_436200` | 31 |  | src/gframe.c |
| `0x4362f0` | `sub_4362F0` | 353 | `mesh_home` | src/gupdate.c, src/gupdate.h |
| `0x436500` | `sub_436500` | 1016 | `objs_sweep` | src/gobj.c, src/gobj.h |
| `0x436900` | `sub_436900` | 1816 | `objs_reset` | src/gobj.c, src/gobj.h |
| `0x437d30` | `sub_437D30` | 541 | `hud_task` | src/rhud.c, src/rhud.h |
| `0x438230` | `sub_438230` | 3713 | `game_update` | src/gupdate.c, src/gupdate.h |
| `0x4390c0` | `Region_UpdateAndProcess_4390C0` | 66 | `gstep_update` | src/gframe.c, src/gframe.h |
| `0x439140` | `fsin_439140` | 9 |  | src/gmath.h |
| `0x439160` | `RegionPool__Allocate_439160` | 56 | `gcams_slot` | src/gregion.c, src/gregion.h |
| `0x4391e0` | `RegionPool__GetOrCreateSlot_4391E0` | 21 | `gcams_first` | src/gregion.c, src/gregion.h |
| `0x4393e0` | `SafeAcos_4393E0` | 49 | `ease01` | src/gmath.c, src/gmath.h |
| `0x4394c0` | `RegionEntity__TransformPointAroundOrigin_4394C0` | 99 | `gshape_xform` | src/gregion.c, src/gregion.h |
| `0x439580` | `sub_439580` | 597 | `rv_follow` | src/rview.c, src/rview.h |
| `0x4397e0` | `sub_4397E0` | 337 | `gcams_reset` | src/gregion.c, src/gregion.h |
| `0x439940` | `method_RegionCamera_virtual_0_439940` | 380 | `gcam_reset` | src/gregion.c, src/gregion.h |
| `0x439ac0` | `sub_439AC0` | 703 | `gcam_spec_eval` | src/gregion.c, src/gregion.h |
| `0x439d80` | `sub_439D80` | 260 | `gcam_terms_update` | src/gregion.c, src/gregion.h |
| `0x439e90` | `sub_439E90` | 867 | `gcams_pick` | src/gregion.c, src/gregion.h |
| `0x43a240` | `sub_43A240` | 1732 | `gcams_update` | src/gregion.c, src/gregion.h |
| `0x43aaa0` | `Manager43AAA0__ResetAll_43AAA0` | 42 | `gentries_reset` | src/gregion.c, src/gregion.h |
| `0x43ab50` | `PoolManager43AC40__Alloc_43AB50` | 234 | `pool_alloc` | src/gobj.c |
| `0x43ac40` | `PoolManager43AC40__Remove_43AC40` | 100 | `pool_free` | src/gobj.c |
| `0x43acd0` | `sub_43ACD0` | 352 | `gentry_exit` | src/gregion.c, src/gregion.h |
| `0x43aeb0` | `sub_43AEB0` | 441 | `gentries_update` | src/gregion.c, src/gregion.h |
| `0x43b110` | `RegionEntry__Reset_43B110` | 39 | `gentry_reset` | src/gregion.c, src/gregion.h |
| `0x43b210` | `Obj43B210__AllocEntry_43B210` | 58 | `fog_slot` | src/gregion.c, src/gregion.h |
| `0x43b290` | `Manager43B__ResetAll_43B290` | 57 | `fog_reset` | src/gregion.c, src/gregion.h |
| `0x43b2d0` | `Entry28_43B__SetColorAndParams_43B2D0` | 102 | `fog_param` | src/gregion.c, src/gregion.h |
| `0x43b340` | `Obj43B210__SetData_43B340` | 38 | `fog_put` | src/gregion.c, src/gregion.h |
| `0x43b430` | `sub_43B430` | 154 | `fog_color` | src/gregion.c, src/gregion.h |
| `0x43b520` | `sub_43B520` | 944 | `fog_blend` | src/gregion.c, src/gregion.h |
| `0x43b8e0` | `RegionFog__Reset_43B8E0` | 33 | `gzone_reset` | src/gregion.c, src/gregion.h |
| `0x43b9e0` | `GlobalObj55A074__Alloc_43B9E0` | 234 | `pool_alloc` | src/gobj.c |
| `0x43bb30` | `D3D_SetShaderConstants_43BB30` | 110 | `rs_upload_camera` | src/rxform.c, src/rxform.h |
| `0x43bd80` | `sub_43BD80` | 1109 | `particles_draw` | src/rparticles.c, src/rparticles.h |
| `0x43c1e0` | `UpdateObj55A074_43C1E0` | 165 | `ripples_update` | src/rparticles.c, src/rparticles.h |
| `0x43d020` | `ExtractFileName_43D020` | 85 | `map_dir` | src/gload.c, src/gload.h |
| `0x43d1d0` | `sub_43D1D0` | 58 | `bgm_find` | src/gload.c, src/gload.h |
| `0x43d5f0` | `PoolManager43D6E0__Alloc_43D5F0` | 234 | `pool_alloc` | src/gobj.c |
| `0x43d6e0` | `PoolManager43D6E0__Remove_43D6E0` | 100 | `pool_free` | src/gobj.c |
| `0x43d750` | `PoolManager43D840__Alloc_43D750` | 234 | `pool_alloc` | src/gobj.c |
| `0x43d840` | `PoolManager43D840__Remove_43D840` | 100 | `pool_free` | src/gobj.c |
| `0x43d8b0` | `PoolManager43D9A0__Alloc_43D8B0` | 234 | `pool_alloc` | src/gobj.c |
| `0x43d9a0` | `PoolManager43D9A0__Remove_43D9A0` | 100 | `pool_free` | src/gobj.c |
| `0x43da10` | `PoolManager43DB00__Alloc_43DA10` | 234 | `pool_alloc` | src/gobj.c |
| `0x43db00` | `PoolManager43DB00__Remove_43DB00` | 100 | `pool_free` | src/gobj.c |
| `0x43dba0` | `D3D_SetSamplerStateCached_43DBA0` | 65 | `rs_set_sampler` | src/rstate.c, src/rstate.h |
| `0x43ded0` | `sub_43DED0` | 45 | `fade_done` | src/gfade.c, src/gfade.h |
| `0x43df10` | `Bgm_Play_43DF10` | 240 | `bgm_play` | src/gload.c, src/gload.h |
| `0x43e070` | `sub_43E070` | 2784 | `script_start` | src/gscript.c, src/gscript.h |
| `0x43fac0` | `sub_43FAC0` | 2043 | `map_load` | src/gload.c, src/gload.h |
| `0x4405c0` | `sub_4405C0` | 868 | `gload` | src/gload.c, src/gload.h |
| `0x4426d0` | `Vec2__SetUnitX_4426D0` | 10 | `flash_unit` | src/gfade.c, src/gfade.h |
| `0x442750` | `sub_442750` | 59 | `rs_set_tss` | src/rstate.c, src/rstate.h |
| `0x442810` | `Obj442980__sub_442810` | 102 | `flash_layout` | src/gfade.c, src/gfade.h |
| `0x442980` | `Obj442980__Reset_442980` | 74 | `flash_reset` | src/gfade.c, src/gfade.h |
| `0x4429d0` | `sub_4429D0` | 285 | `flash_draw` | src/rfx.c, src/rfx.h |
| `0x443080` | `Obj442980__Update_443080` | 240 | `fade_update` | src/gfade.c, src/gfade.h |
| `0x444040` | `sub_444040` | 67 | `hud_text` | src/rhud.c, src/rhud.h |
| `0x444090` | `sub_444090` | 246 | `hud_time` | src/rhud.c, src/rhud.h |
| `0x444190` | `Obj444270__sub_444190` | 215 | `hud_color` | src/rhud.c, src/rhud.h |
| `0x444270` | `Obj444270__SetAnimation_444270` | 73 | `hud_set` | src/rhud.c, src/rhud.h |
| `0x4442c0` | `sub_4442C0` | 529 | `hud_update` | src/rhud.c, src/rhud.h |
| `0x4444e0` | `sub_4444E0` | 1825 | `hud_quads` | src/rhud.c, src/rhud.h |
| `0x444c10` | `sub_444C10` | 335 | `hud_gauge` | src/rhud.c, src/rhud.h |
| `0x444d60` | `sub_444D60` | 839 | `hud_bar` | src/rhud.c, src/rhud.h |
| `0x4450b0` | `sub_4450B0` | 1301 | `hud_draw` | src/rhud.c, src/rhud.h |
| `0x4457f0` | `sub_4457F0` | 167 | `gload_ckpt` | src/gload.c, src/gload.h |
| `0x445960` | `sub_445960` | 40 | `ps_item_price` | src/pstats.c, src/pstats.h |
| `0x445990` | `GetDifficultyMultiplier_445990` | 13 | `ps_item_cap` | src/pstats.h |
| `0x4459a0` | `FormatTime_4459A0` | 140 | `fmt_time` | src/rtitle.c, src/rtitle.h |
| `0x445a40` | `PoolManager445B30__Alloc_445A40` | 234 | `pool_alloc` | src/gobj.c |
| `0x445b30` | `PoolManager445B30__Remove_445B30` | 100 | `pool_free` | src/gobj.c |
| `0x445ba0` | `PoolManager445C90__Alloc_445BA0` | 234 | `pool_alloc` | src/gobj.c |
| `0x445c90` | `PoolManager445C90__Remove_445C90` | 100 | `pool_free` | src/gobj.c |
| `0x4461d0` | `sub_4461D0` | 354 | `frame_pre` | src/gframe.c, src/gframe.h |
| `0x446380` | `sub_446380` | 264 | `pause_toggle` | src/gframe.c, src/gframe.h |
| `0x446f50` | `FindResource_446F50` | 105 | `str_subst_find` | src/strutil.c, src/strutil.h |
| `0x447270` | `sub_447270` | 300 | `str_subst_apply` | src/strutil.c, src/strutil.h |
| `0x448da0` | `Obj448DA0__DecCounts_448DA0` | 47 | `obj_dec_counts` | src/gupdate.c, src/gupdate.h |
| `0x448ed0` | `ActorObj448__Method448ED0` | 70 | `actor_kill` | src/gobj.c, src/gobj.h |
| `0x448f20` | `GoActor__Dispatch8_448F20` | 15 | `actor_update` | src/gdispatch.c, src/gdispatch.h |
| `0x448f30` | `ActorObj448__GetAdjustedPosition_448F30` | 126 | `gcam_subject` | src/gregion.c, src/gregion.h |
| `0x4495e0` | `PoolManager4496D0__Alloc_4495E0` | 234 | `pool_alloc` | src/gobj.c |
| `0x4496d0` | `PoolManager4496D0__Remove_4496D0` | 100 | `pool_free` | src/gobj.c |
| `0x44ea80` | `sub_44EA80` | 114 | `hud_gauge_set` | src/rhud.c, src/rhud.h |
| `0x44ede0` | `PoolManager44EED0__Alloc_44EDE0` | 234 | `pool_alloc` | src/gobj.c |
| `0x44eed0` | `PoolManager44EED0__Remove_44EED0` | 100 | `pool_free` | src/gobj.c |
| `0x44f1b0` | `sub_44F1B0` | 1131 | `ps_auras` | src/pstats.c, src/pstats.h |
| `0x46f870` | `PoolManager46F870__Remove_46F870` | 100 | `pool_free` | src/gobj.c |
| `0x46f900` | `sub_46F900` | 276 | `boss1_draw` | src/ractor.c, src/ractor.h |
| `0x46fa20` | `sub_46FA20` | 100 | `boss1_part_draw` | src/ractor.c, src/ractor.h |
| `0x472be0` | `PoolManager472BE0__Remove_472BE0` | 100 | `pool_free` | src/gobj.c |
| `0x4758b0` | `PoolManager4758B0__Remove_4758B0` | 100 | `pool_free` | src/gobj.c |
| `0x4789f0` | `PoolManager4789F0__Remove_4789F0` | 100 | `pool_free` | src/gobj.c |
| `0x47dd00` | `PoolManager47DD00__Remove_47DD00` | 100 | `pool_free` | src/gobj.c |
| `0x482290` | `PoolManager482290__Remove_482290` | 100 | `pool_free` | src/gobj.c |
| `0x487df0` | `PoolManager487DF0__Remove_487DF0` | 100 | `pool_free` | src/gobj.c |
| `0x48d800` | `method_GoEmotion_virtual_8_48D800` | 835 | `emotion_update` | src/gemotion.c, src/gemotion.h |
| `0x48de70` | `sub_48DE70` | 114 | `locus_draw` | src/rlocus.c, src/rlocus.h |
| `0x48efd0` | `sub_48EFD0` | 115 | `mesh_xform` | src/gupdate.c, src/gupdate.h |
| `0x48f720` | `sub_48F720` | 218 |  | src/gupdate.c |
| `0x48f800` | `sub_48F800` | 198 |  | src/gupdate.c |
| `0x48f8d0` | `method_GoMesh_virtual_8_48F8D0` | 457 | `mesh_update` | src/gupdate.c, src/gupdate.h |
| `0x48fb60` | `MempoolAlloc_48FB60` | 234 | `pool_alloc` | src/gobj.c |
| `0x48ff70` | `method_GoParticle_virtual_8_48FF70` | 294 | `particle_update` | src/gupdate.c, src/gupdate.h |
| `0x4901a0` | `fsin_4901A0` | 9 |  | src/gmath.h |
| `0x4901b0` | `fcos_4901B0` | 9 |  | src/gmath.h |
| `0x4905b0` | `sub_4905B0` | 580 | `popup_draw` | src/rfx.c, src/rfx.h |
| `0x490800` | `method_GoPopup_virtual_8_490800` | 359 | `popup_update` | src/rfx.c, src/rfx.h |
| `0x494700` | `GoScript__vf8` | 24 | `script_update` | src/gdispatch.c, src/gdispatch.h |
| `0x495150` | `sub_495150` | 122 | `box_test` | src/gmath.c, src/gmath.h |
| `0x495df0` | `MempoolAlloc_495DF0` | 234 | `pool_alloc` | src/gobj.c |
| `0x495ee0` | `MempoolAlloc_495EE0` | 234 | `pool_alloc` | src/gobj.c |
| `0x495fd0` | `MempoolAlloc_495FD0` | 234 | `pool_alloc` | src/gobj.c |
| `0x4960c0` | `MempoolAlloc_4960C0` | 234 | `pool_alloc` | src/gobj.c |
| `0x4961b0` | `MempoolAlloc_4961B0` | 234 | `pool_alloc` | src/gobj.c |
| `0x4962a0` | `MempoolAlloc_4962A0` | 234 | `pool_alloc` | src/gobj.c |
| `0x496390` | `MempoolAlloc_496390` | 234 | `pool_alloc` | src/gobj.c |
| `0x497010` | `PoolManager497100__Alloc_497010` | 234 | `pool_alloc` | src/gobj.c |
| `0x497100` | `PoolManager497100__Remove_497100` | 100 | `pool_free` | src/gobj.c |
| `0x498010` | `sub_498010` | 387 | `sky_draw` | src/rfx.c, src/rfx.h |
| `0x4981a0` | `method_GoSkyBox_virtual_8_4981A0` | 231 | `sky_update` | src/rfx.c, src/rfx.h |
| `0x4984f0` | `PoolManager4985E0__Alloc_4984F0` | 234 | `pool_alloc` | src/gobj.c |
| `0x4985e0` | `PoolManager4985E0__Remove_4985E0` | 100 | `pool_free` | src/gobj.c |
| `0x498a20` | `sub_498A20` | 888 | `title_draw` | src/rtitle.c, src/rtitle.h |
| `0x499010` | `sub_499010` | 491 | `title_preview_draw` | src/rtitle.c, src/rtitle.h |
| `0x49a050` | `method_GoWndDemo_virtual_8_49A050` | 27 | `demo_update` | src/gdispatch.c, src/gdispatch.h |
| `0x49a9f0` | `sub_49A9F0` | 2450 | `dialog_draw` | src/rdialog.c, src/rdialog.h |
| `0x49b390` | `method_GoWndDialog_virtual_8_49B390` | 1374 | `dialog_update` | src/gwnddialog.c, src/gwnddialog.h |
| `0x49b950` | `Obj49B950__GetVal_49B950` | 23 | `rm_icon15` | src/rmenu.c, src/rmenu.h |
| `0x49b970` | `Obj49B950__GetVal2_49B970` | 23 | `rm_icon20` | src/rmenu.c, src/rmenu.h |
| `0x49c450` | `sub_49C450` | 656 | `rm_menu_draw` | src/rmenu.c, src/rmenu.h |
| `0x49c730` | `GoWndMain2__virtual_8_49C730` | 115 | `main2_update` | src/gwnd.c, src/gwnd.h |
| `0x49d520` | `sub_49D520` | 212 | `sh_draw` | src/rshop.c, src/rshop.h |
| `0x49d620` | `GoWndShop2__virtual_8_49D620` | 162 | `shop2_update` | src/gwnd.c, src/gwnd.h |
| `0x49dde0` | `sub_49DDE0` | 595 | `dialog_cue_draw` | src/rdialog.c, src/rdialog.h |
| `0x49e040` | `sub_49E040` | 1720 | `wndtext_draw` | src/rwndtext.c, src/rwndtext.h |
| `0x49e700` | `method_GoWndText_virtual_8_49E700` | 829 | `wndtext_update` | src/gwndtext.c, src/gwndtext.h |
| `0x4a0590` | `sub_4A0590` | 995 | `title_rank` | src/rtitle.c, src/rtitle.h |
| `0x4a2990` | `D3D_SetShaderConstants_4A2990` | 110 | `rs_upload_camera2` | src/rxform.c, src/rxform.h |
| `0x4a2c90` | `sub_4A2C90` | 266 |  | src/rfx.c |
| `0x4a47c0` | `sub_4A47C0` | 572 | `fx_particle_draw` | src/rfx.c, src/rfx.h |
| `0x4a4a00` | `sub_4A4A00` | 540 | `fx_bill_draw` | src/rfx.c, src/rfx.h |
| `0x4a4c20` | `sub_4A4C20` | 419 | `fx_bill_shadow_draw` | src/rfx.c, src/rfx.h |
| `0x4a5410` | `sub_4A5410` | 1351 | `goxx_trail_draw` | src/rgoxx.c, src/rgoxx.h |
| `0x4a5960` | `sub_4A5960` | 1513 | `goxx_flare_draw` | src/rgoxx.c, src/rgoxx.h |
| `0x4a5f50` | `sub_4A5F50` | 4851 | `pic_draw` | src/rpicture.c, src/rpicture.h |
| `0x4ae610` | `method_GoXx_virtual_8_4AE610` | 181 | `xx_update` | src/gdispatch.c, src/gdispatch.h |
| `0x4b73b0` | `fsin_4B73B0` | 9 |  | src/gmath.h |
| `0x4b73c0` | `fcos_4B73C0` | 9 |  | src/gmath.h |
| `0x4b7780` | `sub_4B7780` | 905 | `banner_draw` | src/rhud.c, src/rhud.h |
| `0x4b7b10` | `sub_4B7B10` | 485 | `fx_spin_draw` | src/rfx.c, src/rfx.h |
| `0x4ba860` | `sub_4BA860` | 1520 | `locus_trail` | src/rlocus.c, src/rlocus.h |
| `0x4bb280` | `sub_4BB280` | 352 | `fx_ribbon_draw` | src/rfx.c, src/rfx.h |
| `0x4c1cf0` | `sub_4C1CF0` | 49 |  | src/unpack.c, src/unpack.h |
| `0x4c1df0` | `sub_4C1DF0` | 263 |  | src/inflate.h, src/unpack.c, src/unpack.h |
| `0x4c1f00` | `sub_4C1F00` | 376 |  | src/unpack.c, src/unpack.h |
| `0x4c2120` | `ClipRect_4C2120` | 237 | `rect_clip` | src/image.c, src/image.h |
| `0x4c24c0` | `Obj4C2270__Clear_4C24C0` | 96 | `img32_clear` | src/image.c, src/image.h |
| `0x4c34c0` | `sub_4C34C0` | 96 |  | src/ini.c, src/ini.h |
| `0x4c3560` | `StrPrefixNoCase_4C3560` | 79 | `str_prefix_nocase` | src/strutil.c, src/strutil.h |
| `0x4c35b0` | `sub_4C35B0` | 29 | `str_hexdigit` | src/strutil.c, src/strutil.h |
| `0x4c35d0` | `sub_4C35D0` | 37 |  | src/strutil.c, src/strutil.h |
| `0x4c36d0` | `sub_4C36D0` | 24 |  | src/unpack.c, src/unpack.h |
| `0x4c37a0` | `sub_4C37A0` | 1146 | `str_parse_ints` | src/strutil.c, src/strutil.h |
| `0x4c4750` | `Obj4C4__Clear_4C4750` | 92 | `img16_clear` | src/image.c, src/image.h |
| `0x4c5100` | `sub_4C5100` | 57 | `rv_clip` | src/rview.c, src/rview.h |
| `0x4c5290` | `sub_4C5290` | 521 | `rv_planes` | src/rview.c, src/rview.h |
| `0x4c5dd0` | `sub_4C5DD0` | 655 | `rv_build` | src/rview.c, src/rview.h |
| `0x4c6150` | `sub_4C6150` | 335 | `rv_look` | src/rview.c, src/rview.h |
| `0x4c63e0` | `sub_4C63E0` | 58 | `add_clamp01` | src/rcursor.c, src/rcursor.h |
| `0x4c6460` | `Approach_4C6460` | 97 | `approach` | src/gmath.c, src/gmath.h |
| `0x4c64d0` | `ClampPointToBox_4C64D0` | 173 | `box_clamp` | src/gmath.c, src/gmath.h |
| `0x4c6d50` | `sub_4C6D50` | 183 | `box_test_rot` | src/gmath.c, src/gmath.h |
| `0x4c6e10` | `sub_4C6E10` | 304 | `box_clamp_rot` | src/gmath.c, src/gmath.h |
| `0x4c72b0` | `GetUserSavePath_4C72B0` | 179 |  | src/app.c |
| `0x4c7a00` | `sub_4C7A00` | 413 |  | src/ini.c, src/ini.h |
| `0x4c8ac0` | `sub_4C8AC0` | 207 |  | src/ini.c, src/ini.h |
| `0x4c8b90` | `sub_4C8B90` | 268 |  | src/ini.c, src/ini.h |
| `0x4c8ca0` | `sub_4C8CA0` | 297 | `ini_str` | src/ini.c, src/ini.h |
| `0x4c8f10` | `Config4C8__sub_4C8F10` | 110 | `ini_int` | src/ini.c, src/ini.h |
| `0x4c8f80` | `Config4C8__sub_4C8F80` | 74 | `ini_float` | src/ini.c, src/ini.h |
| `0x4c9060` | `sub_4C9060` | 354 |  | src/ini.c, src/ini.h |
| `0x4c91d0` | `Config4C8__sub_4C91D0` | 40 |  | src/ini.c, src/ini.h |
| `0x4cbfe0` | `sub_4CBFE0` | 197 |  | src/ini.c, src/ini.h |
| `0x4cc0b0` | `sub_4CC0B0` | 201 |  | src/ini.c, src/ini.h |
| `0x4cc180` | `sub_4CC180` | 362 |  | src/ini.c, src/ini.h |
| `0x4cc2f0` | `CIniFile__sub_4CC2F0` | 22 |  | src/ini.h |
| `0x4cc310` | `sub_4CC310` | 319 |  | src/ini.c, src/ini.h |
| `0x4cf1e0` | `Time_InitPeriod_4CF1E0` | 41 |  | src/system.c, src/system.h |
| `0x4cf300` | `sub_4CF300` | 1519 |  | src/system.c, src/system.h |
| `0x4cf8f0` | `sub_4CF8F0` | 40 |  | src/system.c, src/system.h |
| `0x4cf920` | `sub_4CF920` | 31 |  | src/system.c, src/system.h |
| `0x4cfa60` | `sub_4CFA60` | 119 |  | src/system.c |
| `0x4cfcf0` | `sub_4CFCF0` | 516 |  | src/app.c, src/crandom.h, src/system.c, src/system.h |
| `0x4cff00` | `sub_4CFF00` | 946 |  | src/app.c |
| `0x4d0890` | `GetMouseState_4D0890` | 80 |  | src/rinput.c, src/rinput.h |
| `0x4d08e0` | `GetKeyboardState_4D08E0` | 89 |  | src/rinput.c, src/rinput.h |
| `0x4d0940` | `GetGamepadState_4D0940` | 138 |  | src/rinput.c, src/rinput.h |
| `0x4d09d0` | `PollAllInputDevices_4D09D0` | 89 |  | src/rinput.c, src/rinput.h |
| `0x4d2c90` | `Viewport136__Reset_4D2C90` | 72 |  | src/rdevice.c, src/rdevice.h |
| `0x4d2d30` | `HashString_4D2D30` | 69 | `nnk_hash` | src/nnk.c, src/nnk.h |
| `0x4d2d80` | `LoadNNKFile_4D2D80` | 433 |  | src/nnk.c, src/nnk.h |
| `0x4d2f40` | `get_4d2f40` | 13 |  | src/nnk.c |
| `0x4d2f50` | `sub_4D2F50` | 196 |  | src/nnk.c |
| `0x4d3020` | `_Open_Rec_4D30A0__QAEHPBDH_Z_4D3020` | 127 |  | src/nnk.c, src/nnk.h |
| `0x4d30f0` | `Rec_4D30F0__Release_4D30F0` | 173 |  | src/nnk.c, src/nnk.h |
| `0x4d31e0` | `Class_4D31E0__Reset_4D31E0` | 7 |  | src/nnk.h |
| `0x4d3240` | `sub_4D3240` | 351 | `nnk_read` | src/nnk.c, src/nnk.h |
| `0x4d3450` | `sub_4D3450` | 527 |  | src/nnk.c, src/nnk.h |
| `0x4d3660` | `sub_4D3660` | 125 |  | src/nnk.c, src/nnk.h |
| `0x4d36e0` | `sub_4D36E0` | 306 | `nnk_find` | src/nnk.c, src/nnk.h |
| `0x4d3820` | `Obj4D3820__Method_4D3820` | 39 | `nnk_open` | src/nnk.c, src/nnk.h |
| `0x4d3850` | `sub_4D3850` | 654 |  | src/nnk.c, src/nnk.h |
| `0x4d3bc0` | `sub_4D3BC0` | 39 | `input_clear` | src/rinput.c, src/rinput.h |
| `0x4d3e40` | `fsin_4D3E40` | 9 |  | src/rinput.c, src/rinput.h |
| `0x4d3e50` | `fcos_4D3E50` | 9 |  | src/rinput.c, src/rinput.h |
| `0x4d3f00` | `sub_4D3F00` | 221 | `stick_angle` | src/rinput.c, src/rinput.h |
| `0x4d3fe0` | `sub_4D3FE0` | 2133 | `input_poll` | src/gframe.h, src/rinput.c, src/rinput.h |
| `0x4d6ed0` | `sub_4D6ED0` | 221 | `rd_cfg_caps` | src/rdevice.c, src/rdevice.h |
| `0x4d7110` | `sub_4D7110` | 21 | `rs_aspect_x` | src/rsprite.c, src/rsprite.h |
| `0x4d7130` | `sub_4D7130` | 21 | `rs_aspect_y` | src/rsprite.c, src/rsprite.h |
| `0x4d71e0` | `sub_4D71E0` | 740 | `rs_fit` | src/rsprite.c, src/rsprite.h |
| `0x4d74d0` | `sub_4D74D0` | 31 | `rs_fit_x` | src/rsprite.c, src/rsprite.h |
| `0x4d74f0` | `sub_4D74F0` | 31 | `rs_fit_y` | src/rsprite.c, src/rsprite.h |
| `0x4d7570` | `sub_4D7570` | 699 | `rs_fit_wide` | src/rsprite.c, src/rsprite.h |
| `0x4d7850` | `sub_4D7850` | 31 | `rs_fit_wide_y` | src/rsprite.c, src/rsprite.h |
| `0x4d78d0` | `sub_4D78D0` | 619 |  | src/rdevice.c, src/rdevice.h |
| `0x4d7bc0` | `ClearDevice_4D7BC0` | 59 | `rs_clear` | src/rscene.c, src/rscene.h |
| `0x4d7c40` | `sub_4D7C40` | 420 |  | src/rdevice.c, src/rdevice.h |
| `0x4d7df0` | `sub_4D7DF0` | 281 |  | src/rdevice.c, src/rdevice.h |
| `0x4d8100` | `sub_4D8100` | 1117 |  | src/rdevice.c, src/rdevice.h |
| `0x4d8710` | `sub_4D8710` | 228 |  | src/rdevice.c, src/rdevice.h |
| `0x4d8800` | `sub_4D8800` | 820 | `rd_init` | src/app.c, src/rdevice.c, src/rdevice.h |
| `0x4d8b40` | `sub_4D8B40` | 243 |  | src/app.c |
| `0x4d8db0` | `sub_4D8DB0` | 32 |  | src/rmesh.c |
| `0x4d8e40` | `sub_4D8E40` | 55 | `rs_set_stream` | src/rstate.c, src/rstate.h |
| `0x4d8fc0` | `sub_4D8FC0` | 148 | `rs_upload_glow` | src/rxform.c, src/rxform.h |
| `0x4d9110` | `sub_4D9110` | 195 | `rs_scene_reset` | src/rscene.c, src/rscene.h |
| `0x4d91e0` | `sub_4D91E0` | 39 | `rs_c3_reset` | src/rscene.c, src/rscene.h |
| `0x4d93c0` | `sub_4D93C0` | 152 | `rt_snap` | src/rtext.c, src/rtext.h |
| `0x4d9460` | `sub_4D9460` | 192 | `rs_screen_scale` | src/rsprite.c, src/rsprite.h |
| `0x4d9600` | `sub_4D9600` | 119 | `rs_bind_vb_tl_ds` | src/rstate.c, src/rstate.h |
| `0x4d9680` | `sub_4D9680` | 119 | `rs_bind_vb_tl_d_t1` | src/rstate.c, src/rstate.h |
| `0x4d9700` | `sub_4D9700` | 119 | `rs_bind_vb_tl_ds_t1` | src/rstate.c, src/rstate.h |
| `0x4d9780` | `sub_4D9780` | 119 | `rs_bind_vb_tl_ds_t2` | src/rstate.c, src/rstate.h |
| `0x4d9860` | `sub_4D9860` | 48 | `rs_bind_vb_quads` | src/rstate.c, src/rstate.h |
| `0x4d9980` | `D3D_SetIndices_5E289C_4D9980` | 29 | `rs_set_indices_0` | src/rstate.c, src/rstate.h |
| `0x4d99a0` | `D3D_SetIndices_5E28C0_4D99A0` | 29 | `rs_set_indices_1` | src/rstate.c, src/rstate.h |
| `0x4d99c0` | `D3D_SetIndices_5E28E4_4D99C0` | 29 | `rs_set_indices_2` | src/rstate.c, src/rstate.h |
| `0x4d99e0` | `D3D_SetIndices_5E2908_4D99E0` | 29 | `rs_set_indices_3` | src/rstate.c, src/rstate.h |
| `0x4d9e10` | `BindShader_4D9E10` | 79 | `rs_bind_shader` | src/rstate.c, src/rstate.h |
| `0x4d9e80` | `sub_4D9E80` | 190 | `rs_upload_world` | src/rxform.c, src/rxform.h |
| `0x4da020` | `sub_4DA020` | 150 | `rs_upload_lights` | src/rxform.c, src/rxform.h |
| `0x4da0c0` | `sub_4DA0C0` | 53 | `rs_upload_light_world` | src/rxform.c, src/rxform.h |
| `0x4dab30` | `sub_4DAB30` | 336 | `rs_lights_reset` | src/rscene.c, src/rscene.h |
| `0x4dad00` | `sub_4DAD00` | 120 | `rs_bind_vb_tris_vs17` | src/rstate.c, src/rstate.h |
| `0x4dad80` | `sub_4DAD80` | 120 | `rs_bind_vb_quads_vs3` | src/rstate.c, src/rstate.h |
| `0x4dae80` | `sub_4DAE80` | 181 | `rs_material_shader` | src/rxform.c, src/rxform.h |
| `0x4daf50` | `sub_4DAF50` | 465 | `rs_lights_upload` | src/rscene.c, src/rscene.h |
| `0x4dcf10` | `sub_4DCF10` | 96 | `pacer_substep` | src/pacer.c, src/pacer.h |
| `0x4dcf70` | `RecordTimeStamp_4DCF70` | 70 |  | src/pacer.c, src/pacer.h |
| `0x4dcfc0` | `sub_4DCFC0` | 121 |  | src/pacer.c, src/pacer.h |
| `0x4dd060` | `sub_4DD060` | 561 | `pacer_measure` | src/pacer.c, src/pacer.h |
| `0x4dd2a0` | `sub_4DD2A0` | 205 | `pacer_init` | src/app.c, src/pacer.c, src/pacer.h |
| `0x4dd3d0` | `sub_4DD3D0` | 113 |  | src/drawlist.c |
| `0x4dd450` | `sub_4DD450` | 113 |  | src/drawlist.c |
| `0x4dd4d0` | `sub_4DD4D0` | 195 | `draw_sort_depth` | src/drawlist.c, src/drawlist.h |
| `0x4dd5c0` | `sub_4DD5C0` | 195 | `draw_sort_batch` | src/drawlist.c, src/drawlist.h |
| `0x4dd6b0` | `AllocFromPool_4DD6B0` | 64 | `draw_alloc` | src/drawlist.c, src/drawlist.h |
| `0x4dd6f0` | `PoolFillFreeList_4DD6F0` | 127 | `draw_alloc_n` | src/drawlist.c, src/drawlist.h |
| `0x4dd770` | `BindDeviceStateAndClear_4DD770` | 202 | `rs_render_setup` | src/rscene.c, src/rscene.h |
| `0x4dd9b0` | `sub_4DD9B0` | 2964 | `rs_flush` | src/rflush.c, src/rflush.h |
| `0x4dedf0` | `CRandom__Init_4DEDF0` | 69 | `crandom_init` | src/crandom.c, src/crandom.h |
| `0x4dee40` | `RandomDiscard_4DEE40` | 51 | `random_discard` | src/crandom.c, src/crandom.h |
| `0x4df100` | `sub_4DF100` | 137 |  | src/rtext.c, src/rtext.h |
| `0x4df190` | `sub_4DF190` | 21 |  | src/rtext.c, src/rtext.h |
| `0x4df1b0` | `Obj4DF270__MeasureSpaces_4DF1B0` | 106 | `rt_measure_spaces` | src/rtext.c, src/rtext.h |
| `0x4df2f0` | `sub_4DF2F0` | 377 | `rt_blit` | src/rtext.c, src/rtext.h |
| `0x4df470` | `sub_4DF470` | 175 | `rt_tag` | src/rtext.c, src/rtext.h |
| `0x4df550` | `FontObj4DF__SetFont_4DF550` | 56 | `rt_set_font` | src/rtext.c, src/rtext.h |
| `0x4df680` | `sub_4DF680` | 1561 | `rt_measure` | src/rtext.c, src/rtext.h |
| `0x4dfcd0` | `sub_4DFCD0` | 2587 | `rt_layout` | src/rtext.c, src/rtext.h |
| `0x4e0720` | `sub_4E0720` | 1716 | `rt_draw` | src/rtext.c, src/rtext.h |
| `0x4e0df0` | `D3DResource4E0__Unlock24_4E0DF0` | 29 | `d3dvbuf_unlock` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0e10` | `D3DResource4E0_Stage24__Ctor_4E0E10` | 116 | `d3dvbuf_create` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0ee0` | `D3DResource4E0_Stage24__Lock24b_4E0EE0` | 106 | `d3dvbuf_lock_ring` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0f50` | `D3DResource4E0__Unlock20_4E0F50` | 29 | `d3dibuf_unlock` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0f70` | `sub_4E0F70` | 108 | `d3dibuf_create` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e0fe0` | `D3DResource4E0__Lock20_4E0FE0` | 72 | `d3dibuf_lock` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e1030` | `D3DResource4E0__Lock20b_4E1030` | 106 | `d3dibuf_lock_ring` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e10a0` | `D3DResource4E0__Release24_4E10A0` | 49 | `d3dvbuf_release` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e10e0` | `D3DResource4E0__Release20_4E10E0` | 49 | `d3dibuf_release` | src/d3dbuf.c, src/d3dbuf.h |
| `0x4e1220` | `sub_4E1220` | 1626 | `rs_defaults` | src/rstate.c, src/rstate.h |
| `0x4e1880` | `sub_4E1880` | 4069 | `rs_select` | src/rstate.c, src/rstate.h |
| `0x4e2cd0` | `sub_4E2CD0` | 223 | `rs_invalidate` | src/rstate.c, src/rstate.h |
| `0x4e2e10` | `InvSqrt_4E2E10` | 64 | `inv_sqrt` | src/gmath.c, src/gmath.h |
| `0x4e2f30` | `Obj4E2__SetParamsExtended_4E2F30` | 69 |  | src/rmesh.c, src/rmesh.h |
| `0x4e2f80` | `Obj4E2__SetParams_4E2F80` | 45 |  | src/rmesh.c, src/rmesh.h |
| `0x4e31c0` | `SceneGraph__TransformHierarchy_4E31C0` | 65 |  | src/ranim.c, src/ranim.h |
| `0x4e3250` | `sub_4E3250` | 2349 |  | src/ranim.c, src/ranim.h |
| `0x4e3b80` | `sub_4E3B80` | 170 | `anim_pose` | src/ranim.c, src/ranim.h |
| `0x4e3e10` | `Reset_4E3E10` | 105 | `rs_mesh_end` | src/rmesh.c, src/rmesh.h |
| `0x4e3e80` | `sub_4E3E80` | 2397 | `rs_mesh_material` | src/rmesh.c, src/rmesh.h |
| `0x4e4800` | `sub_4E4800` | 657 | `rs_draw_model_culled` | src/rmesh.c, src/rmesh.h |
| `0x4e4aa0` | `sub_4E4AA0` | 108 | `rs_draw_mesh_rec` | src/rflush.c, src/rflush.h |
| `0x4e4b10` | `sub_4E4B10` | 770 | `rs_draw_model` | src/rmesh.c, src/rmesh.h |
| `0x4e4e20` | `Obj4E4E__TraverseAndDispatch4B10_4E4E20` | 73 | `rs_walk_models` | src/rmesh.c, src/rmesh.h |
| `0x4e4e70` | `Obj4E4E__sub_4E4E70` | 20 | `rs_draw_tree` | src/rmesh.c, src/rmesh.h |
| `0x4e4e90` | `Obj4E4E__TraverseAndDispatch4800_4E4E90` | 73 | `rs_walk_models_culled` | src/rmesh.c, src/rmesh.h |
| `0x4e4ee0` | `sub_4E4EE0` | 128 | `rs_draw_tree_morphed` | src/rmesh.c, src/rmesh.h |
| `0x4e5070` | `Decrypt_4E5070` | 41 | `nnk_encrypt` | src/nnk.c, src/nnk.h |
| `0x4e5480` | `sub_4E5480` | 449 | `rs_quad` | src/rsprite.c, src/rsprite.h |
| `0x4e5650` | `sub_4E5650` | 113 | `ease` | src/gmath.c, src/gmath.h |
| `0x4e5b00` | `sub_4E5B00` | 41 | `nnk_decrypt` | src/nnk.c, src/nnk.h |
| `0x4ec910` | `sub_4EC910` | 15 |  | src/rtext.c |
| `0x4ec920` | `UnpackBits_4EC920` | 78 |  | src/rtext.c, src/rtext.h |
| `0x4ecab0` | `sub_4ECAB0` | 245 | `rt_glyph_find` | src/rtext.c, src/rtext.h |
| `0x4ecbb0` | `AllocateOrEvictBone_4ECBB0` | 93 | `rt_glyph_slot` | src/rtext.c, src/rtext.h |
| `0x4ecc10` | `CompactElements4ECC10` | 124 | `rt_glyph_compact` | src/rtext.c, src/rtext.h |
| `0x4ecc90` | `sub_4ECC90` | 341 | `rt_glyph` | src/rtext.c, src/rtext.h |
| `0x4ef610` | `RegKey4EF__Open_4EF610` | 59 |  | src/rdevice.c |
| `0x4ef650` | `sub_4EF650` | 167 | `rs_release_shaders` | src/rshader.c, src/rshader.h |
| `0x4ef700` | `sub_4EF700` | 816 | `rs_load_shaders` | src/rshader.c, src/rshader.h |
| `0x4efa50` | `Obj4EFA50__Obj4EFA50` | 43 |  | src/d3denum.c, src/d3denum.h |
| `0x4efa80` | `Obj4EFA50__ClampIndices_4EFA80` | 79 | `rd_enum_clamp` | src/d3denum.c, src/d3denum.h |
| `0x4efad0` | `CompareQueueItems_4EFAD0` | 59 |  | src/d3denum.c, src/d3denum.h |
| `0x4efb10` | `sub_4EFB10` | 61 |  | src/d3denum.c |
| `0x4efb50` | `sub_4EFB50` | 436 |  | src/d3denum.c, src/d3denum.h |
| `0x4f0500` | `sub_4F0500` | 2501 | `rd_enum_devices` | src/d3denum.c, src/d3denum.h |
| `0x4f0ed0` | `sub_4F0ED0` | 104 |  | src/d3denum.c, src/d3denum.h |
| `0x4f1050` | `GetRoamingAppDataPath_4F1050` | 172 |  | src/app.c |
| `0x4f6ad0` | `__ftol2_sse` | 171 |  | src/crt.h |
| `0x4f8ded` | `StreamGuard_4F8DED` | 82 |  | src/crt.c, src/crt.h |
| `0x4fb33a` | `sub_4FB33A` | 10 |  | src/crt.c, src/crt.h |
| `0x4fbf30` | `_swap` | 34 |  | src/crt.c |
| `0x4fbf60` | `_shortsort` | 131 |  | src/crt.c |
| `0x4fbff0` | `_qsort` | 589 | `crt_qsort` | src/crt.c, src/crt.h |
| `0x4fcf08` | `ValidateMask_4FCF08` | 37 |  | src/mbcs.h, src/nnk.c |
