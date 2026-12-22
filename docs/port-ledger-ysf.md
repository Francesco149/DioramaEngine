# Port ledger — Felghana

> **DERIVED** by `tools/gen_port_ledger.py` (pre-commit hook) — do not edit.

Functions of `ysf_win_dx9.exe` the port cites as `YSF_<va>` (src/). *row* = its line in `tools/rhost/ysf/ports/<module>.json`
(`tools/port/pb shadow <module>` is the evidence run).

<!-- game: 2103 functions, 1219354 bytes -->
**97 game functions / 31,010 bytes** cited, of 2,103 non-library functions / 1,219,354 bytes (2.54% of bytes); + 0 library functions; 95 with a row.

| VA | IDA name | bytes | kind | row | port source |
|---|---|---|---|---|---|
| `0x401900` | `img32_rle_401900` | 327 | game | `image`: `img32_rle` | src/image.c |
| `0x401a50` | `img16_rle_401A50` | 337 | game | `image`: `img16_rle` | src/image.c |
| `0x405640` | `sub_405640` | 670 | game | `crandom`: `crandom_reload` | src/crandom.c |
| `0x4058e0` | `RandomInt_4058E0` | 73 | game | `crandom`: `random_u32` | src/crandom.c |
| `0x405960` | `sub_405960` | 76 | game | `crandom`: `random_range` | src/crandom.c |
| `0x41f430` | `ease01_41F430` | 49 | game | `gmath`: `ease01` | src/gmath.c |
| `0x480900` | `ang_norm_480900` | 125 | game | `gmath`: `ang_norm` | src/gmath.c |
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
| `0x508e80` | `img32_clear_508E80` | 90 | game | `image`: `img32_clear` | src/image.c |
| `0x509080` | `img16_clear_509080` | 88 | game | `image`: `img16_clear` | src/image.c |
| `0x509ec0` | `approach_509EC0` | 93 | game | `gmath`: `approach` | src/gmath.c |
| `0x509fd0` | `box_clamp_509FD0` | 157 | game | `gmath`: `box_clamp` | src/gmath.c |
| `0x50a390` | `random_discard_50A390` | 46 | game | `crandom`: `random_discard` | src/crandom.c |
| `0x50a6a0` | `path_mkdirs_50A6A0` | 191 | game | `gfile`: `path_mkdirs` | src/gfile.c |
| `0x516800` | `nnk_hash_516800` | 68 | game | `nnk`: `nnk_hash` | src/nnk.c |
| `0x5168e0` | `nnk_load_index_5168E0` | 459 | game | `nnk`: `nnk_load_index` | src/nnk.c |
| `0x516ab0` | `sub_516AB0` | 13 | game | `nnk`: `nnk_cmp_hash` | src/nnk.c |
| `0x516ac0` | `sub_516AC0` | 582 | game | `nnk`: `nnk_mount_overlay` | src/nnk.c |
| `0x516d10` | `sub_516D10` | 170 | game | `nnk`: `nnk_grow` | src/nnk.c |
| `0x516dc0` | `nnk_mount_base_516DC0` | 506 | game | `nnk`: `nnk_mount_base` | src/nnk.c |
| `0x516fc0` | `nnk_slot_open_516FC0` | 118 | game | `nnk`: `nnk_slot_open` | src/nnk.c |
| `0x517040` | `nnk_release_517040` | 152 | game | `nnk`: `nnk_release` | src/nnk.c |
| `0x5170e0` | `nnk_collapse_5170E0` | 125 | game | `nnk`: `nnk_collapse` | src/nnk.c |
| `0x517160` | `nnk_find_517160` | 299 | game | `nnk`: `nnk_find` | src/nnk.c |
| `0x5172a0` | `nnk_read_5172A0` | 417 | game | `nnk`: `nnk_read` | src/nnk.c |
| `0x5178f0` | `sub_5178F0` | 113 | game |  | src/drawlist.c |
| `0x517970` | `sub_517970` | 113 | game |  | src/drawlist.c |
| `0x5179f0` | `sub_5179F0` | 195 | game | `drawlist`: `draw_sort_depth` | src/drawlist.c |
| `0x517ac0` | `sub_517AC0` | 195 | game | `drawlist`: `draw_sort_batch` | src/drawlist.c |
| `0x517b90` | `draw_alloc_517B90` | 59 | game | `drawlist`: `draw_alloc` | src/drawlist.c |
| `0x517bd0` | `sub_517BD0` | 102 | game | `drawlist`: `draw_alloc_n` | src/drawlist.c |
| `0x51f610` | `sub_51F610` | 25 | game | `geom`: `sqrt_sse` | src/ysf/geom.c, src/ysf/geom.h |
| `0x51f630` | `sub_51F630` | 21 | game | `geom`: `inv_sqrt_sse` | src/ysf/geom.c, src/ysf/geom.h |
| `0x51f650` | `inv_sqrt_51F650` | 78 | game | `gmath`: `inv_sqrt` | src/gmath.c |
| `0x51f6a0` | `Sqrt_Dispatch_51F6A0` | 47 | game | `geom`: `sqrt_dispatch` | src/ysf/geom.c, src/ysf/geom.h |
| `0x51f6d0` | `InvSqrt_Dispatch_51F6D0` | 47 | game | `geom`: `inv_sqrt_dispatch` | src/ysf/geom.c, src/ysf/geom.h |
| `0x51f700` | `rs_invalidate_51F700` | 223 | game | `rstate`: `rs_invalidate` | src/rstate.c |
| `0x51f7e0` | `sub_51F7E0` | 1626 | game | `rstate`: `rs_defaults` | src/rstate.c |
| `0x51fe40` | `rs_select_51FE40` | 5040 | game | `rstate`: `rs_select` | src/rstate.c |
| `0x521210` | `sub_521210` | 223 | game | `rstate`: `rs_tss_save` | src/rstate.c, src/rstate.h |
| `0x521300` | `sub_521300` | 918 | game | `rstate`: `rs_tss_restore` | src/rstate.c, src/rstate.h |
| `0x5216b0` | `d3dvbuf_create_5216B0` | 116 | game | `geom`: `d3dvbuf_create` | src/d3dbuf.c |
| `0x521730` | `sub_521730` | 91 | game | `geom`: `d3dvbuf_lock_ring` | src/d3dbuf.c |
| `0x521790` | `d3dibuf_unlock_521790` | 25 | game | `geom`: `d3dibuf_unlock` | src/d3dbuf.c |
| `0x5217b0` | `sub_5217B0` | 93 | game | `geom`: `d3dibuf_lock_ring` | src/d3dbuf.c |
| `0x521810` | `ImageHandler__ImageHandler_521810` | 41 | game | `geom`: `drawrec_mesh_put` | src/ysf/geom.c, src/ysf/geom.h |
| `0x523740` | `ease_523740` | 113 | game | `gmath`: `ease` | src/gmath.c |
| `0x5237c0` | `nnk_decrypt_5237C0` | 23 | game | `nnk`: `nnk_decrypt` | src/nnk.c |
| `0x523970` | `ang_delta_523970` | 110 | game | `gmath`: `ang_delta` | src/gmath.c |
| `0x523c20` | `ang_wrap_523C20` | 83 | game | `gmath`: `ang_wrap` | src/gmath.c |
| `0x527090` | `cpu_has_cpuid_527090` | 45 | game | `gcpu`: `cpu_has_cpuid` | src/gcpu.c |
| `0x5270c0` | `cpu_cpuid_5270C0` | 26 | game | `gcpu`: `cpu_cpuid` | src/gcpu.c |
| `0x5270e0` | `cpu_detect_5270E0` | 692 | game | `gcpu`: `cpu_detect` | src/gcpu.c |
| `0x5273a0` | `cpu_caches_5273A0` | 1342 | game | `gcpu`: `cpu_caches` | src/gcpu.c |
| `0x527a20` | `cpu_brand_527A20` | 535 | game | `gcpu`: `cpu_brand` | src/gcpu.c |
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
