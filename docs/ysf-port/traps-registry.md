# Traps: rows, gates, binds, the files in the build

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- Identical functions are folded: one VA serves several classes (a destructor in boss5's range called from everywhere). One row, one C function.
- A WinAPI member whose C type is cdecl gets an adapter by itself; do not cast.
- `call` rows: a plain C expression is enough (the result goes where the C type says, `st0` too); `Y_RET` puts a `double` into EAX:EDX. A float / double
  stack argument: `Y_ARG(double, &f->a[0])`. `"-"` works in gates only; a C parameter retail does not pass needs a `call`.
- `NOT BALANCED` around COM calls (`call edx`): the walk does not know what they pop. The registers of such a function (0x528eb0) and of what calls it are unchecked;
  a register the checker calls unread but the disassembly reads: `not_args` with the address.
- Ys VI files in the build with only some functions: `gboot`, `gpath`, `gdevice`, `rsprite`, `gres`, `gwnddialognew`, `gxx`, `rflush` (without the resolve
  pass), `rmesh`, `ranimstep` (`#ifndef DE_GAME_YSF` around the rest; `needs` when the file is another area's). Bringing one more function in = moving the
  `#endif` / `#ifndef` pair; `g_gboot_calls` / `g_gres_calls` members still `own` in `d3dcore.json` / `rtext.json` are bound then.
- An `eh vector constructor` / `destructor` over a class with a ported (de)structor: call it in a C loop, no gate.
- D3D / DirectSound methods need no gate (`COM+0x…` in `rows`). `--only` of `shadow` / `hybrid` picks scenarios, not functions.
- A global whose file is not in the build yet: `src/ysf/later.c` (weak symbols do not link on PE). Bring the file → take its line out.
- A register that is both read and pushed at once: IDA's / `rows`' order says nothing (0x50c070: EAX is the *key*, the object is `s0`; swapped, the port read a string as a
  pointer and the run ended at frame 0, `exception c0000005 at eip …` in `rhost.log`; `i686-w64-mingw32-nm -n build/rhost-ysf/rhost.exe` names the function).
- `static` members the registry must call: `GI_LOCAL` in `ginifile.c` (empty under `DE_GAME_YSF`, `static` in Ys VI: same object), prototypes under `#ifdef` in the header.
- `"own"` keeps the C default: right for a view of a ported class (`GFILE_VIEW`), wrong for `malloc` / `free` defaults (retail's 0x52fee5 / 0x52f0b2) and in files whose
  defaults are cut out (`g_gboot_calls`: NULL). `port:fn` needs the exact C type.
- VC9 vector inserts / erases return checked iterators (`{proxy, element}`) through an out-pointer: adapters in `src/ysf/ini.c`, the shared C underneath.
- One VA, two C functions (`xf_snap` = `rt_snap`, `drawrec_mesh_put` = `rs_rec_mesh`): before writing a small `YSF_`-only helper look for its body in the Ys VI file
  its callers come from; `portreg` refuses the second row only when both have one.
- `RETAIL_GLOBAL(va, T, name, )` with empty `dims`: `portreg` takes the type for the name → `undefined NAME`. Leave the table out here and bind the pointer (`g_vsc`).
- SetRenderTarget (+0x94), the buffers' Lock (+0x2c) and calls through a register loaded early show as `indirect`: a `calls` line. A function-pointer parameter needs a typedef.
- `VS(0x538f04)` and the like are row names of `rs_vs_by_lights` (the block at 0x556748 is equal): `not_addresses`.
- `own` for a member that calls the OS: its default is the host's own import, past the bench's hooks (wuvorbis's `GetProcAddress`: every later heap address moved; one frame's
  D3D hash showed it). Bind `iat:`; an array member takes an `init` loop.
- A new caller of a gated function: when the callee is ported, call it directly under `DE_GAME_YSF` and mark the member `own`; `port:` fails to compile when the two prototypes' types differ.
- An entry that is a bare `jmp rel32` (0x529d60: fread; 0x401e40, for the unwinder) cannot be hooked (`another patch sits on the entry (e9)`): no row, bind its address.
- `__CIpow` / `__CIlog10` take the x87 stack: `ysf/audio.c` `ci_pow`, `ci_log10` call retail's through a bound address.
- A header next to your file wins over `src/`'s of the same name (`src/ysf/system.h` hid `system.h`): name `src/ysf/` files unlike any in `src/`.
- A pointer to a function pointer as a struct member: typedef the function type (`yo_open_fn **open`); a struct inside a refs struct: `"own"` + `init`.
- A struct of a pool: `pool_alloc` / `pool_free` serve every copy: a row per VA with `"fn": "pool_alloc", "call": "pool_alloc((gpool *)0x…, size)"` (the static block's address + 0: base).
- `anitex_create` / `anitex_upload`: the register argument is in the *middle* of the C order (format EDI, palette ECX). A swap is a crash inside the port, `STALL` at the frame; the eip is in `rhost.log`.
- One body, many VAs (templates with the object folded in): rows `"build_3": {"fn": "pool_build", "va": …, "args": [], "call": "pool_build((gpool *)0x…, 0x…, 0)"}` (`pools.json`).
- A nested struct in a `g_x_calls` (`g_dl_calls.ta.path`) cannot be bound: `"own"` + the default in the C file.
- Carving one function out of a Ys VI file: `#ifndef DE_GAME_YSF` … `#endif` around everything else (`gscr_actor.c`, `gaistep.c`); a static initializer that names unported
  functions goes inside too.
- A static helper retail keeps as a function: `RF_LOCAL` in `rfont.c` (as `GI_LOCAL`), so that it gets a row and is compared by itself.
- An array member of a refs struct: `"own"` + one `init` loop (`hud.json` `worn`, `timer`). Gate members need their own `T (*name)(…);` line each (`portreg` reads the header).
- A C file whose head is another area's: `#ifdef DE_GAME_YSF` refs only `#else` … `#endif` (`gmovie.c`: the image views alone).
- A retail variable that keeps an address of its own frame (`yengine_config`: no GamePadID): the row passes `f->in.esp`, a ported caller computes it (`yapp_init`).
- A gate member must be written out (`void (*state)(…);`), not through a function typedef: `portreg` finds no member otherwise.
- An entry that is a bare `jmp` into a ported function (0x41a100, 0x41a3f0, 0x4bd620): no row; its target's row sees the call.
- An object's virtual calls (update +8, destructor +4) from one function at one depth: **one** gate (`"to": "arg0.vt+0x8"`), the other sites in `calls` (`update.json`).
- The walk takes `push ecx` for a save when it is `sprintf`'s argument (all of `scene`'s loaders): `not_args` with the address.
- `actor_init`'s C order is (actor, id, state, kind, .aso, side); a caller's stack order puts side before .aso and kind last, all `int32_t`: `port:` compiles and is wrong. Call it directly.
- A gate has no `not_args`: a register the checker reads wrongly in the callee is passed as an extra argument (`ysf/scrcmd2.h` `b2_init`).
- A tail `jmp edx` through a table (0x42e310) can be gated: `"off": "-0x4"`, `"to": "arg0"`, the C hands the target over (`aistep.json`, `g_yaistep_calls.state`).
- A dialog line's or a draw record's callback: bind retail's address (`g_ysky.cb_*`), never the C function.
- `hframe.a` (the bench's copy of the stack arguments) had 16 dwords: a row with 22 read junk without a word (0x4f5ee0). 24 now, more is refused by `portreg.py`.
- `boss_script_cmd` keeps EDX = n and EAX = the boss, the queue and the command on the stack: `rows` prints the registers first.
- An update that takes the input slot by value: `"args": [], "nstk": 14, "call": "f(*(const ginput *)&f->a[0], (int32_t *)f->a[13])"`. A gate to such a function fails in `P check` when it reads fewer dwords than
  it pops (0x4d6290): port the callee. `portreg` cannot read a member `T (*name)[2]`: typedef the row.
- A table of retail's in `src/ysf/` as a literal: 16 equal bytes = a red static proof. `YSF_TABLE(0x55c4a0, const int8_t, s_chain, [36]) = { … };` instead of `static const` (`tools/standalone/README.md` §Felghana).
