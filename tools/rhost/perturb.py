#!/usr/bin/env python3
"""perturb.py — the port against retail on states no play reaches: calls of a running play repeated with a few dwords changed
(rh_perturb.c; HOOKS.md §Perturbed calls), on the farm.

  perturb.py --run NAME|RE.. [--only FN,..] [--k N] [--states N] [-j N]   the runs, then their summary; every function with a `replace` hook,
                                     or the named ones (port names); --k attempts per entry state, --states entry states per function and play
  perturb.py --show BATCH..          the summary of batches already there: the blocks entered, the divergences, what could not be judged
  perturb.py --add BATCH..           their blocks into $DIORAMA_EPHE/gaps/perturbed.tsv (VA, compared attempts), which blocks.py reads

A play that dies in a function's attempts is run again without that function (up to --retry times)."""
import argparse
import bisect
import collections
import json
import os
import re
import shlex
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import blocks
from blocks import DATA, EPHE, ROOT, x86

REG = {"eax": 0, "ecx": 1, "edx": 2, "ebx": 3, "esp": 4, "ebp": 5, "esi": 6, "edi": 7}
FAM = {s: r for r in ("a", "b", "c", "d") for s in (f"e{r}x", f"{r}x", f"{r}l", f"{r}h")}
FAM.update({s: r for r in ("si", "di", "bp", "sp") for s in ("e" + r, r)})
FLOADS = {"fld", "fcom", "fcomp", "fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr"}
VERDICTS = os.path.join(HERE, "perturb_verdicts.tsv")
YIDA = os.path.join(EPHE, "decompiled-ida", "ysf")
# sites whose field is never changed: a draw record's length and kind say whether its words are a function to call; another record's data called
# as one runs into a system DLL, whose state no savestate holds (leg-05 / -13 / -15 broke at the next actor's end, Ys VI's nightmare-leg-17a here)
KEEP = {0x517E17, 0x517E70} if os.environ.get("DE_ED") == "ysf" else {0x4DDA23, 0x4DDA7C}
PERTURBED = os.path.join(DATA, "perturbed.tsv")


def fbits(f):
    return struct.unpack("<I", struct.pack("<f", f))[0]


class Dict:
    """the sites that read memory and the constants they are held against, off the disassembly"""

    def __init__(self, g):
        self.g = g
        self.rd = g.exe.sec[1]
        self.imm, self.by = {}, collections.defaultdict(list)
        for b in g.ins:
            self.by[g.fn[b]].append(b)

    def fconst(self, o):
        """a float / double constant of .rdata as float bits, or None"""
        m = o.mem
        if m.base or m.index or not self.rd[0] <= m.disp & 0xFFFFFFFF < self.rd[0] + self.rd[1]:
            return None
        p = self.g.exe.off(m.disp & 0xFFFFFFFF)
        if p is None:
            return None
        try:
            v = struct.unpack_from("<f" if o.size == 4 else "<d", self.g.exe.b, p)[0]
            return fbits(v)
        except (OverflowError, struct.error):
            return None

    def eq(self, b, i):
        """the flags of instruction i of block b: read by je / jne only ('e'), or by an order ('i'); the cases of a jump table behind it"""
        g, L = self.g, self.g.ins[b]
        for x in L[i + 1:]:
            if x.mnemonic in ("je", "jne", "sete", "setne", "cmove", "cmovne"):
                return "e", False
            if x.mnemonic[0] == "j" or x.mnemonic.startswith(("set", "cmov")):
                return "i", any(len(g.succ[v]) > 2 for v, _ in g.succ[b])
        return "i", False

    def regs(self, f):
        """{register family: the constants function f loads into it} (cmp eax, edi with edi = 1)"""
        if f not in self.imm:
            m = collections.defaultdict(set)
            for b in self.by[f]:
                for x in self.g.ins[b]:
                    o = x.operands
                    if x.mnemonic == "mov" and o[0].type == x86.X86_OP_REG and o[1].type == x86.X86_OP_IMM and not 0x401000 <= o[1].imm & 0xFFFFFFFF < 0x700000:
                        m[FAM.get(x.reg_name(o[0].reg))].add(o[1].imm & 0xFFFFFFFF)
                    elif x.mnemonic == "xor" and o[0].type == x86.X86_OP_REG == o[1].type and o[0].reg == o[1].reg:
                        m[FAM.get(x.reg_name(o[0].reg))].add(0)
            self.imm[f] = {r: v for r, v in m.items() if r and len(v) <= 6}
        return self.imm[f]

    def against(self, b, i, o, al=(0, 0, 0xFFFFFFFF)):
        """the constants operand o is compared with by instruction i of block b; al: what the other operand is of the field: (field >> s & m) + add"""
        k, table = self.eq(b, i)
        add, s, m = al
        if s or m != 0xFFFFFFFF:                               # a part of the field: its bits' mask : their value
            vs = self.against(b, i, o, (add, 0, 0xFFFFFFFF))
            return {"b%x:%x" % (m << s & 0xFFFFFFFF, (int(v[1:], 16) + d & m) << s & 0xFFFFFFFF) for v in vs for d in ((0,) if v[0] == "e" else (0, 1, -1))}
        if o.type == x86.X86_OP_IMM:
            v = (o.imm - add) & 0xFFFFFFFF
            return {"%s%x" % (k, v)} | ({"e%x" % ((n - add) & 0xFFFFFFFF) for n in range(o.imm + 1)} if table and 0 < o.imm < 220 else set())
        if o.type == x86.X86_OP_REG:
            r = FAM.get(self.g.ins[b][i].reg_name(o.reg))
            return {"%s%x" % (k, (v - add) & 0xFFFFFFFF) for v in self.regs(self.g.fn[b]).get(r, ())}
        return set()

    def held(self, b, i, fam):
        """the constants the value in register family `fam` is compared with after instruction i of block b, some blocks on, through copies in other
        registers and on the stack; '@': the comparison's own address (the walk tries a constant where that is reached)"""
        g, out, seen = self.g, set(), set()
        work = [(b, i + 1, {fam: (0, 0, 0xFFFFFFFF)}, 0)]
        ALL = 0xFFFFFFFF

        def zero(b, n, a):                                      # the flags of a value just computed: zero or not
            class Z:
                type, imm = x86.X86_OP_IMM, 0
            return {"%s@%x" % (v, g.ins[b][n].address) for v in self.against(b, n, Z, a)}

        def name(x, o):
            if o.type == x86.X86_OP_REG:
                return FAM.get(x.reg_name(o.reg))
            if o.type == x86.X86_OP_MEM and o.mem.base and not o.mem.index and x.reg_name(o.mem.base) == "esp":
                return o.mem.disp
            return None
        while work:
            b, i, al, depth = work.pop()
            L, al = g.ins[b], dict(al)
            for n in range(i, len(L)):
                x = L[n]
                o, m = x.operands, x.mnemonic
                r0 = name(x, o[0]) if o else None
                r1 = name(x, o[1]) if len(o) > 1 else None
                if m == "cmp":
                    if r0 in al:
                        out |= {"%s@%x" % (v, x.address) for v in self.against(b, n, o[1], al[r0])}
                    elif r1 in al:
                        out |= {"%s@%x" % (v, x.address) for v in self.against(b, n, o[0], al[r1])}
                elif m == "test":
                    if r0 in al:
                        out |= {"x%x@%x" % ((o[1].imm & al[r0][2]) << al[r0][1] & ALL, x.address)} if o[1].type == x86.X86_OP_IMM else zero(b, n, al[r0])
                elif m == "and" and r0 in al and o[1].type == x86.X86_OP_IMM and not al[r0][0]:
                    al[r0] = (0, al[r0][1], al[r0][2] & o[1].imm & ALL)
                    out.add("x%x" % (al[r0][2] << al[r0][1] & ALL))
                elif m == "shr" and r0 in al and o[1].type == x86.X86_OP_IMM and not al[r0][0]:
                    al[r0] = (0, al[r0][1] + o[1].imm, al[r0][2] >> o[1].imm & ALL >> (al[r0][1] + o[1].imm))
                elif m in ("sub", "add") and r0 in al and o[1].type == x86.X86_OP_IMM:
                    al[r0] = (al[r0][0] + (o[1].imm if m == "add" else -o[1].imm),) + al[r0][1:]
                    out |= zero(b, n, al[r0])
                elif m in ("dec", "inc") and r0 in al:
                    al[r0] = (al[r0][0] + (1 if m == "inc" else -1),) + al[r0][1:]
                    out |= zero(b, n, al[r0])
                elif m == "lea" and r0 is not None:
                    q = o[1].mem
                    s = FAM.get(x.reg_name(q.base)) if q.base and not q.index else None
                    if s in al and s != "sp":
                        al[r0] = (al[s][0] + q.disp,) + al[s][1:]
                    else:
                        al.pop(r0, None)
                elif m in ("mov", "movzx", "movsx") and r0 is not None:
                    if r1 in al:
                        a = al[r1]
                        al[r0] = (0, a[1], a[2] & (1 << 8 * o[1].size) - 1) if m == "movzx" and o[1].type == x86.X86_OP_REG and not a[0] else a
                    else:
                        al.pop(r0, None)
                elif m == "call":
                    for r in "acd":
                        al.pop(r, None)
                elif m != "push" and r0 in al:
                    del al[r0]
                if not al:
                    break
            if al and depth < 14:
                for v, _ in g.succ[b]:
                    key = (v, tuple(sorted(al.items(), key=str)))
                    if key not in seen and len(seen) < 90:
                        seen.add(key)
                        work.append((v, 0, al, depth + 1))
        return out

    def sites(self, f, bl):
        """function f (its blocks bl) → (S lines, C lines, its constants)"""
        g, S, C, pool = self.g, [], [], set()
        for b in bl:
            L = g.ins[b]
            near = any(v not in g.H for v, _ in g.succ[b])
            near2 = near or any(w not in g.H for v, _ in g.succ[b] for w, _ in g.succ[v])
            for i, x in enumerate(L):
                if x.mnemonic == "call":
                    C.append("C %x %d" % (x.address, x.size))
                o = x.operands
                if x.mnemonic == "cmp" and o[1].type == x86.X86_OP_IMM and 0x401000 > (o[1].imm & 0xFFFFFFFF) or \
                        x.mnemonic == "cmp" and o[1].type == x86.X86_OP_IMM and o[1].imm < 0:
                    pool.add("i%x" % (o[1].imm & 0xFFFFFFFF))
                for k, q in enumerate(o):
                    if q.type != x86.X86_OP_MEM or x.mnemonic in ("lea", "nop") or q.mem.segment:
                        continue
                    if k == 0 and x.mnemonic in ("mov", "fst", "fstp", "fistp", "fisttp", "call", "jmp") or x.mnemonic.startswith("set"):
                        continue
                    isf = x.mnemonic in FLOADS
                    if isf:
                        c = self.fconst(q)
                        if c is not None:
                            pool.add("f%x" % c)
                            continue
                    if q.size not in (1, 2, 4, 8):
                        continue
                    m, cs = q.mem, set()
                    if x.mnemonic == "cmp":
                        cs |= self.against(b, i, o[1 - k])
                    elif x.mnemonic == "test" and o[1].type == x86.X86_OP_IMM:
                        cs.add("x%x" % (o[1].imm & 0xFFFFFFFF))
                    elif x.mnemonic in ("mov", "movzx", "movsx") and o[0].type == x86.X86_OP_REG:
                        cs |= self.held(b, i, FAM.get(x.reg_name(o[0].reg), "?"))
                    elif isf:
                        for y in L[i + 1:i + 6]:
                            if y.mnemonic in FLOADS and y.operands and y.operands[0].type == x86.X86_OP_MEM:
                                c = self.fconst(y.operands[0])
                                if c is not None:
                                    cs.add("f%x" % c)
                            elif y.mnemonic in ("fldz", "fld1"):
                                cs.add("f0" if y.mnemonic == "fldz" else "f3f800000")
                        for y in L[max(0, i - 3):i]:
                            if y.mnemonic in ("fldz", "fld1"):
                                cs.add("f0" if y.mnemonic == "fldz" else "f3f800000")
                            elif y.mnemonic in FLOADS and y.operands and y.operands[0].type == x86.X86_OP_MEM and self.fconst(y.operands[0]) is not None:
                                cs.add("f%x" % self.fconst(y.operands[0]))
                    base = REG.get(x.reg_name(m.base), 8) if m.base else 8
                    idx = REG.get(x.reg_name(m.index), 8) if m.index else 8
                    kind = "f" if isf and q.size == 4 else "d" if isf else "i"
                    if x.address in KEEP:
                        kind, cs = "k", set()
                    if kind == "d":
                        continue
                    w = (6 if near else 3 if near2 else 1) * (2 if cs else 1)
                    S.append((x.address, "S %x %d %s %d %d %d %x %d %s" % (x.address, min(q.size, 4), kind, base, idx, m.scale, m.disp & 0xFFFFFFFF, w,
                                                                         " ".join(sorted(cs, key=lambda c: (len(c), c))[:600]))))
        for n, r in enumerate(("a", "c", "d", "b", "si", "di", "bp")):  # what the call brings in registers (rh_perturb.c REG_EA)
            cs = self.held(f, -1, r)
            if cs:
                S.append((f, "S %x 4 r %d 8 1 0 6 %s" % (f, n, " ".join(sorted(cs, key=lambda c: (len(c), c))[:600]))))
        S.sort()
        C.sort(key=lambda l: int(l.split()[1], 16))
        return [s for _, s in S], C, sorted(pool)[:200]

    def steal(self, f, starts):
        """how many entry bytes a 5-byte jmp may cover (whole instructions, none relative, nothing jumps in) | their sum << 8; 0 = none"""
        n, L, rel = 0, self.g.ins[f], 0
        if self.g.moves:                                          # Felghana's host re-encodes a relative call / jump: which offsets, << 16
            L = self.g.entry(f)
        for x in L:
            if n >= 5:
                break
            if self.g.moves and (x.mnemonic in ("call", "jmp") or x.mnemonic[0] == "j") and x.operands[0].type == 2 and x.mnemonic not in ("jecxz", "jcxz"):
                rel |= 1 << n
                n += x.size
                continue
            if x.mnemonic in ("call", "jmp", "ret", "int3") or x.mnemonic[0] == "j" or x.mnemonic.startswith("loop"):
                return 0
            n += x.size
        i = bisect.bisect_right(starts, f)
        if n < 5 or n > 20 or (any(f < t < f + n for t in self.g.targets(f)) if self.g.moves else i < len(starts) and starts[i] < f + n):
            return 0
        s = 0
        o = self.g.exe.off(f)
        for c in self.g.exe.b[o:o + n]:
            s = (s * 31 + c) & 255
        return n | s << 8 | rel << 16


def constant_data(g):
    """the initialised .data that is only ever read by address (tables, the port has its own copies): [lo, hi) ranges; an object = from one
    referenced address to the next, state if anything writes it or takes its address"""
    va, _, raw, ra = g.exe.sec[2]                                 # .data
    end = len(g.exe.b[ra:ra + raw].rstrip(b"\0")) + va
    ref = collections.defaultdict(set)
    for l in open(os.path.join(blocks.IDA, "data_xrefs.tsv")).readlines()[1:]:
        c = l.split("\t")
        ref[int(c[0], 16)].add(c[4].strip())
    a = sorted(v for v in ref if va <= v < end) + [end]
    return [(x, y) for x, y in zip(a, a[1:]) if ref[x] == {"r"}]


blocks.Graph.moves = False


class YsfGraph(blocks.Graph):
    """Felghana: the blocks of the functions of tools/rhost/ysf/ports, found by following the code from each entry (no list of run blocks exists:
    every block is a target)"""

    moves = True

    def entry(self, f):
        """the instructions at a function's entry, whatever blocks they are in"""
        md = blocks.capstone.Cs(blocks.capstone.CS_ARCH_X86, blocks.capstone.CS_MODE_32)
        md.detail = True
        o = self.exe.off(f)
        return list(md.disasm(self.exe.b[o:o + 40], f))

    def targets(self, f):
        """where the jumps inside the function go"""
        i = bisect.bisect_right(self.V, f)
        end = self.V[i] if i < len(self.V) else f + 65536
        return {x.operands[0].imm for b in self.B[bisect.bisect_left(self.B, f):bisect.bisect_left(self.B, end)] for x in self.ins.get(b) or ()
                if x.mnemonic[0] == "j" and x.operands and x.operands[0].type == 2}

    def __init__(self, mods=None):
        self.exe = blocks.Exe(os.path.join(EPHE, "game", "ysf", "ysf_win_dx9.exe"))
        rows = [l.rstrip("\n").split("\t") for l in open(os.path.join(YIDA, "functions_ida.tsv")).readlines()[1:]]
        self.F = sorted((int(c[0], 16), int(c[1]), c[2], False) for c in rows)
        self.V, self.H, self.led, self.unreached = [f[0] for f in self.F], set(), {}, set()
        self.F0 = set(self.V)
        d = os.path.join(HERE, "ysf", "ports")
        for m in sorted(os.listdir(d)):
            if m.endswith(".json") and (not mods or m[:-5] in mods):
                for n, f in json.load(open(os.path.join(d, m))).get("functions", {}).items():
                    self.led[int(str(f["va"]), 16)] = ("game", n, m[:-5])
        self.ins, self.succ, self.fn = {}, {}, {}
        md = blocks.capstone.Cs(blocks.capstone.CS_ARCH_X86, blocks.capstone.CS_MODE_32)
        md.detail = True
        size = {f[0]: f[1] for f in self.F}
        for f in self.led:
            end = f + size.get(f, 0)
            o = self.exe.off(f)
            code, start, edge, todo = {}, {f}, {}, [f]
            while todo:                                            # every instruction reached, then cut at the targets
                a = todo.pop()
                while f <= a < end and a not in code:
                    x = next(md.disasm(self.exe.b[o + a - f:o + a - f + 16], a), None)
                    if x is None:
                        break
                    code[a], s = x, None
                    t = x.operands[0] if x.operands else None
                    if x.mnemonic == "jmp":
                        s = [t.imm & 0xFFFFFFFF] if t.type == x86.X86_OP_IMM else self.cases(t.mem.disp & 0xFFFFFFFF, f, end) if t.type == x86.X86_OP_MEM and t.mem.scale == 4 else []
                    elif x.mnemonic[0] == "j":
                        s = [t.imm & 0xFFFFFFFF, a + x.size]
                    elif x.mnemonic in ("ret", "int3"):
                        s = []
                    if s is not None:
                        edge[a] = [v for v in s if f <= v < end]
                        start.update(edge[a])
                        todo += edge[a]
                        break
                    a += x.size
            for b in start & set(code):
                L, a = [], b
                while a in code and (a == b or a not in start):
                    L.append(code[a])
                    if a in edge:
                        break
                    a += code[a].size
                self.ins[b], self.fn[b] = L, f
                self.succ[b] = [(v, "") for v in edge.get(L[-1].address, [a] if a in start else [])]
        self.B = sorted(self.ins)

    def cases(self, a, lo, hi):
        out = []
        while len(out) < 512 and (v := self.exe.u32(a + 4 * len(out))) is not None and lo <= v < hi:
            out.append(v)
        return out


def dictionary(path, only=None, k=60, states=2, skip=(), check=False, mods=None):
    """FILE for --perturb → the functions in it"""
    ysf = blocks.IDA != YIDA and os.environ.get("DE_ED") == "ysf"
    if ysf:
        blocks.IDA = YIDA
    ysf = blocks.IDA == YIDA
    g = YsfGraph(mods) if ysf else blocks.Graph(blocks.read_vas(os.path.join(DATA, "hitblocks.txt")))
    d = Dict(g)
    by = d.by
    size = {f[0]: f[1] for f in g.F}
    out, n = [], []
    for f in sorted(by):
        nm = g.led[f][1] or g.name(f)
        if only and nm not in only and "%x" % f not in only or f in skip or f not in g.ins or nm.startswith("z_"):   # z_: zlib
            continue
        S, C, pool = d.sites(f, sorted(by[f]))
        op = sum(b not in g.H for b in by[f])
        st = d.steal(f, g.B)
        out.append("F %x %x %d %d %d %s" % (f, f + size[f], states + 2 * bool(op and not ysf), k * (1 + min(op, 9) // (3 if ysf else 1)), st, " ".join(pool)))
        out += S + C
        n.append(f)
    out += ["X"] * check + ["L"] * ysf + ["N 20000018"]                             # errno: the CRT's block of the main thread, the arena's first
    out += ["R %x %x" % r for r in constant_data(g)]
    out += ["O %x" % b for b in g.B if b not in g.H]
    open(path, "w").write("\n".join(out) + "\n")
    return n


def shared_files(farm):
    """the game directories every run on the farm reads: names, sizes, times (all) and the small files' hashes"""
    r = farm.ssh(f"cd {farm.R}/de-rhost/game && find . -printf '%p %s %T@\\n' | sort && find . -type f -size -64k -print0 | sort -z | xargs -0 sha256sum",
                 capture_output=True, text=True)
    if r.returncode or not r.stdout:
        raise SystemExit("perturb: cannot list the farm's game directories: " + r.stderr[-300:])
    return r.stdout.splitlines()


def run(a):
    sys.path[:0] = [os.path.join(ROOT, "tools", "farm")]
    os.chdir(ROOT)
    import farm
    import rhost
    if a.open:                                                # only the functions that still have an open block
        g = blocks.Graph(blocks.read_vas(os.path.join(DATA, "hitblocks.txt")))
        a.only = ",".join(sorted({"%x" % g.fn[b] for b, c in blocks.classes(g).items() if c == "open"}))
        print(f"{a.only.count(',') + 1} functions with open blocks")
        del g
    known = rhost.all_scenarios()
    names = [n for x in a.run for n in ([x] if x in known else [k for k in known if re.search(x, k)])]
    dead, skip, res = names, collections.defaultdict(set), []
    for _ in range(a.retry + 1):
        ns = argparse.Namespace(jobs=1, edition=None, frames=a.frames, hook=",".join("perturb:" + h for h in (["%s.*" % m for m in a.module or []] or ["*"] if rhost.ED == "ysf" else rhost.REPLACE_HOOKS)) + "".join(f",perturb:{h}@2" for h in a.force or []), dump_at=None, d3d=True,
                                extra="--headless", standalone=False, funcs_file=None, coverage_file=None)
        gf = rhost.glyph_file(rhost.ED)                          # the reference machine's letters: expected.json is made with them
        if os.path.exists(gf):
            ns.extra += " --glyphs " + shlex.quote(farm.stage_glyphs(gf))
        batch, b = rhost.make_batch(ns, rhost.resolve_runs(dead), "perturb")
        cache = {}
        for n in dead:
            key = frozenset(skip[n])
            p = os.path.join(b, n, "perturb_in.txt")
            if key not in cache:
                dictionary(p, set(a.only.split(",")) if a.only else None, a.k, a.states, skip[n], a.check, a.module)
                cache[key] = p
            else:
                os.link(cache[key], p)
            aj = os.path.join(b, n, "argv.json")
            args = json.load(open(aj))
            args += ["--perturb", f"{rhost.WROOT}\\runs\\{batch}\\{n}\\perturb_in.txt", "--stall-wall", "900000"] + a.extra.split()
            open(aj, "w").write(json.dumps(args))
        res.append(b)
        print(f"batch {b}", flush=True)
        was = shared_files(farm)
        farm.run_batch(b, os.path.join(rhost.BUILD, "rhost.exe"), a.j, a.limit, ["perturb.txt", "d3d_stream.txt"], quiet=True)
        now = shared_files(farm)
        if now != was:                                            # an altered call got out: every other agent's run reads these files
            print("THE FARM'S GAME FILES CHANGED DURING THIS BATCH — repair them (farm.py game ED) and find the call before the next run:")
            print("\n".join(["  - " + l for l in was if l not in now] + ["  + " + l for l in now if l not in was][:20]))
            raise SystemExit(3)
        again = []
        for n in dead:
            ends = result(os.path.join(b, n))
            exp = json.load(open(os.path.join(rhost.SCEN, n, "expected.json")))
            if ends is None or "state_sem" not in ends:
                last = [l.split() for l in read(os.path.join(b, n, "perturb.txt")) if l.startswith("B ")]
                print(f"  {n}: died in {last[-1][1:] if last else 'nothing of ours'}")
                if last:
                    skip[n].add(int(last[-1][1], 16))
                    again.append(n)
            elif not a.frames:
                bad = [k for k in ("frame", "mt", "state_sem", "d3d") if k in exp and str(exp[k]) != str(ends.get(k))]
                print(f"  {n}: the play ends {'as the pure run' if not bad else 'DIFFERENTLY: ' + ', '.join(bad)}")
        dead = again
        if not dead:
            break
    return res


def read(p):
    return open(p, errors="replace").read().splitlines() if os.path.exists(p) else []


def result(d):
    for l in read(os.path.join(d, "rhost.log")):
        if l.startswith("RESULT"):
            return dict(t.split("=", 1) for t in l.split()[1:] if "=" in t)
    return None


def gather(batches):
    F, O, D, U, P = {}, collections.Counter(), {}, {}, set()
    for b in batches:
        b = b if os.path.isdir(b) else os.path.join(EPHE, "rhost-runs", b)
        for n in sorted(os.listdir(b)):
            for l in read(os.path.join(b, n, "perturb.txt")):
                c = l.split()
                if l[0] == "F":
                    q = F.setdefault(int(c[1], 16), collections.Counter())
                    for t in c[2:]:
                        if re.fullmatch(r"(states|att|cmp|fault|throw|time|host|nan|div|off|ms)=\d+", t):
                            q[t.split("=")[0]] += int(t.split("=")[1])
                elif l[0] == "O":
                    O[int(c[1], 16)] += int(c[2])
                elif l[0] == "D":
                    k = (int(c[1], 16), c[2], " ".join(re.findall(r"@([0-9a-f]+)", l.split("|")[1])))
                    v = " ".join(re.findall(r">([0-9a-f]+)", l.split("|")[1]))
                    if sum(q[:3] == k for q in D) < 12:           # a field's other values: other cases of the same switch
                        D.setdefault(k + (v,), n + ": " + l)
                elif l[0] == "U":
                    U.setdefault((int(c[1], 16), c[2]), l)
                elif l[0] == "X":
                    print(f"NOT PUT BACK {n}: {l[2:300]}")
                elif l[0] == "P":
                    P.add(int(c[1], 16))
    return F, O, D, U, P


def thin(batches, F, O):
    """Felghana (every block is a target): the functions whose blocks the altered calls reached least"""
    size, blk = {}, collections.defaultdict(set)
    for b in batches:
        b = b if os.path.isdir(b) else os.path.join(EPHE, "rhost-runs", b)
        for n in sorted(os.listdir(b)):
            L = read(os.path.join(b, n, "perturb_in.txt"))
            if not L:
                continue
            if "L" not in L:
                return
            for l in L:
                if l[0] == "F":
                    size[int(l.split()[1], 16)] = int(l.split()[2], 16)
            k = sorted(size)
            for l in L:
                if l[0] == "O" and (i := bisect.bisect_right(k, int(l[2:], 16)) - 1) >= 0 and k[i] + 20 <= int(l[2:], 16) < size[k[i]]:
                    blk[k[i]].add(int(l[2:], 16))
    g = {f: len([b for b in blk[f] if O.get(b)]) for f in F}
    print(f"blocks compared in the functions tried: {sum(g.values())} of {sum(len(blk[f]) for f in F)}; never called: "
          + (" ".join("%x" % f for f in sorted(set(size) - set(F))) or "none"))
    for f in sorted(F, key=lambda f: g[f] - len(blk[f]))[:12]:
        if len(blk[f]) > g[f]:
            print(f"  {f:08x} {len(blk[f]) - g[f]:4d} of {len(blk[f]):4d} blocks not reached: " + " ".join("%x" % b for b in sorted(blk[f]) if not O.get(b))[:150])


def show(batches):
    F, O, D, U, P = gather(batches)
    t = sum(F.values(), collections.Counter())
    print(f"{len(F)} functions tried, {t['att']} attempts ({t['att'] * 1000 / max(1, t['ms']):.0f} a second), {t['cmp']} compared; retail: "
          f"{t['fault']} faults, {t['throw']} throws, {t['time']} timeouts, {t['host']} would reach the host; {t['div']} divergent")
    print(f"{sum(v > 0 for v in O.values())} never-run blocks entered and equal, {sum(v == 0 for v in O.values())} entered only without a comparison; "
          f"{len(P)} run by the play itself")
    thin(batches, F, O)
    print(f"not judged ({len(U)} functions):")
    for (f, n), l in sorted(U.items()):
        print("  " + l[:260])
    rules = [l.split("\t") for l in read(VERDICTS) if l and l[0] != "#"]
    left, by = [], collections.Counter()
    for k, l in sorted(D.items()):
        v = next((r for r in rules if r[0] in ("*", "%x" % k[0]) and re.search(r[1], l)), None)
        if v:
            by[v[0], v[2], v[3]] += 1
        else:
            left.append(l)
    print(f"divergences: {len(D)}, {len(D) - len(left)} with a verdict (perturb_verdicts.tsv):")
    for (f, c, why), n in by.most_common():
        print(f"  {n:4d} {f} {c}: {why[:200]}")
    print(f"open ({len(left)}):")
    for l in left:
        print("  " + l[:420])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--run", nargs="+")
    ap.add_argument("--show", nargs="+")
    ap.add_argument("--add", nargs="+")
    ap.add_argument("--only")
    ap.add_argument("--module", nargs="+", help="Felghana (DE_ED=ysf): the functions of these ports/<module>.json")
    ap.add_argument("--force", nargs="+", metavar="NAME", help="Felghana: also these functions whose row says no_shadow (not what ends a thread or a device)")
    ap.add_argument("--open", action="store_true", help="only the functions blocks.py still counts open blocks in")
    ap.add_argument("--k", type=int, default=60)
    ap.add_argument("--states", type=int, default=2)
    ap.add_argument("--frames", type=int)
    ap.add_argument("--check", action="store_true", help="hash everything tracked before and after each function's attempts (slow)")
    ap.add_argument("--extra", default="", help="more rhost arguments")
    ap.add_argument("--retry", type=int, default=6)
    ap.add_argument("--limit", type=int, default=3000)
    ap.add_argument("-j", type=int, default=4)
    a = ap.parse_args()
    if os.environ.get("DE_ED") == "ysf" and a.run and os.environ.get("RHOST_TARGET") != "farm":
        raise SystemExit("perturb: RHOST_TARGET=farm (tools/port/pb sets it): without it the runs get no reference glyphs and end differently")
    if a.run:
        show(run(a))
    if a.show:
        show(a.show)
    if a.add:
        old = {int(l.split()[0], 16): int(l.split()[1]) for l in read(PERTURBED)}
        for v, n in gather(a.add)[1].items():
            if n:
                old[v] = old.get(v, 0) + n
        open(PERTURBED, "w").write("".join(f"{v:08x} {n}\n" for v, n in sorted(old.items())))
        print(f"{len(old)} blocks in {PERTURBED}")


if __name__ == "__main__":
    main()
