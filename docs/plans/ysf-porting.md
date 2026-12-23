# Porting Felghana — the page for a porting agent

One area of the game → C in `src/`, a registry file, proof against retail. Decisions behind this: `felghana.md`. Exact or fail; the disassembly decides.
Every area has its first port (2026-12-23; `docs/port-ledger-ysf.md`): the order below is how it was done, the rest how to change or add.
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
retail and the port on a play's states with one to a few dwords changed, every constant the code compares with walked first (`tools/rhost/HOOKS.md` §Perturbed calls).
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

## 7. About to do X: read Y

Traps and notes, by task: `docs/ysf-port/`. Read the three first lines of the table before the first area; search all with `grep -rn … docs/ysf-port/`.

| about to | read |
|---|---|
| write a registry row, gate, bind, table; bring a Ys VI file into the build | `../ysf-port/traps-registry.md` |
| read the disassembly / `symdis.py` output, copy a constant, look for a twin | `../ysf-port/reading.md` |
| chase a `DIVERGE`, a hybrid that differs, a crash; x87, dead stack, the tools | `../ysf-port/traps-proof.md` |
| touch a structure, an offset, a global (player, actor, mesh, interpreter, pools) | `../ysf-port/layouts.md` |
| reach code no play runs: probe play, poke, altered calls, one function's shadow, coverage; speed | `../ysf-port/probes.md` |
| work on an enemy or its AI | `../ysf-port/enemy-notes.md` |
| work on a boss | `../ysf-port/boss-notes.md` |
| work on effects, shots, particles (xx1, xx2, xx5) | `../ysf-port/effects-notes.md` |
| work on the camp menu, shop, title, windows, anything off 4:3 | `../ysf-port/menu-notes.md` |
| ask what of the exe has no port and why; the start-up, a throw | `../ysf-port/not-ours.md` |

## 8. Not yours

Other areas' JSON and `src/ysf/` files; `tools/port/`, `tools/rhost/ysf/*.c|py` (report a missing feature with the case); `tools/rhost/*.c`; `tests/scenarios-ysf`; Ys VI's glue
(`tools/rhost/rh_*.inc`), `docs/port-ledger*.md` (derived); other agents' farm checkouts. No Windows box, no wine or build on maximus.
