#!/usr/bin/env python3
"""x86.py — what every function of a retail exe takes, leaves alone and gives back, from its machine code (Felghana is link-time
compiled: arguments in any register, callers that count on registers a callee happens not to touch).

  tools/cap python3 tools/port/x86.py build [ysf]      all functions → $DIORAMA_EPHE/xgame/x86-<ed>.json (~3 min, 1 GB)
  python3 tools/port/x86.py show VA [ysf]              one function: arguments, results, clobbers, call sites with the ESP depth

Facts per function: `args` {register: bits used (1 low byte, 2 second byte, 4 the upper half)}, `nstk` stack argument dwords,
`pops`, `st_in` / `st_out` x87 values taken / left, `clob` {register: bits it may change}, `out` {register: bits some caller reads
after the call although this function changes them} = its results, `ptr` its address is taken (callers it cannot see: eax may
count), `sites` [[site, target | null, depth, align, tail, dwords]] (depth = entry ESP − ESP at the call, the arguments pushed;
align: the frame's and esp,-N, [N, k] when it is taken of entry − k and not of entry − 4; dwords: the callee's stack arguments, null = unknown).
`ok` false: the stack did not balance (an indirect call whose popped bytes could not be told, a CRT helper): `why`.
Method: forward symbolic run per function (registers, stack slots), callee summaries to a fixed point; then liveness backwards over
all callers. IDA gives function bounds and names only. Leads for a person, checked again at run time by the shadow (hooks.c).
"""
import json
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "xgame"))
import xlib  # noqa: E402

REGS = ["eax", "ecx", "edx", "ebx", "esi", "edi", "ebp"]
SUB = {}
for i, r in enumerate(REGS):
    SUB[r] = (i, 7)
    SUB[r[1:]] = (i, 3)
for i, r in enumerate(["al", "cl", "dl", "bl"]):
    SUB[r] = (i, 1)
    SUB[r[0] + "h"] = (i, 2)
STD = {0: 7, 1: 7, 2: 7}                                  # the ABI's scratch registers
CALLEE = 0
for i in (3, 4, 5, 6):
    CALLEE |= 7 << (3 * i)
FPOP = {"fstp": 1, "fistp": 1, "fisttp": 1, "faddp": 1, "fmulp": 1, "fsubp": 1, "fsubrp": 1, "fdivp": 1, "fdivrp": 1, "fcomp": 1, "ficomp": 1, "fucomp": 1,
        "fcompp": 2, "fucompp": 2, "fcomip": 1, "fucomip": 1, "fcompi": 1, "fucompi": 1, "fyl2x": 1, "fyl2xp1": 1, "fpatan": 1, "fbstp": 1}
FPUSH = {"fld", "fild", "fld1", "fldz", "fldpi", "fldl2e", "fldl2t", "fldlg2", "fldln2", "fptan", "fsincos", "fxtract", "fbld"}
FNEED2 = {"faddp", "fmulp", "fsubp", "fsubrp", "fdivp", "fdivrp", "fcompp", "fucompp", "fyl2x", "fyl2xp1", "fpatan", "fprem", "fprem1", "fscale"}
FNONE = {"fnstcw", "fldcw", "fnstsw", "fstcw", "fstsw", "fnclex", "fninit", "wait", "fwait", "fnstenv", "fldenv", "fnsave", "frstor", "fnop", "ffree", "fincstp", "fdecstp"}
CI1 = re.compile(r"_*CI(sqrt|sin|cos|tan|atan|asin|acos|exp|log|log10|sinh|cosh|tanh)(_\w+)?$")
CI2 = re.compile(r"(_*CI|crt_)(pow|fmod|atan2)(_\w+)?$")


CF = re.compile(r"_(floor|ceil|sqrt|sin|cos|tan|atan|atan2|pow|exp|log|log10|fabs|fmod|modf|ldexp|frexp|atof|strtod|_CIsqrt)$")


def path(ed):
    return os.path.join(xlib.EPHE, "xgame", f"x86-{ed}.json")


def import_pops():
    """stdcall byte counts from the mingw import libraries (_CreateFileA@28)"""
    out = {}
    for lib in ("kernel32", "user32", "gdi32", "advapi32", "winmm", "dinput8", "dsound", "ole32", "shell32", "d3d9", "ws2_32", "oleaut32", "imm32", "version", "d3dx9_43", "wsock32"):
        try:
            p = subprocess.run(["i686-w64-mingw32-gcc", f"-print-file-name=lib{lib}.a"], capture_output=True, text=True).stdout.strip()
            t = subprocess.run(["i686-w64-mingw32-nm", p], capture_output=True, text=True).stdout
        except OSError:
            continue
        for m in re.finditer(r" T _(\w+)@(\d+)\s", t):
            out[m[1]] = int(m[2])
    return out


def joined(x, y):
    """what a register holds where two ways meet: ("m", r) = still the caller's r on one of them (a read of it reads an argument)"""
    if x == y:
        return x
    r = {t[1] for t in (x, y) if t and t[0] in "im"}
    return ("m", r.pop()) if len(r) == 1 else None


def com_method(f, i):
    """"COM+0xe4" when the indirect call at f.ins[i] is a COM method: the last push is the object whose first dword gave the vtable
    (a C++ virtual takes the object in ecx): mov V,[O] … mov F,[V+off] … push O; call F | call [V+off]"""
    def full(o):
        return o[0] == "r" and o[1] in SUB and SUB[o[1]][1] == 7
    def mem(o):                                                      # [reg + disp], no index
        return o[0] == "m" and o[1] in SUB and not o[2]
    o, want, vt, off, obj = f.ins[i][6][0], None, None, None, None
    if mem(o):
        vt, off = o[1], o[4]
    elif full(o):
        want = o[1]
    else:
        return None
    for j in range(i - 1, max(-1, i - 40), -1):
        m, ops = f.ins[j][2], f.ins[j][6]
        if m in ("call", "jmp") or m[0] == "j":
            return None
        if m == "push" and obj is None:
            if not full(ops[0]):
                return None
            obj = ops[0][1]
        elif m == "mov" and want and full(ops[0]) and ops[0][1] == want:
            if not mem(ops[1]):
                return None
            vt, off, want = ops[1][1], ops[1][4], None
        elif m == "mov" and vt and full(ops[0]) and ops[0][1] == vt:
            if not mem(ops[1]) or ops[1][4]:
                return None
            return f"COM+0x{off:x}" if obj in (None, ops[1][1]) and next((q[6][0][1] for q in reversed(f.ins[j:i]) if q[2] == "push" and full(q[6][0])), None) == ops[1][1] else None
    return None


class Fun:
    __slots__ = ("va", "size", "name", "lib", "ins", "ix", "succ", "args", "nstk", "pops", "st_in", "st_out", "clob", "out", "ptr", "sites", "ok", "why", "noret", "used", "retlive", "rettok", "indirect_pops", "reader")


class Prog:
    def __init__(self, ed):
        self.x = xlib.Exe(ed)
        self.md = self.x.md
        self.imp = {}
        pops = import_pops()
        for l in open(os.path.join(xlib.IDA, ed, "imports_ida.tsv"), encoding="utf-8"):
            c = l.rstrip("\n").split("\t")
            if c[0] != "iat_va":
                self.imp[int(c[0], 16)] = (c[2], pops.get(c[2]))
        self.noret = set()
        self.idaargs = {}
        for l in open(os.path.join(xlib.IDA, ed, "functions_ida.tsv"), encoding="utf-8"):
            c = l.rstrip("\n").split("\t")
            if c[0] != "va":
                if "__noreturn" in c[8]:
                    self.noret.add(int(c[0], 16))
                self.idaargs[int(c[0], 16)] = int(c[5]) if c[5].isdigit() else 0
        self.f = {}

    # ---- decoding: one compact tuple per instruction
    def decode(self, va):
        size, name, lib = self.x.fn[va]
        f = Fun()
        f.va, f.size, f.name, f.lib = va, size, name, lib
        f.ins, f.ix, f.succ = [], {}, []
        f.args, f.nstk, f.pops, f.st_in, f.st_out = {}, 0, 0, 0, 0
        f.clob, f.out, f.ptr, f.sites, f.ok, f.why, f.noret, f.used, f.retlive, f.rettok, f.indirect_pops, f.reader = dict(STD), {}, False, [], True, "", va in self.noret, set(), 0, None, {}, {}
        code = self.x.bytes(va, size)
        rn = self.md.reg_name
        from capstone import x86 as X
        todo, seen, raw = [va], set(), {}
        while todo:
            a = todo.pop()
            while a not in seen and va <= a < va + size:
                seen.add(a)
                i = (list(self.md.disasm(code[a - va:a - va + 16], a, 1)) or [None])[0]     # (a generator left half-way leaks its cs_insn)
                if i is None:
                    f.ok, f.why = False, f"undecodable at {a:x}"
                    break
                m = i.mnemonic.split()[-1]
                pre = i.mnemonic.split()[0] if " " in i.mnemonic else ""
                rd = wr = 0
                R, W = i.regs_access()
                for q in R:
                    s = SUB.get(rn(q))
                    if s:
                        rd |= s[1] << (3 * s[0])
                for q in W:
                    s = SUB.get(rn(q))
                    if s:
                        wr |= s[1] << (3 * s[0])
                ops = []
                for o in i.operands:
                    if o.type == X.X86_OP_REG:
                        ops.append(("r", rn(o.reg)))
                    elif o.type == X.X86_OP_IMM:
                        ops.append(("i", o.imm & 0xffffffff))
                    else:
                        ops.append(("m", rn(o.mem.base) if o.mem.base else None, rn(o.mem.index) if o.mem.index else None, o.mem.scale, o.mem.disp, o.size))
                if m in ("xor", "sub", "pxor") and len(ops) == 2 and ops[0] == ops[1] and ops[0][0] == "r":
                    rd = 0
                elif m == "and" and len(ops) == 2 and ops[1] == ("i", 0) and ops[0][0] == "r":
                    rd = 0
                elif m == "or" and len(ops) == 2 and ops[1] == ("i", 0xffffffff) and ops[0][0] == "r":
                    rd = 0
                nxt = a + i.size
                succ, tgt = [nxt], None
                if m == "jmp":
                    succ = []
                    if ops[0][0] == "i":
                        tgt = ops[0][1]
                        if va <= tgt < va + size:
                            succ = [tgt]
                    elif ops[0][0] == "m" and ops[0][2] and ops[0][3] == 4:      # a switch
                        t = ops[0][4] & 0xffffffff
                        for k in range(1024):
                            v = struct.unpack("<I", self.x.bytes(t + 4 * k, 4))[0]
                            if not va <= v < va + size:
                                break
                            succ.append(v)
                        succ = sorted(set(succ))
                elif m == "call":
                    tgt = ops[0][1] if ops[0][0] == "i" else None
                elif m[0] == "j" or m.startswith("loop"):
                    tgt = ops[0][1]
                    succ = [nxt, tgt] if va <= tgt < va + size else [nxt]
                elif m in ("ret", "retn", "int3", "ud2"):
                    succ = []
                    if m.startswith("ret"):
                        f.pops = ops[0][1] if ops else 0
                if m == "lea" and ops[1][1] == ops[0][1] and not ops[1][2] and not ops[1][4] or m == "mov" and ops[0] == ops[1]:
                    m, rd, wr, ops = "nop", 0, 0, []                 # padding: lea ecx,[ecx+0], mov edi,edi — no use of the register
                raw[a] = (a, i.size, m, pre, rd, wr, tuple(ops), tuple(succ), tgt)
                todo += [s for s in succ if s != nxt]
                if nxt not in succ:
                    break
                a = nxt
        for a in sorted(raw):
            f.ix[a] = len(f.ins)
            f.ins.append(raw[a])
        self.f[va] = f
        return f

    # ---- forward: registers and stack slots
    def forward(self, f, fix=None):
        """fix {site: pops}: for the indirect calls"""
        f.ok, f.why, f.args, f.nstk, f.sites, f.used, f.rettok, f.st_out, unknown = True, "", {}, 0, [], set(), None, 0, []
        if not f.ins:
            f.ok, f.why = False, "no code"
            return
        minst, clob, rets = [0], {}, []
        # state: regs (tuple of 7 tokens), sp (base, off) | None, slots dict, x87 depth, pushes since the last call
        start = (tuple(("i", r) for r in range(7)), (0, 0), {}, 0, 0)
        states, work = {f.va: start}, [f.va]
        guard = 0
        sites = {}

        def use(tok, bits, slot=None):
            if tok and tok[0] in "im":
                f.args[tok[1]] = f.args.get(tok[1], 0) | bits

        def argread(key):
            if key[0] == 0 and key[1] >= 4:
                f.nstk = max(f.nstk, key[1] // 4)

        while work:
            guard += 1
            if guard > 40 * len(f.ins) + 2000:
                f.ok, f.why = False, "no fixed point"
                break
            a = work.pop()
            regs, sp, slots, st, npush = states[a]
            regs, slots = list(regs), dict(slots)
            va, size, m, pre, rd, wr, ops, succ, tgt = f.ins[f.ix[a]]

            def key(o):
                """the stack slot a memory operand names"""
                if o[2]:
                    return None
                if o[1] == "esp":
                    return (sp[0], sp[1] + o[4]) if sp else None
                if o[1] in SUB and SUB[o[1]][1] == 7:
                    t = regs[SUB[o[1]][0]]
                    return (t[1], t[2] + o[4]) if t and t[0] == "s" else None
                return None

            def getslot(k):
                if k in slots:
                    v = slots[k]
                    if v and v[1]:
                        f.used.add(v[1])
                    return v[0] if v else None
                argread(k)
                return None

            is_full = lambda o: o[0] == "r" and o[1] in SUB and SUB[o[1]][1] == 7
            done = False
            if m == "push":
                o = ops[0]
                tok = None
                if o[0] == "r" and is_full(o):
                    tok = regs[SUB[o[1]][0]]
                elif o[0] == "m":
                    k = key(o)
                    if k is not None:
                        tok = getslot(k)
                    for r in range(7):
                        if rd >> (3 * r) & 7:
                            use(regs[r], rd >> (3 * r) & 7)
                elif o[0] == "i":
                    tok = ("c", o[1])
                if sp:
                    sp = (sp[0], sp[1] - 4)
                    slots[sp] = (tok, va if o[0] == "r" else 0)
                saved = o[0] == "r" and is_full(o) and tok == ("i", SUB[o[1]][0]) and SUB[o[1]][0] >= 3
                npush = 0 if saved else npush + 1
                done = True
            elif m == "pop":
                tok = getslot(sp) if sp and sp in slots else None
                if sp:
                    sp = (sp[0], sp[1] + 4)
                if is_full(ops[0]):
                    regs[SUB[ops[0][1]][0]] = tok
                done = True
            elif m == "leave":
                t = regs[6]
                if t and t[0] == "s":
                    sp = (t[1], t[2] + 4)
                    regs[6] = getslot((t[1], t[2]))
                else:
                    sp, regs[6] = None, None
                done = True
            elif m == "mov" and ops[0][0] == "r" and (ops[0][1] == "esp" or is_full(ops[0])):
                o, tok = ops[1], None
                if o[0] == "r":
                    tok = ("s",) + sp if o[1] == "esp" and sp else regs[SUB[o[1]][0]] if o[1] in SUB else None
                elif o[0] == "i":
                    tok = ("c", o[1])
                else:
                    for r in range(7):
                        if rd >> (3 * r) & 7:
                            use(regs[r], rd >> (3 * r) & 7)
                    k = key(o)
                    tok = getslot(k) if k is not None else None
                if ops[0][1] == "esp":
                    sp = (tok[1], tok[2]) if tok and tok[0] == "s" else None
                else:
                    regs[SUB[ops[0][1]][0]] = tok
                done = True
            elif m == "mov" and ops[0][0] == "m" and ops[1][0] == "r" and is_full(ops[1]) and key(ops[0]) is not None:
                slots[key(ops[0])] = (regs[SUB[ops[1][1]][0]], 0)
                done = True
            elif m == "lea" and is_full(ops[0]) and key(ops[1]) is not None:
                k = key(ops[1])
                if k[0] == 0 and k[1] >= 4:
                    argread(k)
                regs[SUB[ops[0][1]][0]] = ("s", k[0], k[1])
                done = True
            elif m in ("add", "sub") and ops[0] == ("r", "esp"):
                v = ops[1][1] if ops[1][0] == "i" else None
                if v is None or not sp:
                    sp = None
                else:
                    v = v - (1 << 32) if v >> 31 else v
                    sp = (sp[0], sp[1] + (v if m == "add" else -v))
                npush = 0
                done = True
            elif m in ("add", "sub") and is_full(ops[0]) and ops[1][0] == "i" and (regs[SUB[ops[0][1]][0]] or (0,))[0] == "s":
                t = regs[SUB[ops[0][1]][0]]
                v = ops[1][1]
                v = v - (1 << 32) if v >> 31 else v
                regs[SUB[ops[0][1]][0]] = ("s", t[1], t[2] + (v if m == "add" else -v))
                done = True
            elif m == "and" and ops[0] == ("r", "esp"):
                n = (-ops[1][1]) & 0xffffffff
                sp = ((n if sp[1] == -4 else (n, -sp[1])), 0) if sp and sp[0] == 0 else None   # N: the usual push ebp frame; (N, below entry): MSVC's ebx frame
                npush = 0
                done = True
            elif m == "call" or (m == "jmp" and not succ and (tgt is not None or ops[0][0] != "i")):
                tail = m == "jmp"
                for r in range(7):                                   # the target expression reads registers
                    if ops[0][0] != "i" and rd >> (3 * r) & 7:
                        use(regs[r], 7)
                callee = self.f.get(tgt) if tgt is not None else None
                name, pops, imp = None, None, False
                if tgt is not None and (callee is None or callee.size == 6):   # an import's jump stub
                    b = self.x.bytes(tgt, 6)
                    if b[:2] == b"\xff\x25" and struct.unpack("<I", b[2:])[0] in self.imp:
                        name, pops = self.imp[struct.unpack("<I", b[2:])[0]]
                        imp, callee = True, None
                if ops[0][0] == "m" and not ops[0][1] and not ops[0][2] and (ops[0][4] & 0xffffffff) in self.imp:
                    name, pops = self.imp[ops[0][4] & 0xffffffff]
                    imp = True
                elif ops[0][0] == "r" or (ops[0][0] == "m" and tgt is None):
                    t = regs[SUB[ops[0][1]][0]] if ops[0][0] == "r" and ops[0][1] in SUB else None
                    if t and t[0] == "p":                            # an import's address held in a register
                        name, pops = self.imp[t[1]]
                        imp = True
                fname = callee.name if callee else ""
                if callee and ("alloca_probe" in fname or "chkstk" in fname):
                    n = regs[0]
                    sp = (sp[0], sp[1] - n[1]) if sp and n and n[0] == "c" else None
                    regs[0] = None
                    done = True
                else:
                    nst = None
                    if callee:
                        pops, nst, cl, ar = callee.pops, callee.nstk, callee.clob, callee.args
                        if not callee.ok:
                            nst = max(nst, self.idaargs.get(callee.va, 0) if callee.lib else 0)
                        if CI1.match(fname):
                            dst, need = 0, 1
                        elif CI2.match(fname):
                            dst, need = -1, 2
                        elif "ftol" in fname:
                            dst, need = -1, 1
                        elif callee.lib:
                            dst, need = int(bool(CF.match(fname))), 0
                        else:
                            dst, need = callee.st_out - callee.st_in, callee.st_in
                    else:
                        cl, ar, dst, need = STD, {}, 0, 0
                        if imp and pops is not None:
                            nst = pops // 4
                        elif imp:
                            pops, nst = 0, None                      # a cdecl import (msvcrt-like: none here) or an unknown one
                        if re.match(r"D3DXVec[234](Length|Dot)|D3DXMatrixDeterminant|D3DXQuaternionDot", name or ""):
                            dst = 1
                        if fix and va in fix:
                            pops = fix[va]
                        elif not imp and not tail:                   # through a pointer: cdecl when the caller cleans up, else the callee took the pushes
                            pops, j = 4 * npush, f.ix[a] + 1
                            for q in f.ins[j:j + 7]:
                                if q[2] == "add" and q[6][0] == ("r", "esp"):
                                    pops = 0
                                    break
                                if q[2] in ("push", "call", "ret", "pop", "leave", "jmp"):
                                    break
                            unknown.append(va)
                        elif tail and pops is None:
                            pops = 0
                    minst[0] = min(minst[0], st - need)
                    st += dst
                    for r, b in ar.items():
                        use(regs[r], b)
                    base = sp and (sp[0], sp[1] + (4 if tail else 0))
                    for k in range(nst if nst is not None else min(npush, 8)):
                        if base:
                            q = (base[0], base[1] + 4 * k)
                            if q in slots:
                                v = slots[q] and slots[q][0]
                                if nst is not None or not (v and v[0] in "im" and v[1] >= 3):   # (unknown count: a saved register is no argument)
                                    use(getslot(q), 7)
                            elif nst is not None:
                                argread(q)
                            if nst is not None:
                                slots[q] = None
                    if not callee and not name and ops[0][0] != "i":
                        name = com_method(f, f.ix[a])
                    sites[va] = [va, tgt if callee else name, -sp[1] if sp else None, sp[0] if sp else 0, int(tail), nst]
                    for r, b in cl.items():
                        regs[r] = None
                        clob[r] = clob.get(r, 0) | b
                    npush = 0
                    if tail:
                        if callee:
                            f.pops = callee.pops
                        rets.append((tuple(regs), sp, st, a))
                        succ = ()
                    else:
                        sp = (sp[0], sp[1] + pops) if sp else None
                        if callee and callee.noret:
                            succ = ()
                    done = True
            elif m.startswith("ret"):
                rets.append((tuple(regs), sp, st, a))
                done = True
            if not done:
                if m[0] == "f" or m == "wait":
                    if m not in FNONE:
                        mem = any(o[0] == "m" for o in ops)
                        need = 0 if m in FPUSH and m not in ("fptan", "fsincos", "fxtract") else 2 if m in FNEED2 or (m == "fxch") else 1
                        if m == "fld" and not mem and ops:
                            need = 1 + int(re.sub(r"\D", "", ops[0][1]) or 0)
                        minst[0] = min(minst[0], st - need)
                        st += (1 if m in FPUSH else 0) - FPOP.get(m, 0)
                for r in range(7):
                    b = rd >> (3 * r) & 7
                    if b:
                        use(regs[r], b)
                for j, o in enumerate(ops):
                    if o[0] == "m":
                        k = key(o)
                        if k is None:
                            continue
                        n = max(1, (o[5] + 3) // 4)
                        writes = j == 0 and m in ("mov", "fstp", "fst", "fistp", "fist", "fisttp", "fnstcw", "movss", "movsd", "movaps", "fnstsw") or m.startswith("set")
                        for q in range(n):
                            kk = (k[0], (k[1] & ~3) + 4 * q)
                            if writes:
                                slots[kk] = None
                            elif m != "lea":
                                use(getslot(kk), 7)
                for r in range(7):
                    b = wr >> (3 * r) & 7
                    if b:
                        regs[r] = None
                        clob[r] = clob.get(r, 0) | b
                if m == "mov" and is_full(ops[0]) if ops else False:
                    pass
            if m == "mov" and ops[0][0] == "r" and is_full(ops[0]):
                r = SUB[ops[0][1]][0]
                clob[r] = 7
                if ops[1][0] == "m" and not ops[1][1] and not ops[1][2] and (ops[1][4] & 0xffffffff) in self.imp:
                    regs[r] = ("p", ops[1][4] & 0xffffffff)
            elif m in ("pop", "lea", "add", "sub") and ops and ops[0][0] == "r" and is_full(ops[0]):
                clob[SUB[ops[0][1]][0]] = 7
            new = (tuple(regs), sp, slots, st, npush)
            for s in succ:
                if s not in f.ix:
                    continue
                old = states.get(s)
                if old is None:
                    states[s] = new
                    work.append(s)
                    continue
                if old[1] != sp or old[3] != st:
                    if old[1] is None and old[3] == st:
                        continue
                    if old[1] != sp and f.ok:
                        f.ok, f.why = False, f"stack depth differs at {s:x}"
                    if old[3] != st and f.ok:
                        f.ok, f.why = False, f"x87 depth differs at {s:x}"
                    continue
                mr = tuple(joined(x, y) for x, y in zip(old[0], new[0]))
                ms = {k: v if v == slots[k] else (joined(v[0], slots[k][0]), v[1]) if v and slots[k] and v[1] == slots[k][1] else None
                      for k, v in old[2].items() if k in slots}
                mp = max(old[4], npush)
                if mr != old[0] or ms != old[2] or mp != old[4]:
                    states[s] = (mr, sp, ms, st, mp)
                    work.append(s)
        keep = None
        for regs, sp, st, a in rets:
            if sp != (0, 0) and f.ok:
                f.ok, f.why = False, f"ESP at the return {a:x} is entry {'unknown' if not sp else format(sp[1], '+#x') if not sp[0] else 'aligned'}"
            keep = [k and regs[r] == ("i", r) for r, k in enumerate(keep or [True] * 7)]
            f.st_out = st
        f.rettok = {r[0][0][1] for r in rets if r[0][0] and r[0][0][0] == "i" and r[0][0][1] != 0}
        f.st_in = -minst[0] if minst[0] < 0 else 0
        f.st_out += f.st_in
        f.clob = {r: b for r, b in clob.items() if not (keep and keep[r])}
        f.sites = [sites[k] for k in sorted(sites)]
        if "security_check_cookie" in f.name:
            f.clob, f.args = {}, {1: 7}                              # (its failure path stores every register)
        elif not f.ok and f.lib:
            f.clob, f.args, f.st_in, f.st_out = dict(STD), {k: v for k, v in f.args.items() if k < 3}, 0, 0
        elif not f.ok:                                               # its restores were not followed: the ABI's word for them
            f.clob = {r: b for r, b in f.clob.items() if r < 3}
        return unknown

    def settle(self, f):
        """an unbalanced function with indirect calls: another number of popped bytes at one of them that balances it"""
        unk = self.forward(f, f.indirect_pops or None) or []
        if f.ok or f.lib or not unk or len(f.ins) > 1200 or len(set(unk)) > 12:
            return
        good = []
        for u in sorted(set(unk)):
            for p in range(0, 44, 4):
                self.forward(f, {**f.indirect_pops, u: p})
                if f.ok:
                    good.append((u, p))
        if len(good) == 1:
            f.indirect_pops[good[0][0]] = good[0][1]
        self.forward(f, f.indirect_pops or None)

    # ---- backward: what callers read after a call
    def live(self, f, sink, local=False):
        n = len(f.ins)
        after, before = [0] * n, [0] * n
        site = {s[0]: s for s in f.sites}
        exitlive = 0 if local else f.retlive | (CALLEE if f.ptr else 0)
        changed = True
        while changed:
            changed = False
            for i in range(n - 1, -1, -1):
                a, size, m, pre, rd, wr, ops, succ, tgt = f.ins[i]
                o = 0
                for s in succ:
                    j = f.ix.get(s)
                    if j is not None:
                        o |= before[j]
                if m.startswith("ret"):
                    o = exitlive
                s = site.get(a)
                if s:
                    g = self.f.get(s[1]) if isinstance(s[1], int) else None
                    if s[4]:
                        o = exitlive
                    if g and g.noret:
                        o = 0
                    cl = sum(b << (3 * r) for r, b in (g.clob if g else STD).items())
                    ar = sum(b << (3 * r) for r, b in g.args.items()) if g else 0
                    b = (o & ~cl) | ar | (rd if ops[0][0] != "i" else 0)
                    if g:
                        sink[g.va] = sink.get(g.va, 0) | o
                        for r, bb in g.clob.items():
                            if local and o >> (3 * r) & bb:
                                g.reader.setdefault(r, a)
                elif m == "push" and a not in f.used and ops[0][0] == "r":
                    b = o
                else:
                    b = (o & ~wr) | rd
                if o != after[i] or b != before[i]:
                    after[i], before[i] = o, b
                    changed = True

    def run(self, log=lambda *x: print(*x, flush=True)):
        for k, va in enumerate(self.x.starts):
            self.decode(va)
        log(f"decoded {len(self.f)} functions")
        order, seen = [], set()
        for va in self.x.starts:                                     # callees first
            st = [(va, 0)]
            while st:
                v, k = st.pop()
                if k == 0:
                    if v in seen:
                        continue
                    seen.add(v)
                    st.append((v, 1))
                    st += [(i[8], 0) for i in self.f[v].ins if i[8] in self.f and i[8] not in seen]
                else:
                    order.append(v)
        import time
        for rnd in range(4):
            n = 0
            for v in order:
                f = self.f[v]
                t0 = time.time()
                old = (f.args, f.nstk, f.clob, f.st_in, f.st_out, f.pops)
                (self.settle if rnd == 1 else lambda g: self.forward(g, g.indirect_pops or None))(f)
                n += old != (f.args, f.nstk, f.clob, f.st_in, f.st_out, f.pops)
                if time.time() - t0 > 3:
                    log(f"  slow: {v:x} {len(f.ins)} instructions {time.time() - t0:.1f} s {f.why}")
            log(f"round {rnd}: {n} summaries changed")
            if not n:
                break
        fs = set(self.x.starts)
        for nm, va, vs, ro, rs in self.x.secs:                       # address taken: in data, or as an immediate
            if nm in (".rdata", ".data"):
                for k in range(0, min(vs, rs) - 3, 4):
                    v = struct.unpack_from("<I", self.x.img, ro + k)[0]
                    if v in fs:
                        self.f[v].ptr = True
        for f in self.f.values():
            for i in f.ins:
                if i[2] in ("push", "mov", "cmp") and i[6] and i[6][-1][0] == "i" and i[6][-1][1] in fs:
                    self.f[i[6][-1][1]].ptr = True
        for rnd in range(8):
            sink = {}
            for f in self.f.values():
                self.live(f, sink)
            n = 0
            for v, b in sink.items():
                if b & ~self.f[v].retlive:
                    self.f[v].retlive |= b
                    n += 1
            log(f"liveness {rnd}: {n} changed")
            if not n:
                break
        for f in self.f.values():                                    # name a caller that reads the register itself, not one that hands it on
            self.live(f, {}, local=True)
        for f in self.f.values():
            f.out = {r: f.retlive >> (3 * r) & b for r, b in f.clob.items() if f.retlive >> (3 * r) & b}
            if f.out.get(0):
                for r in f.rettok or ():                             # returns an argument (this): that register is read
                    f.args[r] = 7

    def facts(self):
        nm = lambda d: {REGS[r]: b for r, b in sorted(d.items())}
        return {f"{f.va:x}": {"name": f.name, "size": f.size, "lib": int(f.lib), "ok": f.ok, "why": f.why, "args": nm(f.args), "nstk": f.nstk, "pops": f.pops, "st_in": f.st_in,
                              "st_out": f.st_out, "clob": nm(f.clob), "out": nm(f.out), "reader": {REGS[r]: a for r, a in f.reader.items() if r in f.out}, "ptr": f.ptr, "noret": f.noret, "sites": f.sites} for f in self.f.values()}


_facts = {}


def load(ed="ysf"):
    if ed not in _facts:
        if not os.path.exists(path(ed)):
            sys.exit(f"no {path(ed)}: tools/cap python3 tools/port/x86.py build {ed}")
        _facts[ed] = {int(k, 16): v for k, v in json.load(open(path(ed))).items()}
    return _facts[ed]


def off_text(align, off):
    """the gate row's "off": "0x14" | "8:0x410" (the frame's and esp,-8 after push ebp) | "16@0xc:0x20" (… of entry − 0xc)"""
    return (f"{align}:" if isinstance(align, int) and align else f"{align[0]}@{align[1]:#x}:" if align else "") + hex(off)


def text(va, t, all_):
    bits = lambda d: ", ".join(k + {7: "", 1: " (low byte)", 3: " (16 bits)"}.get(b, f" (bits {b})") for k, b in d.items()) or "none"
    out = [f"0x{va:x} {t['name']}  {t['size']} B" + ("" if t["ok"] else f"   NOT BALANCED: {t['why']}"),
           f"  arguments: registers {bits(t['args'])}; {t['nstk']} stack dwords; {t['st_in']} on x87; pops {t['pops']}",
           f"  results:   {bits(t['out'])}{' (read after the call at ' + ', '.join(f'{a:x}: {r}' for r, a in t['reader'].items()) + ')' if t['reader'] else ''}{'; st0' if t['st_out'] else ''}{'   (address taken: eax may count too)' if t['ptr'] else ''}",
           f"  leaves alone: {', '.join(r for r in REGS if r not in t['clob'])}"]
    for s in t["sites"]:
        g = all_.get(s[1]) if isinstance(s[1], int) else None
        off = None if s[2] is None else s[2] - 4 * (s[5] if s[5] is not None else 0) - (4 if s[4] else 0)
        out.append(f"  {s[0]:x} {'jmp ' if s[4] else 'call'} {format(s[1], 'x') if isinstance(s[1], int) else s[1] or 'indirect':28s} depth {'?' if s[2] is None else hex(s[2])}"
                   f"  off {'?' if off is None else off_text(s[3], off)}  args {s[5] if s[5] is not None else '?'} {g['name'] if g else ''}")
    return "\n".join(out)


def main():
    a = sys.argv[1:]
    if a[:1] == ["build"]:
        ed = a[1] if len(a) > 1 else "ysf"
        p = Prog(ed)
        p.run()
        t = p.facts()
        with open(path(ed) + ".tmp", "w") as f:
            json.dump(t, f, separators=(",", ":"))
        os.replace(path(ed) + ".tmp", path(ed))
        own = [v for v in t.values() if not v["lib"]]
        print(f"{len(t)} functions; the game's {len(own)}: {sum(v['ok'] for v in own)} balanced, {sum(bool(set(v['args']) - {'ecx', 'edx'}) for v in own)} with arguments in registers no convention names")
    elif a[:1] == ["show"] and len(a) > 1:
        t = load(a[2] if len(a) > 2 else "ysf")
        print(text(int(a[1], 16), t[int(a[1], 16)], t))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
