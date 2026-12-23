#!/usr/bin/env python3
"""ysftwin.py — never-run blocks of Ys VI whose counterpart in Felghana's exe a play ran (or an altered call compared equal), where both games' code is the
same C: proven there, weaker than a run here (blocks.py's class `ysf-twin`).

  tools/cap python3 tools/rhost/ysftwin.py BATCH..       Felghana's coverage batches ($DIORAMA_EPHE/rhost-runs) → $DIORAMA_EPHE/gaps/ysf-twin.tsv
                                                         (Ys VI's block, Felghana's, run | compared); the altered calls: xgame/blocks-ysf.tsv

A block counts when all of this holds: the C function is one (`FUN_00x / YSF_00y` in its comment, or the row's name) and its body has no DE_GAME_YSF; every
instruction of the block has its counterpart (xlib.align); immediates and constants are equal, globals and callees the crosswalk's twins, a field offset that
differs is a pair that code run in both games has too (the header's)."""
import collections
import glob
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, "tools", "xgame")]
import blocks                                                          # noqa: E402
import pair                                                            # noqa: E402
import xlib                                                            # noqa: E402

X = xlib.x86
DEF = re.compile(r"^[a-zA-Z][^;{}=]*?\b(\w+)\([^;{}]*\)\s*\{", re.M)


def bodies():
    """port function → (its text, the comment in front of it), the functions of src/*.c (not src/ysf)"""
    out = {}
    for f in glob.glob(os.path.join(ROOT, "src", "*.c")):
        t = open(f, encoding="utf-8").read()
        for m in DEF.finditer(t):
            e = t.find("\n}", m.end())
            c = max(t.rfind("\n}", 0, m.start()), t.rfind("*/", 0, max(t.rfind("/*", 0, m.start()), 0)), 0)      # one comment, whatever stands behind it
            out.setdefault(m[1], (t[m.start():e], t[c:m.start()]))
    return out


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    runs = [p for b in sys.argv[1:] if b != "-v" for p in glob.glob(os.path.join(blocks.EPHE, "rhost-runs", b, "*", "coverage.txt"))]
    ran = {int(l.split()[0], 16) for p in runs for l in open(p, errors="replace") if l.split() and l.split()[1:2] != ["0"]}
    never, left = set(), set()
    known = set()
    for r in [l.rstrip("\n").split("\t") for l in open(os.path.join(blocks.EPHE, "xgame", "blocks-ysf.tsv"))][1:]:
        left |= {int(z.split("+")[0], 16) for z in r[10].split()}
    known = {int(l, 16) for l in open(os.path.join(blocks.EPHE, "xgame", "blocks-ysf.in"))}
    if not runs or not ran <= known:
        sys.exit(f"ysftwin: {len(runs)} coverage files, {len(ran - known)} addresses that are no block of Felghana's")
    P, C = pair.Pair(), bodies()
    g = blocks.Graph(blocks.read_vas(os.path.join(blocks.DATA, "hitblocks.txt")))
    cls = blocks.classes(g)
    name = {}                                                          # Felghana's function by its port's name
    for f in glob.glob(os.path.join(ROOT, "tools", "rhost", "ysf", "ports", "*.json")):
        for n, r in json.load(open(f)).get("functions", {}).items():
            name.setdefault(r.get("fn", n), int(str(r["va"]), 16))
    twin = {}
    for n, (t, c) in C.items():
        for m in re.finditer(r"FUN_00([0-9a-f]{6}) / YSF_00([0-9a-f]{6})", c):
            twin[int(m[1], 16)] = (int(m[2], 16), n)
    for f, (_, n, _) in g.led.items():
        if f not in twin and n in name and n in C:
            twin[f] = (name[n], n)
    for f, (y, _) in twin.items():
        P.fn[y] = f
    todo = collections.defaultdict(list)
    for b in cls:
        todo[g.fn[b]].append(b)

    def const(exe, o, m):
        v = o.mem.disp & 0xFFFFFFFF
        if m[0] == "f" and o.size in (4, 8) and exe.data_lo <= v < next(s for s in exe.secs if s[0] == ".data")[1]:
            return struct.unpack("<f" if o.size == 4 else "<d", exe.bytes(v, o.size))[0]
        return None

    al, off = {}, set()                                                # function → (instructions here, there, {here: there}); offset pairs run in both
    for f in todo:
        if f not in twin or twin[f][0] not in P.A.fn or f not in P.B.fn:
            continue
        x, y = P.B.dis(f), P.A.dis(twin[f][0])
        if max(len(x), len(y)) > 9000:
            continue
        mate = dict(xlib.align(x, y))
        al[f] = x, y, mate
    known_l = sorted(known)
    from bisect import bisect_right
    home = lambda v: known_l[bisect_right(known_l, v) - 1]
    here = sorted(g.ins)
    mine = lambda v: here[bisect_right(here, v) - 1]
    for f, (x, y, mate) in al.items():
        for i, j in mate.items():
            if mine(x[i].address) in g.H and home(y[j].address) in ran:
                for o, w in zip(x[i].operands, y[j].operands):
                    if o.type == X.X86_OP_MEM and o.mem.base:
                        off.add((o.mem.disp, w.mem.disp))
    why, out = collections.Counter(), []
    for f in al:
        x, y, mate = al[f]
        at = {i.address: k for k, i in enumerate(x)}
        for b in todo[f]:
            bad, m = None, set()
            if "DE_GAME_YSF" in C[twin[f][1]][0]:
                bad = "a DE_GAME_YSF in the C"
            for i in g.ins[b]:
                k = at.get(i.address)
                if bad or k is None or k not in mate:
                    bad = bad or "an instruction without a counterpart"
                    break
                q = y[mate[k]]
                m.add(home(q.address))
                for o, w in zip(i.operands, q.operands):
                    if o.type == X.X86_OP_IMM:
                        c, d = o.imm & 0xFFFFFFFF, w.imm & 0xFFFFFFFF
                        if i.mnemonic == "call":
                            ok = P.fn.get(d) == c
                        elif i.mnemonic[0] == "j":
                            ok = True
                        else:
                            ok = c == d or P.B.is_data(c) and P.data.get(d) == c
                    elif o.type == X.X86_OP_MEM and P.B.is_data(o.mem.disp & 0xFFFFFFFF):
                        c, d = o.mem.disp & 0xFFFFFFFF, w.mem.disp & 0xFFFFFFFF
                        s = const(P.B, o, i.mnemonic)
                        ok = s == const(P.A, w, i.mnemonic) if s is not None else P.data.get(d) == c or P.data.get(d - d % 4) == c - c % 4
                    elif o.type == X.X86_OP_MEM:
                        ok = o.mem.disp == w.mem.disp or i.reg_name(o.mem.base) in ("esp", "ebp") or (o.mem.disp, w.mem.disp) in off
                    else:
                        ok = True
                    if not ok:
                        bad = "an operand that is no twin"
            if bad or not m:
                why[cls[b], bad] += 1
                continue
            how = "run" if m <= ran else "compared" if not m & left else None
            why[cls[b], how or "not run there either"] += 1
            if how:
                out.append((b, min(m), how))
    alone = collections.Counter()
    for b in cls:
        if g.fn[b] not in al:
            why[cls[b], "no twin function"] += 1
            alone[f"{g.fn[b]:x} {g.led[g.fn[b]][1]}"] += cls[b] == "open"
    if "-v" in sys.argv:
        print("no twin function: " + ", ".join(f"{k} {n}" for k, n in alone.most_common(400) if n))
    with open(os.path.join(blocks.DATA, "ysf-twin.tsv"), "w") as f:
        f.write("".join(f"{b:08x} {m:08x} {h}\n" for b, m, h in sorted(out)))
    for (c, w), n in sorted(why.items(), key=lambda t: (t[0][0] != "open", t[0][0], -t[1])):
        if c == "open":
            print(f"{c} {n:5d} {w}")
    print(f"{len(runs)} plays; {len(out)} blocks → {blocks.DATA}/ysf-twin.tsv")


if __name__ == "__main__":
    main()
