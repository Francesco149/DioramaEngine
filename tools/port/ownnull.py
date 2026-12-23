#!/usr/bin/env python3
"""ownnull.py — pointers a ported function of Felghana follows that nobody sets: a refs / calls member left "own" in ports/*.json whose default in the C file is NULL
(needs `pb build`).

  tools/cap python3 tools/port/ownnull.py [--all] [--args] [--views]        --all: also what no function with a row reaches; --args: also handed on;
                                                         --views: instead, the members whose default is a variable of the port's own (read: is retail's meant?)

Read off build/rhost-ysf/rhost.exe: a load from a fixed address in .data / .bss that holds 0, no instruction writes, no table names (portreg's binds are one), and whose
value is then used as an address or called. A line: symbol+offset, the functions that follow it (<- the row they serve). The offset is the member's in the struct.
Every line is a crash the day a play gets there, unless the C tests the pointer first (`?`) or the branch is Ys VI's."""
import collections
import importlib.util
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
_s = importlib.util.spec_from_file_location("pconsts", os.path.join(HERE, "consts.py"))
K = importlib.util.module_from_spec(_s)
_s.loader.exec_module(K)
os.environ["DE_ED"] = "ysf"
sys.path[:0] = [os.path.join(ROOT, "tools", "rhost")]
import perturb                                                         # noqa: E402

LOOK = 24                                                              # instructions a loaded pointer is followed


def main():
    args = "--args" in sys.argv
    cs = perturb.blocks.capstone
    md = cs.Cs(cs.CS_ARCH_X86, cs.CS_MODE_32)
    P = K.Port(md)
    md.detail = True
    data = [(a, a + n) for s, a, n, _, _ in P.pe.sec if s in (b".data", b".bss")]
    inside = lambda v: any(p <= v < q for p, q in data)
    named = set()                                                      # addresses in tables
    for s, a, _, rs, _ in P.pe.sec:
        if s in (b".data", b".rdata"):
            b = P.pe.at(a, rs)
            named |= {int.from_bytes(b[o:o + 4], "little") for o in range(0, len(b) - 3, 4)}
    code = {a: n for a, n in P.sym if P.pe.section(a) == b".text"}
    order = sorted(code)
    uses, written = collections.defaultdict(dict), set()
    for i, a in enumerate(order):
        end = order[i + 1] if i + 1 < len(order) else a + 16
        held = {}                                                      # register -> (address, instructions left, tested)
        for x in md.disasm(P.pe.at(a, end - a), a):
            ops = x.operands
            for k, q in enumerate(ops):
                if q.type == K.IMM and inside(q.imm & 0xFFFFFFFF):
                    named.add(q.imm & 0xFFFFFFFF)                      # its address is taken: someone may write through it
                if q.type != K.MEM:
                    continue
                for r in (q.mem.base, q.mem.index):
                    n = x.reg_name(r) if r else None
                    if n in held and x.mnemonic != "lea":
                        v, _, t = held[n]
                        uses[v].setdefault(a, t)
                v = q.mem.disp & 0xFFFFFFFF
                if not q.mem.base and not q.mem.index and inside(v):
                    if k == 0 and x.mnemonic not in ("cmp", "test", "push", "call", "jmp", "fld", "fild", "fcomp", "fcom", "fadd", "fmul", "fsub", "fdiv"):
                        written.add(v)
                    if x.mnemonic in ("call", "jmp"):
                        uses[v].setdefault(a, False)
            for n in [n for n, h in held.items() if h[1] <= 0]:
                del held[n]
            held = {n: (v, c - 1, t) for n, (v, c, t) in held.items()}
            if args and x.mnemonic == "mov" and ops[0].type == K.MEM and x.reg_name(ops[0].mem.base) == "esp" and ops[1].type == 1 and x.reg_name(ops[1].reg) in held:
                v, _, t = held[x.reg_name(ops[1].reg)]                 # handed on (or spilled)
                uses[v].setdefault(a, t)
            if x.mnemonic in ("test", "cmp") and ops and ops[0].type == 1 and x.reg_name(ops[0].reg) in held:
                n = x.reg_name(ops[0].reg)
                held[n] = held[n][:2] + (True,)
            if x.mnemonic == "call":
                if ops[0].type == 1 and (n := x.reg_name(ops[0].reg)) in held:
                    uses[held[n][0]].setdefault(a, held[n][2])
                for n in ("eax", "ecx", "edx"):
                    held.pop(n, None)
            elif ops and ops[0].type == 1 and x.mnemonic not in ("test", "cmp", "push"):
                n = x.reg_name(ops[0].reg)
                src = held.get(x.reg_name(ops[1].reg)) if x.mnemonic == "mov" and len(ops) == 2 and ops[1].type == 1 else None
                held.pop(n, None)
                if src:
                    held[n] = src
                elif x.mnemonic == "mov" and ops[1].type == K.MEM and not ops[1].mem.base and not ops[1].mem.index and inside(ops[1].mem.disp & 0xFFFFFFFF):
                    held[n] = (ops[1].mem.disp & 0xFFFFFFFF, LOOK, False)
    rows, serves = {}, collections.defaultdict(set)
    d = os.path.join(ROOT, "tools", "rhost", "ysf", "ports")
    for m in sorted(os.listdir(d)):
        if m.endswith(".json"):
            for n, f in json.load(open(os.path.join(d, m))).get("functions", {}).items():
                for c in [f.get("fn", n)] + re.findall(r"\b([a-z_]\w+)\s*\(", f.get("call", "")):
                    if c in P.name:
                        rows[P.name[c]] = n
    for a, n in rows.items():
        todo, seen = [a], set()
        while todo:
            f = todo.pop()
            if f in seen or (f in rows and f != a):
                continue
            seen.add(f)
            serves[f].add(n)
            todo += [c for c in P.body(f)[3]]
    out = collections.defaultdict(list)
    for v, fs in uses.items():
        w = int.from_bytes(P.pe.at(v, 4), "little")
        if v in written or v in named or (not inside(w) if "--views" in sys.argv else w):
            continue
        to = " = &" + dict(P.sym)[P.span(w)[0]].lstrip("_") + f"+0x{w - P.span(w)[0]:x}" if w else ""
        base = P.span(v)[0]
        s = dict(P.sym)[base].lstrip("_")
        for a, t in fs.items():
            if serves[a] or "--all" in sys.argv:
                out[f"{s}+0x{v - base:x}{to}"].append(("?" if t else "") + code[a].lstrip("_") + ("" if a in rows else " <- " + ",".join(sorted(serves[a])[:3])))
    for k, l in sorted(out.items()):
        print(f"{k}: " + "; ".join(l[:8]))
    print(f"{len(out)} pointers", file=sys.stderr)


if __name__ == "__main__":
    main()
