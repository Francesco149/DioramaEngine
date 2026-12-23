# Menus, windows, pictures: camp, shop, title, off 4:3

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- **GoWndText (`rwndtext`), GoWndZzz (`gwndzzz`) and Steam's board (`gleaderboard`) have Ys VI's layout**; the text window one byte more (`voiced`, +0x2B6; the text +0x2B7). Time attack's records are 3 x 16 at
  0x5934c8, the story's best times six pairs at 0x593498; what the title has beyond Ys VI's: `ysf/tamenu.c`. A class made elsewhere needs its `seq` / `vt` bound in the module that has the refs struct
  (`g_gscr_wnd.wt_*` in `dialog.json`): left `own`, the first line of talk crashed.
- `rs_fit_x`'s row (0x513440) took its value as a float; retail loads a qword (`fld QWORD PTR [esp+8]`): a whole number's low half is 0, the event pictures' left and right were 0 off 4:3. No 4:3 run and no
  shadow of them calls it. A D3D-only difference in a `wide-*` play: `--hook replace:MODULE.*` for each module, then each function (10 s a run) names it.
- Blocks behind three fields at once (act 21 + step 2 + `n` = 34) the altered calls do not find by chance: a scratch copy of `perturb.py` whose `S` lines keep only the act's sites, column 9 = 12 and
  the wanted values as `eHEX` (`e15` for +0x384, `e2` for +0x398, `e22 e2c e44 ..` for +0x390) reached the whole barrage in 72 s. Started without `pb` the play ends on another hash (no `glyph_*` in its
  RESULT line), the same one whatever the attempts did. A `poke` in a trace reaches retail's .data only, not an object.
- The camp menu is Ys VI's `rmenu.c` / `gmlist.c` / `gmitem.c`, each page an object at a fixed address: **`ysf/menu.h` names them all** (`g_ym.*`). Whole since 2026-12-23: the draws (`mendraw.c`, `shpdraw.c`),
  the opening, the set-ups and the static constructors (`menreset.c`), the input and the updates (`menstep.c`; its head lists the menu's states 0 .. 22), the shop (`shpstep.c`, its states 0 .. 5).
  Another page of that kind (the title's): `menkit.h` (`under`, `picked`, `fades`, `step`, ..) is what they are written with.
- The light over all keeps its state in 0x590980 for the camp menu and in 0x590984 for the shop: same code, one dword apart (`rm_menu_frame`'s `cur`): every other function of the shop was clean at the first build.
- `chanreset.py` prints a rectangle with its size in the anchors (`anc(80, 32)`, the shop's command rows): retail's own slip, written as it is.
- **A page's set-up = constant stores: do not read them, run them**: `tools/port/chanreset.py` (its docstring) prints each channel's rectangle, uv, sprite, colours. Read the pseudocode for the conditions
  only (arguments, tables, `count`). 18 functions, 16 KB, no divergence at the first build.
