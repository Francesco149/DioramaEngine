#!/usr/bin/env python3
"""twindiff.py — where a shared C function's Felghana code differs from its Ys VI twin in blocks no play enters: the C was opened for both games, so each line must be a
DE_GAME_YSF branch, a header's offset or an error (needs `blocks.py map`).

  tools/cap python3 tools/port/twindiff.py [RE] [--all]        RE on the Felghana VA / name / file; --all: every block

A line: Felghana's VA  mnemonic  Ys VI's operand > Felghana's: immediates, float constants by value, field offsets, callees that are no twins; `new` = instructions with no
counterpart. Pairs from the C's own comments (FUN_00x / YSF_00y). An offset pair that entered code has too is taken as known and only counted."""
import collections
import glob
import importlib.util
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools", "xgame"))
import pair                                                            # noqa: E402
import xlib                                                            # noqa: E402

_s = importlib.util.spec_from_file_location("pblocks", os.path.join(HERE, "blocks.py"))
pb = importlib.util.module_from_spec(_s)
_s.loader.exec_module(pb)


def main():
    a = [x for x in sys.argv[1:] if x[0] != "-"]
    every = "--all" in sys.argv
    P = pair.Pair()
    twin = {}
    for f in glob.glob(os.path.join(ROOT, "src", "*.c")):
        for m in re.finditer(r"FUN_00([0-9a-f]{6}) / YSF_00([0-9a-f]{6})", open(f, encoding="utf-8").read()):
            twin[int(m[2], 16)] = (int(m[1], 16), os.path.basename(f))
    for y, (x, _) in twin.items():
        P.fn[y] = x
    rows = {int(r[0], 16): r for r in pb.rows()}
    ty = lambda i: xlib.token(i)

    def val(exe, o, m):
        v = o.mem.disp & 0xFFFFFFFF
        ro = exe.data_lo <= v < next(s for s in exe.secs if s[0] == ".data")[1]
        if ro and m[0] == "f" and o.size in (4, 8):
            return "%.9g" % struct.unpack("<f" if o.size == 4 else "<d", exe.bytes(v, o.size))[0]
        return None
    known, out = collections.Counter(), []
    for f in sorted(twin):
        if f not in rows or f not in P.A.fn or twin[f][0] not in P.B.fn:
            continue
        r = rows[f]
        left = [(int(p, 16), int(q, 16)) for p, q in (z.split("+") for z in r[10].split())]
        x, y = P.A.dis(f), P.B.dis(twin[f][0])
        if len(x) > 6000:
            continue
        isl = lambda v: every or any(p <= v < p + q for p, q in left)
        mate, L = {}, []
        for j, i in xlib.align(y, x):
            mate[i] = j
        for i, p in enumerate(x):
            v = p.address
            if i not in mate:
                if isl(v) and p.mnemonic not in ("nop", "fxch", "push", "pop") and not (p.mnemonic in ("lea", "mov") and "esp" in p.op_str):
                    L.append((v, "new", f"{p.mnemonic} {p.op_str}"))
                continue
            q = y[mate[i]]
            for o, w in zip(p.operands, q.operands):
                if o.type == xlib.x86.X86_OP_MEM:
                    c, d = o.mem.disp & 0xFFFFFFFF, w.mem.disp & 0xFFFFFFFF
                    if P.A.is_data(c):
                        s, t = val(P.A, o, p.mnemonic), val(P.B, w, p.mnemonic) if P.B.is_data(d) else None
                        if (s or t) and s != t and isl(v):
                            L.append((v, "const", f"{t} > {s}"))
                        elif not s and isl(v) and P.data.get(c) not in (None, d) and P.data.get(c - c % 4) != d - d % 4:
                            L.append((v, "global", f"{d:x} ({P.data.get(c):x}) > {c:x}"))
                    elif o.mem.base and p.reg_name(o.mem.base) not in ("esp", "ebp") and c != d:
                        k = (d, c)
                        if isl(v):
                            L.append((v, "off", k))
                        else:
                            known[k] += 1
                elif o.type == xlib.x86.X86_OP_IMM and isl(v):
                    c, d = o.imm & 0xFFFFFFFF, w.imm & 0xFFFFFFFF
                    if p.mnemonic == "call":
                        if P.fn.get(c) != d and f in rows:
                            L.append((v, "call", f"{d:x} > {c:x}{'' if P.fn.get(c) else '?'}"))
                    elif p.mnemonic[0] == "j" or P.A.is_data(c) or P.A.is_code(c) or p.op_str.startswith("esp"):
                        continue
                    elif c != d:
                        L.append((v, "imm", f"{p.mnemonic} {d:#x} > {c:#x}"))
        out.append((f, r[1], twin[f][1], L))
    for f, n, src, L in out:
        if a and not re.search(a[0], f"{f:x} {n} {src}"):
            continue
        t, k, new = [], 0, []
        for v, kind, s in L:
            if kind == "off":
                if known[s]:
                    k += 1
                    continue
                s = f"+{s[0]:x} > +{s[1]:x}"
            if kind == "new":
                new.append((v, s))
                continue
            t.append(f"{v:x} {kind} {s}")
        if t or new:
            print(f"== {f:x} {n} {src}: " + "; ".join(t) + (f"; ({k} known offsets)" if k else "") + (f"; new {len(new)}: " + " | ".join(f"{v:x} {s}" for v, s in new[:6]) if new else ""))


if __name__ == "__main__":
    main()
