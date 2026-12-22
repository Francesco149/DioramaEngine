#!/usr/bin/env python3
"""pair.py — a Felghana function beside its Ys VI twin, instruction by instruction: what a porter has to change.

  pair.py VA [--six VA]        the differences only: ' ' runs folded, '-' Ys VI's, '+' Felghana's; addresses are normalised through the
                               crosswalks (a global or callee that IS the twin's counts as equal), so what is left is the real change
  pair.py VA --all             the whole listing
  pair.py --ls [--src FILE.c]  the pairs: Felghana VA, size, tier, score, Ys VI VA, port hook, port file, real differences (n / instructions)
Source of the pairs: tools/xgame/crosswalk.py --iterate. A twin is a lead: the port is proven against Felghana's own code.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import difflib
import xlib
from capstone import x86


class Pair:
    def __init__(self):
        self.A, self.B = xlib.Exe("ysf"), xlib.Exe("dx9")
        self.rows = {r["a"]: r for r in xlib.crosswalk()}
        self.fn = {r["a"]: r["b"] for r in self.rows.values() if r["b"]}
        self.data = {}
        d = os.path.join(xlib.EPHE, "xgame", "data-ysf-dx9.tsv")
        for l in list(open(d))[1:]:
            c = l.split("\t")
            self.data[int(c[0], 16)] = int(c[1], 16)

    def text(self, exe, i, conv, lo, hi):
        """the instruction with inner jumps relative and every address through conv"""
        s = f"{i.mnemonic} {i.op_str}"
        for o in i.operands:
            v = (o.imm if o.type == x86.X86_OP_IMM else o.mem.disp if o.type == x86.X86_OP_MEM else 0) & 0xffffffff
            if not v:
                continue
            if lo <= v < hi and i.mnemonic[0] == "j":
                s = s.replace(hex(v), "@")
            elif exe.is_data(v) or exe.is_code(v):
                w = conv(v)
                s = s.replace(hex(v), f"{w:#x}" if w else f"?{v:#x}")
        return s

    def ops(self, a, b):
        A, B = self.A, self.B
        x, y = A.dis(a), B.dis(b)
        ha, hb = a + A.fn[a][0], b + B.fn[b][0]
        conv = lambda v: self.fn.get(v) or self.data.get(v)
        tx = [self.text(A, i, conv, a, ha) for i in x]
        ty = [self.text(B, i, lambda v: v, b, hb) for i in y]
        return x, y, tx, ty, difflib.SequenceMatcher(None, ty, tx, autojunk=False).get_opcodes()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("va", nargs="?")
    ap.add_argument("--six")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--ls", action="store_true")
    ap.add_argument("--src")
    a = ap.parse_args()
    P = Pair()
    if a.ls:
        for va in sorted(P.fn):
            r = P.rows[va]
            if r["lib"] or (a.src and a.src not in r["src"].split(",")):
                continue
            n = t = 0
            if r["size"] <= 20000:
                x, y, _, _, ops = P.ops(va, r["b"])
                n, t = sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2 in ops if tag != "equal"), len(x)
            print(f"{va:06x} {r['size']:6} {r['tier']} {r['score']:.2f} {r['b']:06x} {n:5}/{t:<5} {r['hook'] or '-':22} {r['src']}")
        return
    va = int(a.va, 16)
    six = int(a.six, 16) if a.six else P.fn.get(va)
    if not six:
        sys.exit(f"{va:x} has no twin")
    x, y, tx, ty, ops = P.ops(va, six)
    r = P.rows.get(va, {})
    print(f"ysf {va:06x} ({P.A.fn[va][0]} B) ~ dx9 {six:06x} ({P.B.fn[six][0]} B) tier {r.get('tier')} {r.get('score')} port {r.get('hook')} src/{r.get('src')}")
    for tag, i1, i2, j1, j2 in ops:
        if tag == "equal":
            if a.all:
                for i, j in zip(range(i1, i2), range(j1, j2)):
                    print(f"  {y[i].address:06x} {x[j].address:06x}  {ty[i]}")
            else:
                print(f"      … {i2 - i1} equal …")
            continue
        for i in range(i1, i2):
            print(f"- {y[i].address:06x}         {ty[i]}")
        for j in range(j1, j2):
            print(f"+        {x[j].address:06x}  {tx[j]}")


if __name__ == "__main__":
    main()
