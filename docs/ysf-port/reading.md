# Traps: reading the exe (symdis, x87 code, constants, matching)

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- Felghana is link-time compiled: arguments and results in any register, callers keep live values in ecx / edx across calls that do not touch them. The glue preserves everything but the declared result; so declare all of it.
- The twins' names in IDA (`rt_format_507B10`) are carried-over leads with a score, not facts.
- **Constants: take the bytes** (`peek.py --exe …/ysf_win_dx9.exe -t f64`). IDA prints 16 digits: `0.3333399891853333` is the next double after retail's
  `(double)0.33334f` — one ulp in 48 floats. Write `0x1.555714p-2`.
- `twin none` in `pb modules` often is a twin the matcher missed (inlined parts, folded arguments): 0x521210 / 0x521300 / 0x513540 / 0x51c1d0 have their C in
  `src/`. Compare with what the Ys VI caller calls before writing anything new.
- `pairs.txt` counts register renames as differences in LTCG code: `far` with a small body is often the same C.
- IDA's `0FFFFFFFh` has seven F's: count them (the radial blur's centre colour, 0x0fffffff, Ys VI 0xffffffff).
- **`twin none` = search before writing**: of model's and collide's 28 "none" functions 26 had their C in Ys VI's files (the whole sweep in `gcast.c`; `ang_turn`, `random_bits`,
  `crc32_of`). Search by constant, by what it calls, by its place between ported neighbours (the linker kept the order). The matcher's pick can be the sibling: 0x5269e0 is `cnode_ray`, not `cnode_sweep`.
- A run that ends early with `reason=game-exit` and no error: look at the last new function called. `col_load`'s path is ECX and its object on the stack: the load failed, the game quit.
- `fst a; fstp b; fstp c` of one constant: the third store takes what lay *under* it (0x47c13a: a "white" of 255, 255, 0). Count the pops.
- `rep movsd` in a leaf that takes one register: see which of ESI / EDI it becomes before naming it a read (0x41de80 writes the input slot).
- `symdis.py` prints a store before the test that reads it: `x = (x - 1)`, then `if x != 1` is a test for 0 (`add [x], -1; jne`). `ai_attack` takes a seventh number in ECX (its contact mode;
  state 48: 2): shadow of one play named it, the hybrid did not. Sister states (14 / 54, 9 / 56): diff their `symdis.py` outputs with the labels stripped, port the difference.
- `symdis.py` more: a comparison whose jump is shared by several cases (`jmp` to a common `jbe`) shows only the first case's constant (state 84: 2, 8, 10 shots by the attack); `(-(X) & 50)` after `neg; sbb` is
  `X ? 50 : 0`; a `cdq; sub; sar` prints as a second subtraction of the wrong register: it is a signed / 2. A test that leaves a loop (`test al, al; jz`) leaves it on **no** hit: read which way.
- An argument's stack slot is reused: `[esp+0x54]` was the third argument until 0x45b1d1, then a count. `symdis.py` shows it in a `phi` as `L-c: 3 | edx`: a name `L-n` in a phi is no longer the argument.
- `symdis.py`'s field names are GoActor's: for another class clear `F` and put its own in; a call's arguments are printed in stack order, already right where the listing's pushes
  mislead (the first boss's head turns by (0, y, y), Ys VI's by (y, 0, 0)).
- Reading a function that large: `briefs/bd2.py` (`symdis` + every store to a stack slot a later block reads, + the tables built on the stack) — plain `symdis.py` drops both: a flag that ends a state (`mov byte [esp+2F], 1`)
  is invisible in it. After an x87 depth it got wrong it names 0.0 `0.25f`, `0.015f`, `F5_…`: look at the `fldz`. A setcc before a `jmp` into a shared tail has a constant of its own a path: read each `cmp`.
- `(n % 15)` printed as an argument after `if (n % 15) != 0 goto` is 0 (effect 215's side): list the calls whose `side` push is a register. The thinned shadow (296 of 20,227) and 2,807 altered calls missed it; `--every 7` found it.
- A jump into the middle of another case's test: `cmp eax, 32h; jmp 4fdb84` lands on that case's `jb`, `symdis.py` prints the other case's constant (90 for 50). List the targets that lie behind a `cmp` before you believe a shared tail.
- IDA prints `NAN` for **any** NaN pattern stored as a dword: 0xffffffff *and* 0xff808080 (a dimmed row). Look at the `mov` before writing WHITE. `off_559AAC` with `v1[i]` is the table itself, not a pointer to one.
- A `jmp` out of one case into the middle of another's test (0x42de52): the C had the two cases as one, with the whole test. Look at where the jump lands, not at which block it joins.
