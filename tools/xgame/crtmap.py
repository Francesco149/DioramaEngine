#!/usr/bin/env python3
"""crtmap.py — the statically linked MSVC 2008 C runtime of the two exes, Ys VI address → Felghana address, proven by bytes.

  python3 tools/xgame/crtmap.py [--write]    map every address the CRT port names; --write: src/crt_va_ysf.h and
                                             tools/rhost/ysf/ports/crt.json; else compare with them

Both exes link the same libcmt, so a CRT function is the same bytes but for its relocated dwords. From the functions FLIRT names
alike (one of that name in each exe), every pair of bodies is walked: equal bytes, and where they differ a dword that is an address
in both (absolute, or relative after a call / jump) gives one more pair: code goes on the list, data is noted with its votes. An
address with two answers, a body that differs elsewhere, an IAT slot of another import: reported, never guessed. No third-party
module (no disassembler): a relocated dword is found by its value. Addresses asked for: the 0x4…u / 0x5…u literals inside MV( ) /
RV( ) / IAT( ) / CRT_VA( ) of the files in USERS."""
import collections
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
IDA = os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida"))
EXES = {"dx9": os.path.join(os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), "ys6_win_dx9.exe"),
        "ysf": os.path.join(EPHE, "game", "ysf", "ysf_win_dx9.exe")}
USERS = ["tools/rhost/rh_msvccrt.inc", "tools/rhost/rh_msvccrt_rows.h", "src/crt_start.c", "src/crt_stdio.c", "src/crt_core.c"]
DERIVED = {0x53c088: 8}            # only an element of the table is named in code
ITOA = [(0x4fb86c, 0x531b39)]     # _itoa (FLIRT's in Felghana; Ys VI's: IDA's name)
GIVEN = {0x40abe0: (0x4089f0, "WinMain"), 0x400000: (0x400000, "the image")}
ABSENT = {0x4d31e0, 0x4e8cd0, 0x5021b5, 0x502387, 0x50249e}   # small bodies Ys VI folds or keeps, not in Felghana's exe: no row
PORTS = os.path.join(ROOT, "tools", "rhost", "ysf", "ports", "crt.json")
CRT_LO, CRT_HI = 0x4f5c00, 0x522000   # Ys VI's libcmt
TABLES = [(0x52b5e8, 0x52b604), (0x52b608, 0x52b614)]   # __xi, __xp
ENTRY = (0x4fc75b, 0x5325f4)   # the PE headers' entry points
OUT = os.path.join(ROOT, "src", "crt_va_ysf.h")


class Exe:
    def __init__(self, ed):
        self.img = open(EXES[ed], "rb").read()
        pe = struct.unpack_from("<I", self.img, 0x3c)[0]
        n, optsz = struct.unpack_from("<H", self.img, pe + 6)[0], struct.unpack_from("<H", self.img, pe + 20)[0]
        self.base = struct.unpack_from("<I", self.img, pe + 24 + 28)[0]
        self.secs = []
        for i in range(n):
            s = pe + 24 + optsz + 40 * i
            vs, va, rs, ro = struct.unpack_from("<4I", self.img, s + 8)
            self.secs.append((self.img[s:s + 8].rstrip(b"\0").decode(), self.base + va, max(vs, rs), ro, rs))
        t = next(s for s in self.secs if s[0] == ".text")
        self.tlo, self.thi = t[1], t[1] + t[2]
        self.hi = next(s[1] for s in self.secs if s[0] == ".rsrc")
        self.fn = {}
        for l in open(os.path.join(IDA, ed, "functions_ida.tsv"), encoding="utf-8"):
            c = l.split("\t")
            if c[0] != "va":
                self.fn[int(c[0], 16)] = (int(c[1]), c[2], c[3] == "1")
        self.starts = sorted(self.fn)
        self.iat = {}
        self.imports(struct.unpack_from("<I", self.img, pe + 24 + 104)[0])

    def imports(self, rva):
        d = self.base + rva
        while True:
            ilt, _, _, name, iat = struct.unpack("<5I", self.at(d, 20))
            if not name:
                return
            k = 0
            while True:
                v = struct.unpack("<I", self.at(self.base + (ilt or iat) + 4 * k, 4))[0]
                if not v:
                    break
                self.iat[self.base + iat + 4 * k] = "#%d" % (v & 0xffff) if v >> 31 else self.cstr(self.base + v + 2)
                k += 1
            d += 20

    def cstr(self, va):
        b = self.at(va, 200)
        return b[:b.index(0)].decode("latin1")

    def at(self, va, n):
        for _, a, vs, ro, rs in self.secs:
            if a <= va < a + vs:
                o = va - a
                b = self.img[ro + o:ro + min(o + n, rs)] if o < rs else b""
                return b + b"\0" * (n - len(b))
        return b"\0" * n

    def size(self, va):
        if va in self.fn:
            return self.fn[va][0]
        import bisect
        i = bisect.bisect_right(self.starts, va)
        return (self.starts[i] if i < len(self.starts) else self.thi) - va

    def code(self, v): return self.tlo <= v < self.thi
    def data(self, v): return self.thi <= v < self.hi


class Map:
    def __init__(self):
        self.a, self.b = Exe("dx9"), Exe("ysf")
        self.votes = collections.defaultdict(collections.Counter)
        self.bad, self.good, self.todo = {}, {}, []

    def vote(self, x, y, frm):
        a, b = self.a, self.b
        if x in a.iat or y in b.iat:
            if a.iat.get(x) != b.iat.get(y):
                self.bad[(x, y)] = f"imports {a.iat.get(x)} / {b.iat.get(y)}, from {frm:x}"
                return
        self.votes[x][y] += 1
        if a.code(x) and (x, y) not in self.good and (x, y) not in self.bad:
            self.todo.append((x, y))

    def body(self, x, y):
        """the relocated pairs of two bodies, or why they are not the same code"""
        a, b = self.a, self.b
        known = x in a.fn and y in b.fn
        n = min(a.size(x), b.size(y))
        if known and (a.at(x + n, a.size(x) - n) + b.at(y + n, b.size(y) - n)).strip(b"\xcc"):   # (the int3 after a throw)
            return None, f"sizes {a.size(x)} / {b.size(y)}"
        A, B = a.at(x, n + 4), b.at(y, n + 4)
        i, last, out = 0, 0, []
        while i < n:
            if A[i] == B[i]:
                if A[i] in (0xe8, 0xe9) and i + 5 <= n and A[i + 1:i + 5] == B[i + 1:i + 5]:   # a neighbour called: the same distance
                    d = struct.unpack_from("<I", A, i + 1)[0]
                    ra, rb = (x + i + 5 + d) & 0xffffffff, (y + i + 5 + d) & 0xffffffff
                    if ra in a.fn and rb in b.fn:
                        out.append((i + 1, ra, rb))
                        i += 4
                i += 1
                continue
            hit = None
            for s in range(max(last, i - 3), i + 1):
                va, vb = struct.unpack_from("<I", A, s)[0], struct.unpack_from("<I", B, s)[0]
                rel = s and (A[s - 1] in (0xe8, 0xe9) or (s > 1 and A[s - 2] == 0x0f and 0x80 <= A[s - 1] < 0x90))
                ra, rb = (x + s + 4 + va) & 0xffffffff, (y + s + 4 + vb) & 0xffffffff
                if rel and a.code(ra) and b.code(rb):
                    hit = (s, ra, rb)
                    break
                if (a.code(va) and b.code(vb)) or (a.data(va) and b.data(vb)):
                    hit = (s, va, vb)
                    break
            if not hit:
                if not known and (0xcc in A[max(0, i - 16):i + 1] or A[i - 1] in (0xc3, 0xe9)):   # past a function IDA does not know
                    break
                return None, f"differs at +{i:x}"
            out.append(hit)
            last = i = hit[0] + 4
        return out, None

    def run(self):
        a, b = self.a, self.b
        na, nb = collections.defaultdict(list), collections.defaultdict(list)
        for e, d in ((a, na), (b, nb)):
            for va, (sz, nm, lib) in e.fn.items():
                if lib:
                    d[nm].append(va)
        for nm in na:
            if len(na[nm]) == 1 and len(nb.get(nm, ())) == 1 and a.fn[na[nm][0]][0] >= 24:
                self.todo.append((na[nm][0], nb[nm][0]))
        self.todo.append((ENTRY[0], ENTRY[1]))
        self.flood()
        for lo, hi in TABLES:      # the initializer tables: entry by entry where they are the runtime's own
            p, q = self.lookup1(lo), self.lookup1(hi)
            if p and q and q - p == hi - lo:
                for k in range(0, hi - lo, 4):
                    u, v = struct.unpack("<I", a.at(lo + k, 4))[0], struct.unpack("<I", b.at(p + k, 4))[0]
                    if u and v:
                        self.vote(u, v, lo)
        self.flood()
        for _ in range(3):         # the rest of what is asked for: the one function of that size with these bytes
            have = {x for x, _ in self.good}
            for x in sorted(set(asked()) | {x for x in a.fn if CRT_LO <= x < CRT_HI}):
                if a.code(x) and x in a.fn and x not in have and a.size(x) >= 10:
                    c = [y for y in b.fn if b.size(y) == a.size(x) and self.agrees(self.body(x, y)[0])]
                    if len(c) == 1:
                        self.todo.append((x, c[0]))
            self.flood()
        have = {x for x, _ in self.good}
        self.todo += [(x, y) for x, y in ITOA if self.body(x, y)[0] is not None]
        for nm in na:              # FLIRT's name on both, once: small ones too, when the bytes agree
            if len(na[nm]) == 1 and len(nb.get(nm, ())) == 1 and na[nm][0] not in have and self.body(na[nm][0], nb[nm][0])[0] is not None:
                self.todo.append((na[nm][0], nb[nm][0]))
        self.flood()
        self.by_a = collections.defaultdict(set)
        for x, y in self.good:
            self.by_a[x].add(y)
        self.names = {b.iat[k]: k for k in b.iat}

    def agrees(self, r):
        """a body's pairs: at least one known already, none against what is known"""
        if r is None:
            return False
        k, paired = 0, collections.defaultdict(set)
        for p, q in self.good:
            paired[p].add(q)
        for p, q in {(p, q) for _, p, q in r}:
            v = self.votes.get(p) or paired.get(p)
            if v:
                if q not in v:
                    return False
                k += 1
            elif p in self.a.iat and self.a.iat[p] != self.b.iat.get(q):
                return False
        return k > 0

    def lookup1(self, x):
        v = self.votes.get(x)
        return next(iter(v)) if v and len(v) == 1 else None

    def flood(self):
        a = self.a
        while self.todo:
            x, y = self.todo.pop()
            if (x, y) in self.good or (x, y) in self.bad:
                continue
            r, why = self.body(x, y)
            if why:
                self.bad[(x, y)] = why
                continue
            self.good[(x, y)] = len(r)
            for _, p, q in r:
                if not (a.code(p) and x <= p < x + a.size(x)):    # its own jump tables
                    self.vote(p, q, x)

    def lookup(self, x):
        a = self.a
        if x in GIVEN:
            return GIVEN[x]
        if x in a.iat:
            y = self.names.get(a.iat[x])
            return (y, "import " + a.iat[x]) if y else (None, "import " + a.iat[x] + ": not in Felghana's table")
        if a.code(x):
            s = self.by_a.get(x, set())
            if len(s) == 1:
                return next(iter(s)), "code, bytes"
            if s:   # folded or doubled: the one the callers use
                v = self.votes[x].most_common()
                if v and v[0][0] in s and (len(v) == 1 or v[1][1] < v[0][1]):
                    return v[0][0], f"code, bytes, {v[0][1]} of {sum(n for _, n in v)} callers"
            why = [f"{y:x}: {w}" for (p, y), w in self.bad.items() if p == x]
            return None, "code: " + ("; ".join(why) or "no pair") + (f" (several: {[hex(k) for k in s]})" if s else "")
        if x in DERIVED:
            y, why = self.lookup(x + DERIVED[x])
            return (y - DERIVED[x], f"its element +{DERIVED[x]:x}: {why}") if y else (y, why)
        v = self.votes.get(x)
        if not v:                  # a string or table a known pointer variable leads to
            v = {struct.unpack("<I", self.b.at(next(iter(w)), 4))[0] for p, w in self.votes.items()
                 if a.data(p) and len(w) == 1 and struct.unpack("<I", a.at(p, 4))[0] == x}
            if len(v) == 1:
                return next(iter(v)), "data, a known pointer's target"
            return None, "data: no function names it"
        if len(v) > 1:
            return None, "data: " + ", ".join(f"{y:x} x{n}" for y, n in v.items())
        return next(iter(v)), f"data, {next(iter(v.values()))} uses"


def asked():
    out = {}
    for f in USERS:
        t = open(os.path.join(ROOT, f), encoding="utf-8").read()
        t = re.sub(r"/\*.*?\*/", lambda m: " " * len(m[0]), t, flags=re.S)
        for m in re.finditer(r"0x([45][0-9a-f]{5})u?\b", t):
            out.setdefault(int(m[1], 16), f)
    return out


# rows that cannot run twice from one state: locks, threads, exits, the control word
ONCE = set("""crt_entry crt__exit crt_beginthreadex crt_threadstartex crt_endthreadex crt_lock crt_unlock crt_lockexit crt_unlockexit crt_lock_file crt_unlock_file
crt_lock_file2 crt_unlock_file2 crt_lock_fhandle crt_unlock_fhandle crt_invalid_parameter crt_callnewh crt_freefls crt_control87 crt_controlfp_s""".split())


def ports(va):
    """crt.json: a row per ported CRT function, its body = rep_msvccrt's case (rh_msvccrt.inc) under Ys VI's address"""
    inc = open(os.path.join(ROOT, USERS[0]), encoding="utf-8").read()
    rows = open(os.path.join(ROOT, USERS[1]), encoding="utf-8").read()
    case = {}
    for m in re.finditer(r"    case (0x[0-9a-f]+)u:(.*?)(?=\n    case |\n    /\*|\n    default)", inc, re.S):
        case[int(m[1], 16)] = m[2]
    fns = {}
    for m in re.finditer(r'\{ "(\w+)", (0x[0-9a-f]+)u, (\w+), (\d)(?:, (\d))? \}', rows):
        x, body = int(m[2], 16), case[int(m[2], 16)]
        if x in ABSENT:
            continue
        n = max([int(k) + 1 for k in re.findall(r"\ba\[(\d+)\]", body)] + [int(m[3], 0) // 4])
        fns[m[1]] = {"va": hex(va[x]), "args": (["ecx"] if "MC_ECX" in body else []) + [f"s{k}" for k in range(n)], "ret": "st0" if m[5] == "1" else "eax" if re.search(r"\bR\(", body) else "void",
                     "pops": int(m[3], 0), "nstk": n, "fn": "rep_msvccrt", "call": f"rep_msvccrt(f, {hex(x)}u)" + ("; (void)f->r_eax" if m[5] != "1" else "; (void)f->r_st"),
                     "no_shadow": "the C runtime: the hybrid proves it"}
        if m[1] == "crt_heap_init":
            fns[m[1]]["no_shadow"] = "HeapCreate: a second run makes the next heap (the one dword that differs, 0x593024)"
        elif m[1] not in ONCE:
            del fns[m[1]]["no_shadow"]
    return fns


def ports_text(va):
    d = {"title": "the C runtime (libcmt, the same in Ys VI: rows and binds in tools/rhost/rh_msvccrt.inc) - generated: tools/xgame/crtmap.py --write",
         "sources": ["crt_core", "crt_heap", "crt_mem", "crt_start", "crt_thread", "crt_locale", "crt_mbcs", "crt_ctype", "crt_fltin", "crt_stdio", "crt_lowio", "crt_fltcvt"],
         "needs": ["gplitem"], "headers": [], "init": ["msvccrt_bind()"]}
    t = []
    for f in sorted(os.listdir(os.path.join(ROOT, "src"))):
        if re.fullmatch(r"crt_\w+\.c", f):
            t += re.findall(r"RETAIL_[A-Z]+\((0x[0-9a-f]+)", open(os.path.join(ROOT, "src", f), encoding="utf-8").read())
    d["tables"] = {x: hex(va[int(x, 16)]) for x in t}
    out = "{\n" + "".join(f' "{k}": {json.dumps(v)},\n' for k, v in d.items()) + ' "functions": {\n'
    return out + ",\n".join(f'  "{k}": {json.dumps(v)}' for k, v in ports(va).items()) + "\n }\n}\n"


def main():
    m = Map()
    m.run()
    rows, miss = [], []
    for x, f in sorted(asked().items()):
        y, why = m.lookup(x)
        (rows if y else miss).append((x, y, why, f))
    text = ("/* crt_va_ysf.h — generated by tools/xgame/crtmap.py --write: the CRT's addresses, Ys VI's → Felghana's (the same libcmt in both\n"
            " * exes; code: every byte equal but the relocated ones, data: every user's operand agrees). CRT_VA() in crt_core.h. */\n#pragma once\n"
            + "".join(f"#define CRT_YSF_0x{x:x}u 0x{y:x}u   /* {why} */\n" for x, y, why, _ in rows))
    print(f"crtmap: {len(m.good)} functions equal, {len(rows)} of {len(rows) + len(miss)} addresses mapped")
    for x, _, why, f in miss:
        print(f"  {x:x} {m.a.fn.get(x, (0, '', 0))[1]} ({os.path.basename(f)}): {why}")
    bad = [x for x, *_ in miss if x not in ABSENT]
    if bad:
        sys.exit("crtmap: not mapped: " + " ".join(map(hex, bad)))
    for p, t in ((OUT, text), (PORTS, ports_text({x: y for x, y, *_ in rows}))):
        if "--write" in sys.argv:
            open(p, "w").write(t)
        elif not os.path.exists(p) or open(p).read() != t:
            sys.exit(f"crtmap: {os.path.relpath(p, ROOT)} is not what the exes give (--write)")


if __name__ == "__main__":
    main()
