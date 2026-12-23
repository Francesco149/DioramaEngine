"""static.py — pb's commands that only read: the disassembly's facts (x86.py), the two exes, the crosswalk, the registry."""
import json
import os
import re
import struct

import portreg
import x86

SRC = portreg.SRC
XG = os.path.join(x86.xlib.EPHE, "xgame")
CTYPES = {"char": 1, "int8_t": 1, "uint8_t": 1, "int16_t": 2, "uint16_t": 2, "int": 4, "int32_t": 4, "uint32_t": 4, "float": 4, "double": 8, "int64_t": 8, "uint64_t": 8}


def tsv(name):
    with open(os.path.join(XG, name), encoding="utf-8") as f:
        h = next(f).rstrip("\n").split("\t")
        return [dict(zip(h, l.rstrip("\n").split("\t"))) for l in f]


_exe = {}


def exe(ed):
    """PE bytes only (no capstone, no IDA export)"""
    if ed not in _exe:
        img = open(x86.xlib.EXES[ed], "rb").read()
        pe = struct.unpack_from("<I", img, 0x3c)[0]
        opt = pe + 24
        s = opt + struct.unpack_from("<H", img, pe + 20)[0]
        base = struct.unpack_from("<I", img, opt + 28)[0]
        _exe[ed] = (img, [(base + va, vs, ro, rs) for vs, va, rs, ro in (struct.unpack_from("<4I", img, s + 40 * i + 8) for i in range(struct.unpack_from("<H", img, pe + 6)[0]))])
    return _exe[ed]


def peek(ed, va, n):
    img, secs = exe(ed)
    for a, vs, ro, rs in secs:
        if a <= va < a + max(vs, rs):
            b = img[ro + va - a:ro + min(va - a + n, rs)] if va - a < rs else b""
            return b + b"\0" * (n - len(b))
    return None


def inside(facts, va):
    for f, t in facts.items():
        if f <= va < f + t["size"]:
            return f
    return None


def ported():
    """{VA: C name} of every row in the registry"""
    return {f.va: f.name for m in portreg.modules() for f in m.functions}


def want(a, facts):
    if re.fullmatch(r"(0x)?[0-9a-fA-F]{5,8}", a):
        va = int(a, 16)
        return va if va in facts else inside(facts, va)
    c = [v for v, t in facts.items() if t["name"] == a or t["name"].rsplit("_", 1)[0] == a]
    return c[0] if len(c) == 1 else None


# ---- rows / twins / find / members -----------------------------------------------------------------------------------
def places(t):
    order = ["ecx", "edx", "eax", "ebx", "esi", "edi", "ebp"]
    return [r for r in order if r in t["args"]] + [f"st{i}" for i in range(t["st_in"])] + [f"s{i}" for i in range(t["nstk"])]


def ret_of(t):
    o = {k: b for k, b in t["out"].items() if k in ("eax", "ecx", "edx") or b}
    if t["st_out"]:
        return "st0"
    if not o:
        return "eax?" if t["ptr"] else "void"
    if set(o) == {"eax"}:
        return {1: "al", 3: "ax"}.get(o["eax"], "eax")
    return "+".join(o)


def row(va, t, name=None):
    r = {"va": hex(va), "args": places(t), "ret": ret_of(t)}
    if t["pops"]:
        r["pops"] = t["pops"]
    return f'"{name or t["name"]}": {json.dumps(r)}'


def cmd_rows(a):
    facts, prt = x86.load(), ported()
    tw = {int(r["ysf_va"], 16): r for r in tsv("ysf-dx9.tsv")}
    for x in a.what:
        va = want(x, facts)
        if va is None:
            print(f"{x}: no such function")
            continue
        t, w = facts[va], tw.get(va)
        cname = w and w["port_hook"] or None
        p = cname and portreg.hdr().proto(cname)
        print(f"0x{va:x} {t['name']}  {t['size']} B" + (f"   twin 0x{w['dx9_va']} ({w['tier']} {w['score']}) {cname or '-'} src/{w['port_src'] or '-'}" if w else "   no twin"))
        if p:
            print(f"  C: {p[0]} {cname}({', '.join(map(str, p[1])) or 'void'})")
        if not t["ok"]:
            print(f"  NOT BALANCED ({t['why']}): read the arguments and depths below in the disassembly")
        print("  " + row(va, t, cname) + ("   <- order the places by the C parameters" if len(t["args"]) + t["nstk"] > 1 else ""))
        if t["reader"]:
            print("  results read by: " + ", ".join(f"{r} after 0x{s:x}" for r, s in t["reader"].items()))
        for s in t["sites"]:
            print("  " + site_text(s, facts, prt, tw))


def site_text(s, facts, prt, tw):
    site, to, depth, align, tail, n = s
    g = facts.get(to) if isinstance(to, int) else None
    off = None if depth is None else x86.off_text(align, depth - 4 * (n or 0) - (4 if tail else 0))
    who = f"0x{to:x} {g['name'] if g else ''}" if isinstance(to, int) else to or "indirect"
    st = "ported: " + prt[to] if to in prt else "CRT" if g and g["lib"] else "import" if isinstance(to, str) else ""
    w = tw.get(to) if isinstance(to, int) else None
    if not st and w and w["port_hook"]:
        st = f"twin of {w['port_hook']} ({w['port_src']})"
    ar = f'"args": {json.dumps(places(g))}' if g else f"{n if n is not None else '?'} stack dwords"
    return f'{"jmp " if tail else "call"} "site": "0x{site:x}", "off": "{off or "?"}", {ar}  -> {who}  [{st or "retail"}]'


def cmd_twins(a):
    facts, prt = x86.load(), ported()
    diff = {}
    for l in open(os.path.join(XG, "pairs.txt"), encoding="utf-8"):
        c = l.split()
        if len(c) > 5 and "/" in c[5]:
            diff[int(c[0], 16)] = c[5]
    src = a.module if a.module.endswith(".c") else a.module + ".c"
    print("Felghana  size  tier score  different/instructions  Ys VI    row                  ABI")
    for r in tsv("ysf-dx9.tsv"):
        if src not in r["port_src"].split(","):
            continue
        va = int(r["ysf_va"], 16)
        t = facts.get(va)
        print(f"0x{va:x} {r['ysf_size']:>5s}  {r['tier']} {r['score']}  {diff.get(va, '-'):>9s}  0x{r['dx9_va']}  {'ROW ' if va in prt else '    '}{r['port_hook'] or '-':18s} "
              + (f"({', '.join(places(t))}) -> {ret_of(t)}{f' pops {t_p}' if (t_p := t['pops']) else ''}{'' if t['ok'] else '  NOT BALANCED'}" if t else "CRT / no facts"))
    have = {r["port_hook"] for r in tsv("ysf-dx9.tsv")}
    text = open(os.path.join(SRC, src), encoding="utf-8").read()
    gone = [f"FUN_{v}" for v in dict.fromkeys(re.findall(r"FUN_00([0-9a-f]{6})", text)) if not any(r["dx9_va"] == v for r in tsv("ysf-dx9.tsv"))]
    if gone:
        print(f"in {src} with no Felghana twin (inlined, or really different): {' '.join(gone)}")
    tab = [t for t in re.findall(r"RETAIL_(?:STATIC|GLOBAL)\w*\s*\(\s*(0x[0-9a-fA-F]+)", portreg.strip_c(text))]
    if tab:
        print(f"RETAIL_* tables to map: {' '.join(dict.fromkeys(tab))}   (pb find …)")
    return 0 if have else 1


def cmd_find(a):
    v = int(a.va, 16)
    hit = False
    for r in tsv("ysf-dx9.tsv") + tsv("data-ysf-dx9.tsv"):
        if a.va.lower().removeprefix("0x").lstrip("0") in (r["ysf_va"], r["dx9_va"]):
            hit = True
            print("  ".join(f"{k}={x}" for k, x in r.items() if x))
    near = [r for r in tsv("data-ysf-dx9.tsv") if abs(int(r["dx9_va"], 16) - v) <= 0x40 and int(r["dx9_va"], 16) != v]
    for r in near[:12]:
        d = int(r["dx9_va"], 16) - v
        print(f"near: Ys VI 0x{r['dx9_va']} ({d:+#x}) = Felghana 0x{r['ysf_va']} -> 0x{int(r['ysf_va'], 16) - d:x} if the layout holds ({r['votes']} votes)")
    if v >= 0x52b000 and not a.no_bytes:                             # constants: the same bytes in Felghana's data
        for n in (64, 32, 16):
            b = peek("dx9", v, n)
            if not b or len(set(b)) < 4:
                continue
            img, secs = exe("ysf")
            at, k = [], img.find(b)
            while k >= 0 and len(at) < 6:
                at += [a0 + k - ro for a0, vs, ro, rs in secs if ro <= k < ro + rs]
                k = img.find(b, k + 1)
            if at:
                print(f"the same {n} bytes in Felghana at {' '.join(map(hex, at))}")
                hit = True
                break
    return 0 if hit or near else (print("nothing found"), 1)[1]


def cmd_members(a):
    import subprocess
    import sys
    return subprocess.run([sys.executable, os.path.join(portreg.HERE, "portreg.py"), "members", a.object]).returncode


# ---- modules ---------------------------------------------------------------------------------------------------------
def areas():
    """[(lo, name, wave, title)] of areas.tsv"""
    out = [l.rstrip("\n").split("\t") for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "areas.tsv"), encoding="utf-8") if l[0] not in "#l"]
    out = [(int(c[0], 16), c[1], c[2], c[3]) for c in out]
    assert out == sorted(out) and len({c[1] for c in out}) == len(out), "areas.tsv: not in order, or a name twice"
    return out


def quality():
    """{Felghana VA: (different, instructions)} of the twins (tools/xgame/pair.py)"""
    out = {}
    for l in open(os.path.join(XG, "pairs.txt"), encoding="utf-8"):
        c = l.split()
        if len(c) > 5 and re.fullmatch(r"\d+/\d+", c[5]):
            out[int(c[0], 16)] = tuple(map(int, c[5].split("/")))
    return out


def cmd_modules(a):
    from bisect import bisect_right
    from collections import Counter
    facts, prt, diff, ar = x86.load(), ported(), quality(), areas()
    tw = {int(r["ysf_va"], 16): r for r in tsv("ysf-dx9.tsv")}
    lo = [c[0] for c in ar]
    of = lambda va: ar[bisect_right(lo, va) - 1][1]
    fns = {c[1]: [] for c in ar}
    for va, t in sorted(facts.items()):
        if not t["lib"] and va >= lo[0]:
            fns[of(va)].append(va)
    src = lambda va: (tw[va]["port_src"].split(",")[0] if va in tw else "")
    kind = lambda va: "none" if not src(va) else "same" if diff.get(va, (9, 9))[0] == 0 else "near" if diff.get(va, (9, 9))[0] <= max(2, diff.get(va, (9, 9))[1] // 10) else "far"
    owner = {}
    for s in {src(va) for va in tw} - {""}:
        owner[s] = Counter(of(va) for va in facts if src(va) == s and not facts[va]["lib"]).most_common(1)
    owner = {s: o[0][0] for s, o in owner.items() if o}

    def needs(name):
        c = Counter()
        for va in fns[name]:
            for s in facts[va]["sites"]:
                g = facts.get(s[1]) if isinstance(s[1], int) else None
                if g and not g["lib"] and s[1] not in prt and of(s[1]) not in (name, "crt"):
                    c[of(s[1])] += 1
        return c
    if a.area:
        for name in a.area:
            if name not in fns:
                print(f"no area {name} (tools/port/areas.tsv)")
                return 1
            c = next(c for c in ar if c[1] == name)
            print(f"{name}: {c[3]}   wave {c[2]}, {len(fns[name])} functions, {sum(facts[v]['size'] for v in fns[name])} bytes")
            print(f"  calls unported code of: {', '.join(f'{k} {n}' for k, n in needs(name).most_common()) or 'none'}")
            print("  twin src: " + (", ".join(f"{s} {n}" + ("" if owner[s] == name else f" (owned by {owner[s]})") for s, n in Counter(filter(None, map(src, fns[name]))).most_common()) or "none"))
            for va in fns[name]:
                t, w = facts[va], tw.get(va)
                d = diff.get(va)
                print(f"  0x{va:x} {t['size']:6d}  {'ROW ' if va in prt else '    '}{kind(va):4s} {'%d/%d' % d if d and w else '-':>9s}  {('0x' + w['dx9_va']) if w else '-':8s} "
                      f"{(prt.get(va) or (w and w['port_hook']) or t['name'])[:40]:40s} {src(va):16s}{'' if t['ok'] else ' NOT BALANCED'}{' by pointer' if t['ptr'] else ''}")
        return 0
    print("area      wave  functions   bytes  ported | twins ported in Ys VI: same near  far | none | calls unported code of (call sites)")
    tot = Counter()
    for l, name, wave, title in ar:
        k = Counter(kind(v) for v in fns[name] if v not in prt)
        b, d = sum(facts[v]["size"] for v in fns[name]), sum(v in prt for v in fns[name])
        tot.update(k, f=len(fns[name]), b=b, d=d)
        n = needs(name)
        print(f"{name:10s} {wave:>3s} {len(fns[name]):9d} {b:8d} {d:7d} | {k['same']:26d} {k['near']:4d} {k['far']:4d} | {k['none']:4d} | {' '.join(f'{x}:{y}' for x, y in n.most_common(6))}")
    print(f"{'total':10s}     {tot['f']:9d} {tot['b']:8d} {tot['d']:7d} | {tot['same']:26d} {tot['near']:4d} {tot['far']:4d} | {tot['none']:4d} |   (pb modules AREA = its functions)")
    return 0


# ---- check -----------------------------------------------------------------------------------------------------------
def ysf_text(path):
    """a source as Felghana's build sees it: DE_GAME_YSF's #if branches chosen, comments and other directives gone"""
    t = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m[0]), open(path, encoding="utf-8").read(), flags=re.S)
    t = re.sub(r"//[^\n]*", "", t)
    out, st = [], []
    for l in t.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", l)
        if m:
            k, c = m[1], m[2].strip()
            ysf = c == "DE_GAME_YSF" or c == "defined(DE_GAME_YSF)" or c == "defined DE_GAME_YSF"
            if k in ("ifdef", "if", "ifndef"):
                st.append((None, True) if not ysf and c != "!defined(DE_GAME_YSF)" else (True, (k != "ifndef") == (c[0] != "!")))
            elif k == "else" and st and st[-1][0]:
                st[-1] = (True, not st[-1][1])
            elif k == "endif" and st:
                st.pop()
            out.append("")
        else:
            out.append(l if all(s[1] for s in st) and not re.match(r"\s*#", l) else "")
    return "\n".join(out)


_cites = []


def cites():
    if not _cites:
        for d, _, fs in os.walk(SRC):
            _cites.extend(open(os.path.join(d, f), encoding="utf-8").read() for f in fs if f.endswith((".c", ".h")))
    return _cites


_starts = None
def init_starts():
    """entries IDA made no function of: the C++ initializers (.rdata 0x5513f4 .. 0x551534), what they register at exit or jump to, and those callbacks' own jumps"""
    global _starts
    if _starts is None:
        _starts, todo = set(), [struct.unpack("<I", peek("ysf", va, 4))[0] for va in range(0x5513f4, 0x551538, 4)]
        while todo:
            va = todo.pop()
            if va in _starts:
                continue
            _starts.add(va)
            b = peek("ysf", va, 80)
            if b[0] == 0xE9:
                todo.append(va + 5 + struct.unpack("<i", b[1:5])[0])
            for k in range(75):          # push imm32 of a teardown, _atexit's argument
                if b[k] == 0x68 and 0x5502B0 <= struct.unpack("<I", b[k + 1:k + 5])[0] < 0x550740:
                    todo.append(struct.unpack("<I", b[k + 1:k + 5])[0])
                    break
    return _starts


def check_fn(f, m, facts, err, note):
    t = facts.get(f.va)
    say = lambda s: err(f"{m.name}: {f.name} 0x{f.va:x}: {s}")
    if not any(f"YSF_{f.va:08x}" in text for text in cites()):
        say(f"src/ does not cite YSF_{f.va:08x} (in the function's leading comment, beside its FUN_…: the ledger counts it from there)")
    if f.cfn == "rep_msvccrt" or f.name.startswith("yach_"):   # the C runtime: the bodies equal Ys VI's (tools/xgame/crtmap.py); the achievements: back at once
        return
    if not t and f.va in init_starts():
        return
    if not t and f.va == 0x4213D0:   # `ret`: a callback only pointed to
        return
    if not t:
        return say(f"no function starts there (inside 0x{inside(facts, f.va) or 0:x})")
    after = min((v for v in facts if v > f.va), default=f.va + 16)
    if t["size"] < 5 and after - f.va < 5:
        say("shorter than the 5-byte entry patch and another function follows at once")
    if f.pops != t["pops"]:
        say(f"retail pops {t['pops']} bytes, the row says {f.pops} (\"pops\")")
    if not t["ok"]:
        note(f"{m.name}: {f.name}: the disassembly walk did not balance ({t['why']}): arguments / results not checked")
        return
    used = {a for a in f.args if a in portreg.REGS} | {r for r in portreg.REGS if f.call and re.search(rf"in\.{r}\b", f.call)}
    for r in t["args"]:
        if r not in used and r not in f.not_args:
            say(f"retail reads {r} as an argument, the row does not place it (\"args\"; not one? \"not_args\": {{\"{r}\": \"why\"}})")
    for r in sorted(used - set(t["args"]) - set(f.not_args)):
        say(f"the row takes {r}, retail never reads it before writing it (it does? \"not_args\": {{\"{r}\": \"where\"}})")
    if f.nstk < t["nstk"]:
        say(f"retail reads {t['nstk']} stack dwords, the row has {f.nstk}")
    elif f.nstk > t["nstk"]:
        note(f"{m.name}: {f.name}: {f.nstk} stack dwords in the row, retail reads {t['nstk']} (a parameter it does not use?)")
    if f.fret != bool(t["st_out"]):
        say(f"retail {'returns a value in st0' if t['st_out'] else 'leaves nothing in st0'}, the row says {'st0' if f.fret else 'not'}")
    if f.st_in != t["st_in"]:
        say(f"retail takes {t['st_in']} x87 arguments, the row {f.st_in}")
    bits = {0xff: 1, 0xffff: 3}.get(f.mask, 7) if f.mask else (CTYPES.get(re.sub(r"\bconst\b", "", f.rt).strip(), 4) == 1 and 1) or 7
    for r, b in t["out"].items():
        declared = 0 if f.void or f.fret or r != f.out else bits
        if r == "edx" and portreg.words(f.rt) == 2:
            declared = 7
        if b & ~declared and r not in f.not_results:
            weak = r in ("ecx", "edx") and not f.void                 # beside a declared result: mostly the walk's own doubt
            (note if weak else err)(f"{m.name}: {f.name} 0x{f.va:x}: a caller {'may read' if weak else 'reads'} {r}{'' if b == 7 else f' (bits {b})'} after the call at 0x{t['reader'].get(r, 0):x}, the row returns {'nothing' if f.void else 'st0' if f.fret else f.out + ' bits ' + str(bits)} "
                f"(\"ret\", or \"not_results\": {{\"{r}\": \"why\"}})")


def imports():
    with open(os.path.join(x86.xlib.IDA, "ysf", "imports_ida.tsv"), encoding="utf-8") as f:
        return {l.rstrip("\n").split("\t")[2] for l in f}


def table_sizes(src):
    """{Ys VI VA: bytes | None (a struct, or a named dimension)} of a source's RETAIL_* tables"""
    out = {}
    t = portreg.strip_c(open(os.path.join(SRC, src + ".c"), encoding="utf-8").read())
    for q in re.finditer(r"\bRETAIL_(?:STATIC|GLOBAL)(_PART)?\w*\s*\(\s*(0x[0-9a-fA-F]+)\s*,(.*?)\)\s*[=;]", t, re.S):
        p = portreg.split_top(q[3])
        n = CTYPES.get(re.sub(r"\b(const|unsigned|signed)\b", "", p[-3]).strip()) if len(p) >= 3 else None
        for d in re.findall(r"\[([^\]]*)\]", p[-1]):
            n = n * int(d, 0) if n and re.fullmatch(r"0x[0-9a-fA-F]+|\d+", d.strip()) else None
        out[int(q[2], 16)] = out.get(int(q[2], 16)) or n
    return out


def cmd_tables(a):
    dat = {int(r["dx9_va"], 16): (int(r["ysf_va"], 16), r["votes"]) for r in tsv("data-ysf-dx9.tsv") if r["dx9_va"]}
    have = {k for m in portreg.modules() for k in m.tables}
    img, secs = exe("ysf")
    for src in a.src:
        for k, n in sorted(table_sizes(src.removesuffix(".c")).items()):
            if k in have:
                continue
            b, at = peek("dx9", k, n or 32), []
            i = img.find(b)
            while i >= 0 and len(at) < 9:
                at += [x + i - ro for x, vs, ro, rs in secs if ro <= i < ro + rs]
                i = img.find(b, i + 1)
            w = dat.get(k)
            v = w[0] if w and (w[0] in at or not at) else at[0] if len(at) == 1 else None
            size = "" if n else "   size unknown: 32 bytes compared"
            if v is None:
                print(f"  0x{k:x} ({n} B): {'the same bytes at ' + ' '.join(map(hex, at)) if at else 'not in Felghana'}: decide in the disassembly")
            else:
                print(f'  "0x{k:x}": "0x{v:x}",' + (f"   ({w[1]} votes)" if w else "") + ("" if v in at else "   BYTES DIFFER") + size)


def check(mods, every):
    facts = x86.load()
    errs, notes = [], []
    err, note = errs.append, notes.append
    prt = {f.va: f.name for m in every for f in m.functions}
    gates = {g.site: g for m in every for g in m.gates if g.site}
    excused = {k: v for m in every for k, v in m.calls.items()}
    by = {g.site: [] for g in gates.values()}
    for m in mods:
        for f in m.functions:
            check_fn(f, m, facts, err, note)
            # the platform's functions stop at their first test (no Steam, no Galaxy: src/ysf/platform.c): the glue below is not ported
            t = facts.get(f.va) if f.cfn != "rep_msvccrt" and m.name != "platform" else None
            for s in t["sites"] if t else []:
                g = facts.get(s[1]) if isinstance(s[1], int) else None
                if s[0] in gates or s[0] in excused or s[1] in prt or (g and (g["lib"] or "security_check_cookie" in g["name"])) or isinstance(s[1], str):
                    continue
                err(f"{m.name}: {f.name}: its call 0x{s[0]:x} -> {f'0x{s[1]:x} ' + (g['name'] if g else '') if isinstance(s[1], int) else 'indirect'} has no gate and the callee no row "
                    f"(\"gates\", or \"calls\": {{\"0x{s[0]:x}\": \"why none is needed\"}})")
        for g in m.gates:
            say = lambda s: err(f"{m.name}: gate {g.member}: {s}")
            if g.to in prt:
                note(f"{m.name}: gate {g.member}: its callee is ported by now: \"port:{prt[g.to]}\" in binds instead")
            if not g.site:
                note(f"{m.name}: gate {g.member}: no site: runs below the caller's frame (loose)")
                continue
            o = inside(facts, g.site)
            s = next((x for x in facts[o]["sites"] if x[0] == g.site), None) if o else None
            if not s:
                say(f"0x{g.site:x} is no call site")
                continue
            if g.owner and g.owner != o:
                say(f"0x{g.site:x} is in 0x{o:x}, not in 0x{g.owner:x}")
            if g.to and isinstance(s[1], int) and g.to != s[1]:
                say(f"0x{g.site:x} calls 0x{s[1]:x}, the gate 0x{g.to:x}")
            if isinstance(s[1], int) and s[5] is not None and g.nstk != s[5]:
                say(f"0x{s[1]:x} takes {s[5]} stack dwords, the gate passes {g.nstk}")
            t = facts.get(s[1]) if isinstance(s[1], int) else None
            if t and t["ok"] and not t["lib"]:
                placed = {a for a in g.args if a in portreg.REGS} | set(g.set)
                for r in t["args"]:
                    if r not in placed:
                        say(f"0x{s[1]:x} reads {r}: place it (\"args\", or a constant in \"set\")")
            if s[2] is not None and facts[o]["ok"] and g.owner:
                w = x86.off_text(s[3], s[2] - 4 * g.nstk - (4 if s[4] else 0))
                h = x86.off_text(g.align if g.below == 4 else [g.align, g.below] if g.align else 0, g.off)
                if w != h:
                    say(f"off {h}, the disassembly says {w}")
        for k in m.dead_stack:
            if k not in facts or facts[k]["ptr"]:
                err(f"{m.name}: dead_stack 0x{k:x}: " + ("reached through a pointer too: only direct calls are caught" if k in facts else "no function starts there"))
        for k, v in m.binds.items():
            if v.startswith("iat:") and v[4:] not in imports():
                err(f"{m.name}: bind {k}: Felghana does not import {v[4:]} (\"own\" if nothing it runs calls it)")
            if v.startswith("0x") and not 0x401000 <= int(v, 16) < 0x62b000:
                err(f"{m.name}: bind {k}: {v} is outside Felghana's image")
        for s in m.sources:
            txt = re.sub(r"\b(?:RETAIL_(?:STATIC|GLOBAL)\w*|YSF_TABLE)\s*\(\s*0x[0-9a-fA-F]+", "", ysf_text(os.path.join(SRC, s + ".c")))
            for i, l in enumerate(txt.split("\n"), 1):
                for x in re.findall(r"\b0x[0-9a-fA-F]{6,8}\b", l):
                    if 0x401000 <= int(x, 16) < 0x62b000 and int(x, 16) not in m.not_addresses:
                        err(f"src/{s}.c:{i}: {x} looks like an address of Ys VI in Felghana's build (bind it, #ifdef DE_GAME_YSF, or \"not_addresses\": {{\"{x.lower()}\": \"what it is\"}})")
        dims = {k: v for s in m.sources + m.needs for k, v in table_sizes(s).items()}
        for k, v in m.tables.items():
            n = int(v[1], 16) if isinstance(v, list) and len(v) > 1 else dims.get(k)
            va = m.table_va(k)
            if not n:
                note(f"{m.name}: table 0x{k:x}: size unknown, bytes not compared (\"tables\": {{\"0x{k:x}\": [\"0x{va:x}\", \"0xSIZE\"]}})")
            elif peek("dx9", k, n) != peek("ysf", va, n):
                a, b = peek("dx9", k, n), peek("ysf", va, n) or b""
                i = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), 0)
                (note if isinstance(v, list) and len(v) > 2 else err)(f"{m.name}: table 0x{k:x} -> 0x{va:x}: the games' {n} bytes differ from +0x{i:x}" + (f" ({v[2]})" if isinstance(v, list) and len(v) > 2 else ""))
    return errs, notes


def cmd_check(a):
    every = portreg.modules()
    mods = [m for m in every if not a.module or m.name in a.module]
    if a.module and len(mods) != len(set(a.module)):
        print(f"no such module among {a.module}")
        return 1
    errs, notes = check(mods, every)
    for l in notes:
        print("note  " + l)
    for l in errs:
        print("ERROR " + l)
    print(f"CHECK {'FAIL' if errs else 'PASS'}: {sum(len(m.functions) for m in mods)} functions, {sum(len(m.gates) for m in mods)} gates, {len(errs)} errors, {len(notes)} notes")
    return 1 if errs else 0


def commands(sub):
    p = sub.add_parser("rows")
    p.add_argument("what", nargs="+")
    p.set_defaults(f=cmd_rows)
    p = sub.add_parser("twins")
    p.add_argument("module")
    p.set_defaults(f=cmd_twins)
    p = sub.add_parser("find")
    p.add_argument("va")
    p.add_argument("--no-bytes", action="store_true")
    p.set_defaults(f=cmd_find)
    p = sub.add_parser("tables")
    p.add_argument("src", nargs="+")
    p.set_defaults(f=cmd_tables)
    p = sub.add_parser("members")
    p.add_argument("object")
    p.set_defaults(f=cmd_members)
    p = sub.add_parser("check")
    p.add_argument("module", nargs="*")
    p.set_defaults(f=cmd_check)
    p = sub.add_parser("modules")
    p.add_argument("area", nargs="*")
    p.set_defaults(f=cmd_modules)
