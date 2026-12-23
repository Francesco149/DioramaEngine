#!/usr/bin/env python3
"""portreg.py — Felghana's registry of ported modules: tools/rhost/ysf/ports/<module>.json, one file per module.

  python3 tools/rhost/ysf/portreg.py gen DIR     build.sh: the fragments hooks.c includes + rva.s + sources.txt, into DIR
  python3 tools/rhost/ysf/portreg.py ls          modules, functions, gates
  python3 tools/rhost/ysf/portreg.py members X   the members of a C object (g_nnk_calls): prototypes, what each is bound to

The C types come from the headers: a row names the function and where retail keeps each argument, never a cast. Format:
docs/plans/ysf-porting.md. No third-party module is needed (the farm runs this in the build). Anything not understood stops it.
"""
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
SRC = os.path.join(ROOT, "src")
DIR = os.path.join(HERE, "ports")
REGS = ["eax", "ecx", "edx", "ebx", "esi", "edi", "ebp"]
MOD_KEYS = {"title", "sources", "needs", "headers", "functions", "binds", "gates", "tables", "calls", "not_addresses", "init", "dead_stack"}
FN_KEYS = {"va", "args", "ret", "pops", "nstk", "pure", "no_shadow", "call", "fn", "note", "not_results", "not_args"}
GATE_KEYS = {"site", "in", "off", "to", "args", "set", "ret", "note"}
FLOATS = ("float", "double", "long double")
NARG = 24                                                # hooks.c hframe.a


class Bad(Exception):
    pass


def num(s):
    if not isinstance(s, str) or not re.fullmatch(r"-?0x[0-9a-f]+", s):
        raise Bad(f'{s!r}: want a string like "0x4c80db"')
    return int(s, 16)


# ---- C headers -------------------------------------------------------------------------------------------------------
def strip_c(t):
    t = re.sub(r"/\*.*?\*/", " ", t, flags=re.S)
    t = re.sub(r"//[^\n]*", " ", t)
    t = re.sub(r"\(\s*__attribute__\s*\(\(thiscall\)\)\s*\*", "(*", t)          # a member never gated by its type here ("own")
    return re.sub(r"^[ \t]*#(?:[^\n\\]|\\.|\\\n)*", " ", t, flags=re.M)   # the preprocessor's lines (both sides of an #if stay)


def split_top(s, sep=","):
    out, d, cur = [], 0, ""
    for c in s:
        d += c in "([{"
        d -= c in ")]}"
        if c == sep and not d:
            out.append(cur)
            cur = ""
        else:
            cur += c
    return [x.strip() for x in out + [cur] if x.strip()]


def param_type(p):
    """'const float *at' → 'const float *' (an array parameter is a pointer)"""
    p = " ".join(p.split())
    m = re.fullmatch(r"(.*?)\b([A-Za-z_]\w*)\s*((?:\[[^\]]*\])+)", p)
    if m:
        return (m[1] if m[1].strip() else m[2]).strip() + " *"
    if "(" in p:
        return None                                                  # a function pointer written out: needs a typedef
    m = re.fullmatch(r"(.*[\s*])([A-Za-z_]\w*)", p)
    if not m or m[2] in ("int", "char", "short", "long", "float", "double", "unsigned", "signed", "void", "const") or m[1].strip() in ("const", "struct", "unsigned", "signed"):
        return p
    return m[1].strip()


def params(s):
    s = s.strip()
    return [] if s in ("", "void") else [param_type(x) for x in split_top(s)]


class Headers:
    def __init__(self):
        self.cache, self.text = {}, ""
        for p in sorted(glob.glob(os.path.join(SRC, "*.h")) + glob.glob(os.path.join(SRC, "ysf", "*.h"))):
            self.text += f"\n;\n{strip_c(open(p, encoding='utf-8').read())}"

    def proto(self, fn):
        """→ (return type, [parameter types]) of a function declared in src/*.h"""
        for m in re.finditer(r"(?:^|[;}{])\s*((?:[A-Za-z_][\w]*[\s*]+)+)" + re.escape(fn) + r"\s*\(", self.text, re.S):
            i, d = m.end(), 1
            while d and i < len(self.text):
                d += {"(": 1, ")": -1}.get(self.text[i], 0)
                i += 1
            rt = " ".join(w for w in " ".join(m[1].split()).replace("*", " * ").split() if w not in ("extern", "static", "inline", "WINAPI", "CALLBACK", "_Noreturn"))
            rt = "void" if rt == "VOID" else rt
            if rt.startswith(("return", "typedef", "else")):
                continue
            return rt, params(self.text[m.end():i - 1])
        return None

    def object_type(self, obj):
        m = re.search(r"\bextern\s+(?:struct\s+)?(\w+)\s+" + re.escape(obj) + r"\s*;", self.text)
        return m and m[1]

    def members(self, ty):
        """a struct's members, in order: {name: (return type, [types], pops?) for a function pointer | None}"""
        if ty in self.cache:
            return self.cache[ty]
        body = None
        for m in re.finditer(r"\btypedef\s+struct\s*\w*\s*\{", self.text):
            i, d = m.end(), 1
            while d:
                d += {"{": 1, "}": -1}.get(self.text[i], 0)
                i += 1
            if re.match(r"\s*" + re.escape(ty) + r"\s*;", self.text[i:i + 200]):
                body = self.text[m.end():i - 1]
                break
        if body is None:
            m = re.search(r"\bstruct\s+" + re.escape(ty) + r"\s*\{(.*?)\n\}", self.text, re.S)
            if not m:
                return None
            body = m[1]
        out = {}
        for d in split_top(body, ";"):
            m = re.fullmatch(r"(.*?)\(\s*((?:\w+\s+)*)\*\s*(\w+)\s*(?:\[[^\]]*\])?\s*\)\s*\((.*)\)", d, re.S)
            if m and "(" not in m[1]:
                win = any(w in m[2] for w in ("WINAPI", "CALLBACK", "APIENTRY", "STDMETHODCALLTYPE", "__stdcall"))
                out[m[3]] = (" ".join(m[1].split()), params(m[4]), win)
                continue
            first, *rest = split_top(d)
            for x in [first] + rest:
                m = re.search(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*$", x)
                if not m:
                    raise Bad(f"struct {ty}: cannot read the member '{x}'")
                out[m[1]] = None
        self.cache[ty] = out
        return out


HDR = None


def hdr():
    global HDR
    HDR = HDR or Headers()
    return HDR


def words(t):
    return 2 if re.sub(r"\bconst\b", "", t).strip() in ("double", "int64_t", "uint64_t", "long long", "unsigned long long") else 1


def is_float(t):
    return re.sub(r"\bconst\b", "", t).strip() in FLOATS


def once(pairs, path):
    """a JSON object; a key written twice would lose the first row without a word"""
    d = dict(pairs)
    if len(d) != len(pairs):
        ks = [k for k, _ in pairs]
        sys.exit(f"portreg: {path}: twice: {', '.join(sorted({k for k in ks if ks.count(k) > 1}))}")
    return d


def place(s):
    """'s3' | 'ecx' | 'st0' | '=0x5' (a constant the C side does not see) | '-' (the C side's own: retail passes nothing)"""
    if not isinstance(s, str) or not (re.fullmatch(r"s\d+|st[0-7]|-", s) or s in REGS):
        raise Bad(f"argument place {s!r}: s0.. (stack dword), {' '.join(REGS)}, st0.., -")
    return s


# ---- the registry ----------------------------------------------------------------------------------------------------
class Fn:
    def __init__(self, name, d, mod):
        odd = set(d) - FN_KEYS
        if odd:
            raise Bad(f"{name}: unknown keys {sorted(odd)}")
        if not re.fullmatch(r"[a-z]\w*", name):
            raise Bad(f"{name}: a function's name")
        self.name, self.mod, self.va, self.cfn = name, mod, num(d["va"]), d.get("fn", name)
        self.call, self.pure, self.no_shadow, self.note = d.get("call"), bool(d.get("pure")), d.get("no_shadow", ""), d.get("note", "")
        self.args = [place(x) for x in d.get("args", [])]
        self.not_results, self.not_args = d.get("not_results", {}), d.get("not_args", {})
        self.pops, self.ret_key, self.nstk_key = d.get("pops", 0), d.get("ret"), d.get("nstk")

    def resolve(self):
        p = hdr().proto(self.cfn)
        if not p and not self.call:
            raise Bad(f"{self.name}: no prototype of {self.cfn} in src/*.h")
        self.rt, self.pt = p or ("uint32_t", [])
        if not self.call:
            if len(self.args) != len(self.pt):
                raise Bad(f"{self.name}: {self.cfn} takes {len(self.pt)} parameters ({', '.join(map(str, self.pt))}), the row places {len(self.args)}")
            if None in self.pt:
                raise Bad(f"{self.name}: {self.cfn} takes a function pointer written out: give the parameter a typedef, or the row a \"call\"")
        rk = self.ret_key or ("void" if self.rt == "void" else "st0" if is_float(self.rt) else "eax")
        self.fret = rk == "st0"
        self.void = rk == "void"
        half = {"al": ("eax", 0xff), "ax": ("eax", 0xffff), "cl": ("ecx", 0xff), "dl": ("edx", 0xff), "bl": ("ebx", 0xff)}
        self.out, self.mask = half.get(rk, (rk if rk in REGS else "eax", None))
        if rk not in ("void", "st0") and rk not in half and rk not in REGS:
            raise Bad(f"{self.name}: ret {rk!r}: void, st0, al, ax or a register")
        self.nstk = self.nstk_key if self.nstk_key is not None else max(
            [int(a[1:]) + (words(t) if t else 1) for a, t in zip(self.args, self.pt or [None] * len(self.args)) if re.fullmatch(r"s\d+", a)] + [self.pops // 4])
        if max([self.nstk] + [int(x) + 1 for x in re.findall(r"f->a\[(\d+)\]", self.call or "")]) > NARG:
            raise Bad(f"{self.name}: more than {NARG} stack dwords (hooks.c hframe.a)")
        self.st_in = sum(a.startswith("st") for a in self.args)
        return self

    def arg(self, a, t):
        if a.startswith("st"):
            return f"({t})ST({a[2:]})"
        return f"Y_ARG({t}, {'&f->a[' + a[1:] + ']' if a[0] == 's' and a[1:].isdigit() else '&f->in.' + a})"

    def c_run(self):
        e = self.call or f"{self.cfn}({', '.join(self.arg(a, t) for a, t in zip(self.args, self.pt))})"
        if self.call and re.search(r"f->r_|Y_RET", self.call):         # a statement that sets the result itself
            body = self.call.rstrip(";") + ";"
        elif self.void:
            body = e + ";"
        elif self.fret:
            body = f"f->r_st = {e};"
        else:
            body = f"Y_RET({self.rt}, {e});"
        return f"static void yr_{self.name}(hframe *f) {{ (void)f; {body} }}\n"

    def c_row(self):
        mask = "0" if self.void or self.fret else hex(self.mask) + "u" if self.mask else f"Y_MASK({self.rt})"
        edx = "0" if self.void or self.fret or self.out != "eax" or self.mask else f"Y_EDX({self.rt})"
        ns = json.dumps(self.no_shadow) if self.no_shadow else "NULL"
        return (f'    {{ .name = "{self.name}", .module = "{self.mod}", .va = 0x{self.va:x}u, .pops = {self.pops}, .nstk = {self.nstk}, .st_in = {self.st_in}, .fret = {int(self.fret)}, '
                f".out = {REGS.index(self.out)}, .mask = {mask}, .edx_mask = {edx}, .run = yr_{self.name}, .no_shadow = {ns}, .pure = {int(self.pure)} }},\n")


class Gate:
    """a call-pointer member bound to retail code through a generated thunk"""
    def __init__(self, member, d, mod):
        odd = set(d) - GATE_KEYS
        if odd:
            raise Bad(f"{member}: unknown keys {sorted(odd)}")
        self.member, self.mod, self.d = member, mod, d
        self.site = num(d["site"]) if "site" in d else 0
        self.owner = num(d["in"]) if "in" in d else 0
        m = re.fullmatch(r"(?:(8|16|32|64|128)(?:@(0x[0-9a-f]+))?:)?(-?0x[0-9a-f]+)", d.get("off", "0x0"))
        if not m:
            raise Bad(f'{member}: off {d["off"]!r}: "0x14", or "8:0x410" (the frame\'s and esp,-8), or "16@0xc:0x20" (and esp,-16 of entry − 0xc)')
        self.align, self.below, self.off = int(m[1] or 0), int(m[2] or "0x4", 16), int(m[3], 16)
        if "off" not in d:
            self.owner = 0                                           # loose
        m = re.fullmatch(r"(0x[0-9a-f]+)|arg(\d+)(?:\.vt\+(0x[0-9a-f]+))?", d.get("to", ""))
        if not m:
            raise Bad(f'{member}: to {d.get("to")!r}: "0x…" (a VA), "arg0" (the parameter holds the target), "arg0.vt+0x8" (a virtual call on it)')
        self.to, self.to_arg, self.to_vt = int(m[1], 16) if m[1] else 0, int(m[2]) if m[2] else -1, int(m[3], 16) if m[3] else -1
        self.args = [place(x) for x in d["args"]]
        self.set = d.get("set", {})

    def resolve(self, i):
        self.i = i
        obj, _, name = self.member.partition(".")
        p = (hdr().members(hdr().object_type(obj) or "") or {}).get(name)
        if not p:
            raise Bad(f"{self.member}: no function-pointer member of that name in src/*.h")
        rt, pt, win = p
        if None in pt:
            raise Bad(f"{self.member}: a parameter is a function pointer written out: give it a typedef")
        if len(pt) != len(self.args):
            raise Bad(f"{self.member}: takes {len(pt)} parameters ({', '.join(pt)}), the gate places {len(self.args)}")
        locs, self.first = [], []
        for a, t in zip(self.args, pt):
            self.first.append(len(locs))
            for w in range(words(t)):
                locs.append("L_NONE" if a == "-" else f"L_ST + {a[2:]}" if a.startswith("st") else str(int(a[1:]) + w) if re.fullmatch(r"s\d+", a) else f"L_REG + {REGS.index(a)}")
        if len(locs) > 32:
            raise Bad(f"{self.member}: more than 32 argument dwords")
        self.locs, self.win = locs, win
        self.sets = [(str(int(k[1:])) if re.fullmatch(r"s\d+", k) else f"L_REG + {REGS.index(place(k))}", num(v)) for k, v in self.set.items()]
        self.nstk = max([int(x) + 1 for x in locs + [s[0] for s in self.sets] if x.isdigit()] + [0])
        self.fret = is_float(rt) if self.d.get("ret") is None else self.d["ret"] == "st0"
        r = self.d.get("ret", "eax")
        self.out = REGS.index(r) if r in REGS else 0
        return self

    def c_row(self):
        ta = self.first[self.to_arg] if self.to_arg >= 0 else -1
        s = ", ".join(f"{{ {a}, 0x{v:x}u }}" for a, v in self.sets)
        return (f'    {{ "{self.member}", 0x{self.site:x}u, 0x{self.owner:x}u, {self.off}, {self.align}, {self.below}, 0x{self.to:x}u, {ta}, {self.to_vt}, {len(self.locs)}, {self.nstk}, {int(self.fret)}, '
                f"{{ {', '.join(self.locs) or '0'} }}, {len(self.sets)}, {{ {s or '{ 0, 0 }'} }}, {self.out} }},\n")


class Module:
    def __init__(self, path):
        self.name = os.path.basename(path)[:-5]
        try:
            d = json.load(open(path, encoding="utf-8"), object_pairs_hook=lambda kv, path=path: once(kv, path))
            odd = set(d) - MOD_KEYS
            if odd:
                raise Bad(f"unknown keys {sorted(odd)}")
            self.title, self.sources, self.needs, self.headers = d["title"], d.get("sources", []), d.get("needs", []), d.get("headers", [])
            for s in self.sources + self.needs:
                if not os.path.exists(os.path.join(SRC, s + ".c")):
                    raise Bad(f"no src/{s}.c")
            self.init = d.get("init", [])                            # C statements after the binds
            self.functions = [Fn(n, f, self.name).resolve() for n, f in d.get("functions", {}).items()]
            self.binds, self.gates = {}, [Gate(m, g, self.name) for m, g in d.get("gates", {}).items()]
            for k, v in d.get("binds", {}).items():
                if not re.fullmatch(r"g_\w+(\.\w+(\[\d+\])?)?", k) or not isinstance(v, str) or not re.fullmatch(r"0x[0-9a-f]+|iat:\w+|port:\w+|own", v):
                    raise Bad(f'bind {k}: {v!r} — "g_x.member": "0x…" (Felghana\'s address), "iat:Name", "port:function", "own" (the port\'s default stays)')
                self.binds[k] = v
            self.calls = {num(k): v for k, v in d.get("calls", {}).items()}          # retail call sites that need no gate: why
            self.not_addresses = {num(k): v for k, v in d.get("not_addresses", {}).items()}
            self.dead_stack = {num(k): v for k, v in d.get("dead_stack", {}).items()}          # retail functions that read their uninitialized frame: why
            self.tables = {num(k): v if isinstance(v, str) else v for k, v in d.get("tables", {}).items()}
        except (Bad, ValueError, KeyError) as e:
            raise SystemExit(f"portreg: {path}: {'missing key ' if isinstance(e, KeyError) else ''}{e}")

    def table_va(self, k):
        v = self.tables[k]
        return num(v if isinstance(v, str) else v[0])


def modules(only=None):
    out = [Module(p) for p in sorted(glob.glob(os.path.join(DIR, "*.json")))]
    try:
        i = 0
        for m in out:
            for g in m.gates:
                g.resolve(i)
                i += 1
        for what, seen in (("function", [f.name for m in out for f in m.functions]), ("function VA", [hex(f.va) for m in out for f in m.functions]),
                           ("bind", [b for m in out for b in list(m.binds) + [g.member for g in m.gates]]), ("source", [s for m in out for s in m.sources])):
            twice = sorted({x for x in seen if seen.count(x) > 1})
            if twice:
                raise Bad(f"{what} in two modules (or twice in one): {twice}")
        bound = {b.split("[")[0] for m in out for b in list(m.binds) + [g.member for g in m.gates]}
        for obj in sorted({b.split(".")[0] for b in bound if "." in b}):
            ty = hdr().object_type(obj)
            mem = hdr().members(ty) if ty else None
            if not mem:
                raise Bad(f"{obj}: no struct object of that name in src/*.h")
            gone = [x for x in (b.split(".")[1] for b in bound if b.startswith(obj + ".")) if x not in mem]
            if gone:
                raise Bad(f"{obj}: no members {gone} (struct {ty})")
            miss = [x for x in mem if f"{obj}.{x}" not in bound]
            if miss:
                raise Bad(f"{obj} (struct {ty}): members not bound: {', '.join(miss)} — every member needs a bind, a gate, or \"own\"")
    except Bad as e:
        raise SystemExit(f"portreg: {e}")
    return [m for m in out if not only or m.name in only]


def source_tables(mods):
    """the RETAIL_* tables of the linked sources: [(Ys VI VA, C name, is a global, file)]"""
    out = []
    for s in linked(mods):
        t = strip_c(open(os.path.join(SRC, s + ".c"), encoding="utf-8").read())
        for m in re.finditer(r"\bRETAIL_(STATIC|GLOBAL)(_PART|_PTRS|_DECL)?\s*\(\s*(0x[0-9a-fA-F]+)\s*,(.*?)\)\s*[=;]", t, re.S):
            parts = split_top(m[4])
            name = parts[-2]
            if m[2] != "_DECL":
                out.append((int(m[3], 16), name, m[1] == "GLOBAL", s))
    return out


def linked(mods):
    out = []
    for m in mods:
        for s in m.sources + m.needs:
            if s not in out:
                out.append(s)
    return out


def rva_s(mods):
    """every RETAIL_* table symbol of the linked port objects at Felghana's VA; one without a mapping becomes an undefined symbol whose name says so"""
    tab = {}
    for m in mods:
        for k in m.tables:
            if k in tab and tab[k] != m.table_va(k):
                raise SystemExit(f"portreg: table {hex(k)}: two Felghana VAs")
            tab[k] = m.table_va(k)
    out = ["/* generated by tools/rhost/ysf/portreg.py: the RETAIL_* tables (src/retail_data.h) at Felghana's VAs */"]
    for va, name, glob_, src in source_tables(mods):
        if va not in tab:
            continue
        if glob_:
            out.append(f".globl _{name}\n.set _{name}, 0x{tab[va]:x}")
    for k, v in sorted(tab.items()):
        out.append(f".globl __rva_0x{k:x}\n.set __rva_0x{k:x}, 0x{v:x}")
    own = set()   # YSF_TABLE(0x…, …): a table of Felghana's own, the VA is its own
    for s in linked(mods):
        own |= {int(x, 16) for x in re.findall(r"\bYSF_TABLE\s*\(\s*(0x[0-9a-f]+)\s*,", strip_c(open(os.path.join(SRC, s + ".c"), encoding="utf-8").read()))}
    out += [f".globl __yva_0x{v:x}\n.set __yva_0x{v:x}, 0x{v:x}" for v in sorted(own)]
    return "\n".join(out) + "\n"


def fragments(mods):
    binds, iat = [], []
    for m in mods:
        for k, v in m.binds.items():
            if v.startswith("0x"):
                binds.append(f"    Y_VA({k}, {v}u);\n")
            elif v.startswith("iat:"):
                obj, _, name = k.partition(".")
                p = (hdr().members(hdr().object_type(obj) or "") or {}).get(name) if name else None
                if p and not p[2]:                                   # the member is cdecl, the import pops its arguments: an adapter
                    i = len(iat)
                    ps, call = ", ".join(f"{t} a{j}" for j, t in enumerate(p[1])) or "void", ", ".join(f"a{j}" for j in range(len(p[1])))
                    iat.append(f"static {p[0]} (WINAPI *yi_{i})({', '.join(p[1]) or 'void'});\nstatic {p[0]} ya_{i}({ps}) {{ {'' if p[0] == 'void' else 'return '}yi_{i}({call}); }}\n")
                    binds.append(f'    Y_IAT(yi_{i}, "{v[4:]}"); {k} = ya_{i};\n')
                else:
                    binds.append(f'    Y_IAT({k}, "{v[4:]}");\n')
            elif v.startswith("port:"):
                binds.append(f"    {k} = {v[5:]};\n")
        for g in m.gates:
            binds.append(f"    Y_VA({g.member}, A(ysf_g{g.i}));\n")
    binds += [f"    {x.rstrip(';')};\n" for m in mods for x in m.init]
    gates = [g for m in mods for g in m.gates]
    stubs = "".join(f"YSF_GATE_STUB{'_ST' if g.fret else ''}({g.i}, {4 * len(g.locs) if g.win else 0});\n" for g in gates)
    names = sorted((v, k) for m in mods for k, v in m.binds.items() if v.startswith("0x") and num(v) >= 0x551000)
    heads = []
    for m in mods:
        heads += [h for h in m.headers if h not in heads]
    return {
        "port_headers.inc": "".join(f'#include "{h}"\n' for h in heads),
        "port_gates.inc": stubs + "enum { G_N = %d };\nstatic const ygate G[G_N + 1] = {\n%s    { 0 }\n};\nstatic long g_gate_n[G_N + 1];\n" % (len(gates), "".join(g.c_row() for g in gates)),
        "port_dead.inc": "".join(f"    {{ 0x{k:x}u, {json.dumps(v)} }},\n" for k, v in sorted({k: v for m in mods for k, v in m.dead_stack.items()}.items())),
        "port_run.inc": "".join(f.c_run() for m in mods for f in m.functions),
        "port_rows.inc": "".join(f.c_row() for m in mods for f in m.functions),
        "port_names.inc": "".join(f'    {{ "{k}", {v}u }},\n' for v, k in names),
        "port_iat.inc": "".join(iat),
        "port_binds.inc": "".join(binds),
    }


def main():
    a = sys.argv[1:]
    if a[:1] == ["gen"] and len(a) == 2:
        mods = modules()
        out = {n: "/* generated by tools/rhost/ysf/portreg.py from tools/rhost/ysf/ports/ */\n" + t for n, t in fragments(mods).items()}
        out["rva.s"] = rva_s(mods)
        out["sources.txt"] = "".join(s + "\n" for s in linked(mods))
        for n, t in out.items():
            p = os.path.join(a[1], n)
            with open(p + ".tmp", "w", encoding="utf-8") as f:
                f.write(t)
            os.replace(p + ".tmp", p)
    elif a == ["ls"]:
        for m in modules():
            print(f"{m.name:14s} {len(m.functions):3d} functions {len(m.binds):4d} binds {len(m.gates):3d} gates   {m.title}")
    elif a[:1] == ["members"] and len(a) == 2:
        mem = hdr().members(hdr().object_type(a[1]) or a[1])
        if not mem:
            sys.exit(f"no struct object {a[1]}")
        bound = {k: v for m in modules() for k, v in list(m.binds.items()) + [(g.member, "gate " + json.dumps(g.d)) for g in m.gates]} if glob.glob(os.path.join(DIR, "*.json")) else {}
        for k, p in mem.items():
            print(f"  {a[1]}.{k:20s} {bound.get(a[1] + '.' + k, '—'):30s} {(p[0] + ' (' + ', '.join(map(str, p[1])) + ')' + (' WINAPI' if p[2] else '')) if p else 'data'}")
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
