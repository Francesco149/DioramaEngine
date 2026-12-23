# rhost hooks — the port beside or instead of retail, on identical state

How a hook works and what to respect when adding one; altered calls; runs without retail code. Per function, what was measured when it was
ported: `docs/findings/rhost-hook-evidence.md`.

## Hooks — port functions vs retail on identical state (`--hook shadow:NAME[@N],replace:NAME`)

`rh_hooks.c` registry; port code is linked in with the port's own flags. A port function never
calls its own retail VA. Add one = `pre`/`post`/`rep` functions + a table row (with the bytes the
retail function pops) + `VERIFY_HOOKS` in `rhost.py`.

**Stack-neutral trampoline:** a hooked call site jumps to a stub that writes nothing below ESP,
switches to the hook stack (0x587f0000 down, inside the main stack reservation) for `pre`
(snapshots), then enters retail at the caller's exact ESP with only the return slot swapped for
the post stub; post puts the caller's return address back into the dead slot and runs `post` (the
port on the restored pre-state, compare, retail's outcome restored) on the hook stack. In
replace mode `rep` runs on the hook stack and the stub returns with the callee's pop count. So
shadows leave retail's stack byte-identical to a direct call. Hooks NEST: a stub entered while
ESP is already off retail's stack (the hook stack, a fiber's) stays there; one entered from
retail's stack switches to `g_hook_top` (HOOK_TOP, or just below the live port frames while a
port function is calling into retail); the single-slot globals are put back for the outer frame.

**Replace mode returns the caller's ECX / EDX (2026-10-15):** a replaced function hands back EAX (and
st0 for `fret`), EDX only when the port sets `r_edx`, and otherwise the ECX / EDX the caller passed. Retail
is built with whole-program optimization: callers keep live values in registers across calls to leaves
that never touch them — `0x41172b` loads a flag's group into EDX, calls `0x4107e0` and compares EDX after.
Before, replace returned EDX = 0 and ECX = the return address: town-shop-2 then placed one channel's UVs
differently (shadow saw nothing — the return value was right).

**Shadow mode returns retail's ECX (2026-10-15):** the post stub keeps EAX / ECX / EDX as retail's function
returned them (before, ECX came back as whatever the post handler left): `0x401120` reads its record through
ECX after calling `0x4010e0`, which leaves ECX alone — a shadow on `0x4010e0` crashed the replay at once.

**Entry hooks (2026-10-15):** a function reached only through pointers (a render task the flush calls by
register) has no call site to redirect; its row's `.entry = 1` makes replace mode also write a `jmp` to the
hook stub over its first instruction (the stack there is a call site's, so the stub is the same). Replace
only — shadow needs retail's body.

**d3dx9_43.dll is delay-loaded (2026-10-15):** a static import mapped it before `main()` reserved the fixed
ranges, and its ASLR base persists while any process maps it — once it sat at 0x66cb0000, inside the sound
pool. `build.sh` links a dlltool delay library; the DLL loads after the reservations.

**Retail call gates (2026-10-15):** a port function that calls retail code — an unported callee,
a draw callback — does it through a per-call-site pointer (e.g. `src/rflush.h` `g_rflush_calls`),
which rhost binds to a gate: the callee runs on retail's stack at the ESP retail's own call would
have (from the replaced function's entry ESP — the replace wrappers push it as a context — and
retail's frame layout at that site), after retail's dead stack below is zeroed. Every run zeroes
it at the same retail call sites too (`rh_scrub.c` scrub-before, pure runs included), so the
callee finds the same stack whether retail or the port made the call. Needed because retail
reads uninitialized stack and the system COM code it calls directly (the movie's DirectShow)
behaves by its stack: before gates, draw callbacks run under the port's flush on the hook stack
left stack-address halves in heap tables (quirk #14) and DirectShow allocated differently.
External calls (IAT, D3D) from the hook stack switch to the system stack like calls from
retail's stack; only calls already outside `[SYS_TOP, RETAIL_HI)` go direct.
A gate's ESP may come through a chain of port frames: the archive load `0x401540` (call site `0x401d09` in
`0x401cd0`) is gated from a replaced `0x401cd0` (context = its entry ESP) or from GoWndText's draw calling the
port's `ani_get` directly (context = the draw's entry ESP; `0x401cd0`'s entry = the draw's body ESP − 8, both its
call sites pushing one argument).

**No retail call gates from code the sound fiber runs (2026-11-28):** a hook entered on the sound fiber stays on the
fiber's stack (nesting rule above), so the port runs *below* retail's ESP there; a gate at retail's ESP would put the
callee on top of the port's live frames (seen: `0x4d5910`'s two virtual calls → eip 1 at boot). On the fiber, ported
callees are called directly (`rh_gaudio.inc`); an unported one needs a gate variant that switches stacks first.

**Uninit-fix (`rh_uninit.c`, OpenSummoners origin):** sites where retail copies uninitialized
bytes into state or the D3D stream are zeroed in every run (quirks #10, #14, #15, #65, #71; the corpus is
blessed with them; `--no-uninit-fix` = raw retail). Census recipe for the next one: per-100-frame
`--hash-every` pure vs hybrid → `--dump-at` both → `rhs.py` → `--watch-write VA@F` on a differing
dword → read the writer.

**`rhost.py hybrid`** = every scenario with ALL replaceable port functions (`REPLACE_HOOKS`) standing
in for retail; frame, RNG position, state hash and D3D stream must equal `expected.json`.

Hybrid (2026-10-14): `replace:` nnk_find + nnk_decrypt + pacer_init + pacer_measure +
pacer_substep over the boot → `state_sem` identical to pure retail (then `7640eeabe7087a7a`).
Port code reaches OS time through `src/sysapi.h` (`g_sys`), which the hooks rebind to rhost's
virtual clock.

## Perturbed calls — the port vs retail on states no play reaches (`rh_perturb.c`, `perturb.py`)

`python3 tools/rhost/perturb.py --run NAME|RE.. [--only FN,..] [--k 30] [--states 1] [--check]` (farm): pure retail plays, `--hook perturb:` on
every function with a `replace` hook, `--perturb FILE` (`perturb_in.txt`, written per run). `--show BATCH`: summary; `--add BATCH`: the blocks into
`$DIORAMA_EPHE/gaps/perturbed.tsv`, `blocks.py`'s class `perturbed`. Divergences with a reading: `perturb_verdicts.tsv`.

- **At a hook's entry** (calls 1, 10, 100, 1000, … of a function): savestate S (`rh_snap.c`, mid-call) + retail's stack, x87 image, SEH head, scrub depths, the
  port's and the glue's statics (between `rh_mark.c`'s marks). Then K attempts: S + changes → retail's body → outcome kept; S + the same changes →
  the row's `rep` → every tracked dword, the host variables (`px_fh` = the D3D stream), the caller's stack, eax / st0, popped bytes compared.
  Last S again; the real call goes on. **Gate of the mode itself:** the play ends with `expected.json`'s state and D3D stream (`perturb.py` says so per run).
- **First the walk** (2026-12-23): every site a trace passed × every constant its value is held against (`cmp` / `test` immediates, constants kept in
  registers, the numbers of a jump table; followed through register and stack copies, 14 blocks on): `e` = equality → the value, `i` = an order → value, ± 1,
  `x` bits set / cleared, `b` a bit field := value (an opcode inside a script word: `shr` / `and` before the `cmp`), `f` value and its neighbours; `@` = the
  comparison: a constant waits for a parent that gets there. Felghana: the registers a call comes with are walked too (`eax` = the kind). Each once per play, under the state that first reached the site; a change that enters a new block
  becomes a parent, traced, its new sites walked with it: pairs (kind == 13, then motion == 0x10A) come out of the control flow, not of luck. Known hole
  (f461168 taken out): before, 1 play of 3 after 15,000 attempts; now 3 of 3, the first at attempt 84. Then `--k` random attempts per state.
- **What changes at random:** one single-stepped run of retail's body records the state its own instructions read (no pointers off a pointer needed: the addresses
  are concrete); values from the constants each field is compared with (disassembly), ± 1, a neighbour field's, 0 / −1 / …; pointers only become 0.
  An attempt that enters a never-run block (INT3s) is kept as a parent, traced again and changed further.
- **Every way in** goes through a `jmp` at the entry; the covered bytes run from a copy (68 functions cannot take one: their call sites are redirected).
- **An attempt ends early** on a fault, a C++ throw, an import that would reach the host (`ABORT_IMPORTS`: file writes, windows, threads, COM …), Present / Reset,
  `rh_fatal`, 32 MB of new heap, or the watchdog thread (60 ms; only while EIP is in retail's, the glue's or the port's code). Retail ending early = not
  compared; only the port ending = divergence.
- **eax** is learnt on the play's own state (all, 16 bits, al, none); two NaNs are equal; `errno` is left out.
- **Wild writes** outlive a savestate: retail's code, .rdata, the thunks are read-only during such runs, guards stand behind its image, its stack and the
  device region. `--check` hashes everything tracked before and after each function (`NOT PUT BACK`).
- Never the state of a play: a divergence is a lead. Read which field changed and what values the code that writes it can produce.
- Speed: the savestates' copies stay read-only between attempts (`rh_snap_seal`; closing and opening them was 4/5 of the time): 135-170 attempts a second with
  4 runs. `#N` in a `D` line = the attempt. Felghana's summary names the functions never called and the blocks not reached.
- Memory: savestate slabs capped at 128 MB in this mode; a play that dies is run again without the function it died in.

## Standalone — no retail code (`--standalone`, `standalone-survey`; `rh_sa.c`, docs/plans/standalone.md)

OpenSummoners' recipe. **`--standalone`**: `retail_map(…, data_only)` copies the PE headers + `.rdata` `.data` `.rsrc`; `.text`
is 0xCC except a 5-byte `jmp` at the entry of every hook of the spec (replace mode only: `rhost.py standalone_hooks()` = the
hybrid set) — calls by address, vtables, the script tables and the port's retail call gates all land on a port through them.
The patches that edit retail code are off (cookie, cpuid, uninit-fix, scrub-before / -after, actor-shell check); the IAT and
the platform are as in every run. Sealed before the first instruction (image RW, never executable; `.text` RX; DEP asked) and
audited: `<run>\standalone_audit.txt` (ranges copied / `CODE-not-copied`, every thunk, int3 vs other bytes, no 16-byte window
of retail `.text` present, exec outside the code range, verdict). Any INT3 hit = `STANDALONE-HIT va= ret= caller= frame=`
(+ FATAL); `rhost.py corpus --check --standalone` resolves the names (functions_ida.tsv) — the gate. Last full pass: `tools/ci/standalone_gate.json`.
What the standalone needs beyond the thunks: (1) a gate whose target is a port goes through the target's thunk into its
entry hook (the same replace wrapper and context push as the hybrid) — every gate target needs a row; (2) the callback
VAs the CRT stores in `.data` stay retail's (`_exit` 0x4f6f4d, encoded at 0x56c080: a row lands it on the port), only the
ones handed to the OS (FLS / thread / locale-enum callbacks) are the ports' own; (3) the patches it skips (cpuid helper,
uninit-fix stubs) still take their room on the fixed stub page (`cpuid_install(1)`, `rh_uninit_install(1)`: zeros), so
GetProcAddress's fixed thunks — whose encoded addresses the CRT keeps in `.data` (0x5e7084..) — land where the hybrid's do
(the log line `stub page: top … before the hooks` must match the hybrid's). The hook spec (1,863 rows on 2026-12-23) passes the
Windows command line's 32 K: rhost.py writes a long `--hook` to `<run>\hooks_in.txt` and passes `--hook @FILE`.

`RHOST_DROP_HOOKS=a,b` (diagnostic) runs the standalone / survey without those rows — a fixed trap reproduced
(2026-11-29: `ini-retail` without the atof rows → "reached retail code at 004fbc08 … frame 0", the product's crash); the
gate record refuses it. The entry stubs' host code page is 256 KB (32 B a hook; 64 KB overflowed at the 2,041st hook, a
setup crash that came and went by run) and checked.

**`standalone-survey [--only RE] [SCEN..] [--survey-cap N]`** — the worklist in one pass (`--standalone-survey --funcs F`): retail's
whole image runs (a hybrid run: same hooks + the standalone's entry thunks), and every other IDA entry (`--funcs`: "va size")
traps; a hit is counted (first frame, caller kind, return address), its byte put back for one single-stepped instruction and
re-armed, up to the cap (default 1000 per function per run), then left off. Caller kinds: `gate` (a port's retail call gate),
`port` (host / port code calling a retail VA directly: `b_new_arr`, the entry), `retail` (only reached under unported retail
callers), `stub` (rhost thunk pages), `sys` / `dll` (a system DLL / the game's own wuvorbis / vorbisfile calling back — their
code is allowed in the standalone, owner 2026-11-28, and never trapped: only ys6_win_dx9.exe's). Every gate variant
(`RH_GATE_NOTE`) counts (target, host call site) in both modes → `gates.txt`. Per scenario kept in
`$DIORAMA_EPHE/standalone/runs/<scen>/`, aggregated over all kept → `$DIORAMA_EPHE/standalone/worklist.tsv` (va, name, size,
FLIRT lib, cited by src/ = a port without a hook row, caller kinds, entries, scenarios, first, a retail caller, a port caller
by host symbol) + `gates.tsv` (target, hooked?, host site, calls); `--aggregate-only` re-ranks without runs. Ranked: frontier
(entered from port code) first, then scenarios, then bytes. The traps' exception frames land below ESP on retail's stack (as
`coverage`'s): diagnostic, not parity (newgame-intro still ended = pure).
