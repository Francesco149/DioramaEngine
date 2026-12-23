# Constant folding vs the x87 control word

> Checked 2026-12-23: every retail instruction and constant cited; open: gcc's side and the counts (the check was not re-run).

Retail runs under cw 007f: every `+ - * /` and `fsqrt` rounds to 24 bits. gcc folds a constant operation in the type's own
precision (53 / 64 bits). Where a port expression has two operands gcc knows — literals, or a count / flag value known after a
branch, inlining, unrolling — the fold can differ from what retail computes. First seen: Ernst's 9-ring (2a6b362). Audit closed
2026-12-22: 180 port files, 3060 functions; **one more real defect** (`hurt_actor`), 0 folds left.

## What gcc folds (15.2.0, measured with small functions)

| expression | plain `-O2` | `-frounding-math` | strict |
|---|---|---|---|
| inexact `/ * + -` (`2π / 9`), also after `if (n == 9)` | folded | run time | run time |
| exact in 64 bits, not in 24 (`180 * DEG`, `i * 0.1f` peeled, `0.1f * 3` in a compare) | folded | **folded** | run time |
| `sqrt` of a constant, inexact | folded | run time | run time |
| `__builtin_powi` of constants | folded | folded | folded (not used in `src/`) |
| int → float, double → float of a constant | folded | conversion kept for double → float | same |
| `x - 0.0` | `x` | run time | run time |
| `x * 1.0`, `x / 1.0`, `x * -1.0` | `x`, `x`, `fchs` | the same | the same |
| a comparison decided from a value range | 53 / 64-bit bounds | one 64-bit ulp wider | bounds rounded outwards to 24 bits |

So `-frounding-math` alone is not enough: a `(double)(float)` constant has 24 significant bits, times a small integer it is exact in
64. Strict = `-frounding-math` + `tools/ci/x87fold/strict.c`, an `LD_PRELOAD` for cc1: `real_arithmetic` (tree and RTL folding) reports
"inexact" whenever the exact result needs more than 24 bits, `frange_arithmetic` rounds its bounds outwards to 24. Conversions of
one constant need no guard: `fld qword; fstp dword` rounds once to nearest under any precision, as the fold does.

## The check

`python3 tools/ci/x87_fold_check.py [-v] [FILE..]` (in `build_all.sh`, ~30 s on 12 threads): every port file of `build.sh` compiled as
built and strict, assembly compared per function (pool constants by content). A function that differs holds a fold. A self-test runs
first (`x87fold/selftest.c`: 5 folds that must be found, 4 functions that must not), so a cc1 the preload no longer fits fails
loudly. Resolve a hit: read retail's disassembly; run time there → wrap an operand in `x87_rt()` (`src/gmath.h`, an opaque
operand); folded there → write retail's `.rdata` bit pattern as the literal.

Negative tests (one fix undone in a copy of the file, `-v`):
- `ldeg` of 2a6b362 (`180 * DEG`): FAIL, `enemy_ai61`, `mult_expr … exact>24`.
- `ln` of 2a6b362 (`2π / 9`): FAIL without `-frounding-math` in the build; with it gcc no longer folds, so there is no bug to find.
- `arc` of `hurt_actor`: FAIL.

`-frounding-math` is now in `PORT_FLAGS` and `src/Makefile`: after the fixes below the code of all 3060 functions is identical
with and without it (`--flags=-frounding-math`: 0 differ), so it changes no behaviour and costs nothing; it covers the inexact half for
new code. The check covers the rest.

Speed, leg-05a hybrid on the farm (same end state d31e85717c66a1a5 / eb4d9b8f53660168), before: 644, 630 fps; after: 698, 762 (host
shared, load ~10: the spread is noise, no slowdown seen).

## Candidates (all of them)

Single operation then stored as a float ("one op"): fold = RN24(exact) unless the 64-bit step rounds twice; each value computed
exactly. All retail forms are run time. All are run time in the port now.

| function (retail) | expression | retail | fold vs run time | verdict |
|---|---|---|---|---|
| `enemy_ai61` rings | `2π / n`, n = 9 (qword) | `fild; fdivr 0x52c0a0` | 0.6981317202 / 0.69813174 | fixed 2a6b362 |
| `enemy_ai61` rings | `deg * DEG`, deg = 180 (qword) | `fild; fmul 0x52c010` | differ | fixed 2a6b362 |
| `hurt_actor` 0046db80 | guard arc `150 or 360 * 0.5 * DEG > ad`, unstored | 0046df89 `fmul 0x52dab8`, 0046df8f `fmul 0x52c010`, `fcompp` | `0x1.4f1a6c38p+0` / `0x1.4f1a6cp+0`; `0x1.921fb51p+1` / `0x1.921fb6p+1` | **fixed** (150°: a hit at exactly `ad` = `0x1.4f1a6cp+0` was guarded, in retail it is not; 360°: no float lies between the two, no effect) |
| `hurt_actor` | `gold + 0.0` (int) | 0046e615 `fild`, 0046e628 `fadd 0x52d028` | one op | equal |
| `hurt_actor` | `hp - dmg`, dmg = 0 | 0046e4af `fisub` | x − 0, x a float | equal |
| `hurt_player` 0046e930 | `hp - dmg`, dmg = 0 | 0046ead6 `fisub` | x − 0, x a float | equal |
| `hud_draw` 004450b0 | `563 - (double)9.8f` | 00445540 `fsub 0x530ad0` | `0x1.14999ap+9` both | equal |
| `act_motion` 0044d380 | `accel * 0.75`, accel 0.135f / 0.0675f | 0044d8b3 `fmul 0x52f928` | `0x1.9eb854p-4`, `p-5` both | equal |
| `act_motion` | `1 - blend`, 0.35f / 0.12f / 0.05f | 0044d9f4 `fld1; fsubrp` | `0x1.4cccccp-1`, `0x1.c28f5cp-1`, `0x1.e66666p-1` both | equal |
| `pl_state` 00450ad0 | `accel * 0.3f` | 00451d30 `fmul 0x5311d8` | `0x1.4bc6aap-5`, `p-6` both | equal |
| `pl_state` | `1 - blend`, the same three | 00451f13 `fld1; fsubrp` | as above | equal |
| `enemy_stats` 0042f5e0 | `(lv - 1) / 59`, lv 48 / 47 / 26 | 0042f67e `fdiv 0x52fc08` | `0x1.97dd4ap-1`, `0x1.8f2fbap-1`, `0x1.b1e5f8p-2` both | equal |
| `head_pick` | `at2.y - 0.0` | `fsub 0x52d028` | x a float | equal |
| `xx_proj_update` | `at.x - 0.0`, `at.y - 0.0` | 004b1aca `fsub 0x52d028` | x a float | equal |
| `boss8_beams` 0048a1d0, `boss8_beam` 0048a720 | `to - from`, from.x = from.z = 0 | 0048a30d / 0048a329, 0048a7e6 / 0048a7fe `fsub` | x a float | equal |
| `boss8_update` 0048ce10 | `pos.x - 0`, `pos.z - 0` | 0048ce8e, 0048cea1 `fldz; fsub / fsubr` | x a float | equal |

`x * ±1.0`: gcc drops these under every flag, where retail's `fmul` would round a value wider than 24 bits (`fsin`, `fcos`, `fpatan`).
Listed once with a second hook (`real_onep` / `real_minus_onep` answer no, `-fdump-tree-optimized` read): no `* 1.0` / `/ 1.0` is
left in any function; `* -1.0` in `boss4_rocks`, `leap`, `boss8m_pose`, `xx_item_update` / `item_bounce`, every operand a float: equal.
Not in the check: a new `x * 1.0` on an `x87_fsin` result would need an eye (`neg1()` in `gactmove.c` / `gactidle.c` is the precedent).

## The reverse: constants

- Two constants meeting at run time in the port: only the rows above and the opaque `-1.0`s, all run time in retail.
- Constants stored through a volatile (`xf32(0x1.111112p-5 - 0.0)` in `boss4_rocks` and seven more): exact, equal.
- Every f32 / f64 constant in the port's code (1086 file / value pairs) occurs as a bit pattern in retail's image, none is an 80-bit
  pool constant. (Anywhere in the image: the per-function `.rdata` address is the citation at each literal.)

Not covered: the host's own C (`tools/rhost/*.c`), built without the port's flags.
