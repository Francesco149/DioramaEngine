#!/usr/bin/env python3
"""consts.py — constants of a retail function's never-entered blocks that its port does not have: a wrong literal, texture index, string or callee
in code no play proves (Felghana: needs `pb build` and `blocks.py map`; --ed dx9: Ys VI, needs `farm.py build`, the blocks are those of
tools/rhost/blocks.py whose class is `open`, or --cls CLASS,..).

  tools/cap python3 tools/port/consts.py [RE] [--ed dx9] [--all] [--off]     RE on name / module / area; --all: every block, not only what is left; --off: field offsets too

Retail's side: floats by value, immediates from 10 up, strings, callees that have a row, block by block. The port's: everything the compiled function in
build/rhost-ysf/rhost.exe has or points to, through helpers without a row of their own, and (lines with ~) through the rows it calls. Folded arithmetic, a range test
written the other way and an inlined callee show up too: a line is a place to read, not an error; a constant that is there but in the wrong place does not show."""
import argparse
import bisect
import importlib.util
import json
import math
import os
import re
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
_s = importlib.util.spec_from_file_location("pblocks", os.path.join(HERE, "blocks.py"))   # (tools/rhost has a blocks.py as well)
pb = importlib.util.module_from_spec(_s)
_s.loader.exec_module(pb)
sys.path[:0] = [os.path.join(ROOT, "tools", "rhost")]
IMM = 2
MEM = 3


class Pe:
    def __init__(self, path):
        self.b = open(path, "rb").read()
        pe = struct.unpack_from("<I", self.b, 0x3C)[0]
        n, opt = struct.unpack_from("<H", self.b, pe + 6)[0], struct.unpack_from("<H", self.b, pe + 20)[0]
        base = struct.unpack_from("<I", self.b, pe + 24 + 28)[0]
        self.sec = [(self.b[o:o + 8].rstrip(b"\0"), *(lambda vs, va, rs, ra: (base + va, max(vs, rs), rs, ra))(*struct.unpack_from("<4I", self.b, o + 8)))
                    for o in (pe + 24 + opt + 40 * i for i in range(n))]

    def at(self, va, n):
        for _, a, _, rs, ra in self.sec:
            if a <= va < a + rs:
                return self.b[ra + va - a:ra + min(rs, va - a + n)]
        return b""

    def section(self, va):
        return next((s for s, a, n, _, _ in self.sec if a <= va < a + n), b"")


def text(b):
    m = re.match(rb"[\x20-\x7e\x80-\xfe]{4,}\0", b)
    return m[0][:-1] if m else None


def floats(b):
    out = set()
    if len(b) >= 4:
        out.add(struct.unpack_from("<f", b)[0])
    if len(b) >= 8:
        out.add(struct.unpack_from("<d", b)[0])
    return {x for x in out if math.isfinite(x)}


class Port:
    def __init__(self, md, ed="ysf", exe=None):
        self.exe = exe = exe or os.path.join(ROOT, "build", "rhost-ysf" if ed == "ysf" else "rhost", "rhost.exe")
        self.pe, self.md, self.memo = Pe(exe), md, {}
        nm = subprocess.run(["i686-w64-mingw32-nm", "-n", exe], capture_output=True, text=True, check=True).stdout
        rows = [l.split() for l in nm.splitlines() if len(l.split()) == 3]
        self.sym = sorted({int(a, 16): n for a, _, n in rows if n[0] != "."}.items())
        self.va, self.name = [a for a, _ in self.sym], {}
        for a, n in self.sym:
            self.name.setdefault(re.sub(r"@\d+$", "", n[1:] if n[0] == "_" else n), a)   # (a stdcall callback: _wndproc@16)

    def span(self, a):
        i = bisect.bisect_right(self.va, a)
        return self.va[i - 1], self.va[i] if i < len(self.va) else a + 16

    def body(self, a):
        """(floats, ints, strings, code addresses) of the function at a"""
        if a in self.memo:
            return self.memo[a]
        lo, hi = self.span(a)
        F, N, S, C = set(), set(), set(), set()
        for x in self.md.disasm(self.pe.at(lo, hi - lo), lo):
            for q in x.operands:
                v = (q.mem.disp if q.type == MEM else q.imm if q.type == IMM else 0) & 0xFFFFFFFF
                if not v:
                    continue
                s = self.pe.section(v)
                if s == b".text":
                    if not lo <= v < hi and self.span(v)[0] == v:
                        C.add(v)
                elif s in (b".rdata", b".data"):
                    i, j = self.span(v)
                    b = self.pe.at(v, 512)
                    if t := text(b):
                        S.add(t)
                    F |= floats(b[:8])
                    if q.type == IMM or q.mem.index or q.mem.base or j - i > 8:       # a table
                        b = self.pe.at(i, min(j - i, 1 << 14)) if s == b".data" or j - i < 1 << 14 else self.pe.at(v, 2048)
                        for o in range(0, len(b) - 3, 4):
                            F |= floats(b[o:o + 8])
                            p = struct.unpack_from("<I", b, o)[0]
                            N.add(p)
                            if self.pe.section(p) in (b".rdata", b".data") and (t := text(self.pe.at(p, 256))):
                                S.add(t)
                            elif self.pe.section(p) == b".text" and self.span(p)[0] == p:
                                C.add(p)
                        N |= set(b) | {struct.unpack_from("<H", b, o)[0] for o in range(0, len(b) - 1, 2)}
                        S |= {t for t in re.findall(rb"[\x20-\x7e\x80-\xfe]{4,}", b)}
                elif q.type == IMM:
                    N.add(v)
                    F |= floats(struct.pack("<I", v))
                else:
                    N.add(v)
        self.memo[a] = F, N, S, C
        return self.memo[a]

    def closure(self, a, stop, wide):
        F, N, S, seen, todo, rows = set(), set(), set(), set(), [(a, 0)], set()
        while todo:
            f, d = todo.pop()
            if f in seen:
                continue
            seen.add(f)
            r = self.body(f)
            F |= r[0]
            N |= r[1]
            S |= r[2]
            for c in r[3]:
                if c in stop and c != a:
                    rows.add(c)
                    if wide and d < 2:
                        todo.append((c, d + 1))
                else:
                    todo.append((c, d))
        return F, N, S, rows


def felghana(P):
    """graph, {VA: the port's address}, {function: its blocks no play and no altered call entered}"""
    g, row = pb.graph(), {}
    d = os.path.join(ROOT, "tools", "rhost", "ysf", "ports")
    for m in sorted(os.listdir(d)):
        for n, f in json.load(open(os.path.join(d, m))).get("functions", {}).items() if m.endswith(".json") else ():
            c = [f.get("fn", n)] + re.findall(r"\b([a-z_]\w+)\s*\(", f.get("call", ""))
            row[int(str(f["va"]), 16)] = next((P.name[x] for x in c if x in P.name), None)
    return g, row, {int(r[0], 16): {int(z.split("+")[0], 16) for z in r[10].split()} for r in pb.rows()}


def ys6(P, cls):
    import blocks
    g = blocks.Graph(blocks.read_vas(os.path.join(blocks.DATA, "hitblocks.txt")))
    g.blk, left = {}, {}
    for b in sorted(g.ins):
        if g.ins[b]:
            g.blk.setdefault(g.fn[b], []).append((b, g.end[b] - b))
    for b, k in blocks.classes(g).items():
        if k in cls:
            left.setdefault(g.fn[b], set()).add(b)
    g.led = {f: (t, n, src.rsplit("/", 1)[-1]) for f, (t, n, src) in g.led.items()}
    g.area = {f: "" for f in g.blk}
    cited = {}                                       # the ledger has no name for a function that shares its C: the definition behind the comment that cites it
    for n in sorted(os.listdir(os.path.join(ROOT, "src"))):
        if n.endswith(".c"):
            t = open(os.path.join(ROOT, "src", n), encoding="utf-8").read()
            for m in re.finditer(r"/\*(?:[^*]|\*(?!/))*\*/", t):
                d = re.search(r"^[a-zA-Z][^;{}=]*?\b(\w+)\([^;{}]*\)\s*\{", t[m.end():m.end() + 1500], re.M)
                for v in re.findall(r"FUN_00([0-9a-f]{6})", m[0]) if d and d[1] in P.name else ():
                    cited.setdefault(int(v, 16), []).append(d[1])
    row = {}
    for f, v in g.led.items():
        row[f] = P.name.get(v[1]) or next((P.name[n] for n in cited.get(f, ())), None)
        if not v[1] and row[f]:
            g.led[f] = (v[0], cited[f][0], v[2])
    return g, row, left


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("re", nargs="?", default=".")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--off", action="store_true")
    ap.add_argument("--ed", choices=("ysf", "dx9"), default="ysf")
    ap.add_argument("--cls", default="open")
    a = ap.parse_args()
    import capstone
    P = Port(capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32), a.ed)
    P.md.detail = True
    g, row, left = felghana(P) if a.ed == "ysf" else ys6(P, a.cls.split(","))
    stop = {v for v in row.values() if v}
    exe = g.exe
    txt, rd, da = exe.sec[0], exe.sec[1], exe.sec[2]
    byte = lambda v, n: exe.b[exe.off(v):exe.off(v) + n] if exe.off(v) else b""
    for f in sorted(g.blk):
        nm = g.led[f][1]
        if not re.search(a.re, f"{nm} {g.led[f][2]} {g.area[f]}"):
            continue
        if not row.get(f):
            if f in left:
                print(f"{f:x} {nm} ({g.led[f][2]}): no code under this name in the build, not looked at")
            continue
        bl = [b for b, _ in g.blk[f] if a.all or b in left.get(f, ())]
        if not bl:
            continue
        near, far = P.closure(row[f], stop, False), P.closure(row[f], stop, True)
        out = []
        for b in bl:
            for i, x in enumerate(g.ins[b]):
                m = x.mnemonic
                for q in x.operands:
                    k, has = None, None
                    if q.type == MEM and not q.mem.base and not q.mem.index:
                        v = q.mem.disp & 0xFFFFFFFF
                        if m[0] == "f" and rd[0] <= v < rd[0] + rd[1] and q.size in (4, 8):
                            c = struct.unpack("<f" if q.size == 4 else "<d", byte(v, q.size))[0]
                            k, has = f"{c:.9g}", lambda r, c=c: c in r[0] or -c in r[0] or (c == int(c) and abs(int(c)) & 0xFFFFFFFF in r[1]) if math.isfinite(c) else True
                    elif q.type == MEM and a.off and q.mem.base and x.reg_name(q.mem.base) not in ("esp", "ebp") and 0x10 <= q.mem.disp < 0x20000:
                        v = q.mem.disp
                        k, has = f"+{v:x}", lambda r, v=v: v in r[1]
                    elif q.type == IMM:
                        v = q.imm & 0xFFFFFFFF
                        if m == "call":
                            t = row.get(v)
                            if t:
                                k, has = f"call:{g.led[v][1]}", lambda r, t=t: t in r[3]
                        elif m[0] == "j" or m in ("shl", "sar", "shr") or x.op_str.startswith("esp"):
                            continue
                        elif rd[0] <= v < da[0] + da[1]:
                            t = text(byte(v, 512))
                            if t:
                                k, has = repr(t[:40])[1:], lambda r, t=t: any(t in s for s in r[2])
                        elif not txt[0] <= v < txt[0] + txt[1] and v >= 10 and v < 0xFFFFFFF6:
                            fl = struct.unpack("<f", struct.pack("<I", v))[0]
                            if 0x38000000 <= v & 0x7FFFFFFF < 0x4C000000 and m in ("mov", "push"):
                                k, has = f"{fl:.9g}f", lambda r, c=fl, v=v: c in r[0] or v in r[1]
                            else:
                                M = 0xFFFFFFFF
                                sx = v if v < 1 << 31 else v - (1 << 32)
                                k, has = (f"#{v:x}", lambda r, v=v, sx=sx: any(y & M in r[1] for y in (v, v - 1, v + 1, -v, ~v, 4 * v)) or float(sx) in r[0] or float(-sx) in r[0]
                                          or m == "and" and any(not (v | y) & M ^ M for y in ()))
                    if k and not has(near):
                        out.append((x.address, ("~" if has(far) else "") + k))
        if out:
            t = {}
            for v, k in out:
                t.setdefault(k, []).append(f"{v:x}")
            print(f"{f:x} {nm} ({g.led[f][2]}): " + "; ".join(f"{k} @{','.join(v[:3])}{'..' if len(v) > 3 else ''}" for k, v in t.items()))


if __name__ == "__main__":
    main()
