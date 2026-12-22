#!/usr/bin/env python3
"""datawalk.py — which Felghana global is which Ys VI global: votes from aligned instructions of twin functions.

For every pair of the crosswalk (score ≥ --min) both functions are decoded and aligned; where two aligned instructions name an
absolute address in .rdata / .data (operand or immediate), that is one vote for the pair of addresses; aligned call targets vote for a
pair of functions; aligned [reg+disp] operands vote for a structure offset pair.
Out ($DIORAMA_EPHE/xgame/): data-ysf-dx9.tsv (ysf_va dx9_va votes rivals n_functions), calls-ysf-dx9.tsv (function pairs the crosswalk
lacks or has otherwise), layout-ysf-dx9.tsv (per Ys VI port file: dx9 offset → ysf offset votes). LEADS, as the crosswalk.
  python3 tools/xgame/datawalk.py [--min 0.6]
"""
import argparse
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import xlib
from capstone import x86


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("eds", nargs="*", default=["ysf", "dx9"])
    ap.add_argument("--min", type=float, default=0.6)
    a = ap.parse_args()
    ea, eb = a.eds
    A, B = xlib.Exe(ea), xlib.Exe(eb)
    data, fns, calls = collections.Counter(), collections.defaultdict(set), collections.Counter()
    layout = collections.defaultdict(collections.Counter)
    rows = [r for r in xlib.crosswalk(ea, eb) if r["b"]]
    known = {r["a"]: r["b"] for r in rows}
    for r in rows:
        if r["score"] < a.min or r["size"] > 20000:
            continue
        x, y = A.dis(r["a"]), B.dis(r["b"])
        for i, j in xlib.align(x, y):
            p, q = x[i], y[j]
            if p.mnemonic in ("call", "jmp") and p.operands and p.operands[0].type == x86.X86_OP_IMM and q.operands[0].type == x86.X86_OP_IMM:
                u, v = p.operands[0].imm & 0xffffffff, q.operands[0].imm & 0xffffffff
                if u in A.fn and v in B.fn:
                    calls[(u, v)] += 1
                continue
            for o, w in zip(p.operands, q.operands):
                if o.type == x86.X86_OP_IMM:
                    u, v = o.imm & 0xffffffff, w.imm & 0xffffffff
                elif o.type == x86.X86_OP_MEM:
                    u, v = o.mem.disp & 0xffffffff, w.mem.disp & 0xffffffff
                    if o.mem.base and w.mem.base and u < 0x8000 and v < 0x8000 and o.mem.base not in (x86.X86_REG_ESP, x86.X86_REG_EBP):
                        layout[r["src"].split(",")[0] or "-"][(v, u)] += 1
                else:
                    continue
                if A.is_data(u) and B.is_data(v):
                    data[(u, v)] += 1
                    fns[(u, v)].add(r["a"])
    best = collections.defaultdict(list)
    for (u, v), n in data.items():
        best[u].append((n, v))
    d = os.path.join(xlib.EPHE, "xgame")
    ok = 0
    with open(os.path.join(d, f"data-{ea}-{eb}.tsv"), "w") as o:
        o.write(f"{ea}_va\t{eb}_va\tvotes\trivals\tfunctions\n")
        back = collections.defaultdict(list)
        for (u, v), n in data.items():
            back[v].append((n, u))
        for u in sorted(best):
            l = sorted(best[u], reverse=True)
            n, v = l[0]
            riv = sum(k for k, _ in l[1:]) + sum(k for k, w in back[v] if w != u)
            ok += riv * 4 <= n
            o.write(f"{u:06x}\t{v:06x}\t{n}\t{riv}\t{len(fns[(u, v)])}\n")
    new = conf = 0
    with open(os.path.join(d, f"calls-{ea}-{eb}.tsv"), "w") as o:
        o.write(f"{ea}_va\t{eb}_va\tvotes\tcrosswalk\n")
        for (u, v), n in sorted(calls.items(), key=lambda kv: (kv[0][0], -kv[1])):
            k = known.get(u)
            if k != v:
                o.write(f"{u:06x}\t{v:06x}\t{n}\t{'%06x' % k if k else ''}\n")
                new += k is None
                conf += k is not None
    with open(os.path.join(d, f"layout-{ea}-{eb}.tsv"), "w") as o:
        o.write(f"port_file\t{eb}_off\t{ea}_off\tvotes\n")
        for f in sorted(layout):
            for (v, u), n in sorted(layout[f].items()):
                o.write(f"{f}\t{v:#x}\t{u:#x}\t{n}\n")
    print(f"{len(best)} {ea} globals paired ({ok} without real rivals); calls: {new} new function pairs, {conf} against the crosswalk; → {d}")


if __name__ == "__main__":
    main()
