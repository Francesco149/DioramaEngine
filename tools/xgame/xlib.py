"""xlib.py — the two games' machine code side by side: PE bytes, capstone, the crosswalk, aligned instruction pairs."""
import bisect
import difflib
import os
import struct

import capstone
from capstone import x86

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
IDA = os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida"))
EXES = {"dx9": os.path.join(os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), "ys6_win_dx9.exe"),
        "ysf": os.path.join(EPHE, "game", "ysf", "ysf_win_dx9.exe"), "yso": os.path.join(EPHE, "exe", "yso", "yso_win.exe")}


class Exe:
    def __init__(self, ed):
        self.ed = ed
        self.img = open(EXES[ed], "rb").read()
        pe = struct.unpack_from("<I", self.img, 0x3c)[0]
        n = struct.unpack_from("<H", self.img, pe + 6)[0]
        opt = pe + 24
        self.base = struct.unpack_from("<I", self.img, opt + 28)[0]
        self.secs = []
        for i in range(n):
            s = opt + struct.unpack_from("<H", self.img, pe + 20)[0] + 40 * i
            nm = self.img[s:s + 8].rstrip(b"\0").decode()
            vs, va, rs, ro = struct.unpack_from("<4I", self.img, s + 8)
            self.secs.append((nm, self.base + va, vs, ro, rs))
        self.text = next(s for s in self.secs if s[0] == ".text")
        self.lo = self.secs[0][1]
        self.data_lo = next(s for s in self.secs if s[0] == ".rdata")[1]
        self.data_hi = next(s for s in self.secs if s[0] == ".rsrc")[1]
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.fn = {}
        for l in open(os.path.join(IDA, ed, "functions_ida.tsv"), encoding="utf-8"):
            c = l.rstrip("\n").split("\t")
            if c[0] != "va":
                self.fn[int(c[0], 16)] = (int(c[1]), c[2], c[3] == "1")
        self.starts = sorted(self.fn)

    def bytes(self, va, n):
        for _, a, vs, ro, rs in self.secs:
            if a <= va < a + max(vs, rs):
                o = va - a
                b = self.img[ro + o:ro + min(o + n, rs)] if o < rs else b""
                return b + b"\0" * (n - len(b))
        return b""

    def owner(self, va):
        i = bisect.bisect_right(self.starts, va) - 1
        return self.starts[i] if i >= 0 and va < self.starts[i] + self.fn[self.starts[i]][0] else None

    def is_data(self, v):
        return self.data_lo <= v < self.data_hi

    def is_code(self, v):
        return self.text[1] <= v < self.text[1] + self.text[2]

    def dis(self, va):
        """the function's instructions (a jump table inside it ends the decode there)"""
        size = self.fn[va][0]
        return list(self.md.disasm(self.bytes(va, size), va))


def token(i):
    t = []
    for o in i.operands:
        t.append("r%d" % o.size if o.type == x86.X86_OP_REG else "m%d" % o.size if o.type == x86.X86_OP_MEM else "i")
    return i.mnemonic + " " + ",".join(t)


def align(a, b):
    """aligned instruction index pairs of two decoded functions (difflib over opcode + operand kinds)"""
    m = difflib.SequenceMatcher(None, [token(i) for i in a], [token(i) for i in b], autojunk=False)
    for tag, i1, i2, j1, j2 in m.get_opcodes():
        if tag == "equal":
            for k in range(i2 - i1):
                yield i1 + k, j1 + k


def crosswalk(ea="ysf", eb="dx9"):
    rows = []
    with open(os.path.join(EPHE, "xgame", f"{ea}-{eb}.tsv"), encoding="utf-8") as f:
        next(f)
        for l in f:
            c = l.rstrip("\n").split("\t")
            rows.append({"a": int(c[0], 16), "name": c[1], "size": int(c[2]), "lib": c[3] == "1", "tier": c[4], "score": float(c[5] or 0),
                         "b": int(c[6], 16) if c[6] else None, "bname": c[7], "hook": c[9], "src": c[10]})
    return rows


def memop(i):
    for o in i.operands:
        if o.type == x86.X86_OP_MEM:
            yield o.mem.base, o.mem.index, o.mem.disp & 0xffffffff
