#!/usr/bin/env python3
"""gen_port_ledger.py — the derived status pages (run by the pre-commit hook).

  python3 tools/gen_port_ledger.py [--check]

Inputs: src/*.c|h (FUN_<va> citations = ported retail functions; PORT-DEBT(tag, kind, va) tags),
tools/rhost/rh_hooks.c (which ported functions have an rhost hook = in-game evidence), the IDA
export functions_ida.tsv (names, sizes, FLIRT-library flag; $DIORAMA_EPHE/decompiled-ida/dx9 —
optional: without it sizes are carried over from the previous ledger), docs/FRONT.md.
Felghana: YSF_<va> citations + tools/rhost/ysf/ports/*.json (the rows of the bench).
Outputs: docs/STATUS.md, docs/port-ledger.md, docs/port-ledger-ysf.md, docs/port-debt.md. --check exits 3 if stale.
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src")
DOCS = os.path.join(ROOT, "docs")
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
IDA = os.path.join(os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida")), "dx9", "functions_ida.tsv")
YSF = re.compile(r"\bYSF_([0-9a-fA-F]{8})\b")       # Felghana's function (docs/plans/felghana.md): port-ledger-ysf.md
FUN = re.compile(r"\bFUN_([0-9a-fA-F]{8})\b")
DEBT = re.compile(r"PORT-DEBT\(([\w-]+),\s*([\w-]+),\s*([^)]*)\)\s*:?\s*([^\n]*?)\s*(?:\*/.*)?$")
KINDS = ("stub", "simplified", "hardcode", "scaffold")


def src_files():
    for d, _, fs in os.walk(SRC):
        for f in sorted(fs):
            if f.endswith((".c", ".h")) and "host" not in os.path.relpath(d, SRC).split(os.sep):
                yield os.path.join(d, f)


def scan():
    ported, debts = {}, []
    for p in src_files():
        rel = os.path.relpath(p, ROOT)
        for i, line in enumerate(open(p, encoding="utf-8", errors="replace"), 1):
            for va in FUN.findall(line):
                ported.setdefault(int(va, 16), set()).add(rel)
            m = DEBT.search(line)
            if m:
                debts.append((m.group(1), m.group(2), m.group(3).strip(), f"{rel}:{i}", m.group(4).strip()))
    return ported, debts


def hooked():
    p = os.path.join(ROOT, "tools", "rhost", "rh_hooks.c")
    if not os.path.exists(p):
        return {}
    src = open(p).read()
    rows = {int(va, 16): name for name, va in re.findall(r'\{\s*"(\w+)",\s*0x([0-9a-fA-F]+)u', src)}
    # rows filled at install from a VA table (a template's copies): (hook_t){ "name", TABLE[i], ... }
    for name, tab in re.findall(r'\(hook_t\)\{\s*"(\w+)",\s*(\w+)\[\w+\]', src):
        m = re.search(r'\b' + tab + r'\[\d*\]\s*=\s*\{([^}]*)\}', src)
        for va in re.findall(r'0x([0-9a-fA-F]+)u', m.group(1) if m else ""):
            rows[int(va, 16)] = name
    # rows from a port table of structs: (hook_t){ "name", g_table[k].va, ... } — the table in src/*.c, one `{ …, 0xVAu, … }`
    # row per entry, the VA its first hex field after the leading small integers (src/gactor.c g_actor_shells)
    for name, tab in re.findall(r'\(hook_t\)\{\s*"(\w+)",\s*(\w+)\[\w+\]\.va\b', src):
        for fn in sorted(os.listdir(os.path.join(ROOT, "src"))):
            if not fn.endswith(".c"):
                continue
            t = open(os.path.join(ROOT, "src", fn), encoding="utf-8", errors="replace").read()
            m = re.search(r'\b' + tab + r'\[\w*\]\s*=\s*\{(.*?)\n\};', t, re.S)
            if m:
                for row in re.findall(r'\{([^{}]*)\}', m.group(1)):
                    v = re.search(r'0x([0-9a-fA-F]+)u', row)
                    if v:
                        rows[int(v.group(1), 16)] = name
    return rows


def ida_table():
    rows = {}
    if os.path.exists(IDA):
        for l in open(IDA, encoding="utf-8"):
            c = l.rstrip("\n").split("\t")
            if c[0] == "va":
                continue
            rows[int(c[0], 16)] = (c[2], int(c[1]), c[3] == "1")
    return rows


def ysf_ledger():
    """Felghana's page and its line in STATUS.md"""
    cited = {}
    for p in src_files():
        for va in YSF.findall(open(p, encoding="utf-8", errors="replace").read()):
            cited.setdefault(int(va, 16), set()).add(os.path.relpath(p, ROOT))
    rows = {}
    d = os.path.join(ROOT, "tools", "rhost", "ysf", "ports")
    for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if f.endswith(".json"):
            for name, r in json.load(open(os.path.join(d, f), encoding="utf-8")).get("functions", {}).items():
                rows[int(r["va"], 16)] = (name, f[:-5])
    info, total = {}, None
    p = IDA.replace(os.sep + "dx9" + os.sep, os.sep + "ysf" + os.sep)
    if os.path.exists(p):
        for l in open(p, encoding="utf-8"):
            c = l.rstrip("\n").split("\t")
            if c[0] != "va":
                info[int(c[0], 16)] = (c[2], int(c[1]), c[3] == "1")
        game = [r for r in info.values() if not r[2]]
        total = (len(game), sum(r[1] for r in game))
    else:
        info, total = prev_sizes("port-ledger-ysf.md")
    total = total or (0, 0)
    get = lambda va: info.get(va, ("?", 0, False))
    g = [va for va in cited if not get(va)[2]]
    lib = [va for va in cited if get(va)[2]]
    size = sum(get(va)[1] for va in g)
    share = f"{100.0 * size / max(1, total[1]):.2f}%"
    page = ["# Port ledger — Felghana", "", "> **DERIVED** by `tools/gen_port_ledger.py` (pre-commit hook) — do not edit.", "",
            "Functions of `ysf_win_dx9.exe` the port cites as `YSF_<va>` (src/). *row* = its line in `tools/rhost/ysf/ports/<module>.json`", "(`tools/port/pb shadow <module>` is the evidence run).", "",
            f"<!-- game: {total[0]} functions, {total[1]} bytes -->",
            f"**{len(g)} game functions / {size:,} bytes** cited, of {total[0]:,} non-library functions / {total[1]:,} bytes ({share} of bytes); + {len(lib)} library functions; {len(set(rows) & set(cited))} with a row.", "",
            "| VA | IDA name | bytes | kind | row | port source |", "|---|---|---|---|---|---|"]
    for va in sorted(cited):
        n, z, l = get(va)
        page.append(f"| `0x{va:06x}` | `{n}` | {z} | {'lib' if l else 'game'} | {f'`{rows[va][1]}`: `{rows[va][0]}`' if va in rows else ''} | {', '.join(sorted(cited[va]))} |")
    line = f"- Felghana: **{len(g)} game functions** cited ({size:,} of {total[1]:,} game bytes, {share}), {len(set(rows) & set(cited))} with a row in the bench — `docs/port-ledger-ysf.md`."
    return "\n".join(page) + "\n", line


def prev_sizes(page="port-ledger.md"):
    """carry name/size over from the previous ledger when the IDA export is absent (CI)"""
    out, total = {}, None
    p = os.path.join(DOCS, page)
    if os.path.exists(p):
        for l in open(p, encoding="utf-8"):
            m = re.match(r"\| `0x([0-9a-f]{6,8})` \| `([^`]*)` \| (\d+) \| (game|lib) \|", l)
            if m:
                out[int(m.group(1), 16)] = (m.group(2), int(m.group(3)), m.group(4) == "lib")
            m = re.search(r"<!-- game: (\d+) functions, (\d+) bytes -->", l)
            if m:
                total = (int(m.group(1)), int(m.group(2)))
    return out, total


def triage():
    """docs/port-debt-triage.tsv (hand-maintained): (tag, retail VA) → (class, path)"""
    out, path = {}, os.path.join(DOCS, "port-debt-triage.tsv")
    if os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            if line.startswith("#") or not line.strip():
                continue
            f = line.rstrip("\n").split("\t")
            if len(f) >= 4:
                out[(f[0], f[1].lower())] = (f[2], f[3])
    return out


CLASSES = {"a": "affects the standalone / hybrid on a reachable path", "b": "the port's own legacy build only",
           "c": "unreachable in the shipped product, or cosmetic"}


def render():
    ported, debts = scan()
    tri = triage()
    hooks = hooked()
    ida = ida_table()
    carried, carried_total = prev_sizes()
    info = ida or carried
    if ida:
        game = [(va, r) for va, r in ida.items() if not r[2]]
        total = (len(game), sum(r[1] for _, r in game))
    else:
        total = carried_total or (0, 0)
    rows = []
    for va in sorted(ported):
        name, size, lib = info.get(va, ("?", 0, False))
        rows.append((va, name, size, hooks.get(va, ""), ", ".join(sorted(ported[va])), lib))
    # the coverage ratio counts game functions only; ported CRT / library functions (FLIRT) are reported apart
    grows = [r for r in rows if not r[5]]
    pbytes = sum(r[2] for r in grows)
    lrows = [r for r in rows if r[5]]
    lbytes = sum(r[2] for r in lrows)
    ledger = ["# Port ledger", "",
              "> **DERIVED** by `tools/gen_port_ledger.py` (pre-commit hook) — do not edit.", "",
              "Retail functions the port cites as `FUN_<va>` (src/). *rhost hook* = the function has a shadow /",
              "replace hook in `tools/rhost/rh_hooks.c` (`rhost.py verify` is the evidence run).", "",
              f"<!-- game: {total[0]} functions, {total[1]} bytes -->",
              f"**{len(grows)} game functions / {pbytes:,} bytes** cited, of {total[0]:,} non-library functions / "
              f"{total[1]:,} bytes in `ys6_win_dx9.exe` ({100.0 * pbytes / max(1, total[1]):.2f}% of bytes); "
              f"+ {len(lrows)} library (CRT, FLIRT) functions / {lbytes:,} bytes; "
              f"{sum(1 for r in rows if r[3])} with an rhost hook.", "",
              "| VA | IDA name | bytes | kind | rhost hook | port source |", "|---|---|---|---|---|---|"]
    for va, name, size, hook, srcs, lib in rows:
        ledger.append(f"| `0x{va:06x}` | `{name}` | {size} | {'lib' if lib else 'game'} | "
                      f"{('`' + hook + '`') if hook else ''} | {srcs} |")
    debt = ["# PORT-DEBT registry", "",
            "> **DERIVED** by `tools/gen_port_ledger.py` from `PORT-DEBT(tag, kind, retail)` comments in `src/` —",
            "> do not edit. Kinds: `stub` (call boundary wired, body missing), `simplified` (reduced control",
            "> flow), `hardcode` (a constant where retail computes/sources it), `scaffold` (host plumbing with",
            "> no engine counterpart). Retire them; never let one silently cap parity.", "",
            f"**{len(debts)} open debts** — " + ", ".join(f"{k} {sum(1 for d in debts if d[1] == k)}" for k in KINDS), ""]
    bad = [d for d in debts if d[1] not in KINDS]
    if bad:
        debt += [f"> ⚠️ unknown kind in: " + ", ".join(f"`{d[0]}` ({d[1]})" for d in bad), ""]
    cls = [tri.get((d[0], d[2].lower()), ("?", ""))[0] for d in debts]
    debt += ["Triage (`docs/port-debt-triage.tsv`, hand-maintained, joined by tag + retail VA): " +
             ", ".join(f"**{k}** {cls.count(k)} ({v})" for k, v in CLASSES.items()) +
             (f", **untriaged** {cls.count('?')}" if "?" in cls else ""), ""]
    debt += ["| class | tag | kind | retail | where | what's missing | path (who reaches it) — coverage |",
             "|---|---|---|---|---|---|---|"]
    for tag, kind, va, where, what in sorted(debts, key=lambda d: (tri.get((d[0], d[2].lower()), ("?",))[0], d[3])):
        c, why = tri.get((tag, va.lower()), ("?", ""))
        debt.append(f"| {c} | `{tag}` | {kind} | `{va}` | {where} | {what} | {why} |")
    notes = os.path.join(DOCS, "port-debt-notes.md")
    if os.path.exists(notes):
        debt += ["", open(notes, encoding="utf-8").read().rstrip("\n")]
    front = open(os.path.join(DOCS, "FRONT.md"), encoding="utf-8").read()
    m = re.search(r"<!-- FRONT:BEGIN -->\n(.*?)<!-- FRONT:END -->", front, re.S)
    ysf_page, ysf_line = ysf_ledger()
    status = ["# Status", "", "> **DERIVED** by `tools/gen_port_ledger.py` — counts from the source, the front from",
              "> `docs/FRONT.md`. Do not edit.", "",
              f"- Port: **{len(grows)} game functions** cited ({pbytes:,} of {total[1]:,} game bytes, "
              f"{100.0 * pbytes / max(1, total[1]):.2f}%) + {len(lrows)} library (CRT) functions ({lbytes:,} B), "
              f"{sum(1 for r in rows if r[3])} with an rhost hook — `docs/port-ledger.md`.",
              ysf_line,
              f"- PORT-DEBT: **{len(debts)}** open — `docs/port-debt.md`.", "", "## Current front", "",
              (m.group(1).strip() if m else "(see docs/FRONT.md)")]
    return {"port-ledger.md": "\n".join(ledger) + "\n", "port-ledger-ysf.md": ysf_page, "port-debt.md": "\n".join(debt) + "\n", "STATUS.md": "\n".join(status) + "\n"}


def main():
    out = render()
    stale = [f for f, t in out.items() if not os.path.exists(os.path.join(DOCS, f)) or open(os.path.join(DOCS, f), encoding="utf-8").read() != t]
    if "--check" in sys.argv:
        if stale:
            print("stale: " + ", ".join(stale))
            sys.exit(3)
        return
    for f, t in out.items():
        open(os.path.join(DOCS, f), "w", encoding="utf-8").write(t)
    print("wrote " + ", ".join(sorted(out)) + (" (stale: " + ", ".join(stale) + ")" if stale else ""))


if __name__ == "__main__":
    main()
