#!/usr/bin/env python3
"""callgraph.py — who calls whom: the original's call graph against the port's, both games.

  tools/cap python3 tools/port/callgraph.py --build [--ed ysf|dx9]      the objects, on the farm (callgraph_build.sh: -O1, nothing inlined; ~2 min), into build/callgraph/
  tools/cap python3 tools/port/callgraph.py [--ed ysf|dx9] [RE] [--all] [--list 1,2,3,4] [--count]
                                       RE on VA / name / file; --all: also what a rule or tools/port/callgraph_verdicts.tsv settles
  tools/cap python3 tools/port/callgraph.py --ed ED --of VA|NAME        one function: both sides' callees

Shadow, hybrid and altered calls compare a function with its original; none of them sees that nobody calls it, or that its caller calls another. This does. Lists:
  1  a ported function nothing in the port refers to (its registry row does not count), though ported retail code calls it or a table of the exe holds it
  2  an edge A -> B of the exe whose C counterpart reaches the OTHER game's twin of B and not B
  3  an edge A -> B with B nowhere under A's C
  4  the reverse: A's C calls B, the exe's A does not
Retail: calls, jumps and stored addresses in the disassembly of each function (IDA's borders), tables of functions in .rdata / .data. The port: relocations of the objects; a call
through a member (`g_x_calls.a`) goes to what the host binds there (port_binds.inc / rh_hooks.c, compiled along), else to its default; a helper that cites no retail
function is looked through. VAs: registry rows, else the FUN_ / YSF_ citation above the definition.
Rules (the class in brackets with --all): via / copy / inline / marks: the exe has the callee between in place (its callees, globals, field offsets are in A); inC / under: the C has; self, template:
one C function for several of the exe's; x87: an instruction; said: the C's comment names it; helper: a branch of a shared helper that other callers take; virtual / table / weak: through a table, any of
its functions; no-caller: static constructors, atexit entries, unwinding. A rule can hide an error where a wrong callee has the right ones beneath it."""
import argparse
import collections
import glob
import json
import os
import re
import struct
import subprocess
import sys
import tarfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
VERDICTS = os.path.join(HERE, "callgraph_verdicts.tsv")
IMM, MEM = 2, 3
FN87 = ("fsin", "fcos", "fsqrt", "fpatan", "fptan", "fabs", "frndint", "fprem", "fyl2x", "f2xm1", "fscale")


def marks(x):
    """an instruction's constants that tell code apart: field offsets, literals"""
    for q in x.operands:
        if q.type == MEM and (q.mem.base or q.mem.index) and x.reg_name(q.mem.base) not in ("esp", "ebp"):
            v = q.mem.disp & 0xFFFFFFFF
        elif q.type == IMM and x.mnemonic[0] != "j" and x.mnemonic != "call" and x.reg_name(x.operands[0].reg if x.operands[0].type == 1 else 0) != "esp":
            v = q.imm & 0xFFFFFFFF
        else:
            continue
        if 8 <= v < 0x400000 or 0x01000000 <= v < 0xFFFFFF00:
            yield v


def md():
    import capstone
    m = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    m.detail = m.skipdata = True
    return m


# ---- the exe ---------------------------------------------------------------------------------------------------------
class Retail:
    def __init__(self, ed):
        d = os.path.join(EPHE, "decompiled-ida", ed)
        self.name, self.size, self.lib, ida = {}, {}, set(), {}
        for l in open(os.path.join(d, "functions_ida.tsv"), encoding="utf-8", errors="replace").read().splitlines()[1:]:
            c = l.split("\t")
            v = int(c[0], 16)
            self.name[v], self.size[v] = c[2], int(c[1])
            ida[v] = [int(x, 16) for x in c[7].split(",") if x]          # with the pieces it shares with others, far from its body
            if c[3] == "1" or "security_check_cookie" in c[2]:
                self.lib.add(v)
        self.starts = sorted(self.name)
        exe = os.path.join(os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game") if ed == "dx9" else os.path.join(EPHE, "game", "ysf"),
                           "ys6_win_dx9.exe" if ed == "dx9" else "ysf_win_dx9.exe")
        b = open(exe, "rb").read()
        pe = struct.unpack_from("<I", b, 0x3C)[0]
        n, opt = struct.unpack_from("<H", b, pe + 6)[0], struct.unpack_from("<H", b, pe + 20)[0]
        base = struct.unpack_from("<I", b, pe + 52)[0]
        self.sec = []
        for o in (pe + 24 + opt + 40 * i for i in range(n)):
            vs, va, rs, ra = struct.unpack_from("<4I", b, o + 8)
            self.sec.append((base + va, max(vs, rs), rs, ra, b[o:o + 8].rstrip(b"\0")))
        self.b = b
        self.text = self.sec[0][0], self.sec[0][0] + self.sec[0][1]
        cache = os.path.join(EPHE, "xgame", f"callgraph-{ed}.json")
        if not os.path.exists(cache) or os.path.getmtime(cache) < os.path.getmtime(os.path.join(d, "functions_ida.tsv")):
            self.scan(cache)
        j = json.load(open(cache))
        self.calls = {int(k): {int(x): y for x, y in v.items()} for k, v in j["calls"].items()}      # A -> {B: the site}
        for a, bs in ida.items():
            for x in bs if a in j["away"] else ():
                if x in self.name and x != a and str(x) not in j["addr"].get(str(a), {}):
                    self.calls[a].setdefault(x, 0)
        self.addr = {int(k): {int(x): y for x, y in v.items()} for k, v in j["addr"].items()}        # A -> {B: where A takes B's address}
        self.data = {int(k): set(v) for k, v in j["data"].items()}                                   # A -> addresses of .rdata / .data it names
        self.words = {int(k): v for k, v in j["words"].items()}                                      # B -> words of .rdata / .data that hold it
        self.twin = collections.defaultdict(set)                                                     # code that is the same instruction for instruction
        for k, v in j["same"].items():
            self.twin[int(k)] = set(v)
        self.mark = {int(k): set(v) for k, v in j["mark"].items()}
        self.x87 = {int(k): set(v) for k, v in j["x87"].items()}
        self.callers = collections.defaultdict(set)
        for a, bs in self.calls.items():
            for x in bs:
                self.callers[x].add(a)

    def at(self, va, n):
        for a, _, rs, ra, _ in self.sec:
            if a <= va < a + rs:
                return self.b[ra + va - a:ra + min(rs, va - a + n)]
        return b""

    def scan(self, cache):
        m, S = md(), set(self.starts)
        calls, addr, data, words, code, x87, mark, away = {}, {}, {}, {}, collections.defaultdict(list), {}, {}, []
        for f in self.starts:
            C, D, G, T, X, K = {}, {}, set(), [], set(), set()
            for x in m.disasm(self.at(f, self.size[f]), f):
                if x.id == 0:
                    continue
                br = x.mnemonic == "call" or x.mnemonic[0] == "j"
                T.append(f"{x.mnemonic} {x.operands[0].imm - f:x}" if br and x.operands[0].type == IMM and f <= x.operands[0].imm < f + self.size[f] else f"{x.mnemonic} {x.op_str}")
                if x.mnemonic in FN87:
                    X.add(x.mnemonic)
                K.update(v for v in marks(x) if not self.sec[0][0] <= v < self.sec[2][0] + self.sec[2][1])
                for q in x.operands:
                    if q.type == IMM:
                        v = q.imm & 0xFFFFFFFF
                        if br and x.mnemonic != "call" and not f <= v < f + self.size[f] and v not in S:
                            away.append(f)
                        if v in S and v != f:
                            (C if br else D).setdefault(v, x.address)
                        elif v >= self.text[1]:
                            G.add(v)
                    elif q.type == MEM and q.mem.disp & 0xFFFFFFFF >= self.text[1]:
                        G.add(q.mem.disp & 0xFFFFFFFF)
            code["|".join(T)].append(f)
            mark[f] = sorted(K)
            if X:
                x87[f] = sorted(X)
            calls[f], addr[f], data[f] = C, D, sorted(v for v in G if v < self.sec[2][0] + self.sec[2][1])
        for a, _, rs, ra, n in self.sec[1:3]:
            for o in range(0, rs - 3, 4):
                v = struct.unpack_from("<I", self.b, ra + o)[0]
                if v in S:
                    words.setdefault(v, []).append(a + o)
        json.dump({"calls": calls, "addr": addr, "data": data, "words": words, "same": {f: v for v in code.values() if len(v) > 1 for f in v}, "x87": x87, "mark": mark, "away": sorted(set(away))}, open(cache, "w"))


# ---- the port --------------------------------------------------------------------------------------------------------
class Obj:
    """one COFF object: sections with bytes and relocations"""
    def __init__(self, name, b):
        self.name = name
        _, n, _, sp, ns, oh, _ = struct.unpack_from("<HHIIIHH", b, 0)
        st = sp + 18 * ns
        s_at = lambda o: b[st + o:b.index(b"\0", st + o)].decode()
        self.sym, i = {}, 0
        while i < ns:
            e = sp + 18 * i
            nm = s_at(struct.unpack_from("<I", b, e + 4)[0]) if b[e:e + 4] == b"\0\0\0\0" else b[e:e + 8].rstrip(b"\0").decode()
            v, sec, ty, cl, aux = struct.unpack_from("<IhHBB", b, e + 8)
            self.sym[i] = nm, v, sec, ty, cl
            i += 1 + aux
        self.sec = []
        for i in range(n):
            o = 20 + oh + 40 * i
            nm = b[o:o + 8].rstrip(b"\0").decode()
            if nm[0] == "/":
                nm = s_at(int(nm[1:]))
            _, _, rs, ra, rp, _, nr, _, ch = struct.unpack_from("<IIIIIIHHI", b, o + 8)
            k = 0
            if ch & 0x01000000:
                nr, k = struct.unpack_from("<I", b, rp)[0], 1
            self.sec.append((nm, b[ra:ra + rs] if ra else b"", [struct.unpack_from("<IIH", b, rp + 10 * j) for j in range(k, nr)], rs))


def plain(n):
    return re.sub(r"@\d+$", "", n[1:] if n[:1] == "_" else n)


class Port:
    """nodes = (object, section); funcs: node -> C name; refs: node -> [(kind, target node / ('va', x) / ('ext', name), offset, whole)]"""
    def __init__(self, ed, R):
        self.R, self.ememo, self.words = R, {}, {}
        self.func, self.glob, self.byname = {}, {}, collections.defaultdict(list)
        self.dat, self.rel, self.label = {}, {}, {}
        objs = []
        with tarfile.open(os.path.join(ROOT, "build", "callgraph", ed + ".tar.gz")) as t:
            for e in t:
                if e.name.endswith(".o"):
                    objs.append(Obj(os.path.basename(e.name)[:-2], t.extractfile(e).read()))
        for o in objs:
            for nm, v, sec, ty, cl in o.sym.values():
                if sec > 0 and (ty == 0x20 or cl == 2 or cl == 3 and not nm.startswith(".")):
                    k = o.name, sec
                    if ty == 0x20:
                        self.func[k] = plain(nm)
                        self.byname[plain(nm)].append(k)
                    self.label.setdefault(k, plain(nm))
                    if cl == 2:
                        self.glob[nm] = k, v
        self.refs, self.bind, self.mark = {}, {}, {}
        m = md()
        for o in objs:
            sid = {}
            for i, (nm, b, rel, _) in enumerate(o.sec, 1):
                k = o.name, i
                T = {}
                for at, s, ty in rel:
                    n, v, sec, _, _ = o.sym[s]
                    add = struct.unpack_from("<I", b, at)[0] if ty in (6, 20) else 0
                    if sec > 0:
                        t = (o.name, sec), v
                    elif sec == 0 and v:                                 # common
                        t = self.glob.get(n, (("ext", n), 0))
                    else:
                        t = self.glob.get(n, (("ext", n), 0))
                    if n.startswith(("__rva_", "___rva_")):
                        t = ("va", int(n.rsplit("_", 1)[1], 16)), 0
                    off = t[1] + (add if ty == 6 else 0)
                    T[at] = t[0], off & 0xFFFFFFFF
                if k in self.func:
                    self.refs[k] = self.code(k, m, b, T)
                elif nm.startswith((".data", ".rdata")):
                    self.dat[k], self.rel[k] = b, T
        self.names(ed)

    def code(self, k, m, b, T):
        out, last, load, size = [], {}, {}, 0
        for x in m.disasm(b, 0):
            if x.id == 0:
                continue
            self.mark.setdefault(k, set()).update(marks(x))
            R = [(x.address + j, T[x.address + j]) for j in range(x.size) if x.address + j in T]
            br = x.mnemonic == "call" or x.mnemonic[0] == "j"
            if x.mnemonic in FN87:
                out.append(("x87", ("ext", x.mnemonic), 0, False))
            if x.mnemonic.startswith("rep") and "movs" in x.mnemonic and "esi" in last and "edi" in last:
                self.bind.setdefault(("copy", k), []).append((last["edi"], last["esi"], size))
            o2 = x.operands
            if x.mnemonic == "mov" and o2[0].type == 1 and o2[1].type == IMM and not R:
                size = o2[1].imm or size
            if x.mnemonic == "mov" and k[0] == "host_hooks" and len(R) == 1 and any(q.type == MEM for q in o2):      # a struct assigned: a loop, its rest
                if o2[0].type == 1:
                    load[o2[0].reg] = R[0][1], bool(o2[1].type == MEM and (o2[1].mem.base or o2[1].mem.index))
                elif o2[1].type == 1 and o2[1].reg in load:
                    src, loop = load.pop(o2[1].reg)
                    self.bind.setdefault(("copy", k), []).append((R[0][1], src, size + 4 if loop else 4))      # (+ 4: an odd last word)
            if not R:
                for q in x.operands:
                    if q.type == IMM and not br and self.R.text[0] <= q.imm & 0xFFFFFFFF < self.R.text[1] and q.imm & 0xFFFFFFFF in self.R.name:
                        out.append(("va", ("va", q.imm & 0xFFFFFFFF), 0, False))
                continue
            io_ = x.imm_offset
            if br and x.operands[0].type == IMM:
                out.append(("call", R[0][1][0], 0, False))
                continue
            im = [t for a, t in R if io_ and a == x.address + io_]
            me = [t for a, t in R if not (io_ and a == x.address + io_)]
            idx = any(q.type == MEM and (q.mem.base or q.mem.index) for q in x.operands)
            for t, off in me:
                w = x.mnemonic == "mov" and x.operands[0].type == MEM
                if w and k[0] == "host_hooks" and not idx:               # a bind
                    if im:
                        self.bind[t, off] = im[0]
                        continue
                    if x.operands[1].type == IMM:
                        self.bind[t, off] = ("va", x.operands[1].imm & 0xFFFFFFFF), 0
                        continue
                    if x.operands[1].type == 1 and x.reg_name(x.operands[1].reg) in last:
                        self.bind[t, off] = last[x.reg_name(x.operands[1].reg)]
                        continue
                out.append(("store" if w else "mem", t, off, idx or x.mnemonic == "lea"))
            for t, off in im:
                if x.mnemonic == "mov" and x.operands[0].type == 1:
                    last[x.reg_name(x.operands[0].reg)] = t, off
                out.append(("addr", t, off, True))
        return out

    # what a pointer at data+off leads to: the bind, else the default
    def slot(self, t, off):
        if (t, off) in self.bind:
            return self.bind[t, off][0]
        r = self.rel.get(t, {}).get(off)
        return r[0] if r else None

    def edges(self, k):
        if k not in self.ememo:
            self.ememo[k] = list(dict.fromkeys(self.edges_(k)))
        return self.ememo[k]

    def edges_(self, k):
        """(target, weak) of the function k: functions and VAs it calls or names"""
        for kind, t, off, whole in self.refs.get(k, ()):
            if t in self.func or t[0] == "va":
                yield t, False
            elif t[0] != "ext":
                s = self.slot(t, off)
                if s and (s in self.func or s[0] == "va"):
                    yield s, False
                if k[0] == "host_hooks" and t in self.dat:               # a gate's table: the retail functions it holds
                    if t not in self.words:
                        b = self.dat[t]
                        self.words[t] = [v for v in struct.unpack(f"<{len(b) // 4}I", b[:len(b) & ~3]) if v in self.R.name] if len(b) < 1 << 16 else []
                    for v in self.words[t]:
                        yield ("va", v), True
                if whole and k[0] != "host_hooks":
                    seen, todo = {t}, [t]
                    while todo:
                        d = todo.pop()
                        for o in {o for o in self.rel.get(d, {})} | self.boundat.get(d, set()):
                            s = self.slot(d, o)
                            if s and (s in self.func or s[0] == "va"):
                                yield s, True
                            elif s and s in self.dat and s not in seen:
                                seen.add(s)
                                todo.append(s)

    def names(self, ed):
        for (tag, k), v in [x for x in self.bind.items() if x[0][0] == "copy"]:
            del self.bind[tag, k]
            for (d, do), (s, so), size in v:
                for o, r in self.rel.get(s, {}).items():
                    if not so <= o < so + size:
                        continue
                    self.bind.setdefault((d, do + o - so), r)
        self.boundat = collections.defaultdict(set)
        for d, o in self.bind:
            self.boundat[d].add(o)
        self.va, self.fn, self.other = collections.defaultdict(set), collections.defaultdict(set), collections.defaultdict(set)
        cite, oth, self.src, self.comm = collections.defaultdict(set), collections.defaultdict(set), {}, collections.defaultdict(str)
        A, B = ("YSF_00", "FUN_00") if ed == "ysf" else ("FUN_00", "YSF_00")
        for p in glob.glob(os.path.join(ROOT, "src", "**", "*.[ch]"), recursive=True):
            t = open(p, encoding="utf-8", errors="replace").read()
            f = "port_" + os.path.relpath(p, os.path.join(ROOT, "src"))[:-2].replace("/", "_")
            for c in re.finditer(r"/\*(?:[^*]|\*(?!/))*\*/", t):
                d = re.match(r"(?:\s|#[^\n]*\n|/\*(?:[^*]|\*(?!/))*\*/)*[a-zA-Z][^;{}=/]*?\b(\w+)\([^;{}]*\)\s*\{", t[c.end():c.end() + 3000])
                if not d or d[1] in ("xf32", "xf64") or not (c.start() == 0 or t[c.start() - 1] == "\n"):
                    continue
                for n in ([k for k in self.byname.get(d[1], ()) if k[0] == f] or (self.byname.get(d[1], ()) if p.endswith(".h") else ())):
                    self.src[n] = os.path.relpath(p, ROOT)
                    self.comm[n] += c[0]
                    cite[n] |= {int(v, 16) for v in re.findall(A + r"([0-9a-f]{6})\b", c[0])}
                    oth[n] |= {int(v, 16) for v in re.findall(B + r"([0-9a-f]{6})\b", c[0])}
        self.row = {}
        for v, names in rows(ed).items():
            for n in names:
                for k in self.byname.get(n, ()):
                    if k[0] != "host_hooks":
                        self.fn[v].add(k)
                        self.va[k].add(v)
                if self.fn[v]:
                    self.row[v] = names[0]
                    break
        for k, vs in cite.items():
            for v in vs:
                if v in self.R.name and (not self.va[k] or v not in self.row):
                    self.fn[v].add(k)
            if not self.va[k]:
                self.va[k] |= {v for v in vs if v in self.R.name}
        for k, vs in oth.items():
            if not self.va[k]:
                self.other[k] |= vs
        self.va = {k: v for k, v in self.va.items() if v}
        self.fn = {k: v for k, v in self.fn.items() if v}

    def reach(self, a):
        """{VA: weak} the port's A leads to, {other game's VA: C name}, {helper's name}; cited functions stop the walk"""
        out, oth, via, seen = {}, {}, set(), set()
        todo = [(k, False, 0) for k in self.fn.get(a, ())]
        while todo:
            k, w, d = todo.pop()
            if (k, w) in seen or (k, False) in seen:
                continue
            seen.add((k, w))
            via |= {t[1] for kind, t, _, _ in self.refs.get(k, ()) if kind == "x87"}
            for t, weak in self.edges(k):
                ww = w or weak
                if t[0] == "va":
                    out[t[1]] = out.get(t[1], True) and ww
                    continue
                vs = self.va.get(t)
                if vs and t not in self.fn[a]:
                    for v in vs:
                        out[v] = out.get(v, True) and ww
                    continue
                if t in self.other and self.other[t]:
                    for v in self.other[t]:
                        oth[v] = self.func[t]
                if t[0] == "host_hooks" and (k[0] == "host_hooks" and d > 3 or re.match(r"(rep|post|pre)_|gate_|rh_|gc_", self.func[t])):
                    continue
                via.add(self.func[t])
                todo.append((t, ww, d + 1))
        return out, oth, via


def rows(ed):
    """{VA: [C names]} of the registry"""
    out = {}
    if ed == "ysf":
        for m in glob.glob(os.path.join(ROOT, "tools", "rhost", "ysf", "ports", "*.json")):
            for n, f in json.load(open(m)).get("functions", {}).items():
                c = re.findall(r"\b([a-z_]\w+)\s*\(", f.get("call") or "")
                out[int(str(f["va"]), 16)] = [f.get("fn", n)] + c + [n]
        return out
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import gen_port_ledger as g
    return {v: [n] for v, n in g.hooked().items()}


def build(ed):
    r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "farm", "farm.py"), "build", "bash", "tools/port/callgraph_build.sh", ed])
    if r.returncode:
        sys.exit(r.returncode)
    host, root = os.environ.get("DE_FARM", "root@ampere"), os.environ.get("DE_FARM_ROOT", "/data/diorama")
    os.makedirs(os.path.join(ROOT, "build", "callgraph"), exist_ok=True)
    sys.exit(subprocess.run(["scp", "-q", f"{host}:{root}/wt/{os.path.basename(ROOT)}/build/callgraph/{ed}.tar.gz", os.path.join(ROOT, "build", "callgraph") + "/"]).returncode)


# ---- the comparison --------------------------------------------------------------------------------------------------
def crosswalk(ed):
    """{VA of this game: the other's}"""
    out = {}
    for l in open(os.path.join(EPHE, "xgame", "ysf-dx9.tsv")).read().splitlines()[1:]:
        c = l.split("\t")
        if c[6]:
            y, d = int(c[0], 16), int(c[6], 16)
            out[y if ed == "ysf" else d] = d if ed == "ysf" else y
    for l in open(os.path.join(EPHE, "xgame", "calls-ysf-dx9.tsv")).read().splitlines()[1:]:
        c = l.split("\t")
        y, d = int(c[0], 16), int(c[1], 16)
        out.setdefault(y if ed == "ysf" else d, d if ed == "ysf" else y)
    return out


def bodies(P):
    """node -> comment + text of its definition (which retail functions it says it holds inline)"""
    out = {}
    by = collections.defaultdict(list)
    for k, p in P.src.items():
        by[p].append(k)
    for p, ks in by.items():
        t = open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()
        for k in ks:
            m = re.search(r"^[a-zA-Z][^;{}=\n]*?\b" + re.escape(P.func[k]) + r"\([^;{}]*\)\s*\{", t, re.M)
            if m:
                e = t.find("\n}", m.end())
                out[k] = P.comm[k] + t[m.start():e if e > 0 else len(t)]
    return out


class Compare:
    def __init__(self, ed):
        self.ed, self.R = ed, Retail(ed)
        self.P = Port(ed, self.R)
        self.x = crosswalk(ed)
        self.text = bodies(self.P)
        self.memo, self.pm = {}, {}

    def reach(self, a):
        if a not in self.memo:
            self.memo[a] = self.P.reach(a)
        return self.memo[a]

    def mine(self, a):
        """retail's callees of A, addresses it takes and tables it names included"""
        return set(self.R.calls.get(a, {})) | set(self.R.addr.get(a, {}))

    def saysinline(self, a, b):
        return any("%06x" % b in self.text.get(k, "").lower() for k in self.P.fn.get(a, ()))

    def through(self, a, b):
        """a cited function C the port's A calls and the exe's does not, B beneath it: retail has C inline"""
        seen, todo = set(), [(v, None) for v in self.reach(a)[0] if v not in self.R.calls.get(a, {})]
        while todo:
            c, top = todo.pop()
            if c in seen or c not in self.P.fn:
                continue
            seen.add(c)
            r = self.reach(c)[0]
            if b in r:
                return top or c
            todo += [(v, top or c) for v in r if v not in self.R.calls.get(a, {})]

    def holds(self, a, b):
        """retail's A has B's body inline: every callee and every global of B is A's too"""
        cb, db = set(self.R.calls.get(b, {})) - self.R.lib, set(self.R.data.get(b, ()))
        return bool(cb or db) and cb <= self.mine(a) and db <= self.R.data.get(a, set())

    def mostly(self, c, a):
        """the exe's A calls all that C calls, or (constant arguments: branches gone) half of it, three at least"""
        n, m = set(self.R.calls.get(c, {})) - self.R.lib - {c}, self.mine(a)
        return n <= m or len(n & m) >= max(3, len(n) / 2)

    def like(self, small, big):
        """B's marks (field offsets, literals) are all but a tenth in the other's code, three at least"""
        return len(small) >= 3 and len(small & big) >= 0.9 * len(small)

    def portmarks(self, a, d=0):
        """the constants of A's C and of what it calls that the exe's A does not"""
        if a in self.pm:
            return self.pm[a]
        out, seen, todo = set(), set(), [(k, 0) for k in self.P.fn.get(a, ())]
        while todo:
            k, d = todo.pop()
            if k in seen or k[0] == "host_hooks":
                continue
            seen.add(k)
            out |= self.P.mark.get(k, set())
            for t, w in self.P.edges(k):
                if not w and t[0] != "va" and d < 3 and not self.P.va.get(t, set()) & self.mine(a):
                    todo.append((t, d + 1))
        self.pm[a] = out
        return out

    def lists(self):
        R, P = self.R, self.P
        self.users, self.helper = collections.defaultdict(set), collections.defaultdict(set)      # an uncited helper: the functions above it, the cited ones below it
        for k in P.fn:
            for h in self.reach(k)[2]:
                self.users[h].add(k)
        for h in self.users:
            for k in P.byname.get(h, ()):
                seen, todo = set(), [k]
                while todo:
                    x = todo.pop()
                    if x not in seen:
                        seen.add(x)
                        for t, _ in P.edges(x):
                            if t in P.va:
                                self.helper[h] |= P.va[t]
                            elif t[0] != "va":
                                todo.append(t)
        # 1: who is referred to at all
        used = set()
        for k in P.fn:
            used |= {b for b in self.reach(k)[0]}
        for k in P.refs:                                                 # functions without a citation, tables of the port
            if k[0] != "host_hooks" and k not in P.va:
                used |= {b for t, _ in P.edges(k) for b in ({t[1]} if t[0] == "va" else P.va.get(t, ()))}
        used |= {b for v in list(used) for b in R.twin.get(v, ())}
        for b in sorted(P.fn):
            if b in used or b in R.lib:
                continue
            cs = [c for c in R.callers.get(b, ()) if c in P.fn]
            if cs:
                yield 1, cs[0], b, "", f"{len(cs)} ported callers"
            elif b in R.words:
                yield 1, 0, b, "table", f"only by the exe's own table {R.words[b][0]:x}: entered at its VA"
            else:
                n = [x for x in R.addr if b in R.addr[x]]
                yield 1, 0, b, "no-caller", "nothing calls it in the exe either" + (f", its address taken in {n[0]:x}" if n else "")
        for a in sorted(P.fn):
            if a not in R.calls or a in R.lib:
                continue
            r, oth, via = self.reach(a)
            calls = {b: s for b, s in list(R.addr.get(a, {}).items()) + list(R.calls[a].items()) if b != a}
            same = {t for b in calls for t in R.twin.get(b, ())} | set(calls)
            kin = {b for k in P.fn[a] for v in P.va.get(k, ()) for b in self.mine(v)}      # a template's copies: one C function
            have = set(r) | {t for b in r for t in R.twin.get(b, ())}
            miss = [b for b in calls if b not in have and b not in R.lib and (b in P.fn or R.size[b] > 6)]
            extra, seen = [], set()
            for v in sorted(r):
                if v not in same and v != a and v in P.fn and v not in R.lib and not any(P.va.get(k, set()) & same for k in P.fn[v]) and not P.fn[v] & seen:
                    seen |= P.fn[v]
                    extra.append(v)
            loose = [v for v in extra if v not in kin and not r[v] and not self.holds(a, v) and not self.saysinline(a, v)]
            for b in R.calls[a]:
                if b != a and b in P.fn and b not in R.lib and r.get(b) and not any(t in r and not r[t] for t in R.twin.get(b, ())):
                    yield 3, a, b, "table", f"@{calls[b]:x} only among all that a table or a gate the C names holds"
            spread = set()
            for b in miss:
                why = f"@{calls[b]:x}"
                below = set(R.calls.get(b, {})) - {b}
                f87 = R.x87.get(b, set())
                if P.fn.get(b, set()) & P.fn[a]:
                    yield 3, a, b, "self", f"{why} one C function for both"
                    continue
                c = self.through(a, b)
                if self.x.get(b) in oth:
                    yield 2, a, b, "", f"{why} the C calls {oth[self.x[b]]} = the other game's {self.x[b]:x}"
                elif b not in P.fn and not self.saysinline(a, b):
                    yield 3, a, b, "", f"{why} NOT PORTED and no gate, {R.size[b]} b"
                elif c:
                    yield 3, a, b, "via", f"{why} under {R.name[c]} {c:x}, inline in the exe's A"
                elif below - R.lib and below - R.lib <= have:
                    spread |= below
                    yield 3, a, b, "inC", f"{why} the C has it inline: its own callees are A's"
                elif c := next((c for c in same if b in R.calls.get(c, ()) and c in r and self.mostly(c, a)), None) or next(
                        (c for c in r if not r[c] and b in R.calls.get(c, ()) and self.mostly(c, a)), None):
                    yield 3, a, b, "copy", f"{why} beneath {R.name[c]} {c:x}, which the C calls and the exe's A has inline (its callees are A's)"
                elif f87 and R.size[b] <= 32 and f87 <= via:
                    yield 3, a, b, "x87", f"{why} the instruction itself"
                elif below <= have | R.lib and self.like(R.mark[b], self.portmarks(a)):
                    yield 3, a, b, "marks", f"{why} the C has its offsets and literals: inline"
                elif self.saysinline(a, b):
                    yield 3, a, b, "said", f"{why} the C names it"
                else:
                    yield 3, a, b, "", why + f" {R.size[b]} b" + (" | instead? " + " ".join(f"{v:x}:{R.name[v]}" for v in loose[:4]) if loose else "")
            for v in extra:
                yield (4, a, v, self.why_extra(a, v, r[v], kin, spread, calls, via),
                       f"{R.size.get(v, 0)} b, marks {len(R.mark.get(v, set()) & R.mark[a])}/{len(R.mark.get(v, ()))}, globals {len(R.data.get(v, set()) & R.data[a])}/{len(R.data.get(v, ()))}, "
                       f"callees {len(set(R.calls.get(v, {})) & set(calls))}/{len(R.calls.get(v, ()))}")

    def why_extra(self, a, v, weak, kin, spread, calls, via):
        """the rule that explains a call the port has and the exe's A has not"""
        R, m, g = self.R, self.R.mark.get(v, set()), self.R.data.get(v, set())
        inside = set(R.calls.get(v, {})) <= set(calls) | R.lib
        if weak:
            return "weak"                                                # only through a table the C names as a whole
        if v in kin:
            return "template"
        if v in spread or any(v in R.calls.get(b, ()) for b in calls):
            return "under"                                               # the exe's A calls B, B calls it: B is inline in the C
        if self.holds(a, v) or R.size.get(v, 99) <= 40 and R.calls.get(v) and set(R.calls[v]) <= set(calls) or len(R.calls.get(v, ())) > 2 and self.mostly(v, a):
            return "inline"
        if inside and self.like(m, R.mark[a]) or len(m) >= 7 and len(m & R.mark[a]) >= 0.75 * len(m) or inside and m and m <= R.mark[a] and R.size.get(v, 99) <= 40:
            return "marks"
        if inside and len(g) > 1 and all(any(x <= y < x + 0x90 for y in R.data[a]) for x in g):
            return "marks"
        if v in R.words and v not in R.callers:
            return "virtual"                                             # a table's function: the exe calls it through the table
        if self.saysinline(a, v):
            return "said"
        if R.x87.get(v) and R.size.get(v, 99) <= 32 and R.x87[v] <= R.x87.get(a, set()):
            return "x87"
        for h in via:                                                    # a helper of the C with a parameter, its other callers' originals do call it
            if h in self.helper and v in self.helper[h] and any(x != a and v in self.mine(x) for x in self.users[h]):
                return "helper"
        return ""


def verdicts():
    out = {}
    if os.path.exists(VERDICTS):
        for l in open(VERDICTS, encoding="utf-8").read().splitlines():
            if l and l[0] != "#":
                c = l.split("\t")
                for i in c[1].split(","):
                    for a in c[2].split(","):
                        for b in c[3].split(","):
                            out[c[0], i, a, b] = c[4:]
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("re", nargs="?", default=".")
    ap.add_argument("--ed", choices=("ysf", "dx9"), default="ysf")
    ap.add_argument("--build", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--count", action="store_true")
    ap.add_argument("--list", default="1,2,3,4")
    ap.add_argument("--of")
    a = ap.parse_args()
    if a.build:
        build(a.ed)
    C = Compare(a.ed)
    R, P = C.R, C.P
    nm = lambda v: f"{v:x} {P.row.get(v) or next((P.func[k] for k in P.fn.get(v, ())), R.name.get(v, '?'))}" if v else "-"
    if a.of:
        v = int(a.of, 16) if re.fullmatch(r"(0x)?[0-9a-f]{6}", a.of) else next(v for v in P.fn if a.of in nm(v).split() or any(P.func[k] == a.of for k in P.fn[v]))
        r, oth, via = C.reach(v)
        print(nm(v), "; C:", ", ".join(f"{P.func[k]} ({P.src.get(k)})" for k in P.fn.get(v, ())), "; helpers:", " ".join(sorted(via)))
        for b in sorted(set(r) | C.mine(v)):
            print("  both " if b in r and b in C.mine(v) else "  exe  " if b not in r else "  port ", nm(b), "" if b in P.fn else "(not ported)", "weak" if r.get(b) else "")
        print("  other game's:", " ".join(f"{k:x}:{n}" for k, n in oth.items()))
        return
    V, n = verdicts(), collections.Counter()
    for i, x, y, rule, note in C.lists():
        h = lambda v: f"{v:x}" if v else "-"
        w = next((V[k] for k in ((a.ed, str(i), h(x), h(y)), (a.ed, str(i), "*", h(y)), (a.ed, str(i), h(x), "*")) if k in V), None)
        kind = w[0] if w else rule or "OPEN"
        n[i, kind] += 1
        line = f"{i} {nm(x)} -> {nm(y)} [{kind}] {note} {w[1] if w and len(w) > 1 else ''} ({next((P.src.get(k, '') for k in P.fn.get(x or y, ())), '')})"
        if not a.count and str(i) in a.list.split(",") and (a.all or kind == "OPEN") and re.search(a.re, line):
            print(line)
    print(f"{a.ed}: {len(P.fn)} ported functions; " + "; ".join(f"list {i} {k}: {c}" for (i, k), c in sorted(n.items())))


if __name__ == "__main__":
    main()
