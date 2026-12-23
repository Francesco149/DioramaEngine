#!/usr/bin/env python3
"""blocks.py — which basic blocks of Ys VI's ported game functions no recorded run has executed, and what stands in front of them.

  blocks.py                          counts per class, then the open functions by weight (bytes)
  blocks.py --src gmlist.c [--cls null]   the edges into never-run blocks of a src/ file ('all'): FROM>TO and the condition that holds on
                                     it ("e load 0x579bf8,0" = taken when that dword equals 0; R = a register)
  blocks.py --run NAME|RE.. [--add]  pure retail on the farm with a breakpoint on every block; what it adds, the fewest runs that hold it
  blocks.py --new BATCH.. [--add]    the same for coverage batches already there; --add merges into the hits

Input: $DIORAMA_EPHE/gaps/blocks_in.txt (every block, IDA), hitblocks.txt (the ones retail ran: filed scenarios + one-time sweeps),
the exe's bytes ($DIORAMA_GAME), the IDA function list, docs/port-ledger.md (kind "game", port name, src/ file). Left out: functions
of docs/findings/unreached.md, library functions.

Method: the control flow graph of each function (jump tables included). A never-run block is `open` while a path of uncut edges
leads to it from a run block; an edge is cut when a rule or blocks_verdicts.tsv names its class, and blocks behind cut edges only
take the class of the cut. The rules, each decided from the disassembly:
  throw     every path from here ends in _CxxThrowException
  data      a case of the motion VM / script VM that no shipped .ASO / no .XSO of a reachable map asks for
  crtcheck  the block calls the CRT's invalid-parameter report (checked iterators)
  steam     the block initialises the Steam API
  rng       the inlined random generator at the end of its 351-entry table (0x15f): refilled by the shared 0x40c550
  zerolen   a vector of length exactly 0 (test ah,44h) is not divided by its length
  idiom     compiler idioms: signed % with a negative dividend (and; jns; dec; or; inc), unsigned → float (fadd 2^32)
  pool      0 from a fixed object pool: the pool is full        alloc     0 from new / malloc
  file      a loader failed: a missing or corrupt file            system    a Windows / COM / device call failed
  null      a NULL check on a register the other way uses as an address, or on an address sum. NOT a proof: only "never NULL so far"
  twin      the port has one C function for several of the exe's, and the same condition ran in another of them
  pad       the jump a loop's alignment leaves behind (no way in)
  unwind    no way in, outside the function's body: an exception handler
A never-run block that altered calls entered with the port equal to retail (tools/rhost/perturb.py, gaps/perturbed.tsv: block, compared
attempts, 3 counted per run) is `perturbed` whatever a rule says of it: compared, but on states no play reached.
An open block whose counterpart in Felghana's exe ran there, from the same C with no DE_GAME_YSF in it (ysftwin.py, gaps/ysf-twin.tsv), is `ysf-twin`: weaker
than run, the state it needs here was never built.
blocks_verdicts.tsv: verdicts by reading (dead, hardware, library, steam, read = compared with the port line by line, …); a line that
fits no edge any more is reported."""
import argparse
import bisect
import collections
import os
import re
import struct
import sys

import capstone
from capstone import x86

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
IDA = os.path.join(EPHE, "decompiled-ida", "dx9")
DATA = os.path.join(EPHE, "gaps")
EXE = os.path.join(os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), "ys6_win_dx9.exe")
VERDICTS = os.path.join(HERE, "blocks_verdicts.tsv")


class Exe:
    def __init__(self, path=EXE):
        self.b = open(path, "rb").read()
        pe = struct.unpack_from("<I", self.b, 0x3C)[0]
        n, opt = struct.unpack_from("<H", self.b, pe + 6)[0], struct.unpack_from("<H", self.b, pe + 20)[0]
        self.sec = []
        for i in range(n):
            o = pe + 24 + opt + 40 * i
            vs, va, rs, ra = struct.unpack_from("<4I", self.b, o + 8)
            self.sec.append((0x400000 + va, max(vs, rs), rs, ra))

    def off(self, va):
        for a, n, rs, ra in self.sec:
            if a <= va < a + n and va - a < rs:
                return va - a + ra
        return None

    def u32(self, va):
        o = self.off(va)
        return None if o is None else struct.unpack_from("<I", self.b, o)[0]


def read_funcs():
    out = []
    for l in open(os.path.join(IDA, "functions_ida.tsv")).readlines()[1:]:
        c = l.rstrip("\n").split("\t")
        out.append((int(c[0], 16), int(c[1]), c[2], c[3] not in ("0", "")))
    return sorted(out)


def read_ledger():
    led = {}
    for l in open(os.path.join(ROOT, "docs", "port-ledger.md")):
        m = re.match(r"\| `0x([0-9a-f]+)` \| `([^`]*)` \| (\d+) \| (\w+) \| ([^|]*) \| (.*) \|", l)
        if m:
            led[int(m[1], 16)] = (m[4], m[5].strip(" `"), m[6].split(",")[0])
    return led


def read_vas(p):
    return {int(l.split()[0], 16) for l in open(p) if l.strip()}


class Graph:
    """the blocks of the game functions, their instructions and edges"""

    def __init__(self, hits):
        self.exe = Exe()
        self.F = read_funcs()
        self.V = [f[0] for f in self.F]
        self.F0 = set(self.V)
        self.led = read_ledger()
        self.B = sorted(read_vas(os.path.join(DATA, "blocks_in.txt")))
        self.H = hits
        self.unreached = {int(x, 16) for x in re.findall(r"^\| `0x([0-9a-f]+)`", open(os.path.join(
            ROOT, "docs", "findings", "unreached.md")).read(), re.M)}
        self.imp = {}
        for l in open(os.path.join(IDA, "imports_ida.tsv")).readlines()[1:]:
            c = l.rstrip("\n").split("\t")
            self.imp[int(c[0], 16)] = c[2]
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True
        self.ins, self.succ, self.pred, self.fn, self.end = {}, {}, collections.defaultdict(list), {}, {}
        bs = set(self.B)
        # every constant of the code that points into code: where one switch's table ends, the next begins
        sec = self.exe.sec[0]
        code = self.exe.b[sec[3]:sec[3] + sec[2]]
        self.tabs = {v for o in range(len(code) - 3) if code[o + 3] == 0 and code[o + 2] in range(0x40, 0x53)
                     for v in (struct.unpack_from("<I", code, o)[0],) if code[o - 1] in range(0x80, 0xC0) or code[o - 2] == 0xFF}
        for i, b in enumerate(self.B):
            f = self.F[bisect.bisect(self.V, b) - 1]
            if f[0] not in self.led or self.led[f[0]][0] != "game" or f[0] in self.unreached:
                continue
            nx = self.B[i + 1] if i + 1 < len(self.B) else f[0] + f[1]
            lim = min(nx, b + 0x4000)
            if self.F[bisect.bisect(self.V, nx) - 1][0] != f[0]:
                lim = f[0] + f[1] if f[0] + f[1] > b else nx     # past its function's size: an EH funclet / a chunk
            o, L = self.exe.off(b), []
            for x in md.disasm(self.exe.b[o:o + lim - b], b):
                L.append(x)
                if x.mnemonic in ("jmp", "ret", "int3") or x.mnemonic[0] == "j":
                    break
            self.fn[b], self.ins[b] = f[0], L
            self.end[b] = L[-1].address + L[-1].size
            s, t = [], L[-1]
            if t.mnemonic == "jmp":
                op = t.operands[0]
                if op.type == x86.X86_OP_IMM:
                    s = [(op.imm & 0xFFFFFFFF, "jmp")]
                elif op.type == x86.X86_OP_MEM and op.mem.scale == 4:
                    s = [(v, "case") for v in self.table(op.mem.disp & 0xFFFFFFFF, bs, f[0], max(f[0] + f[1], nx))]
            elif t.mnemonic[0] == "j":
                s = [(t.operands[0].imm & 0xFFFFFFFF, "taken"), (self.end[b], "fall")]
            elif t.mnemonic not in ("ret", "int3") and not self.noreturn(t):
                s = [(self.end[b], "next")]
            self.succ[b] = [(v, k) for v, k in dict(s).items() if v in bs]
        for b, s in self.succ.items():
            self.succ[b] = s = [(v, k) for v, k in s if v in self.ins and (self.fn[v] == self.fn[b] or v not in self.F0)]
            for v, k in s:
                self.pred[v].append((b, k))

    def table(self, a, bs, lo, hi):
        out = []
        while len(out) < 1024:
            v = self.exe.u32(a + 4 * len(out))
            if v is None or not lo <= v < hi or out and a + 4 * len(out) in self.tabs:
                break
            out.append(v)
        return [v for v in out if v in bs]

    def target(self, x):
        """call → name of what it calls ('import:NAME', 'sub:VA', 'mem' / 'reg' for a pointer)"""
        op = x.operands[0]
        if op.type == x86.X86_OP_IMM:
            return "sub:%x" % (op.imm & 0xFFFFFFFF)
        if op.type == x86.X86_OP_MEM and not op.mem.base and not op.mem.index:
            return "import:" + self.imp.get(op.mem.disp & 0xFFFFFFFF, "?%x" % (op.mem.disp & 0xFFFFFFFF))
        return "mem" if op.type == x86.X86_OP_MEM else "reg"

    def name(self, va):
        i = bisect.bisect(self.V, va) - 1
        return self.F[i][2] if self.V[i] == va else "%x" % va

    def noreturn(self, x):
        return x.mnemonic == "call" and "CxxThrowException" in self.callee(x)

    def callee(self, x):
        t = self.target(x)
        return self.name(int(t[4:], 16)) if t.startswith("sub:") else t

    # --- where a tested value comes from -------------------------------------------------------------------------------------------------
    def flags(self, b):
        """the instruction that set the flags block b's jump reads (its index), or None"""
        L = self.ins[b]
        for i in range(len(L) - 2, -1, -1):
            if x86.X86_REG_EFLAGS in L[i].regs_access()[1] or L[i].mnemonic in ("sahf",):
                return i
            if L[i].mnemonic == "call":
                return None
        return None

    def source(self, b, i, reg, depth=0):
        """where register `reg` got its value before instruction i of block b, walking up single predecessors:
        ('call', callee) | ('load', text) | ('lea', text) | ('imm', n) | ('arg',) | ('this',) | ('?',)"""
        L = self.ins[b]
        for k in range(i - 1, -1, -1):
            x = L[k]
            if x.mnemonic == "call" and reg in ("eax", "ecx", "edx"):
                return ("call", self.callee(x)) if reg == "eax" else ("?",)
            if reg not in [x.reg_name(r) for r in x.regs_access()[1]] and not (
                    reg in ("eax", "ebx", "ecx", "edx") and any(x.reg_name(r) in (reg[1:], reg[1] + "l", reg[1] + "h")
                                                                for r in x.regs_access()[1])):
                continue
            o = x.operands
            if x.mnemonic == "mov" and o[1].type == x86.X86_OP_REG:
                return self.source(b, k, x.reg_name(o[1].reg), depth)
            if x.mnemonic == "mov" and o[1].type == x86.X86_OP_MEM:
                m = o[1].mem
                if m.base and x.reg_name(m.base) in ("esp", "ebp") and not m.index:
                    return ("stack", x.op_str.split(", ", 1)[1])
                return ("load", re.sub(r"\be[a-ds][xip]\b", "R", x.op_str.split("[", 1)[1][:-1]))
            if x.mnemonic == "mov" and o[1].type == x86.X86_OP_IMM:
                return ("imm", o[1].imm & 0xFFFFFFFF)
            if x.mnemonic == "lea":
                return ("lea", x.op_str.split(", ", 1)[1])
            if x.mnemonic == "add" and o[1].type == x86.X86_OP_IMM:
                return ("lea", "+%x" % o[1].imm)
            if x.mnemonic == "xor" and o[0].type == o[1].type == x86.X86_OP_REG and o[0].reg == o[1].reg:
                return ("imm", 0)
            return ("op", x.mnemonic)
        p = [q for q, _ in self.pred[b]]
        if len(p) == 1 and depth < 12 and p[0] != b:
            return self.source(p[0], len(self.ins[p[0]]), reg, depth + 1)
        if not p and b == self.fn[b]:
            return ("this",) if reg == "ecx" else ("?",)
        return ("phi",) if p else ("?",)

    def cond(self, b, v, kind):
        """edge b → v as (relation that holds on it, left source, right): the tested value of a jcc after test / cmp"""
        i = self.flags(b)
        L = self.ins[b]
        j = L[-1].mnemonic
        neg = {"je": "jne", "jne": "je", "jl": "jge", "jge": "jl", "jg": "jle", "jle": "jg", "ja": "jbe", "jbe": "ja", "jb": "jae",
               "jae": "jb", "js": "jns", "jns": "js", "jp": "jnp", "jnp": "jp", "jo": "jno", "jno": "jo"}
        rel = j if kind == "taken" else neg.get(j, "?")
        if i is None:
            return rel, ("?",), "?"
        x = L[i]
        o = x.operands
        if x.mnemonic == "test" and o[0].type == o[1].type == x86.X86_OP_REG and o[0].reg == o[1].reg:
            return rel, self.source(b, i, x.reg_name(o[0].reg)), "0"
        if x.mnemonic == "cmp":
            if o[0].type == x86.X86_OP_REG:
                l = self.source(b, i, x.reg_name(o[0].reg))
            else:
                m = o[0].mem
                l = ("load" if not (m.base and x.reg_name(m.base) in ("esp", "ebp")) else "stack",
                     re.sub(r"\be[a-ds][xip]\b", "R", x.op_str.split("[", 1)[1].split("]")[0]))
            if o[1].type == x86.X86_OP_IMM:
                r = "%x" % (o[1].imm & 0xFFFFFFFF)
            elif o[1].type == x86.X86_OP_REG:
                s = self.source(b, i, x.reg_name(o[1].reg))
                r = "%x" % s[1] if s[0] == "imm" else str(s)
            else:
                r = "[" + x.op_str.rsplit("[", 1)[1]
            return rel, l, r
        return rel, ("op", x.mnemonic + " " + x.op_str), "0"

    # --- the rules ----------------------------------------------------------------------------------------------------------------------
    POOL = re.compile(r"(Pool\w*|ItemQueue|Mempool)_*Alloc_")
    LOAD = re.compile(r"^(unpack_load|nnk_|File__(Open|Read)|sub_4DE640|sub_4E7F80|sub_4DCCD0|ani_load|AnimObj__|anitex_create)")
    NEW = re.compile(r"^(\?\?2@|\?\?_U@|_malloc|_calloc|_realloc)")
    DEV = re.compile(r"^(d3d[vi]buf_|draw_alloc_n|Object_425A10__|FontObj4DF|DirectSoundCreate8|InitSoundSystem|rd_init|pump_frame)")

    # a switch over a motion function's number − 2 (its byte table): the numbers the shipped .ASO call decide it
    DATA_SWITCH = {0x402A62: 0x403304, 0x404947: 0x405C4C}

    def aso_functions(self):
        if not hasattr(self, "_aso"):
            sys.path.insert(0, os.path.join(ROOT, "tools", "formats"))
            import gamefs
            A, self._aso = gamefs.Archive(), set()
            for n in A.names(".ASO"):
                d = A.get(n)
                c = struct.unpack_from("<I", d, 8)[0]
                for i in range(c):
                    o, ln = struct.unpack_from("<II", d, 16 + 20 * i + 8)
                    code = struct.unpack_from("<%dI" % ln, d, 16 + 20 * c + o)
                    pc = 0
                    while pc < ln:
                        w = code[pc]
                        pc += 1 + (w & 0xFFF if w >> 24 == 2 else 0 if w >> 24 == 1 else 1)
                        if w >> 24 == 2:
                            self._aso.add(w >> 12 & 0xFFF)
        return self._aso

    # the script VM's two switches: by opcode, by script function
    SCRIPT_SWITCH = {0x49172D: "ops", 0x49175A: "functions"}

    def script_use(self):
        """what the scripts of the maps a player can reach use (tools/formats/reach.py's graph)"""
        if not hasattr(self, "_use"):
            sys.path.insert(0, os.path.join(ROOT, "tools", "formats"))
            import gamefs
            import reach
            import scene
            import xso
            A = gamefs.Archive()
            und = {("MAP\\" + m["dir"]).upper() for m in reach.graph(A, scene.maps(A)[2])[1]}
            self._use = {"ops": set(), "functions": set()}
            for n in A.names(".XSO"):
                if n.rsplit("\\", 1)[0].upper() + "\\" in und:
                    continue
                d = A.get(n)
                x = xso.parse(d)
                for e in x["entries"]:
                    for _, op, fn, _ in xso.walk(d, x["base"], e):
                        self._use["ops"].add(op)
                        if op == 2:
                            self._use["functions"].add(fn)
        return self._use

    def throws(self):
        """blocks from which every path ends in a _CxxThrowException"""
        T = {b for b, L in self.ins.items() if any(self.noreturn(x) for x in L)}
        while True:
            n = {b for b, s in self.succ.items() if b not in T and s and all(v in T for v, _ in s)}
            if not n:
                return T
            T |= n

    def is_pointer(self, b, v, reg):
        """does the other way out of b use the register as an address (or as `this`)?"""
        o = [w for w, _ in self.succ[b] if w != v]
        for _ in range(3):
            if not o:
                return False
            for x in self.ins[o[0]]:
                for p in x.operands:
                    if p.type == x86.X86_OP_MEM and reg in (x.reg_name(p.mem.base) if p.mem.base else "",
                                                            x.reg_name(p.mem.index) if p.mem.index else ""):
                        return True
                if x.mnemonic == "push" and x.op_str == reg:
                    return False
                if x.mnemonic == "call":
                    return reg == "ecx"
                if x.operands and x.operands[0].type == x86.X86_OP_REG and x.reg_name(x.operands[0].reg) == reg and x.mnemonic == "mov":
                    return False
            o = [w for w, _ in self.succ[o[0]]]
        return False

    def rule(self, b, v, kind):
        """the class of the edge b → v when the disassembly alone decides it, else None"""
        if v in self.T:
            return "throw"
        if kind == "case" and b in self.DATA_SWITCH:
            t = self.exe.off(self.DATA_SWITCH[b])
            jt = self.ins[b][-1].operands[0].mem.disp & 0xFFFFFFFF
            used = {self.exe.u32(jt + 4 * self.exe.b[t + f - 2]) for f in self.aso_functions() if f - 2 <= 0xD7}
            return None if v in used else "data"
        if kind == "case" and b in self.SCRIPT_SWITCH:
            jt = self.ins[b][-1].operands[0].mem.disp & 0xFFFFFFFF
            return None if v in {self.exe.u32(jt + 4 * n) for n in self.script_use()[self.SCRIPT_SWITCH[b]]} else "data"
        if kind not in ("taken", "fall"):
            return None
        rel, l, r = self.cond(b, v, kind)
        L = self.ins[v]
        i = self.flags(b)
        x = self.ins[b][i] if i is not None else None
        for y in L[:6]:
            if y.mnemonic == "call" and self.callee(y).startswith("InvalidParameterWrapper"):
                return "crtcheck"
            if y.mnemonic == "call" and "SteamInternal" in self.callee(y):
                return "steam"
        if rel == "je" and r == "15f":
            return "rng"
        if x is not None and x.mnemonic == "test" and x.op_str == "ah, 0x44":
            o = [w for w, _ in self.succ[b] if w != v]
            if o and any(y.mnemonic.startswith("fdiv") for y in self.ins[o[0]][:14]) and not any(
                    y.mnemonic.startswith("fdiv") for y in L):
                return "zerolen"
        if rel == "js" and x.mnemonic == "and" and [y.mnemonic for y in L][:3] == ["dec", "or", "inc"]:
            return "idiom"
        if len(L) and L[0].mnemonic == "fadd" and L[0].operands[0].type == x86.X86_OP_MEM and rel in ("jl", "js"):
            if self.exe.u32(L[0].operands[0].mem.disp & 0xFFFFFFFF) == 0x4F800000 or L[0].operands[0].size == 8:
                return "idiom"
        if l[0] == "call":
            c = l[1]
            if self.POOL.search(c) and rel == "je":
                return "pool"
            if self.NEW.match(c) and rel == "je":
                return "alloc"
            if self.LOAD.match(c) and rel in ("je", "jl"):
                return "file"
            if c.startswith("import:") or self.DEV.match(c) and rel in ("je", "jl"):
                return "system"
            if c in ("reg", "mem") and rel == "jl" and r == "0":
                return "system"
        if rel == "je" and r == "0" and x is not None:
            if x.mnemonic == "test" and x.operands[0].type == x86.X86_OP_REG and self.is_pointer(b, v, x.reg_name(x.operands[0].reg)):
                return "null"
            if l[0] == "lea":
                return "null"
        return None

    def norm(self, x):
        if x.mnemonic == "call" and x.operands[0].type == x86.X86_OP_IMM:
            return "call"
        return x.mnemonic if x.mnemonic[0] == "j" else x.mnemonic + " " + x.op_str

    def sig(self, b, v, kind):
        """an edge's text without addresses of code: port function, condition, the block it leads to"""
        i = self.flags(b)
        L = self.ins[b]
        c = re.sub(r"\b(e?[a-d][xlh]|e[sd]i|ebp)\b", "R", self.norm(L[i])) if i is not None else ""
        return (self.led[self.fn[b]][1], kind, L[-1].mnemonic, c, sum(x.mnemonic == "call" for x in self.ins[v]))

    def twins(self):
        """the signatures of the run edges of the port functions that stand for more than one function of the exe"""
        n = collections.Counter(self.led[f][1] for f in set(self.fn.values()))
        self.multi = {k for k, c in n.items() if k and c > 1}
        return {self.sig(b, v, k) for b, s in self.succ.items() if b in self.H and self.led[self.fn[b]][1] in self.multi
                for v, k in s if v in self.H}

    def describe(self, b, v, kind):
        """an edge's condition as text: "e load 0x579bf8,0" = taken when the dword at 0x579bf8 equals 0"""
        if kind not in ("taken", "fall"):
            return kind
        rel, l, r = self.cond(b, v, kind)
        t = " ".join(map(str, l))[:60]
        i = self.flags(b)
        if t.startswith(("phi", "?", "op")) and i:
            x = self.ins[b][i - 1]
            t += "{" + (x.mnemonic + " " + x.op_str)[:40] + "}"
        return f"{rel[1:]} {t},{str(r)[:26]}".replace("dword ptr ", "").replace("byte ptr ", "")

    def verdict(self, b, v, kind):
        """the class blocks_verdicts.tsv gives the edge (first line that fits), else None"""
        f = self.fn[b]
        names = {"%x>%x" % (b, v), "va:%x" % f, "fn:" + self.led[f][1], "src:" + self.led[f][2].rsplit("/", 1)[-1]}
        for where, rx, cls, _ in self.verdicts:
            if where in names and re.search(rx, self.describe(b, v, kind)):
                self.used[where, rx] += 1
                return cls
        return None

    def classify(self):
        """→ {never-run block: class}; 'open' = reached from a run block over edges no rule or verdict cuts"""
        self.T = self.throws()
        self.used = collections.Counter()
        self.verdicts = [l.rstrip("\n").split("\t") for l in open(VERDICTS) if l.strip() and l[0] != "#"] if os.path.exists(VERDICTS) else []
        tw = self.twins()
        cut = {}
        for b, s in self.succ.items():
            for v, k in s:
                if v not in self.H:
                    c = self.rule(b, v, k) or self.verdict(b, v, k)
                    if not c and self.led[self.fn[b]][1] in self.multi and self.sig(b, v, k) in tw:
                        c = "twin"
                    if c:
                        cut[b, v] = c
        never = [b for b in self.ins if b not in self.H]
        got, work = {}, []
        for b in never:
            for q, k in self.pred[b]:
                if q in self.H and (q, b) not in cut:
                    work.append(b)
        for b in work:
            got[b] = "open"
        while work:
            b = work.pop()
            for v, _ in self.succ[b]:
                if v not in self.H and v not in got and (b, v) not in cut:
                    got[v] = "open"
                    work.append(v)
        # the rest hangs on cut edges only: the class of the first one above it
        work = [(q, b) for (q, b) in cut if (q in self.H or got.get(q) == "open") and b not in got]
        while work:
            nx = []
            for q, b in work:
                if b in got:
                    continue
                got[b] = cut.get((q, b)) or got[q]
                nx += [(b, v) for v, _ in self.succ[b] if v not in self.H and v not in got]
            work = nx
        sizes = {f[0]: f[1] for f in self.F}
        for b in never:
            if b not in got:
                L = self.ins[b]
                inside = b < self.fn[b] + sizes[self.fn[b]]
                got[b] = ("pad" if len(L) == 1 and L[0].mnemonic == "jmp" and 0 < self.succ[b][0][0] - b <= 16 else
                          "open" if inside else "unwind")
        self.cut = cut
        return got


def run(names):
    """pure retail with a coverage breakpoint on every block, on the farm → the batch directory"""
    sys.path[:0] = [HERE, os.path.join(ROOT, "tools", "farm")]
    os.chdir(ROOT)
    import farm
    import rhost
    known = rhost.all_scenarios()
    names = [n for x in names for n in ([x] if x in known else [k for k in known if re.search(x, k)])]
    ns = argparse.Namespace(jobs=1, edition=None, frames=None, hook=None, dump_at=None, d3d=False, extra="--headless", standalone=False,
                            funcs_file=None, coverage_file=os.path.join(DATA, "blocks_in.txt"))
    _, b = rhost.make_batch(ns, rhost.resolve_runs(names), "blocks")
    for _ in range(6):                                        # systemd-run's scope name collides now and then
        if "RESULT" in farm.run_batch(b, None, 4, 3600, ["coverage.txt"], quiet=True):
            break
    return b


def new_hits(batches, hits):
    per = {}
    for b in batches:
        b = b if os.path.isdir(b) else os.path.join(EPHE, "rhost-runs", b)
        for s in os.listdir(b):
            p = os.path.join(b, s, "coverage.txt")
            if os.path.exists(p):
                per[s] = read_vas(p) | per.get(s, set())
    left = set().union(*per.values()) - hits if per else set()
    new = set(left)
    print(f"{len(per)} runs, {len(new)} blocks no run had reached")
    while left:                                               # the fewest runs that hold them all, greedily
        s = max(per, key=lambda n: len(per[n] & left))
        print(f"  {s}: {len(per[s] & left)}")
        left -= per[s]
    return new


def classes(g):
    """never-run block → class, the blocks altered calls have compared taken out of the others"""
    k = g.classify()
    pt = os.path.join(DATA, "perturbed.tsv")
    for l in open(pt) if os.path.exists(pt) else ():
        b = int(l.split()[0], 16)
        if b in k:
            k[b] = "perturbed"
    pt = os.path.join(DATA, "ysf-twin.tsv")
    for l in open(pt) if os.path.exists(pt) else ():
        b = int(l.split()[0], 16)
        if k.get(b) == "open":
            k[b] = "ysf-twin"
    return k


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", action="append", help="list the open edges of this src/ file (repeatable; 'all')")
    ap.add_argument("--cls", default="open", help="with --src: the class to list (default open)")
    ap.add_argument("--hits", default=os.path.join(DATA, "hitblocks.txt"), help="the blocks retail has run")
    ap.add_argument("--run", nargs="+", metavar="NAME|RE", help="block coverage of these scenarios on the farm")
    ap.add_argument("--new", nargs="+", metavar="BATCH", help="what these coverage batches add")
    ap.add_argument("--add", action="store_true", help="with --run / --new: merge it into the hits")
    a = ap.parse_args()
    hits = read_vas(a.hits)
    if a.run or a.new:
        n = new_hits((a.new or []) + ([run(a.run)] if a.run else []), hits)
        if a.add:
            hits |= n
            open(a.hits, "w").write("".join("%08x\n" % v for v in sorted(hits)))
        return
    g = Graph(hits)
    k = classes(g)
    size = lambda b: g.end[b] - b
    if a.src:
        for f in sorted({v[2] for v in g.led.values()}):
            if "all" not in a.src and f.rsplit("/", 1)[-1] not in a.src:
                continue
            last = None
            for b in sorted(g.ins):
                if g.led[g.fn[b]][2] != f or not (b in g.H or k[b] == "open"):
                    continue
                for v, kd in g.succ[b]:
                    if v in g.H or (g.cut.get((b, v)) or k[v]) != a.cls or (b not in g.H and a.cls == "open"):
                        continue
                    if g.fn[b] != last:
                        last = g.fn[b]
                        print(f"{f} {last:x} {g.led[last][1]}")
                    print(f"    {b:x}>{v:x} {g.describe(b, v, kd)}")
        return
    n, by = collections.Counter(k.values()), collections.Counter()
    for b in k:
        by[k[b]] += size(b)
    print(f"{len(g.ins)} blocks of ported game functions, {len(k)} never run ({sum(by.values())} bytes)")
    for c, x in n.most_common():
        print(f"  {c:9s} {x:5d} blocks {by[c]:6d} bytes")
    for w, rx, *_ in g.verdicts:
        if not g.used[w, rx]:
            print(f"  verdict without an edge: {w} {rx}")
    per = collections.defaultdict(lambda: [0, 0])
    for b in k:
        if k[b] == "open":
            per[g.fn[b]][0] += 1
            per[g.fn[b]][1] += size(b)
    for f, (x, y) in sorted(per.items(), key=lambda t: -t[1][1]):
        print(f"{y:6d} B {x:3d} {f:x} {g.led[f][1] or g.name(f)} {g.led[f][2]}")


if __name__ == "__main__":
    main()
