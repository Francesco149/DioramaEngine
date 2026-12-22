#!/usr/bin/env python3
"""gen_knowledge.py — the repo's RE knowledge as an IDA "knowledge pack" (JSON) for
tools/ida/de_ida_export.py (kb=...).

  python3 tools/ida/gen_knowledge.py -o knowledge.dx9.json [--edition dx9]

Sources, strongest last (a later source overrides an earlier one at the same VA):
  1. LEADS  ../ys6-decomp/config/functions.tsv + data-manifest.tsv (env YS6_DECOMP): names from
     the archived byte-exact decomp (dx9 VAs only). Its names are LLM-era guesses — kept as
     reading aids, never as evidence. Applied as <name>_<VA> with a "lead(ys6-decomp)" comment.
  2. GLOBALS below: singletons established in docs/findings (cite the finding).
  3. PORT   src/*.c provenance: a C function whose leading comment names exactly one
     `FUN_<va>` → that C name (a VA claimed by two port functions is skipped).
Edition ysf (Felghana): the Ys VI pack's names carried over the crosswalk (tools/xgame/: $DIORAMA_EPHE/xgame/ysf-dx9.tsv function twins with
score ≥ 0.55, data-ysf-dx9.tsv globals without real rivals), as <name>_<Felghana VA> with a "twin of dx9 …" comment: leads. A function
src/ cites as YSF_<va> gets the port's name.
Every applied name keeps the VA suffix so grep-by-address still works.
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "src")
YS6_DECOMP = os.environ.get("YS6_DECOMP", os.path.join(os.path.dirname(ROOT), "ys6-decomp"))

# Established engine globals (dx9 VAs): va -> (name, C type or None, finding that proves it)
GLOBALS = {
}

AUTO = re.compile(r"^(fn_|sub_|gap_|fcn|unk|FUN_|census_)|^$")
AUTO_DATA = re.compile(r"^g_(?:[a-z]+_)?[0-9A-Fa-f]{6}$")


def sanitize(s):
    return re.sub(r"[^A-Za-z0-9_]", "_", s.replace("::", "__"))


def ys6_decomp_leads():
    names, cmts = {}, {}
    p = os.path.join(YS6_DECOMP, "config", "functions.tsv")
    if not os.path.exists(p):
        print("note: %s missing — no ys6-decomp leads" % p, file=sys.stderr)
        return names, cmts
    for line in open(p, encoding="utf-8"):
        if line.startswith("#"):
            continue
        f = line.rstrip("\n").split("\t")
        if len(f) < 3 or AUTO.search(f[2]):
            continue
        va = int(f[0], 16)
        base = sanitize(f[2])
        names[va] = base if base.lower().endswith("%x" % va) else "%s_%X" % (base, va)
        note = (f[4] if len(f) > 4 else "").strip()
        cmts[va] = "lead(ys6-decomp): %s%s" % (f[2], (" — " + note[:240]) if note else "")
    p = os.path.join(YS6_DECOMP, "config", "data-manifest.tsv")
    if os.path.exists(p):
        for line in open(p, encoding="utf-8"):
            if line.startswith("#"):
                continue
            f = line.rstrip("\n").split("\t")
            if len(f) < 9 or f[8] not in ("defined", "undef") or AUTO_DATA.match(f[1]) or not f[0].startswith("0x"):
                continue
            va = int(f[0], 16)
            if va < 0x52b000:
                continue
            names[va] = sanitize(f[1])
            cmts[va] = "lead(ys6-decomp): %s %s" % (f[2], f[1])
    return names, cmts


def port_names(tag="FUN"):
    """VA -> port C function name from provenance comments directly above definitions"""
    defn = re.compile(r"^(?:static\s+)?[A-Za-z_][\w\s\*]*?\b([a-z_][a-z0-9_]*)\s*\([^;]*$")
    fun = re.compile(r"\b" + tag + r"_([0-9a-fA-F]{8})\b")
    claims = {}
    if not os.path.isdir(SRC):
        return {}
    files = [os.path.join(d, f) for d, _, fs in os.walk(SRC) for f in fs if f.endswith(".c")]
    for fn in sorted(files):
        comment = []
        for line in open(fn, encoding="utf-8", errors="replace"):
            s = line.strip()
            if s.startswith(("/*", "*", "//")):
                comment.append(s)
                continue
            m = defn.match(line)
            if m and comment:
                vas = set(fun.findall(" ".join(comment)))
                if len(vas) == 1:
                    claims.setdefault(int(vas.pop(), 16), set()).add(m.group(1))
            if s:
                comment = []
    return {va: next(iter(n)) for va, n in claims.items() if len(n) == 1}


def twins():
    """Felghana names from the Ys VI pack through the crosswalk"""
    x = os.path.join(os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine"), "xgame")
    base, cm = ys6_decomp_leads()
    for va, nm in port_names().items():
        base[va] = "%s_%X" % (nm, va)
        cm[va] = "port: src/ %s" % nm
    strip = lambda n, va: re.sub(r"_%x$" % va, "", n, flags=re.I)
    names, cmts = {}, {}
    for l in list(open(os.path.join(x, "ysf-dx9.tsv"), encoding="utf-8"))[1:]:
        c = l.rstrip("\n").split("\t")
        if not c[6] or c[3] == "1":
            continue
        va, six, sc = int(c[0], 16), int(c[6], 16), float(c[5] or 0)
        cmts[va] = "twin of dx9 %06x (%s %.2f)%s%s" % (six, c[4], sc, " " + strip(base[six], six) if six in base else "", " src/" + c[10] if c[10] else "")
        if six in base and sc >= 0.55:
            names[va] = "%s_%X" % (strip(base[six], six), va)
    for l in list(open(os.path.join(x, "data-ysf-dx9.tsv"), encoding="utf-8"))[1:]:
        c = l.rstrip("\n").split("\t")
        va, six, n, riv = int(c[0], 16), int(c[1], 16), int(c[2]), int(c[3])
        if riv * 4 > n:
            continue
        cmts[va] = "twin of dx9 %06x (%d votes)" % (six, n)
        nm = strip(base[six], six) if six in base else "g6"
        names[va] = "%s_%06x_%06X" % (nm, six, va)
    for va, nm in port_names("YSF").items():
        names[va] = "%s_%X" % (nm, va)
        cmts[va] = "port: src/ %s" % nm
    return names, cmts


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-o", "--out", required=True)
    ap.add_argument("--edition", default="dx9")
    a = ap.parse_args()
    names, cmts, gtypes = {}, {}, {}
    if a.edition == "dx9":
        names, cmts = ys6_decomp_leads()
        n_leads = len(names)
        for va, (nm, ty, why) in GLOBALS.items():
            names[va] = nm
            cmts[va] = why
            if ty:
                gtypes[va] = ty
        for va, nm in port_names().items():
            names[va] = "%s_%X" % (nm, va)
            cmts[va] = "port: src/ %s" % nm
    elif a.edition == "ysf":
        names, cmts = twins()
        n_leads = len(names)
    else:
        n_leads = 0
    kb = {"names": {"%x" % k: v for k, v in sorted(names.items())},
          "cmts": {"%x" % k: v for k, v in sorted(cmts.items())},
          "gtypes": {"%x" % k: v for k, v in sorted(gtypes.items())},
          "protos": {}, "decls": ""}
    with open(a.out, "w", encoding="utf-8") as f:
        json.dump(kb, f, indent=0)
    print("knowledge[%s]: %d names (%d ys6-decomp leads), %d comments, %d typed globals -> %s" % (
        a.edition, len(names), n_leads, len(cmts), len(gtypes), a.out))


if __name__ == "__main__":
    main()
