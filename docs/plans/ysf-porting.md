# Porting Felghana — the page for a porting agent

One area of the game → C in `src/`, a registry file, proof against retail. Decisions behind this: `felghana.md`. Exact or fail; the disassembly decides.
All commands from your worktree; long ones through `tools/job run --budget 200 -- …`. `P` = `tools/port/pb`, `EPHE` = `$DIORAMA_EPHE`.

## 1. Take an area

`P modules` = the whole game in 77 areas (`tools/port/areas.tsv`: the linker kept the original source files together): size, what is ported, twins, what it calls.
`P modules AREA` = its functions: Felghana VA, bytes, `ROW` if done, twin quality (`different/instructions`), Ys VI twin, name, `src/` file of the twin, `by pointer`.

Order (each wave leans on the one before; areas of one wave go **side by side**, one agent each):

| wave | areas | why |
|---|---|---|
| 1 | corefile coremisc coreimg · geom xform d3dcore d3denum · drawlist rtext cpu cache · anim model model2 · collide · audio ogg · stl ini · input · platform | runtime: almost no calls out; everything above gates into it until it is there |
| 2 | sprite gdraw ggfx hud cursor · ani motion · cast region ripple · scndata sound save textsub · pools gstate gstats · frame wndproc bootwin engcfg movie | services |
| 3 | effect damage actor acttick actidle player actai aistep mesh · script scrcmd scene update · locus xx1 xx2 · enemy1-7 · boss1-8 · dialog title skybox menu1 menu2 shop | the game's own; mostly no twin |

- `·` separates groups that call each other: give a group to one agent in turn, not to two at once. Size for one agent: 100–200 small functions or ~15 KB of
  untwinned code; split a bigger area at a function boundary (`areas.tsv`: add a line) before handing it out.
- `platform` is the Steam / Galaxy glue (stats, achievements, leaderboards, cloud): not ported (owner policy; `docs/port-debt-notes.md`), its call sites are gated. Its few functions of
  the game itself (0x502d40, 0x506ad0, 0x506cc0, 0x5072b0, 0x501170 …: those a scenario runs, `rhost.py coverage`) belong to whoever meets them first.
- Leave `crt` alone (CRT / unwind code IDA did not flag; the few the port needs exist in `src/crt*.c`).
- `twin src … (owned by X)`: the shared file belongs to area X. Only X's agent restructures it; you may add a citation or an `#ifdef DE_GAME_YSF` statement there.

## 2. Look at a function

```
P rows VA|NAME            its ABI as a ready registry row, its call sites as ready gate lines, its C prototype if a twin is ported
python3 tools/xgame/pair.py VA            Ys VI twin side by side: only real differences marked
python3 tools/ida/show.py --ed ysf VA [--asm|--xrefs|--raw]     (--raw: x87 operand sizes; IDA's listing hides doubles)
P find VA6                a Ys VI address (global, table, function) → Felghana's, with votes: a lead, look at one user in the disassembly
EPHE/xgame/layout-ysf-dx9.tsv             structure offsets Ys VI → Felghana per port file
```

**Same code or not.** `same`: share the C as is. Differs in a few lines / offsets: share it, `#ifdef DE_GAME_YSF` around **whole statements** (offsets: in the
struct's header). More than that, or no twin: `src/ysf/<area>.c|h` (`#include "ysf/<area>.h"`, `"sources": ["ysf/<area>"]`). Never copy a shared file. **Ys VI's objects must not change** (§5).
Read a `near` twin's differences as carefully as new code: a changed constant is one line in the diff.

## 3. Write it

- C with retail semantics; leading comment cites `FUN_00<va6> / YSF_00<va>` (no twin: `YSF_` alone). An unported callee is a bare `0x…` in comments, never `YSF_`.
- Globals retail keeps: a pointer (or a `g_x` struct of pointers) the registry binds. Calls into unported code: a function-pointer member per call site.
  A port function calls another port function directly in C. It never calls its own retail VA.
- Constant tables: `RETAIL_STATIC(0xYSVI_VA, …)`; the registry maps the VA (`P tables FILE` prints the lines, bytes compared).
- x87: floats are 24-bit in game; `volatile float` where retail stores; `x87_rt()` for constant operands (CLAUDE.md *Parity rules*).

## 4. The registry: `tools/rhost/ysf/ports/<area>.json`

Your file only; nobody edits a shared list (`base.json` = what every module leans on: ask before adding). Examples: `gfile.json` (a class), `nnk.json` (gates), `image.json` (register arguments).

```json
{ "title": "…", "sources": ["gfile"],            src/*.c this module brings into the build (one module per file)
  "needs": ["gscr_scene"],                       src/*.c only linked for symbols (several modules may)
  "headers": ["gfile.h"],
  "functions": { "file_read": {"va": "0x5081f0", "args": ["ecx","s0","s1","s2"], "pops": 12} },
  "binds": { "g_gfile.vt": "0x554cc4", "g_gfile_calls.rd_read": "iat:ReadFile", "g_x_calls.a": "port:other_fn", "g_x_calls.b": "own" },
  "gates": { "g_nnk_calls.gm_read": {"site": "0x516b2c", "in": "0x516ac0", "off": "0x14", "to": "0x508bd0", "args": ["s0","ecx"]} },
  "tables": { "0x544590": "0x5664a0" } }
```

- **functions**: key = C name (or `"fn"`). `args`: where retail keeps each C parameter, in the C order: `eax ecx edx ebx esi edi ebp`, `s0`… (stack dword; a double takes two),
  `st0`…, `-`. `ret`: only when not the C type's default (`void st0 al ax` or a register). `pops`: bytes. `call`: a C expression when no plain call fits
  (`f->in.esi`, `f->a[0]`). `pure: true`: no memory effect, every call's result compared. `no_shadow: "why"`: cannot run twice.
  **`rows` prints the places in register order, not in the C order**: take the order from a caller (a literal in a register tells). The bench catches a swap only
  where the two results differ. Parameters that are the same at every call are gone from Felghana's function: pass them in `call`
  (`str_parse_ints`: `"call": "Y_RET(int, str_parse_ints((const char *)f->in.ecx, (int32_t *)f->a[0], 2, 0, 0, ','))"`, with `"args": [], "nstk": 1`).
  `not_args` / `not_results`: `{"edx": "why"}` when the bench is wrong about a register, with the evidence.
- **binds**: every member of every `g_x` struct you bind (`P members g_x_calls` lists them): an address, `iat:Name`, `port:fn`, or `own` (nothing ported uses it yet).
  A struct two areas use is bound once: whoever comes first binds what it needs, `own` for the rest; the area that owns the source later takes the lines over.
  CRT functions behind a pointer (`g_str_atof`) take retail's address.
- **gates**: unported retail callee per call site; `off` = ESP depth at the call before its arguments, from `P rows` (`"16:0x20"` = aligned frame). `set`: constants retail passes in registers.
  `to`: a VA, `arg0` (the parameter is the target), `arg0.vt+0x8` (virtual). When the callee gets ported, its row makes the gate obsolete: turn it into `port:`.
- **tables** `{ys6: ysf}`; `["0x…", "0xSIZE", "why the bytes differ"]` when the size is not in the source or the games differ on purpose.
- **calls** `{"0xSITE": "why no gate is needed"}` (the callee is a `static` inside the port's function, an error path that throws), **not_addresses** `{"0x…": "what the constant is"}`, **init** `["C statement"]` after the binds.
- **dead_stack** `{"0xVA": "why"}`: a retail function that reads its own uninitialized frame. It is entered with the dead stack zeroed in every run, pure ones too; its port writes zeros there.

## 5. Prove it

```
P check                   static: every row, gate, bind, table, citation against the disassembly. 0 errors before you build
P build                   on the farm; errors come back digested
P shadow AREA [--only SCENARIO_RE] retail runs, the port re-runs each call from the same state; every byte, register, D3D call compared
P perturb AREA [--only SCENARIO_RE] [--k N]   the same calls on ALTERED states (a few fields the body reads, changed): branches no play takes
P hybrid [--only SCENARIO_RE]      retail with EVERY ported function replaced; end state = the pure run of the same exe
python3 tools/farm/farm.py build make -C tests run        host tests, when you touched shared C
```

**Done** = `P check` 0 errors · `P shadow AREA` 0 divergences over all of `tests/scenarios-ysf` and the shadowed run = pure · `P hybrid` SAME on all · every function the
scenarios never called is named in the commit as *unexercised* (read twice, host test if pure) · Ys VI unchanged: every shared file you touched compiles to the same object without
`DE_GAME_YSF` (`P same`). One commit per proven piece, `rhost: Felghana — <area>: …`, evidence line in the body. The ledger page regenerates in the hook.

**`P perturb AREA --only '^leg-(08|12|15|16)$|^shop$'`** (< 5 min; after the shadow; choose plays that call your functions, `never called:` names the ones they do not):
retail and the port on a play's states with one to a few dwords changed, every constant the code compares with walked first (README §Perturbed calls).
A `D` line = lead, reduced to the fewest changes: read who writes the field. A value the code can write = port bug, fix it. One it cannot (an index past a
table) = a line in `tools/rhost/perturb_verdicts.tsv`. `blocks not reached` = what is still only read, not proven: read those twice.
It must say *the play ends as the pure run*; if it says the farm's game files changed: stop, tell the orchestrator. `no_shadow` functions are not tried.

## 6. When it fails

- `DIVERGE f … st0 / one float`: precision or operand order (`--raw`); constant folding. `… caller's stack`: an out-parameter or `pops`. `… heap/host`: a different allocation order.
- Shadow clean, hybrid DIFFERENT, few dwords holding `58ff….` or code addresses = stale stack copied into the heap: some retail function reads its uninitialized frame and a replaced one no longer dirtied it.
  Find the structure in the dump (its vtable, its strings), its builder in the exe, name it in `dead_stack`. Never mask it.
  Dumps: `rhost.py diff A/rhost.log B/rhost.log` names the block; `--dump-at end` on both, then `rhost.py diff A.rhs B.rhs`.
- Shadow clean, hybrid different early in rng: a function called where shadow skipped it (`--every 1`), or one that keeps a register its caller relies on (`P rows`: *results read by*).
- `retail popped N` / `x87 depth`: the row is wrong, not the C.
- `SHADOW … the bench disturbed it`: report it with the scenario.
- `check` says a register is an argument and the disassembly saves and restores it: the walk's error → `not_args` with the two addresses.
- `NOT BALANCED` in rows: read arguments and depths yourself.

## 7. Traps

- Felghana is link-time compiled: arguments and results in any register, callers keep live values in ecx / edx across calls that do not touch them. The glue preserves everything but the declared result; so declare all of it.
- Identical functions are folded: one VA serves several classes (a destructor in boss5's range called from everywhere). One row, one C function.
- `fninit`-free code: a function may leave a value on the x87 stack (`st0`) with no C type saying so.
- A WinAPI member whose C type is cdecl gets an adapter by itself; do not cast.
- `expected.json` belongs to the reference host: neither compared nor edited here. `P` compares with a pure run of the same exe (`build/rhost-ysf/pure.json`).
- The twins' names in IDA (`rt_format_507B10`) are carried-over leads with a score, not facts.
- **Constants: take the bytes** (`peek.py --exe …/ysf_win_dx9.exe -t f64`). IDA prints 16 digits: `0.3333399891853333` is the next double after retail's
  `(double)0.33334f` — one ulp in 48 floats. Write `0x1.555714p-2`.
- `twin none` in `pb modules` often is a twin the matcher missed (inlined parts, folded arguments): 0x521210 / 0x521300 / 0x513540 / 0x51c1d0 have their C in
  `src/`. Compare with what the Ys VI caller calls before writing anything new.
- Structures split or shift by single bytes: `mipmap` is +0x45 of the config (Ys VI +0x44), `rview`'s lens half is a block of its own (`g_lens`), the pixel-shader
  cache and the fog's end left the device block (`RD_PS`, `RD_FOG_END`). `twin same` compares code with mapped addresses: it does not see this.
- `replaying leg-01 no longer ends with its blessed profile`: another agent re-recorded a leg and the shared store (`EPHE/profiles-ysf`) moved. Give your tree its own
  (`RHOST_PROFILES=…`) or leave out the scenario that starts from it (`--only`), and say so; never `--bless` from here.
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
- `tools/job run` puts the cap on itself: no `tools/cap` inside it (`Unit … already loaded`).
- A register that is both read and pushed at once: IDA's / `rows`' order says nothing (0x50c070: EAX is the *key*, the object is `s0`; swapped, the port read a string as a
  pointer and the run ended at frame 0, `exception c0000005 at eip …` in `rhost.log`; `i686-w64-mingw32-nm -n build/rhost-ysf/rhost.exe` names the function).
- `static` members the registry must call: `GI_LOCAL` in `ginifile.c` (empty under `DE_GAME_YSF`, `static` in Ys VI: same object), prototypes under `#ifdef` in the header.
- `"own"` keeps the C default: right for a view of a ported class (`GFILE_VIEW`), wrong for `malloc` / `free` defaults (retail's 0x52fee5 / 0x52f0b2) and in files whose
  defaults are cut out (`g_gboot_calls`: NULL). `port:fn` needs the exact C type.
- VC9 vector inserts / erases return checked iterators (`{proxy, element}`) through an out-pointer: adapters in `src/ysf/ini.c`, the shared C underneath.
- `pairs.txt` counts register renames as differences in LTCG code: `far` with a small body is often the same C.
- One VA, two C functions (`xf_snap` = `rt_snap`, `drawrec_mesh_put` = `rs_rec_mesh`): before writing a small `YSF_`-only helper look for its body in the Ys VI file
  its callers come from; `portreg` refuses the second row only when both have one.
- A structure's offsets are proven as far as something has read them: `rview.planes` lay 4 bytes further on, the wind / water constants (`rvsc`) are swapped, `rscene.fade` was
  where Ys VI has it and the "lead" was a new layer-12 effect (the 3 x 5 grid, `grid_on` / `grid_fade`). Walk every global of a new function through its C member's address.
- A function that makes a GDI object (`CreateCompatibleDC`) diverges in `gdi_real` only: the host's real handle. `no_shadow`, the hybrid proves it.
- `RETAIL_GLOBAL(va, T, name, )` with empty `dims`: `portreg` takes the type for the name → `undefined NAME`. Leave the table out here and bind the pointer (`g_vsc`).
- SetRenderTarget (+0x94), the buffers' Lock (+0x2c) and calls through a register loaded early show as `indirect`: a `calls` line. A function-pointer parameter needs a typedef.
- Shadow samples (~1,400 of 138,014 flushes): a branch that runs in 30 frames is seen by the hybrid's D3D hash only. To find it: `farm.py scen NAME --ed ysf
  "--extra=--hook replace:* --d3d-stream" --fetch d3d_stream.txt`, the same without the hook, diff the frames, then `--d3d-log F-F` on both (stack addresses differ, the
  `arg[…]` / `data[…]` lines count). `farm.py scen --ed ysf --hybrid` replaces nothing: it is a pure run.
- IDA's `0FFFFFFFh` has seven F's: count them (the radial blur's centre colour, 0x0fffffff, Ys VI 0xffffffff).
- `VS(0x538f04)` and the like are row names of `rs_vs_by_lights` (the block at 0x556748 is equal): `not_addresses`.
- **`twin none` = search before writing**: of model's and collide's 28 "none" functions 26 had their C in Ys VI's files (the whole sweep in `gcast.c`; `ang_turn`, `random_bits`,
  `crc32_of`). Search by constant, by what it calls, by its place between ported neighbours (the linker kept the order). The matcher's pick can be the sibling: 0x5269e0 is `cnode_ray`, not `cnode_sweep`.
- A run that ends early with `reason=game-exit` and no error: look at the last new function called. `col_load`'s path is ECX and its object on the stack: the load failed, the game quit.
- `own` for a member that calls the OS: its default is the host's own import, past the bench's hooks (wuvorbis's `GetProcAddress`: every later heap address moved; one frame's
  D3D hash showed it). Bind `iat:`; an array member takes an `init` loop.
- Several `--hook` arguments: only the last counts. One, comma-separated: `--hook replace:model.*,replace:mdl_dds_free` (`module.*` or a bare function name).
- A new caller of a gated function: when the callee is ported, call it directly under `DE_GAME_YSF` and mark the member `own`; `port:` fails to compile when the two prototypes' types differ.
- **The x87 control word is a result no row names:** the stub puts back the entry's (fnsave / frstor). A function that changes it for good (`vorbis_load`: wuvorbis; what
  calls it) gives floats one ulp off in *later, retail* code: shadow clean, hybrid different in `state_sem` only. Hand it back in the `call`: `ogg.json`, `vorbis_load`.
- An entry that is a bare `jmp rel32` (0x529d60: fread; 0x401e40, for the unwinder) cannot be hooked (`another patch sits on the entry (e9)`): no row, bind its address.
- `__CIpow` / `__CIlog10` take the x87 stack: `ysf/audio.c` `ci_pow`, `ci_log10` call retail's through a bound address.
- A header next to your file wins over `src/`'s of the same name (`src/ysf/system.h` hid `system.h`): name `src/ysf/` files unlike any in `src/`.
- A pointer to a function pointer as a struct member: typedef the function type (`yo_open_fn **open`); a struct inside a refs struct: `"own"` + `init`.
- The sound thread's functions ran under shadow without trouble (`yogg_refill`, 1.2 M calls): only loaders, thread ends and device makers are `no_shadow`.
- **GoActor is `src/ysf/gplayer.h`** (Ys VI's names, only the fields a ported function has read; add yours, with a `YA(…)` assert). +8 from the hit volume on (`ghit_src`: hit
  +0x110, orbit +0x14c), +0x10 from `world` to the colour blend, the channel at +0x8b0 (Ys VI +0x870). A shared struct *beside* `gplayer` (`ghit_src`, `gobj`) has to move too: `mot_attack` wrote its orbit
  8 bytes low through the old one: every handler was clean, `mot_step` diverged.
- A struct of a pool: `pool_alloc` / `pool_free` serve every copy: a row per VA with `"fn": "pool_alloc", "call": "pool_alloc((gpool *)0x…, size)"` (the static block's address + 0: base).
- `mt=` / `rng` differing with everything else running = a wrong argument or field, bisect by function (`farm.py scen
  game-over --ed ysf "--extra=--hook replace:NAME"`, 20 s each), then shadow that scenario.
- `anitex_create` / `anitex_upload`: the register argument is in the *middle* of the C order (format EDI, palette ECX). A swap is a crash inside the port, `STALL` at the frame; the eip is in `rhost.log`.
- `P rows` takes ~20 s per function: not in a loop over an area. Write the rows from the disassembly, let `P check` correct them (pipe its errors through `| head`).
- One body, many VAs (templates with the object folded in): rows `"build_3": {"fn": "pool_build", "va": …, "args": [], "call": "pool_build((gpool *)0x…, 0x…, 0)"}` (`pools.json`).
- An address in retail's own frame that outlives the call (strtok's position in the CRT's per-thread data, +0x18, pointing into the `_alloca`): the row hands the entry's ESP over
  (`"call": "({ g_ysound_esp = f->in.esp; … })"`), the port computes retail's address (`ysf/sound.c` `token_out`). Whoever ports the *caller* (0x42a870) sets it there.
- A function that calls the x87-word changers (`yaudio_init`) needs the `fnstcw` hand-back in its own row too, up the whole chain.
- **The player's state is `src/ysf/pstate.h`** (Ys VI's names; `g_ps` = 0x5c42e4, the equipment; the base stats and what follows lie 0x1098 bytes further on, all in the game
  block 0x5c4118): `pstats` has max MP / MP at +8, so everything from STR on is 8 bytes later, an actor's too. An actor kind's record is 0x200 bytes (`gakind`), only the name checked.
- A nested struct in a `g_x_calls` (`g_dl_calls.ta.path`) cannot be bound: `"own"` + the default in the C file.
- Carving one function out of a Ys VI file: `#ifndef DE_GAME_YSF` … `#endif` around everything else (`gscr_actor.c`, `gaistep.c`); a static initializer that names unported
  functions goes inside too.
- The x87 word again: `frame_pre` (its gate, the map change 0x4220d0, loads music) was clean under shadow and different in **every** hybrid. Any row on the way to
  `vorbis_load` hands the word back, through gates too (`gstate.json`). A new function that calls a gate which may load music: put it in from the start.
- A window's constructor makes a DC: `gdi_real`, `no_shadow` (`ypause_toggle`, `yshop_toggle`).
- Sound: 64 slots at 0x5b6870 (as Ys VI), three streams. Pools: `gobj.c`'s table (24 pools at 0x58eb40, Ys VI's order).
- The pools lie as in Ys VI, 0x24 apart: Felghana's block = Ys VI's + 0x34e08 (GP_MESH 0x559ee8 → 0x58ecf0, the particles 0x58ed14, GP_XX 0x58ed80). `gcast.c` keeps
  the meshes' own pointer (`g_gcast_meshes`).
- Areas are address ranges, not files: `cast` holds the HUD's task, the frame rate and the lantern (`src/ysf/cast.c`, `gupdate.c`). A record's callback (*by pointer*) is hooked at its entry
  like any other function.
- A static helper retail keeps as a function: `RF_LOCAL` in `rfont.c` (as `GI_LOCAL`), so that it gets a row and is compared by itself.
- The cursor object (0x5c2260), the channels, the fonts, the triangle lists lie as in Ys VI; the constants beside equal code do not: `pair.py` prints 0x416d60 without a word on
  its query's depth (-6, Ys VI -4) or the decal's rates (`P tables`: *BYTES DIFFER*). Peek at every constant a shared function reads.
- An array member of a refs struct: `"own"` + one `init` loop (`hud.json` `worn`, `timer`). Gate members need their own `T (*name)(…);` line each (`portreg` reads the header).
- A C file whose head is another area's: `#ifdef DE_GAME_YSF` refs only `#else` … `#endif` (`gmovie.c`: the image views alone).
- `git commit -- <paths>` leaves the hook's regenerated ledgers out: name `docs/STATUS.md docs/port-*.md` too.
- The twins' names of the three region managers are shifted: 0x41f4b0 makes the entries (0x5c410c), 0x41fdf0 the fog (0x5c40b8), 0x41df00 the cameras (0x5c4008).
- `fst a; fstp b; fstp c` of one constant: the third store takes what lay *under* it (0x47c13a: a "white" of 255, 255, 0). Count the pops.
- The attacker of a hit (`ghit_src`) is 8 bytes later from the volume on in Felghana, its STR at +0xE4 (`gplayer.stats`), not at `ghit_src.str`.
- `rep movsd` in a leaf that takes one register: see which of ESI / EDI it becomes before naming it a read (0x41de80 writes the input slot).
- A flag of the host's display (`0x59613c`, the 32-bit back buffer) can differ between two farm runs with the same pure hash: a branch on it may be proven by luck. Read both arms.
- Git's pre-commit runs the host suite when C changed (1–2 min): give the tool call a longer timeout.
- **The movie runs under the bench** (`rh_dev_movie.c`: a fake multimedia stream, `logo.avi` at every start): its COM code is proven like any other. A row whose C locks the
  movie's texture raises `rh_movie_lock` around the call (`movie.json`), else the D3D hash of frame 1 differs with equal bytes.
- `SteamAPI_RunCallbacks` is no import of the exe (`iat:` → `FATAL bind`, every run dead at frame 0): a pointer in .data, 0x59276c, as Galaxy's getter 0x592740.
- Code behind an ini key no scenario sets: a scenario of your own (`tests/scenarios-ysf/tmp-NAME`, never committed) = another's `trace.jsonl` + a line
  `{"ini": {"game": {"KEY": "value"}}}`, its `expected.json` copied. A text file of the game serves as `TextFilter_Dictionary` (`xrelease/music/bgmdef.txt`: forward slashes; the
  value goes in quotes: `gini_get_str` 0x50bde0 drops the first character unseen, as in Ys VI; without quotes a letter is lost).
- **The effects**: GoEffect is 0x1D8 bytes (`rfx.h`): the id at +0x198 is a word, the mode +0x19A, from +0x19C on Ys VI's + 4. A particle definition is 0x924 bytes (Ys VI 0x91C): the child's id
  +2 a word, the count +4, the speed +0xC, **everything from Ys VI's +0x20 on 8 bytes later** (`geffect.c` `DO()`); templates (0xF0) and GoParticle's system as in Ys VI. 0x40dae0 and Ys VI's
  `particle_step` (0x42a760) are about the same size: look at them side by side before writing anew.
- A pool's row takes the block's *base*: `pool_alloc`'s code names base + 4 (free list), + 8 (live), + 0xC (n). Wrong by 4: allocations fail, a crash after the first one, and the shadow run hangs
  instead of ending: read `rhost.log` in the farm's run directory.
- The second projection's far plane is not in the lens block: 0x596104 (`g_zfar2`).
- **GoMesh is `ysf/mesh.h`**: the collision holders +0x10 (+0x420 / +0x434 / +0x448), +0x414 a flag byte Ys VI does not have (effects 0x79 / 0x7D / 0x7E at the model's nodes
  `f_00xx`, ground shadows), +0x418 added to the culling radius. A particle's hit fields (+0x110 .. +0x150) lie 8 bytes later, as everybody's.
- A maker inlined with `[+0x19B] = 2, [+0x196] = 0xFF`, then 0x411890, 0x4117d0, 0x42ba40 and the rush's - 5 is `fx_spawn` inlined: call it, no code of its own.
- The scripts' arguments start at variable 0x200 (Ys VI 0x180). The matcher's `emotion_ctor` (0x4b2b70) is GoLocusSword's constructor: read the class number `gobase_init` gets.
- `tools/job ls` lists every agent's jobs: give yours a `--label`.
- A particle definition below +0x20: Ys VI's +4 .. +0x11 lie 4 bytes further on, +0x12 / +0x13 6, from +0x14 on 8 (`gparticle.c` `DO`). `IMGTEX_ACTOR` is 424.
- A shadow divergence of code that runs in the window procedure (focus, device reset): its locals are on the system stack (0x5801.... - 0x586f....), which the
  savestate does not restore: the port sees what retail's run left there (`nnk.json`, `nnk_read`). Log the arguments at the port's entry (`rh_log`) before looking for a cause.
- `near` / `far` as names are macros of `windef.h`; `src/ysf/ini.h` hides `src/ini.h` from the files beside it (`"../ini.h"`).
- A retail variable that keeps an address of its own frame (`yengine_config`: no GamePadID): the row passes `f->in.esp`, a ported caller computes it (`yapp_init`).
- **A crash in the port** ends a run a minute later (`status=stalled`, the `exception … at eip` line in the report; the address: `rhost.map` beside the exe). A shadow over all
  scenarios costs that minute in each: `P hybrid --only` on two or three first. The first cause to look for: a refs member still `own` (NULL here) in *another* module's JSON
  (`g_fxnew.xx_live`).
- **An enemy's AI state is `gai` at +0x6AC of the actor** (0x18C bytes; Ys VI +0x670, 0x160): the same to `phase`, + 4 from `vec` on, + 0x24 from `mv`, + 0x28 from `at2`; the actor +0x30 .. +0x3C
  (`ysf/gplayer.h`; the wander +0x520). `twin none` in actai was `ai_aim`, `ai_sees`, `ai_chase`, `ai_step_ahead`, `ai_probe`, `ai_walk`, `ai_wander`: `gai.c`'s, nearly unchanged.
- An actor kind's record is 0x200 bytes: `kind << 9`, its live count +0x70, `actor_init`'s arguments +0x60 .. +0x6C.
- A gate member must be written out (`void (*state)(…);`), not through a function typedef: `portreg` finds no member otherwise.
- `P rows VA VA …` loads the facts once: a whole area in one call into a file (103 functions: under a minute), then `grep`.
- An entry that is a bare `jmp` into a ported function (0x41a100, 0x41a3f0, 0x4bd620): no row; its target's row sees the call.
- An object's virtual calls (update +8, destructor +4) from one function at one depth: **one** gate (`"to": "arg0.vt+0x8"`), the other sites in `calls` (`update.json`).
- The map loaders (`scene.json`) read the archives and are shadowed all the same; only what opens a window (a script, the game over's dialog) differs, in `gdi_real`.
- The walk takes `push ecx` for a save when it is `sprintf`'s argument (all of `scene`'s loaders): `not_args` with the address.
- `gobj.c` is in the host suite: no header with Direct3D in it.
- The interpreter's commands (`ysf/scrcmd.c`) find their actor by +0x168 (`who`); most of what is left of that area does the same with meshes (+0x25C, `ymesh_find`).
- `actor_init`'s C order is (actor, id, state, kind, .aso, side); a caller's stack order puts side before .aso and kind last, all `int32_t`: `port:` compiles and is wrong. Call it directly.
- GoMesh's turns a frame are +0x408 / +0x40C / +0x410 (x, y, z, degrees); the ray's t is +0x54, its ground kind +0xB1. `__CIcos` / `__CIsin`: retail's by address (`gactmove.c` `ci1`).
- **The actor's water height is +0x438**; +0x434 is the height it was placed at (Ys VI has none; a hovering enemy in states 0, 1 keeps to it). A field named after a single reader is a guess: correct the header, then every user of the name (`gai.c`): shadow of the new module alone was clean, the hybrid was not.
- The interpreter (`ysf/script.c`, 0x4b63c0): funcids 40 .. 279 are Ys VI's numbers, many bodies are not; 280 .. 301 are new. Two script areas, two files: `scrcmd` (actors), `scrcmd2`
  (locks, meshes, bosses, windows, pictures). `P rows` prints its frame depth right (`8:0x413c`) though it says `NOT BALANCED`; one site (0x4b7c19) is 4 short: the callee pops.
- A gate has no `not_args`: a register the checker reads wrongly in the callee is passed as an extra argument (`ysf/scrcmd2.h` `b2_init`).
- **GoWndDialog (`rdialog`) and GoWndDemo (`gwnddemo`) have Ys VI's layout to the byte.** What differs is the code: the mouse row is always fitted with mode 2, a changed selection plays
  sound 3, the title's picks are six difficulties (`ysf/skybox.c`). `dialog_pick_label` (0x4c1970) is Ys VI's 0x49a0a0; `g_gload.label` = 0x5948a8.
- `P build` syncs the tree the farm's hybrid reads: no build while one runs. A `no_shadow` for `gdi_real` hides the rest: shadow it once without, see that nothing else differs, then mark it.
- A tail `jmp edx` through a table (0x42e310) can be gated: `"off": "-0x4"`, `"to": "arg0"`, the C hands the target over (`aistep.json`, `g_yaistep_calls.state`).
- **A function static's first use is invisible to a shadow sample** (its guard is set by then): the effects' points were (0, -0.5, 0) in the C, (0, 0, -0.5) in retail: read
  the three stores' addresses. The first look at a hybrid that differs in `state_sem` alone: `rhost.py diff` of the two logs, a block 0x606000 = the statics.
- Equal rng, equal D3D, one heap block: not always stale stack. Two *constants* that differ (`00000000` / `ffffffff`) are an argument swap: `fx_spawn`'s last three are +0x19B, +0x180, +0x196.
- `random_f()` is `random_scaled(1.0f)` here; `g_view->yaw` is 0x5b6324, a block of its own (`g_ypl.view_yaw`), the quads' skew 0x5b6328.
- **Enemies: 85 updates by state in .data 0x591350** ([0] the player, [1] a townsperson, [3] on the enemies and bosses). The ones looked at (states 3, 4, 7, 17, 49) are Ys VI's template
  `actor_shell` (`src/gactor.c`, its forms `AS_*`): dying `yai_die` + `mot_step`; else out of view (`culled`, no flags16c bit 24, not `view_sees(pos, …)`) or 0x5c5614 → `act_idle`; else the
  state's own AI, `ai_prestep`, `act_ai_move`; then `actor_move`, `act_push`, `hit_test(1, …)`, `act_tick`; the cameras; the draw. Port the template once, by a table; read each for its extras.
- That template is frozen by **0x59373a**; the player, the townspeople and the cameras in every update by 0x59373b (`g_yai.paused`). One byte apart, equal in most frames.
- A state's own AI (`yai_hop`, state 3, is the example): `ai.state` 0 `ai_init` + `ai.mv` / `ai.hv` (32 bytes each) from record + 0x90 / + 0xB0 of `*g_ydmg.kinds` (0x108 bytes a kind, from kind 14);
  1 `ai_idle`; 2 picks `ai.unk_690`, the event (1 / 2 stop, 0x10 / 0x20 / 0x400 / 0x800 walk), for `ai.unk_694` calls; `ai_prestep` runs it. `ai.unk_6bc` is the distance to the target.
- A stun is state 3 of the AI with motion 0x13b (Ys VI 0x133), ended by `chan_set(4)`; `ai.fx_on` = an effect rides `a->rot`, freed at its end and at the death. Four AIs call `yai_hit` themselves
  (from 0x44d660, 0x45c0b0, 0x45dec0, 0x45fdd0): not only the pre-step.
- Draw order and count decide everything after it: `random_u15() % n` is signed there (`cdq; idiv`), a `div` or `and 0x80000001` elsewhere. A wrong count shows as `rng` / `mt=` in the hybrid, not in shadow.
- The game block (0x5c4118, 0x1c28 bytes) through one bound pointer: offsets, not addresses (`ysf/ysave.c` `GI(off)`): `P check` takes 0x5c.... in code for an address of Ys VI.
- The map change and load are `ysf/ysave.c` `ygload` / `ymap_load`, shadowed whole (405 calls). An inlined `4 * bb_h / 3` block with 640.0 is `rs_fit_x` (mode 2 centred,
  3 stretched right), its `1.0 !=` test `rs_aspect_x(0)`.
- A dialog line's or a draw record's callback: bind retail's address (`g_ysky.cb_*`), never the C function.
- `rh_movie_lock` flags *every* texture locked while it is raised: only around `mv_open` / `mv_upload` (`g_ysky.movie_lock`, set by `skybox.json`'s `init`). Raised by a row around a whole
  update or map load: shadow clean, D3D hash different in all 25 hybrids.
- **All 25 scenarios run at 640 x 480**: every branch behind `rs_aspect_x(0) != 1.0` is unseen, also with the hybrid SAME on all. Twenty seconds: a `tmp-` scenario = `quit-title`'s trace + a line
  `{"ini": {"renderer": {"BackBufferWidth": "1280", "BackBufferHeight": "720"}}}` (800: the narrow strips). It found the title's side sprites at Ys VI's indices (0x26 / 0x27; Felghana 0x38 / 0x39).
- **An enemy, end to end** (enemy1's 14 took one build and three fixes): its line in `docs/findings/ysf-enemy-states.tsv`; `tools/cap python3 tools/port/symdis.py VA` (the AI as statements;
  check its `phi` lines and out-parameters in the listing); the pieces of `ysf/enemy.h` (`yen_start`, `yen_keep_out`, `yen_pick`, `yen_wants` + `yen_strike`, `yen_turn_away`, `yen_hop_up`,
  `yen_fx` + `yen_rides`): most AIs are these with other numbers; its line in `s_rows` (`ysf/enemy.c`), a form of its own for what the update has beside the template; two rows in
  `enemy.json`. `symdis.py` prints a float's own literal for a double of the same value: write `0.15f`; hex where no float has it.
- Two errors the first build had, both of reading: `d > 10.56` taken for `<` in the second of two equal-looking tests, and `fsin` / `fcos` rounded to a float before the product (they give 64 bits
  whatever the control word; retail multiplies st0 as it is: keep them `long double`).
- **A state no scenario has is proven by a probe play** (`tools/port/probe.py`): a filed play + one `poke` a pair at frame 2, retail's table 0x591350 at the state its monsters run = the
  VA of the new state's update. `make leg-02 4=23 5=24`, `pb hybrid --only '^tmp-probe'`, `probe.py expect`, `pb perturb enemy --only '^tmp-probe'`, `probe.py rm`. Pure, hybrid and altered calls
  as for any play: 14 states in a build and 8 minutes, no wait for the campaign. The monsters keep their own sprite: a motion it lacks is refused as in retail, its marks come from the altered
  calls; what stays unreached there (`blocks not reached`) is read twice. Works for bosses' and any other function reached through a .data table; a hook at the entry sees the call.
- `symdis.py` prints a store before the test that reads it: `x = (x - 1)`, then `if x != 1` is a test for 0 (`add [x], -1; jne`). `ai_attack` takes a seventh number in ECX (its contact mode;
  state 48: 2): shadow of one play named it, the hybrid did not. Sister states (14 / 54, 9 / 56): diff their `symdis.py` outputs with the labels stripped, port the difference.
- **A kind no map has, with its own sprite and motions** (`probe.py cast NAME BASE END OLD=NEW@FRAME .. FRAME:VA=V ..`): the record of a kind the map places is rewritten to the new kind's
  before the map loads, so its real `.ani` is there and the marks come in play; heap addresses are the same in every run, so an actor's HP, phase, place, the player's can be poked too (a dump:
  `farm.py scen NAME --ed ysf "--extra=--dump-at F,F" --fetch 'state_*.rhs'`, `rhs.py`). `game-over` (kinds 15, 16 from frame 720, their map loaded at 797, actors at 0x30003aa0 + 0x9c0 i) is short:
  the three of states 60 .. 62 met each of their ten attacks, their deaths and the last one's in 14 plays of 25 seconds together: `cast t game-over 5000 15=71@720 16=72@720 801:300045c0=62 801:300045c4=73 801:30004b0c=0`.
- **Enemies: all 84 states done** (`enemy1.c` .. `enemy7.c`, `entrio.c`). Shadowed whole on 2026-12-23: the filed plays, and `probe.py make leg-03 ..` (its states 3, 4, 5) for the 27 states
  none of them has: no divergence. `enemy5.c`'s `ring`, `stones`, `two_shots`, `waves` (ai + 0xCC .. + 0xEB, spare fields used as a block of the state's own) are the
  pattern. State 64 owns nine parts (0x59487c, kinds 0x4c x 8, 0x4d the tail): only the last but one can be hurt; `[7]` dies, the tail moves up, `[6]` is next. A poke that kills one further up crashes
  retail itself (0x46445b reads the slot it has just cleared).
- `yfx_setup`'s mode 11 is `fx_spawn`'s `under` **0**, 9 is 1 (`((b)a.under e 0) * 2 + 9` in `symdis.py`): the one fault in states 64 and 70.
- **A probe's player dies at the first blow and the play stands still from there** (the camera, no AI's target): his HP is the actor's, 0x300030e0 + 0xd8 (game-over's map); 0x5c4380 alone does nothing. Poke
  it and his DEF (+ 0xe8) every 10 frames. A step no dice reach: poke `phase`, `phase_was`, `spr.id`, `spr.mark` (+0x6e4, +0x6e8, +0x928, +0x950) together, the place too. A poke's value is
  a signed decimal: a negative float as an unsigned one saturates to 0x7fffffff, a NaN place that runs on without a word.
- **Probe casts that end early in retail itself**: a motion the sprite lacks, poked into `spr.id` (E_FAIL, the game quits at the next frame); state 69 below half HP on game-over's map (it looks for ground near the player for
  ever: no Present); two of state 67 there (its spouts' effect 120 is NULL, 0x4f2a45): one is enough. A poke before the map load (797) into 0x5c5610 / 0x5c567c / 0x5c5648 is undone by it: poke at 801.
- `symdis.py` more: a comparison whose jump is shared by several cases (`jmp` to a common `jbe`) shows only the first case's constant (state 84: 2, 8, 10 shots by the attack); `(-(X) & 50)` after `neg; sbb` is
  `X ? 50 : 0`; a `cdq; sub; sar` prints as a second subtraction of the wrong register: it is a signed / 2. A test that leaves a loop (`test al, al; jz`) leaves it on **no** hit: read which way.
- **rhost.exe ends below 0x400000**, else `build.sh` refuses it: `.text` + `.data` of host and port. A big zeroed array in `.data` is the first thing to look for (`rhost.map`), it belongs in `.bss`.
- An argument's stack slot is reused: `[esp+0x54]` was the third argument until 0x45b1d1, then a count. `symdis.py` shows it in a `phi` as `L-c: 3 | edx`: a name `L-n` in a phi is no longer the argument.
- `hframe.a` (the bench's copy of the stack arguments) had 16 dwords: a row with 22 read junk without a word (0x4f5ee0). 24 now, more is refused by `portreg.py`.
- `yen_wants` / `yen_strike` cover most strikes: near (0.75) without the dice, far with; `rnd % n + m + t` is what every `((1 - q) * 15) * 2 + rnd` form comes to.
- A Python script beside `capstone` must not be called `dis.py`; `tools/cap` expands `$1` in an awk program (systemd-run): put it in a file.
- **GoWndText (`rwndtext`), GoWndZzz (`gwndzzz`) and Steam's board (`gleaderboard`) have Ys VI's layout**; the text window one byte more (`voiced`, +0x2B6; the text +0x2B7). Time attack's records are 3 x 16 at
  0x5934c8, the story's best times six pairs at 0x593498; what the title has beyond Ys VI's: `ysf/tamenu.c`. A class made elsewhere needs its `seq` / `vt` bound in the module that has the refs struct
  (`g_gscr_wnd.wt_*` in `dialog.json`): left `own`, the first line of talk crashed.
- `rs_fit_x`'s row (0x513440) took its value as a float; retail loads a qword (`fld QWORD PTR [esp+8]`): a whole number's low half is 0, the event pictures' left and right were 0 off 4:3. No 4:3 run and no
  shadow of them calls it. A D3D-only difference in a `wide-*` play: `--hook replace:MODULE.*` for each module, then each function (10 s a run) names it.
- **A boss, end to end** (`ysf/boss.h`): the head to +0x274 is one for bosses 1, 2, 4, 8 (3 and 7: another 0x10 of models before the controller; 5: + 4); the set-up, the end and
  most of the update are its pieces (`yboss_models`, `_volumes`, `_part`, `_mirror`, `_free`, `_script`, `_ease`, `_glow`, `_points`, `_debris` (its chance: 1 in 32, the second boss 1 in 50), `_face`, `_light`, `_seen`, `_queue`, `_reflect`): retail has
  them inlined in each. Own: the parts' tables, the AI, what a motion does at a frame, the draw. Which play: boss 1 `leg-03`, 2 `leg-15`, 3 `leg-19`, 4 / 5 / 7 `ta-bosses`; GoBoss8
  (s_62\s_6298, 0x5c5838 set) none.
- `symdis.py`'s field names are GoActor's: for another class clear `F` and put its own in; a call's arguments are printed in stack order, already right where the listing's pushes
  mislead (the first boss's head turns by (0, y, y), Ys VI's by (y, 0, 0)).
- What the second boss's first build had wrong, all in the reading: `D3DXMatrixRotationZ` for `Y` (the import thunks 0x544ec2 / 0x544ece lie side by side: `objdump -p` names the slot),
  a slot rewritten between two inlined `fx_spawn`s (`&L3c` printed without its values = look at the stores before it), `0.020000001f` typed as 0.02f (copy `symdis`'s literals as they are),
  `% 50` for `% 32`. `phi st0: A | B` is in the order the paths arrive, not `? :`: read the jump (the second boss's 0.9 / 0). The draws skip a body at alpha <= 0.12 (boss 2), < 0.01 (boss 3).
- **GoBoss3** (`yboss3`): two bodies: two controllers (+0x180, +0x220), alphas, motions (+0x2E0), script queues (+0x2EC, +0x334), chains (+0x49C); the second's place +0x410, its yaw matrix
  +0x450, angle +0x2D4. Its helpers have rows (`_seq`, `_paced`, `_touch`, `_ahead`); its update is `boss3u.c`.
- **The third boss's AI (`ysf/boss3a.c`, 35 KB) is a function an act**: `act` (+0x384, 13 .. 26, its time `t`, `step`) for the first body, `act2` (+0x3D4, 0 .. 12, `t2`) for the second; then each
  motion's end, `act2_next`, `act_next` (dice of 200 by distance and HP). `n` (+0x390) serves both. It took one build and one fix.
- Reading a function that large: `briefs/bd2.py` (`symdis` + every store to a stack slot a later block reads, + the tables built on the stack) — plain `symdis.py` drops both: a flag that ends a state (`mov byte [esp+2F], 1`)
  is invisible in it. After an x87 depth it got wrong it names 0.0 `0.25f`, `0.015f`, `F5_…`: look at the `fldz`. A setcc before a `jmp` into a shared tail has a constant of its own a path: read each `cmp`.
- `(n % 15)` printed as an argument after `if (n % 15) != 0 goto` is 0 (effect 215's side): list the calls whose `side` push is a register. The thinned shadow (296 of 20,227) and 2,807 altered calls missed it; `--every 7` found it.
- Blocks behind three fields at once (act 21 + step 2 + `n` = 34) the altered calls do not find by chance: a scratch copy of `perturb.py` whose `S` lines keep only the act's sites, column 9 = 12 and
  the wanted values as `eHEX` (`e15` for +0x384, `e2` for +0x398, `e22 e2c e44 ..` for +0x390) reached the whole barrage in 72 s. Started without `pb` the play ends on another hash (no `glyph_*` in its
  RESULT line), the same one whatever the attempts did. A `poke` in a trace reaches retail's .data only, not an object.
- **What a fight's play does not do, its probe does** (the third boss's update: 100 blocks behind the difficulty, two acts, the scene): an object's address is the same in every run (`FIRST: call 1 … ecx 200118b0`
  in a shadow's log; `--dump-at F,F` + `rhs.py` for its fields), so `probe.py cast NAME leg-19 9000 F:VA=V ..` puts `act`, `t`, `step`, HP there mid-fight (floats as dwords), the player's HP and 0x5c5648 / 0x5c5644
  (difficulty, rush) again every 20 frames: a death loads the save and puts them back. Hybrid of two such plays (Hard, Nightmare): under two minutes. Look at a counter in a dump that the act did run.
- A `.rdata` row read as bytes: start at its address, not at the line's (0x55c798 begins in the middle of `objdump`'s row): the one fault in 18 KB.
- **GoBoss4** (`yboss4`, 0x13684+ bytes; large heap, 0x300950f0 in `ta-bosses`): 512 rocks (GoMesh; +0x390, states +0xC50, matrices +0x2060, first turns +0xA060), 64 to come (+0x13060, +0x13470 by the clock +0x13574), the shaft
  (+0x1366C, 1 .. 4: the fall between the hands). `ta-bosses` fights it only above 75 % HP: poke HP (+0xD8), `wish` (+0xBD4), `close` (+0xBD0), `turns` (+0x135A0) for the rest. Its update (`boss4u.c`): motion 8's
  second sound comes from the node an earlier block of the same call left on the stack (`f_0037`, not its own `f_0017`; 0x499bf8 writes that slot in every call that gets there: no dead stack, no `dead_stack` line); in motion 16 the stones' effects run past their 64 matrices when the cue does, into `late_at`.
- **Every motion of a boss in one play** (the fourth's update: 15 motions x 3 difficulties, 3 laps, 6,000 frames, 4 minutes): the update takes the motion from `state` and the frame from the controller, so poke both: `state` = S,
  `ctl.t` = F - 3 (floats), `ctl.last` = `ctl.stop` = 2000.0, `ctl.flags` = 0, `cue` = 0, for each frame F at which the motion does something; between them leave 2 calls a frame. The script's commands are pokes of `q.on`.
  Pokes are dwords, aligned: two flag bytes go together. What was reached: a temporary `rh_log` in the port where `cue` changes, then `rhost.log` of the hybrid; the altered calls alone do not say what a play itself ran.
  `gxx_mirror` is 8 bytes longer than what a boss has: +0xC40 is its own field.
- **GoBoss5** (`yboss5`, `boss5.c` / `boss5u.c`; 0x200148c0 in `ta-bosses`, frames 49869 .. 53444): the 4 bytes more are a float at +0x220, its way's pace: the motion +0x224, the script's queue +0x22C, all
  behind `hud_hp` later; `boss.c`'s pieces up to there take it (`HEAD(o)`). An act (+0x29C, clock `t` +0x284, count `cue` +0x278) beside each motion; what comes next +0x2A4 (motion) / +0x2A8 (act), 255: drawn. The play wins in
  the first half: `half` 2 (HP < 50 %), the dark (act 19), the end only by probes. Poke `next_state`, `next_act`, `again` 0, `hold` 0 and the controller's flag (+0x200 = 1): it starts any act at that frame; HP to 0.5 only in half 2
  (in half 1 its second half starts over it). GoBoss7's constructor and mirrors lie in its range (`yboss7_new`, `yboss7_mirrors`, `_free`).
- `symdis.py`: a label **between** an addition and its store (`fstp` at 0x4a52a6) is entered from elsewhere with another value on the x87 stack: `pace = 0.3`, printed as `pace + 0.008`. A `goto` into the middle of a statement: read
  what lies on the stack there. A `goto` into the tail of a call (0x4a4236) brings its own arguments along: the shot's kind was another. Both seen by a probe or the altered calls, not by the filed play.
- **Shadow two functions, not a module**: `farm.py scen NAMES --ed ysf "--extra=--hook shadow:NAME@3,shadow:NAME2@3 --stall-wall 900000"`, then `DIVERGE` / `hook-result shadow` in each `rhost.log`: 100 s for eight plays; `pb shadow boss --every 1`
  compares boss 4's rocks too (0.8 M calls) and does not end. `tools/job stop` leaves the farm's processes running: end your own there by PID (`farm.py sh`).
- What the plays and probes together never enter: `farm.py scen .. --coverage FILE` takes any instruction's address, not only functions': every jump target of a big function in a file, `sort -u` over the runs.
- **GoBoss7** (`yboss7`; `boss7.c`, its AI `boss7a.c`, its update `boss7u.c`): three bodies (itself, two hands): 6 models +0x160, controllers +0x180, motions +0x370, script queues +0x380, `act` / `step`
  +0x468, two ways to a place (`yboss7_way` +0x4C4, the hands' +0x590), six orbs on its nodes (+0x5C4 .. +0x741), volumes +0x744 / +0x7C8 / +0x7D4, 35 parts +0x830 (outside the rush, 0x5c5664 != 5 and 0x5c570c <= 0, DEF
  999 and no +0x13C: not `yboss_part`), 16 flame images +0x8EC, two mirrors +0xA00 / +0xA50. Every `goto` out of the AI's acts ends in one call of 0x4b0b60 (`yboss7_next`: a motion over, the next one).
- **A set-up whose shadow differs in heap pointers only** (N x 3 of them: a part's block at +0xC8, +0x138, +0x178) allocated another *size* before: part 11 has 4 volumes, this page said 2. It is no host effect: every
  other function was clean at every call (`@1`) and the hybrid was not; `hookbisect.py` with the new functions' names found it in 9 minutes.
- **The seventh boss's acts in one play** (`probe.py cast`, `ta-bosses`, boss 0x200183b0, set up at frame 54009; drop the trace's keys after 54250, they restart the fight): max HP 10,000; `hurt` (+0x464) = 2 every 10 frames opens it
  (act 0 step 1) and ends step 4; HP 6,000 = act 1; `taken` (+0x9AC) = 700 ends the hands' step 2; HP 900 = act 2; the hole by itself on Easy / Normal, `unk_9d4` = 1 on the difficulty 0; HP 0. The set-up outside the rush: 0x5c570c = 0 at 54000 .. 54030.
- **A few functions at every call**: `farm.py scen PLAY --ed ysf "--extra=--hook shadow:F@1,shadow:G@1 --stall-wall 900000" --fetch rhost.log`, then `grep 'DIVERGE\|hook-result'` (20,000 calls of the seventh boss: 8
  minutes); `pb shadow boss --every 7` compares every boss of the play and takes an hour.
- `xx_dust` (Ys VI's C, image 458) is `yxx_dust`; 0x4e9d40 is `gxx17.c` `xx_scorch` and 0x4e95f0 `xx_floor_setup` (equal code): whoever ports xx1 brings them in, then `g_yboss_calls.mark2` goes.
- `boss_script_cmd` keeps EDX = n and EAX = the boss, the queue and the command on the stack: `rows` prints the registers first.
- **Sub 17's set-up (`ysf/xx2.c`)**: the block is Ys VI's `gxx_proj` and five dwords (`yxx_proj`: the side, the homing's target, the start height, the light). GoXx past its volume lies 8 bytes
  later than `gxx.h` says (`hit_next` +0x138, `atk_add` +0x13C; DEF +0xE8): go through `gplayer`'s fields. Boss parts by pool: BOSS1 +0x2D8 x 4, BOSS2 +0x31C x 2, BOSS3 +0x554 x 6, BOSS4 +0x2D4 x 4,
  BOSS5 +0x360 x 4, BOSS7 +0x830 x 35, BOSS8 +0x2D0.
- The camp menu is Ys VI's `rmenu.c` / `gmlist.c` / `gmitem.c`, each page an object at a fixed address: **`ysf/menu.h` names them all** (`g_ym.*`). Whole since 2026-12-23: the draws (`mendraw.c`, `shpdraw.c`),
  the opening, the set-ups and the static constructors (`menreset.c`), the input and the updates (`menstep.c`; its head lists the menu's states 0 .. 22), the shop (`shpstep.c`, its states 0 .. 5).
  Another page of that kind (the title's): `menkit.h` (`under`, `picked`, `fades`, `step`, ..) is what they are written with.
- The light over all keeps its state in 0x590980 for the camp menu and in 0x590984 for the shop: same code, one dword apart (`rm_menu_frame`'s `cur`): every other function of the shop was clean at the first build.
- `chanreset.py` prints a rectangle with its size in the anchors (`anc(80, 32)`, the shop's command rows): retail's own slip, written as it is.
- **xx1, first batch** (`ports/xx1.json`): the ground decals and their triangles, blood, drip, footprint, scorch, splash, the dropped items, the sparkle, `mat_axis_angle`: the bodies are `gxxnew.c`'s, `gxx17.c`'s,
  `gscr_xx.c`'s, opened by moving the `#ifndef` pairs; what has fewer arguments in Felghana goes through `ysf/xx1.c`. `g_gxx` (`gxx.c`'s inputs) is bound.
  Gates still on `xx_items` / `xx_pickups` / `yxx_blood` though their callee is ported (they run it through the hook): `script`'s items1 .. 3, `motion`'s fx_a / fx_b, `scrcmd2`'s and `aistep`'s pickups, `enemy`'s blood:
  the members' types differ. Next: the ones named below as equal (open `gxx2.c`, `gxx21.c`), then 0x4e3810 (the items' update, 5.8 KB; `gxx.c` `xx_item_update` is its half).
- **GoXx's subs have Ys VI's numbers up to 28** (the dispatcher 0x4f2c70; Ys VI's table `gdispatch.c` `s_xx_subs`): look a "none" up by its sub, not by the matcher (0x4e2b80 is `xx_drift_update`, not the puff's; the puff's is
  0x4edb80). 0x21 = `xx_aura_update` (29 there), 0x23 = the plunge (31). Felghana's own: 6 (0x4eb0e0, the marker), 0x1d .. 0x20, 0x22, 0x24, 0x25. `tools/port/sigdiff.py FVA:VIVA ..` prints what constants, offsets, globals and callees
  only one of the two has: empty = the C is Ys VI's as it is (24 functions so, no divergence at the first build). `sigdiff` equal still is no proof: read every call site's
  *missing* moves too (0x4f5810 is Ys VI's `xx_aim_update` but for one copy: the mark does not follow its object; the shadow of leg-03, the first boss's lightning, named it).
- **xx1 / xx2, third batch** (`ysf/xx3.c` = Felghana's own: marker 6, spring 18, mists 29 .. 32, the pictures' set-up; the rest opened in `gxx2.c`, `gxx21.c`, `gbolt.c`, `glocus.c`, `gmisc.c`, `gscr_xx.c`, `gxx.c`).
  `gxx.h`'s fields from the DEF on now have Felghana's offsets. Its sub 30 (Ys VI) is 34, 31 is 35, 29 is 33. The rest of xx1 is in the fourth batch below.
- **A GoXx sub no play has is proven by poking a live one** (`probe.py cast NAME leg-08 5100 F:VA=V ..`): leg-08's spring 0x302b1740 and light 0x302b19a0 live from before frame 3000 to its end; write the sub's fields
  (+0x160 ..), the position, then the dword +0x10 = `sub << 16 | 0x13`. An owner = the player 0x300030e0, a channel = his + 0x8b0, a quad = the object's own +0x1f0. Thirteen subs in one play of 25 seconds, then `pb perturb` over it.
- **xx1 whole, the dispatcher (fourth batch, `ysf/xx4.c`)**: the items' update is `gxx.c`'s with a pickup of its own; the homing shots `gxx2.c`'s with a second kind (`aimed`, +0x1C0: the third boss's; the dword
  `unk_494` of GoBoss3 is its tally), the maker `yxx_homing_shots`; subs 36 (floes), 37 (`yxx_cue_update`: 17 timed commands of the scripts), the picture's draw, the destructor, subs 14 .. 16's updates.
  The projectile and the banner: the next entry. The spinning shot's set-up 0x501170 came with the seventh boss.
  `symdis.py` lists a switch's *sound or colour* only in the `phi` behind it: read that line for each case (the boosts' sounds 7, 13, 14 were missed so; the end state named it: two 3D voices, `4e6e6b28` = their default range).
- **The projectile whole (`ysf/xx5.c`, `ports/xx5.json`)**: 40 behaviours (`gxx_proj.b`), Ys VI's 23 under other numbers (`xx5.h` has the table). What the two share is `gxx17.c`'s: its statics are `G17`
  (`static` in Ys VI, a `g17_` name here through `ysf/proj17.h`, which only those two files include), the differing constants `G17_*` macros. Three of those constants the reading missed, the plays named: the dust's image
  (458, `yxx_dust`'s: a texture pointer in the new GoXx's +0x160), the behaviour of the burst's sixteen shots (22), the ripples' height (4.8). Look at every literal of a body you open, ids of images and of behaviours too.
- A jump into the middle of another case's test: `cmp eax, 32h; jmp 4fdb84` lands on that case's `jb`, `symdis.py` prints the other case's constant (90 for 50). List the targets that lie behind a `cmp` before you believe a shared tail.
- **Every behaviour of the projectile in 25 seconds** (as the subs above): leg-08's spring 0x302b1740 made a sub-17 at frame 3000 (all fields, then + 0x10 = 0x110013), its effect one of the looping 0x300a9b60 + 0x1e0 i
  (+0x194 := 0x1ff0000), its owner the townsman 0x30003aa0. One behaviour a play, 300 frames: an effect that has ended frees the object, and what is made next in its place takes the pokes.
  With the seventh boss alive (34 .. 37): `ta-bosses`, frame 55002, his live shots 0x302b52a0, 0x302bc240, 0x302be5e0, 0x302b4200 (keep their effects), the ball's owner his part 0x302c1a20, homing (f18 = 6.28, i17 = 1).
  Dumps of the pure plays show the ball struck by the player, by the boss, and the tenth stroke's blow. Altered calls do not get there: their sampled calls lie before his fight, and 36 without him faults in retail.
- `g_imgtex` lies one image further on for the flare (38, Ys VI 37): `IMGTEX_FLARE` in `rgoxx.h`; the fan's puffs 29.
- IDA prints `NAN` for **any** NaN pattern stored as a dword: 0xffffffff *and* 0xff808080 (a dimmed row). Look at the `mov` before writing WHITE. `off_559AAC` with `v1[i]` is the table itself, not a pointer to one.
- An update that takes the input slot by value: `"args": [], "nstk": 14, "call": "f(*(const ginput *)&f->a[0], (int32_t *)f->a[13])"`. A gate to such a function fails in `P check` when it reads fewer dwords than
  it pops (0x4d6290): port the callee. `portreg` cannot read a member `T (*name)[2]`: typedef the row.
- **A page's set-up = constant stores: do not read them, run them**: `tools/port/chanreset.py` (its docstring) prints each channel's rectangle, uv, sprite, colours. Read the pseudocode for the conditions
  only (arguments, tables, `count`). 18 functions, 16 KB, no divergence at the first build.
- **A play that differs only in one build, its functions' shadows clean**: the port reads its own uninitialized stack where retail reads its (quirk 107: a ray that hit nothing, its `kind`). Find
  it: `tools/port/hookbisect.py PLAY FRAMES [NAMES]` (which function), `tools/port/firstdiff.py PLAY LAST NAME` (which frame), then `--dump-at` both + `rhost.py diff`, `--watch-write ADDR@FRAME-1` → the port's `eip`
  → `build/rhost-ysf/rhost.map`. Give the field a fixed value; never move locals about until it passes.

- **Three cheap nets before reading** (each needs `blocks.py map`): `tools/port/consts.py [RE]` = floats, immediates, strings, callees of never-entered blocks the compiled port has nowhere (`--off`: field offsets): 145
  lines for the whole game, most of them divisions and masks; `tools/port/twindiff.py [RE]` = where a shared C function differs from its Ys VI twin there. Every image index is another in Felghana: `g_imgtex[371]` was 427.
- A `jmp` out of one case into the middle of another's test (0x42de52): the C had the two cases as one, with the whole test. Look at where the jump lands, not at which block it joins.
- **A script command no play runs**: a script's code lies at the same heap address in every run: `--dump-at`, look for an instruction with as many operands (`0x02000000 | funcid << 12 | dwords`), poke the funcid:
  `probe.py cast s9 newgame-boot 7000 1500:20d9b9f4=34652164` turns `ysa_place` (130) into sub 9 (268) at frame 2961; + 4 is its first operand.
- Two constraints at once in altered calls (a kind in EDX *and* a global): a copy of `perturb.Dict.sites` that returns only `S` lines of those sites (`S VA 4 r 2 8 1 0 12 e47 e48` = register EDX at the entry, `e` = that very value).

### What of the exe is not ours (2026-12-23)

The exe's code: 2,617 functions in `functions_ida.tsv` (1,316,873 bytes) + what IDA has no function for (199 stretches: 103 of them jump tables, the exception handlers' funclets, ~100 initializers / teardowns / callbacks).
Rows + `YSF_` citations cover 2,070 of the 2,617; the other 547 (85,334 bytes):

| what | functions, bytes | who reaches it | port |
|---|---|---|---|
| 0x506ef0 0x507190 SSTP's send | 2, 956 | `yreport_error`: a failure's text with `SSTPEnable` = 1 and a "ghost" running | **open**: `ysf-sa` |
| 0x50ccf0 0x42cf10 0x52ef07 0x52ef3f 0x52eeb8 0x52eed5 0x52eee0 0x52ef77 string / vector too long, out of range | 8, 442 | a length past 2^30, an index past the end: `std::length_error` thrown, no `RuntimeError`: ends in WinMain's `catch (...)` | no (the gates `too_long`, `*_xlen`, `*_xran`: `ysf-sa`) |
| 0x544f10 .. 0x544ff0 `_com_issue_error` | 5, 259 | the movie's smart pointers: an interface refused with anything but `E_NOINTERFACE` | no: a throw as above |
| 0x506340 .. 0x506a80 Steam's leaderboards | 16, 1,634 | seven callers, each behind `0x595340` != 0 (0x421ed7, 0x4df884, 0x4dfa53, 0x4e0bbb, 0x4e2357, 0x4e23d9, 0x4f27e6), which only 0x4078bc sets, Steam present | Steam only |
| 0x5060a0 their object's constructor; 0x4059b0 0x405bc0 0x405be0 0x4bf3d0 0x4bf410 Steam's interfaces by version | 1, 662 + 5 outside the table | 0x4078ac, Steam present | Steam only |
| 0x5022a0 0x5023a0 0x502470 0x5026c0 0x502800 a statistic, an achievement set / asked | 5, 1,235 | the 17 `yach_*` past their first test (both flags 0: back) | Steam / Galaxy only (PORT-DEBT platform-glue) |
| 0x501970 .. 0x505690 Galaxy's listeners, their handlers | 63, 6,427 | 0x5045c0 from the start-up (0x407970: `galaxy_on`) and Galaxy's own calls | Galaxy only |
| 0x5019a0 0x5019c0 0x5019e0 0x5056f0 .. 0x506080 a string stream for them | 11, 4,687 | the two lines above | with them |
| 24 of 5 bytes (0x40ce40 .. 0x4bf430) | 24, 120 | `jmp` to a pool's free, for the unwinder | targets ported; C has no unwinder |
| 0x40ce00 | 1, 4 | GoBase's class byte (24 vtables) | the C reads the byte |
| 0x401cb0 0x40a170 | 2, 20 | the CRT's (`_RTC_NumErrors`, an exception's `what`) | no |
| 0x480980 0x486fc0 | 2, 39 | `anim_ctl_reset` for array constructors; `sqrt` of a float through `_CIsqrt` (no caller) | the C calls the first in a loop |
| 0x51f610 0x51f630 0x51f6a0 0x51f6d0 | 4, 140 | SSE `sqrt`, `1 / sqrt`, their first-call dispatch: only through 0x57c708 / 0x57c70c, which nobody but they reads | dead code |
| import thunks (0x52ef94, 0x52ef9a, 0x544e62 .. 0x544f0a: D3DX9, DirectSound, DirectInput, Imm, dbghelp) | 31, 186 | everybody | the port imports the same functions |
| the C runtime | 372, 68,523 | below | below |

- **The C runtime's rest** (FLIRT's names; `docs/findings/msvc-crt.md` for the same library in Ys VI): `crt.json` + `crtx.json` have every one a play or a port calls with state behind it; helpers of those are inlined in their C (`_setlocale_nolock`,
  `_output_l`, `_doexit` ..). Left: what gcc / mingw brings itself (`_ftol2_sse`, 64-bit division, `_alloca_probe`, the /GS check, `atan2`, `acos`, `atan`, `fmod`, `sqrt`, `ceil`, `floor`, `strncpy`, `strtok`, `qsort`), the V6 small-block
  heap (never chosen), C++'s exception machinery (`rterror.c` does app_main's catch), `_invalid_parameter` / `terminate` paths, Galaxy's and Steam's delay loader (0x52ec70, 573 bytes, tables 0x575f30 / 0x575f50).
- **Outside IDA's table** (found by a walk over every byte no function covers): the 12 menus' constructors 0x4c59e0 .. 0x4dcb30, 0x419400, 0x50a4d0, the teardowns 0x54ea90 .. 0x550730: rows or citations (`statics.json`). 0x50e390 (the input slot
  cleared) is a tail of `GoWndText`'s update: inlined there. 0x4213d0 (`ret`): the save dialog's OK and enemy state 2, a callback. The destructors 0x401c80, 0x401d60, 0x409820 .. 0x529a10 only the exception handlers' funclets jump to.
- **By address, not by name:** every bind, gate and `init` of `ports/*.json` that names code without a row: SSTP, the leaderboards, the throws above, 0x4213d0; every function pointer in `.data` / `.rdata` to code without a row: Galaxy's and
  Steam's vtables, the CRT's, 0x40ce00, the dead pair. A build without retail's code has nothing else of it to call. The proof is the standalone's (INT3 over the code, the audit), not this walk's.
- **Without a port a player can reach without Steam: SSTP's send only.** A crash (an access violation) ends the process by itself instead of silently through WinMain's `catch (...)` (PORT-DEBT se-translator-ysf).

### The start-up, a throw, the speed

- `ysf/appmain.c`: WinMain, app_main (its registration on retail's own slot, entry ESP - 0x10; `hooks.c` `rt_slot`, `rt_save`), the crash translator. The port's frames pass retail's ESP down (`yapp_init(err, esp - 0x234)`).
  A local with a destructor in a port frame a throw may cross: `rt_unwind_push` / `_pop` where retail's state changes (`yapp_init`).
- A throw at boot, two plays not filed (`pb hybrid` calls a MessageBox trouble): `tmp-NAME/trace.jsonl` = Ys VI's `error-bgmdef` / `error-cmdline` with `"edition": "ysf"` and Felghana's exe in the command line; `farm.py scen
  tmp-NAME --ed ysf`, the same with `"--extra=--hook replace:*"`: equal ends, `rt catch: app_main caught a RuntimeError` in `rhost.log`.
- **Speed** (`leg-29`, alone on 1 of the farm's threads, headless, 24,257 frames): pure 1,330 frames a second (0.75 ms), hybrid 623 (1.6 ms). 63 % of the hybrid's time is the bench: `zero_dead` (`rh_scrub_gate`: the dead stack
  zeroed at each of ~310 gate calls a frame); without it ~0.6 ms. No port function stands out: `vec3_normalize` 1.8 %, `particle_step` 1.5 %, `zi_fast` 1.3 %, `cbox_ends_in` 0.8 %. How: `nix shell nixpkgs#perf -c perf record -p PID` on the
  farm, `perf script -F ip`, the addresses against `nm` of `build/rhost-ysf/rhost.exe`.

## 8. Not yours

Other areas' JSON and `src/ysf/` files; `tools/port/`, `tools/rhost/ysf/*.c|py` (report a missing feature with the case); `tools/rhost/*.c`; `tests/scenarios-ysf`; Ys VI's glue
(`tools/rhost/rh_*.inc`), `docs/port-ledger*.md` (derived); other agents' farm checkouts. No Windows box, no wine or build on maximus.
