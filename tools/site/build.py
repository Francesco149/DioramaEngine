#!/usr/bin/env python3
"""build.py — the public web page: python3 tools/site/build.py [--out build/site] [--check]

Every number on it is counted here, from the ledgers (docs/port-ledger*.md), the map snapshots (site/map-*.tsv: tools/site/snapshot.py), the recorded
plays (tests/scenarios*/), the gate record (tools/ci/standalone_gate.json; Felghana's own when tools/ci/standalone_gate_ysf.json exists) and git.
Texts: site/pages/*.html ({{name}} = a value or a block made here), site/plays.tsv, news.tsv, formats.tsv, areas.tsv, docs/findings/engine-quirks.md with
site/quirks.tsv, docs/findings/hidden-content.md (site/hidden.md until that exists). site/data.json: links, the front page's picks (a pick that is gone stops the build), Felghana's state until its own
gate record exists (then the record decides: plays, standalone, download, the line in "What's new").
A missing value stops the build. --check: links resolve, pictures within their limits, nothing private in the output. Standard library only."""
import argparse
import html
import json
import os
import re
import shutil
import subprocess
import sys
from collections import Counter, defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SITE = os.path.join(ROOT, "site")
GAMES = ("vi", "f")
NAME = {"vi": "Ys VI", "f": "Felghana", "both": "both"}
LEDGER = {"vi": "docs/port-ledger.md", "f": "docs/port-ledger-ysf.md"}
PLAYS = {"vi": "tests/scenarios", "f": "tests/scenarios-ysf"}
CELL, COLS, CW, CH = 512, 96, 6, 7
# the map's states: key, name, what it says
STATES = (("run", "Ours, run by a play", "compared with the original in play"),
          ("alt", "Ours, altered calls", "compared on changed values only"),
          ("nev", "Ours, never run", "read, not compared by running"),
          ("crt", "C runtime", "Microsoft's library"),
          ("not", "Not needed", "Steam, Galaxy, dead code"),
          ("red", "Not ours yet", "helpers, error handling"),
          ("gap", "No function", "tables and padding"))
GROUPS = (("start", "Title, saves, game over"), ("bosses", "Bosses, Time Attack, Boss Rush"), ("modes", "Difficulties, modes, rare monsters"), ("menus", "Menus, shops, controls"),
          ("screen", "Screens, speeds, graphics settings"), ("limits", "Settings files, odd installations, errors"))
KINDS = ("graphics", "effects", "camera", "sound", "input", "menus", "ai", "combat", "items", "saves", "scripts", "text", "math", "memory", "startup")
KIND = {"ai": "monsters", "startup": "start-up"}
PRIVATE = re.compile(r"/home/|/mnt/|/opt/|/data/|C:\\de-|\b(maximus|ampere|ojou|cutestation|bunker|wslop|headpats)\b|\b(?!127\.0\.0\.1\b)\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3}\b|[\w.]+@[\w-]+\.\w+|\bssh\b|\bsk-\w{8}", re.I)
# our words for things a reader has not met, in the technical texts
PLAIN = ((r"\brhost's\b", "the test host's"), (r"\brhost\b", "the test host"), (r"\bon the farm\b", "under wine"), (r"\bthe Windows (box|desktop)\b", "a Windows PC"), (r"\bon the (box|desktop)\b", "on Windows"),
         (r"\bscenarios\b", "recorded plays"), (r"\bscenario\b", "recorded play"), (r"\b(the )?corpus\b", "the recorded plays"), (r"\bagent drivers?\b", "the driver"),
         (r"\b[Hh]ybrid\b", "mixed program"), (r"\b[Ff]arm\b", "test PC"))
esc = html.escape


def read(p):
    with open(os.path.join(ROOT, p), encoding="utf-8") as f:
        return f.read()


def tsv(p):
    ls = [l.rstrip("\n") for l in read(p).split("\n") if l.strip() and l[0] != "#"]
    h = ls[0].split("\t")
    out = []
    for l in ls[1:]:
        c = l.split("\t")
        if len(c) > len(h):
            sys.exit(f"build: {p}: too many columns: {l[:100]}")
        out.append(dict(zip(h, c + [""] * (len(h) - len(c)))))
    return out


def num(x):
    return f"{x:,}"


def pct(a, b):
    return f"{100 * a / b:.2f} %"


def clock(frames):
    m = round(frames / 3600)
    return f"{m // 60} h {m % 60:02d} min"


def git(fmt):
    r = subprocess.run(["git", "log", "-1", "--format=" + fmt, "--date=short"], cwd=ROOT, capture_output=True, text=True)
    if r.returncode or not r.stdout.strip():
        sys.exit("build: git log failed")
    return r.stdout.strip()


# ---- the program

AREAS = [(re.compile(a), b) for a, b in (l.split("\t") for l in read("site/areas.tsv").split("\n") if l.strip() and l[0] != "#")]


def area(src):
    n = re.sub(r"\.\w+$", "", os.path.basename(src))
    return next((b for r, b in AREAS if r.match(n)), None)


def ledger(g):
    t = read(LEDGER[g])
    m = re.search(r"<!-- game: (\d+) functions, (\d+) bytes -->", t)
    if not m:
        sys.exit(f"build: {LEDGER[g]}: no totals line")
    fn = {}
    for r in re.finditer(r"^\| `0x([0-9a-f]+)` \| `([^`]*)` \| (\d+) \| (\w+) \|.*\| ([^|]*) \|$", t, re.M):
        src = [s.strip() for s in r[5].split(",") if s.strip()]
        fn[int(r[1], 16)] = {"bytes": int(r[3]), "kind": r[4], "src": src, "area": next((a for a in map(area, src) if a), None)}
    lost = sorted({f["src"][0] for f in fn.values() if not f["area"]})
    if lost:
        print("build: no area in site/areas.tsv for", " ".join(lost[:10]))
    for f in fn.values():
        f["area"] = f["area"] or "Other"
    return fn, int(m[1]), int(m[2])


def program(g):
    """→ the ledger's counts, the states' bytes and cells, the map as SVG"""
    led, total_fn, total_b = ledger(g)
    t = read(f"site/map-{g}.tsv").split("\n")
    m = re.match(r"# (\S+) text (\w+) (\d+) plays (\d+)", t[0])
    if not m:
        sys.exit(f"build: site/map-{g}.tsv: first line")
    lo, size = int(m[2], 16), int(m[3])
    state, names = bytearray(size), [""] * (size // CELL + 1)
    key = [s[0] for s in STATES]
    GAP = key.index("gap")
    state[:] = bytes([GAP]) * size

    def fill(a, n, k):
        a -= lo
        n = min(n, size - a)
        state[a:a + n] = bytes([key.index(k)]) * n
    for l in t[2:]:
        if not l:
            continue
        va, n, kind, alt, nev = l.split("\t")
        va, n = int(va, 16), int(n)
        ours = va in led and kind != "l"
        # ours without a measurement of its branches counts as never run
        fill(va, n, "crt" if kind == "l" else "not" if not ours and kind in "sd" else "red" if not ours else "run" if kind != "u" else "nev")
        for txt, k in ((alt, "alt"), (nev, "nev")):
            for r in txt.split() if ours else ():
                a, b = r.split("+")
                fill(int(a, 16), int(b, 16), k)
        what = led[va]["area"] if ours else {"l": "C runtime", "s": "Steam, Galaxy", "d": "called by nothing"}.get(kind, "")
        for c in range((va - lo) // CELL, (va - lo + max(n, 1) - 1) // CELL + 1):
            if what and what not in names[c] and names[c].count(";") < 1:
                names[c] += ("; " if names[c] else "") + what
    rest = Counter()                                     # the game's functions that are not ours, by what they are
    for l in t[2:]:
        c = l.split("\t")
        if len(c) > 2 and int(c[0], 16) not in led and c[2] != "l":
            rest[c[2] if c[2] in "sd" else "x"] += int(c[1])
    byt = Counter(state)
    cells = []
    for o in range(0, size, CELL):
        c = Counter(x for x in state[o:o + CELL] if x != GAP)
        cells.append(c.most_common(1)[0][0] if c else GAP)
    cc = Counter(cells)
    rows = (len(cells) + COLS - 1) // COLS
    svg = [f'<svg class="map" viewBox="0 0 {COLS * CW + 1} {rows * CH + 1}" role="img" aria-label="Map of the {NAME[g]} program, {num(len(cells))} blocks">']
    i = 0
    while i < len(cells):
        j = i
        while j < len(cells) and cells[j] == cells[i] and j // COLS == i // COLS:
            j += 1
        a = []
        for c in range(i, j):
            a += [x for x in names[c].split("; ") if x and x not in a]
        w = ", ".join(a[:3]) + (" ..." if len(a) > 3 else "")
        svg.append(f'<rect class="m-{key[cells[i]]}" x="{i % COLS * CW}" y="{i // COLS * CH}" width="{(j - i) * CW}" height="{CH}"><title>0x{lo + i * CELL:06x}-0x{lo + min(j * CELL, size) - 1:06x}: {STATES[cells[i]][1]}'
                   f'{". " + esc(w) if w else ""}</title></rect>')
        i = j
    grid = "".join(f"M{x * CW + .5} 0V{rows * CH}" for x in range(COLS + 1)) + "".join(f"M0 {y * CH + .5}H{COLS * CW}" for y in range(rows + 1))
    svg.append(f'<path class="grid" d="{grid}"/></svg>')
    game = [f for f in led.values() if f["kind"] == "game"]
    return {"rest": rest, "fn": len(game), "bytes": sum(f["bytes"] for f in game), "total_fn": total_fn, "total_b": total_b, "led": led, "svg": "".join(svg), "cells": {k: cc[i] for i, k in enumerate(key)},
            "sbytes": {k: byt[i] for i, k in enumerate(key)}, "ncells": len(cells), "size": size, "measured": m[1], "mplays": int(m[4])}


def legend(P):
    out = ['<table class="d legend"><tr><th>State<th>Meaning<th class="n">Ys VI<th class="n">bytes<th class="n">Felgh.<th class="n">bytes']
    for k, n, w in STATES:
        out.append(f'<tr><td class="nw"><i class="gem m-{k}"></i>{n}<td class="nw">{w}' + "".join(f'<td class="n">{num(P[g]["cells"][k])}<td class="n">{num(P[g]["sbytes"][k])}' for g in GAMES))
    out.append('<tr class="sum"><td>All blocks<td class="nw">colour = the larger part' + "".join(f'<td class="n">{num(P[g]["ncells"])}<td class="n">{num(P[g]["size"])}' for g in GAMES) + "</table>")
    return "\n".join(out)


def bar(parts):
    """parts: (class, share)"""
    return '<span class="bar">' + "".join(f'<i class="{c}" style="width:{100 * s:.1f}%"></i>' for c, s in parts if s > 0) + "</span>"


# ---- the plays

def plays():
    told = {(r["game"], r["play"]): r for r in tsv("site/plays.tsv")}
    saves = {(r["game"], r["play"]): r for r in tsv("site/saves.tsv")}
    out = []
    for g in GAMES:
        for n in sorted(os.listdir(os.path.join(ROOT, PLAYS[g]))):
            p = os.path.join(ROOT, PLAYS[g], n, "expected.json")
            if n[0] in "._" or not os.path.exists(p):
                continue
            with open(p) as f:
                fr = int(json.load(f)["frame"])
            t = told.get((g, n)) or {"group": "story" if n.startswith("leg-") else "limits", "what": "New; not described yet.", "boss": ""}
            out.append({"game": g, "play": n, "frames": fr, "save": saves.get((g, n)), **{k: t[k] for k in ("group", "what", "boss")}})
    return out


def sorted_story(ps, g):
    return sorted((p for p in ps if p["game"] == g and p["group"] == "story"), key=lambda p: (p["play"] != "boss-1", p["play"]))


def story_table(ps, g):
    out = ['<div class="scroll"><table class="d sort"><tr><th>Play<th>What happens<th>Boss beaten<th class="n">Level<th>Saved at<th class="n">No.<th class="n">Frames<th class="n">Min']
    tot = 0
    for p in sorted_story(ps, g):
        s = p["save"]
        tot += p["frames"]
        out.append(f'<tr><td class="c nw">{p["play"]}<td>{esc(p["what"])}<td>{esc(p["boss"])}<td class="n">{s["level"] if s else ""}<td>{esc(s["place"]) if s else ""}<td class="n">{s["slot"] if s else ""}'
                   f'<td class="n">{num(p["frames"])}<td class="n">{p["frames"] / 3600:.0f}')
    out.append(f'<tr class="sum"><td>{len(out) - 1} plays<td>{clock(tot)} of play<td><td><td><td><td class="n">{num(tot)}<td class="n">{tot / 3600:.0f}</table></div>')
    return "\n".join(out)


def boss_table(ps):
    out = ['<div class="scroll"><table class="d sort"><tr><th>Game<th>Boss<th class="n">Level after<th>In the play']
    for g in GAMES:
        lv = ""
        for p in sorted_story(ps, g):
            lv = p["save"]["level"] if p["save"] else lv if p["play"] != "boss-1" else ""
            for b in filter(None, (x.strip() for x in p["boss"].split(","))):
                out.append(f'<tr><td class="nw">{NAME[g]}<td>{esc(b)}<td class="n">{lv}<td class="c nw">{p["play"]}')
    return "\n".join(out) + "</table></div>"


def theme_tables(ps):
    out = []
    for k, title in GROUPS:
        sel = [p for p in ps if p["group"] == k]
        out.append(f'<h3>{title} <b>{len(sel)}</b></h3><div class="scroll"><table class="d"><tr><th>Game<th>Play<th>What<th class="n">Frames')
        out += [f'<tr><td class="nw">{NAME[p["game"]]}<td class="c nw">{p["play"]}<td>{esc(p["what"])}<td class="n">{num(p["frames"])}' for p in sel]
        out.append("</table></div>")
    return "\n".join(out)


# ---- texts

def inline(t, repo):
    code = []
    t = re.sub(r"`([^`]+)`", lambda m: code.append(m[1]) or f"\0{len(code) - 1}\0", t)
    for a, b in PLAIN:
        t = re.sub(a, b, t)
    t = esc(t, quote=False)
    t = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", t)
    t = re.sub(r"\[([^\]]+)\]\((https?://(?:[^()\s]|\([^()\s]*\))+)\)", r'<a href="\2">\1</a>', t)
    t = re.sub(r"\[([^\]]+)\]\([^)]*\)", r"\1", t)
    t = re.sub(r"\b([Qq]uirks?) #?(\d+)", r'\1 <a href="quirks.html#q\2">\2</a>', t)
    t = re.sub(r"(?<![\w/])(docs/[\w./-]+\.md)", lambda m: f'<a href="{repo}/blob/master/{m[1]}">{m[1]}</a>', t)
    return re.sub("\0(\\d+)\0", lambda m: f"<code>{esc(code[int(m[1])], quote=False)}</code>", t)


def md(t, repo):
    out, para, lst = [], [], False
    t = re.sub(r"<!--.*?-->", "", t, flags=re.S)

    def flush():
        if para:
            out.append(("<li>" if lst else "<p>") + inline(" ".join(para), repo))
            para.clear()
    fence = None
    for l in t.split("\n"):
        if l.startswith("```"):
            if fence is None:
                flush()
                fence = []
            else:
                out.append("<pre>" + esc("\n".join(fence)) + "</pre>")
                fence = None
        elif fence is not None:
            fence.append(l)
        elif not l.strip():
            flush()
            if lst:
                out.append("</ul>")
                lst = False
        elif re.match(r"\s*[-*] ", l):
            flush()
            if not lst:
                out.append("<ul>")
                lst = True
            para.append(re.sub(r"^\s*[-*] ", "", l))
        elif l.startswith("|"):
            flush()
            c = [x.strip() for x in re.split(r"(?<!\\)\|", l.strip().strip("|"))]
            if not all(re.fullmatch(r":?-+:?", x) for x in c):
                first = not (out and out[-1].startswith("<!--t-->"))
                row = "".join(("<th>" if first else "<td>") + inline(x, repo) for x in c)
                out.append("<!--t-->" + ('<table class="d">' if first else "") + "<tr>" + row)
        elif re.match(r"#+ ", l):
            flush()
            out.append("<p><b>" + inline(l.lstrip("# "), repo) + "</b>")
        else:
            para.append(l.strip())
    flush()
    if lst:
        out.append("</ul>")
    done = []
    for i, x in enumerate(out):
        done.append(x.replace("<!--t-->", ""))
        if x.startswith("<!--t-->") and not (i + 1 < len(out) and out[i + 1].startswith("<!--t-->")):
            done.append("</table>")
    return "\n".join(done)


PICS = (os.path.join(SITE, "img"), os.path.join(ROOT, "docs", "img", "hidden"))   # both go into the page's img/


def picture(p, who):
    p = os.path.basename(p.split(",")[0].strip())
    if not any(os.path.exists(os.path.join(d, p)) for d in PICS):
        sys.exit(f"build: {who}: no picture {p} in " + " or ".join(os.path.relpath(d, ROOT) for d in PICS))
    return p


def side(pics, who):
    """an entry's picture at its right, several in a row; each a link to itself"""
    P = [picture(x, who) for x in pics.split(",") if x.strip()]
    return f'<div class="{"side" if len(P) == 1 else "row"}">' + "".join(f'<a href="img/{x}"><img src="img/{x}" alt="{esc(who)}"></a>' for x in P) + "</div>" if P else ""


def slug(t):
    return "h-" + re.sub(r"[^a-z0-9]+", "-", t.lower()).strip("-")


def picks(data, Q, H):
    """the front page's two small tables"""
    by, ti = {n: q for q in Q for n in q["nos"]}, {e["title"]: e for e in H}
    lost = [str(n) for n in data["pick_quirks"] if n not in by] + [t for t in data["pick_hidden"] if t not in ti]
    if lost:
        sys.exit("build: site/data.json picks what is no longer there: " + "; ".join(lost))
    first = lambda t, k: " ".join([x for x in re.split(r"(?<=[.!?]) (?=[A-Z])", t) if not re.match("Left|Right|The two pictures", x)][:k])   # the front page: the first sentences, not the picture's caption
    thumb = lambda e: f'<a href="quirks.html#q{e["no"]}"><img class="th" src="img/{picture(e["pic"], "quirk")}" alt=""></a>' if e["pic"] else ""
    q = "".join(f'<tr><td class="nw">{NAME[by[n]["game"]]}<td>{thumb(by[n])}{esc(first(by[n]["plain"], 2) or by[n]["title"])}<td class="n"><a href="quirks.html#q{by[n]["no"]}">{n}</a>' for n in data["pick_quirks"])
    h = ""
    for t in data["pick_hidden"]:
        e = ti[t]
        text = re.sub(r"[`*]", "", " ".join(e["text"].split()))
        s = re.match(r".*?[.!?](?= [A-Z]|$)|.*", text)[0]
        h += (f'<tr><td class="nw">{NAME[e["game"]]}<td>' + (f'<a href="hidden.html#{slug(t)}"><img class="th" src="img/{picture(e["pic"], t)}" alt="{esc(t)}"></a>' if e["pic"] else "")
              + f'<a href="hidden.html#{slug(t)}">{esc(t)}</a><br>{esc(s)}')
    return q, h


def quirks(repo):
    t = re.split(r"^## (\d+)\. (.*)$", read("docs/findings/engine-quirks.md"), flags=re.M)[1:]
    info = {int(r["no"]): r for r in tsv("site/quirks.tsv")} if os.path.exists(os.path.join(SITE, "quirks.tsv")) else {}
    Q = []
    for n, title, body in zip(t[0::3], t[1::3], t[2::3]):
        r = info.get(int(n), {})
        if r and (r["kind"] not in KINDS or r["game"] not in NAME or r["seen"] not in ("yes", "rare", "no")):
            sys.exit(f"build: site/quirks.tsv: quirk {n}: {r}")
        f = title.startswith("Felghana: ")
        title = re.sub(r"^Felghana: (\w)", lambda m: m[1].upper(), title)
        Q.append({"no": int(n), "title": title.replace("`", ""), "body": body.strip(), "game": r.get("game") or ("f" if f else "vi"), **{k: r.get(k, "") for k in ("kind", "seen", "verified", "how", "plain", "pic")}})
        if Q[-1]["pic"]:
            picture(Q[-1]["pic"], f"quirk {n}")
    if not Q:
        sys.exit("build: no quirks")
    gone = [q for q in Q if q["title"].startswith("(withdrawn)")]
    one = []
    for q in Q:                                          # the same quirk entered once for each game: one row, both numbers
        q["nos"] = [q["no"]]
        twin = next((o for o in one if q["game"] == "both" and q["plain"] and (o["game"], o["plain"]) == ("both", q["plain"])), None)
        if twin:
            twin["nos"].append(q["no"])
            twin["body"] += f"\n\n**No. {q['no']}: {q['title']}**\n\n{q['body']}"
        elif q not in gone:
            one.append(q)
    Q = one
    RANK = {"yes": 0, "rare": 1, "no": 2, "": 3}
    SEEN, HOW = {"yes": ("run", "yes"), "rare": ("nev", "rarely"), "no": ("not", "no")}, {"run": "by running it", "read": "in the code", "data": "in the data"}

    def mark(q, long):
        if q["verified"]:
            return '<i class="gem m-run"></i>' + (f'checked again {q["verified"]}, {HOW.get(q["how"], q["how"])}' if long else HOW.get(q["how"], q["how"]))
        return '<i class="gem m-alt"></i>' + ("read again in part" if long else "in part") if q["how"] else '<i class="gem m-nev"></i>' + ("not checked again yet" if long else "not yet")
    nos = lambda q: ", ".join(map(str, q["nos"]))
    idx = ['<div class="scroll"><table class="d sort"><tr><th class="n">No.<th>Game<th>Kind<th>Seen in play<th>What<th>Checked']
    first = lambda q: (RANK[q["seen"]], q["no"])
    for q in sorted(Q, key=first):
        s = SEEN.get(q["seen"])
        # for the player; the technical title where there is none
        what = re.match(r".*?[.](?= [A-Z]|$)|.*", q["plain"])[0] or q["title"]
        what = q["plain"] if len(what) < 90 and q["plain"] else what      # a short first sentence is often only the set-up
        idx.append(f'<tr><td class="n"><a href="#q{q["no"]}">{nos(q)}</a><td class="nw">{NAME[q["game"]]}<td class="nw">{KIND.get(q["kind"], q["kind"])}<td class="nw">' + (f'<i class="gem m-{s[0]}"></i>{s[1]}' if s else "")
                   + f'<td>{esc(what)}<td class="nw">{mark(q, False)}')
    groups = defaultdict(list)
    for q in Q:
        groups[q["kind"]].append(q)
    ent = []
    for k in KINDS + ("",):
        if not groups[k]:
            continue
        name = KIND.get(k, k) or "not sorted yet"
        ent.append(f'<h3 id="k-{k or "none"}">{name[0].upper() + name[1:]} <b>{len(groups[k])}</b></h3>')
        for q in sorted(groups[k], key=first):
            also = "".join(f'<i id="q{x}"></i>' for x in q["nos"][1:])
            seen = {"yes": "You can see it. ", "rare": "Rarely seen. ", "no": "Not visible. "}.get(q["seen"], "")
            head = f'<h4><span>{nos(q)}</span>{NAME[q["game"]] if q["game"] != "both" else "Both games"}<em>{seen}{mark(q, True)}</em></h4>'
            ent.append(f'<div class="q" id="q{q["no"]}">{also}{head}' + side(q["pic"], q["plain"] or q["title"])
                       + (f'<p class="plain">{esc(q["plain"])}' if q["plain"] else "")
                       + f'<details open><summary>From our notes: {esc(q["title"])}</summary><div class="tech">{md(q["body"], repo)}</div></details></div>')
    for q in gone:
        why = re.split(r"\n\s*\n", re.sub(r"^Wrong: ", "", q["body"]))[0]
        ent.append(f'<p class="proof" id="q{q["no"]}">1 withdrawn: {q["no"]}, "{esc(re.sub(r"^.withdrawn. (Felghana: )?", "", q["title"]))}". Our mistake: {inline(why, repo)}')
    return Q, "\n".join(idx) + "</table></div>", "\n".join(ent)


def hidden(repo):
    p = "docs/findings/hidden-content.md"
    own = not os.path.exists(os.path.join(ROOT, p))
    t = re.split(r"^## (.*)$", re.sub(r"<!--.*?-->", "", read("site/hidden.md" if own else p), flags=re.S), flags=re.M)[1:]
    H = []
    for title, body in zip(t[0::2], t[1::2]):
        e = {"title": title.strip(), "game": "", "kind": "", "pic": "", "proof": ""}
        text, cur = [], None
        for l in body.strip().split("\n"):
            m = re.match(r"(game|kind|pic|proof):\s*(.*)$", l)
            if m:
                cur = m[1]
                e[cur] = m[2].strip()
            elif cur == "proof" and l.strip():
                e["proof"] += " " + l.strip()
            else:
                cur = None if not l.strip() else cur if cur == "proof" else None
                text.append(l)
        e["text"] = "\n".join(text)
        if e["game"] in NAME and e["kind"] in ("cut", "hidden", "unused", "leftover"):
            H.append(e)
        elif e["game"] or e["kind"]:
            sys.exit(f"build: hidden content: {title}: game {e['game']!r}, kind {e['kind']!r}")
    if not H:
        sys.exit("build: no hidden content")
    TITLES = (("hidden", "Hidden: in the game, hard to find"), ("cut", "Cut: made, then taken out"), ("unused", "Unused: works, never asked for"), ("leftover", "Left over: tests and remains"))
    out = []
    for k, title in TITLES:
        sel = [e for e in H if e["kind"] == k]
        if not sel:
            continue
        out.append(f'<h3>{title} <b>{len(sel)}</b></h3>')
        for e in sel:
            out.append(f'<div class="q" id="{slug(e["title"])}"><h4>{esc(e["title"])}<em>{"both games" if e["game"] == "both" else NAME[e["game"]]}</em></h4>' + (side(e["pic"], e["title"]) + md(e["text"], repo) if "," not in e["pic"] else md(e["text"], repo) + side(e["pic"], e["title"]))
                       + (f'<p class="proof">How we know: {inline(e["proof"], repo)}' if e["proof"] else "") + "</div>")
    return H, "\n".join(out)


def code_table(P):
    t = defaultdict(lambda: Counter())
    for g in GAMES:
        for f in P[g]["led"].values():
            if f["kind"] == "game":
                a = t[f["area"]]
                a[g + "n"] += 1
                a[g + "b"] += f["bytes"]
                if g == "f" and any(not s.startswith("src/ysf/") for s in f["src"]):
                    a["shared"] += f["bytes"]
    big = max(a["fb"] + a["vib"] for a in t.values())
    out = ['<div class="scroll"><table class="d sort"><tr><th>Area<th class="n">Ys VI functions<th class="n">bytes<th class="n">Felghana functions<th class="n">bytes<th class="n">of these shared<th>Size, both games']
    s = Counter()
    for k, a in sorted(t.items(), key=lambda x: -(x[1]["fb"] + x[1]["vib"])):
        s.update(a)
        out.append(f'<tr><td class="nw">{esc(k)}<td class="n">{num(a["vin"])}<td class="n">{num(a["vib"])}<td class="n">{num(a["fn"])}<td class="n">{num(a["fb"])}<td class="n">{100 * a["shared"] / a["fb"] if a["fb"] else 0:.0f} %'
                   f'<td>{bar((("m-run", a["vib"] / big), ("m-alt", a["fb"] / big)))}')
    out.append(f'<tr class="sum"><td>All<td class="n">{num(s["vin"])}<td class="n">{num(s["vib"])}<td class="n">{num(s["fn"])}<td class="n">{num(s["fb"])}<td class="n">{100 * s["shared"] / s["fb"]:.0f} %<td></table></div>')
    return "\n".join(out), 100 * s["shared"] / s["fb"]


def formats_table(repo):
    told = {r["file"]: r for r in tsv("site/formats.tsv")}
    out = ['<div class="scroll"><table class="d"><tr><th>File<th>What is in it<th>Used for<th>Description']
    for f in sorted(os.listdir(os.path.join(ROOT, "docs", "formats"))):
        if f.endswith(".md"):
            r = told.get(f) or {"ext": "", "what": re.sub(r"[`#]", "", read("docs/formats/" + f).split("\n")[0]).strip(), "who": ""}
            out.append(f'<tr><td class="c nw">{r["ext"]}<td>{esc(r["what"])}<td class="nw">{r["who"]}<td class="nw"><a href="{repo}/blob/master/docs/formats/{f}">{f}</a>')
    return "\n".join(out) + "</table></div>"


# ---- the pages

PAGES = (("index", "Status"), ("quirks", "Quirks"), ("hidden", "Hidden"), ("campaign", "Plays"), ("method", "Method"), ("formats", "Formats"), ("code", "Code"))


def frame(key, title, body, v):
    tabs = "".join(f'<a href="{k}.html"{" class=on" if k == key else ""}>{t}</a>' for k, t in PAGES)
    menu = "".join(f'<li><i class="gem {c}"></i><a href="{k}.html">{t}</a>' for (k, _), t, c in zip(PAGES, ("Status of the ports", "Quirks of the originals", "Cut, hidden, unused", "The recorded plays", "How it is checked", "File formats", "The code by area"), ("m-run", "m-nev", "m-red", "m-run", "m-run", "m-nev", "m-nev")))
    t = read("site/pages/_frame.html")
    return fill(t, {**v, "title": title, "tabs": tabs, "menu": menu, "body": fill(body, v, key), "left": read("site/pages/_left.html") if key == "index" else "<!-- -->"}, "_frame")


def fill(t, v, where=""):
    def one(m):
        if m[1] not in v or v[m[1]] in (None, ""):
            sys.exit(f"build: {where}: no value for {{{{{m[1]}}}}}")
        return str(v[m[1]])
    return re.sub(r"\{\{(\w+)\}\}", one, t)


def build(out):
    data = json.loads(read("site/data.json"))
    repo = data["repo"]
    P = {g: program(g) for g in GAMES}
    ps = plays()
    gate = json.loads(read("tools/ci/standalone_gate.json"))
    fgate = os.path.join(ROOT, "tools", "ci", "standalone_gate_ysf.json")
    fgate = json.loads(read(fgate)) if os.path.exists(fgate) else None
    Q, qidx, qent = quirks(repo)
    H, hent = hidden(repo)
    ctab, shared = code_table(P)
    n = {g: sum(p["game"] == g for p in ps) for g in GAMES}
    fr = {g: sum(p["frames"] for p in ps if p["game"] == g) for g in GAMES}
    story = {g: sorted_story(ps, g) for g in GAMES}
    bosses = {g: [b.strip() for p in story[g] for b in p["boss"].split(",") if b.strip()] for g in GAMES}
    fb_all = len(re.findall(r"^## \d+ ", read("docs/game-ysf/bosses.md"), re.M))
    last = [p for p in story["f"] if p["save"]][-1]
    hy = data["felghana_hybrid"]
    ok = gate["result"] == "PASS" and gate["proof"] == "PROVEN"
    fok = bool(fgate and fgate["result"] == "PASS" and fgate["proof"] == "PROVEN")
    fexe = fok and data["felghana_exe"]   # set by hand once a nightly with the exe is out
    pq, ph = picks(data, Q, H)
    seen = Counter(q["seen"] for q in Q)
    news = tsv("site/news.tsv")
    if fok:
        news.append({"date": fgate["date"][:10], "what": f"The Oath in Felghana passes its own check: all {fgate['scenarios']} plays end the same without the original's code. Its exe comes with the {'nightly build' if fexe else 'next nightly build'}."})
        news.sort(key=lambda r: r["date"], reverse=True)
    vr, vt = P["vi"]["rest"], P["vi"]["total_b"]
    share = lambda k: f"{100 * vr[k] / vt:.1f} %"
    new = fr["vi"] + fr["f"]
    v = {"repo": repo, "nightly": data["nightly"], "date": git("%cd"), "commit": git("%h"), "checked": gate["date"][:10], "map_date": max(P[g]["measured"] for g in GAMES),
         "n_all": num(len(ps)), "time_all": clock(new), "frames_all": num(new), "bosses_f_all": fb_all, "bosses_f": len(bosses["f"]), "bosses_vi": len(bosses["vi"]), "f_place": last["save"]["place"], "f_level": last["save"]["level"],
         "f_boss": bosses["f"][-1], "legend": legend(P), "vi_gate_n": gate["scenarios"], "f_hybrid_n": hy["plays"], "f_hybrid_date": hy["date"], "vi_story_time": clock(sum(p["frames"] for p in story["vi"])),
         "f_story_time": clock(sum(p["frames"] for p in story["f"])), "quirk_n": len(Q), "quirk_checked": sum(bool(q["verified"]) for q in Q) or "0", "quirk_part": sum(not q["verified"] for q in Q) or "0", "quirk_index": qidx, "quirk_entries": qent,
         "quirk_kinds": " ".join(f'<a href="#k-{k}">{KIND.get(k, k)}</a>' for k in KINDS if any(q["kind"] == k for q in Q)) or "they are being sorted", "hidden_n": len(H), "hidden_entries": hent,
         "story_vi": story_table(ps, "vi"), "story_f": story_table(ps, "f"), "boss_table": boss_table(ps), "themes": theme_tables(ps), "code_table": ctab, "shared": f"{shared:.0f}", "formats_table": formats_table(repo),
         "vi_same": f'<i class="gem m-{"run" if ok else "red"}"></i> {gate["scenarios"]} of {n["vi"]}, {gate["date"][:10]}', "f_same": f'<i class="gem m-{"run" if fok or not fgate else "red"}"></i> {fgate["scenarios"] if fgate else hy["plays"]} of {n["f"]}, {fgate["date"][:10] if fgate else hy["date"]}',
         "vi_alone": f'<i class="gem m-{"run" if ok else "red"}"></i> ' + (f'yes: all {gate["scenarios"]} plays, exe proven free of the original' if ok else "the last check failed"),
         "f_alone": '<i class="gem m-run"></i> ' + f'yes: all {fgate["scenarios"]} plays, exe proven free of the original' if fok else '<i class="gem m-red"></i> its last check failed' if fgate else '<i class="gem m-nev"></i> in work: it runs, its own full check is not passed yet',
         "vi_build": f'<i class="gem m-run"></i> <a href="{data["nightly"]}">nightly</a>', "f_build": '<i class="gem m-run"></i> <a href="%s">nightly</a>' % data["nightly"] if fexe else '<i class="gem m-nev"></i> next nightly' if fok else '<i class="gem m-red"></i> none yet',
         "f_download": f'<a href="{data["nightly"]}">Felghana: in the same nightly</a>' if fexe else "Felghana: ready, in the next nightly." if fok else "Felghana: not yet. Its exe joins this download as soon as it passes its own check.",
         "news": "".join(f'<dt>{r["date"]}<dd>{esc(r["what"])}' for r in news[:9]),
         "pick_quirks": pq, "pick_hidden": ph, "seen_yes": seen["yes"], "seen_rare": seen["rare"], "seen_no": seen["no"] + seen[""],
         "vi_rest": f"The rest is not missing: {share('d')} nothing ever calls, {share('s')} is for Steam and Galaxy, {share('x')} is error handling and helpers no play reaches.",
         "vi_rest_pct": f"{100 - 100 * P['vi']['bytes'] / vt:.2f} %", "builds": "both games, nightly" if fexe else "Ys VI, nightly",
         "f_missing": "The last bosses of the story are not played yet. " * (len(bosses["f"]) < fb_all) + ("Steam's achievements, leaderboards and cloud saves." if fexe else "A build to download. Steam's parts."),
         "f_proof": "Felghana's plays reach only part of its story so far, so its later bosses are checked in the Time Attack alone." if fok else "Felghana's own program without the original's code runs, but has not passed the full check yet.",
         "f_stand": f"Felghana: {fgate['scenarios']} plays, all equal, on {fgate['date'][:10]}." if fok else "Felghana is not through this check yet."}
    for g in GAMES:
        p, b = P[g], P[g]["sbytes"]
        our = b["run"] + b["alt"] + b["nev"]
        v.update({f"{g}_map": p["svg"], f"{g}_fn": num(p["fn"]), f"{g}_fn_all": num(p["total_fn"]), f"{g}_bytes": num(p["bytes"]), f"{g}_bytes_all": num(p["total_b"]), f"{g}_pct": pct(p["bytes"], p["total_b"]),
                  f"{g}_left": num(p["total_b"] - p["bytes"]), f"{g}_n": n[g], f"{g}_time": clock(fr[g]), f"{g}_run": pct(b["run"], our), f"{g}_alt": pct(b["alt"], our), f"{g}_nev": pct(b["nev"], our), f"{g}_nev_b": num(b["nev"]),
                  f"{g}_mplays": p["mplays"], f"{g}_bar": bar((("m-run", b["run"] / our), ("m-alt", b["alt"] / our), ("m-nev", b["nev"] / our)))})
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    for f in ("style.css", "sort.js", "wave.png", "name.png"):
        shutil.copy(os.path.join(SITE, f), out)
    for d in PICS:
        shutil.copytree(d, os.path.join(out, "img"), dirs_exist_ok=True)
    for k, t in PAGES:
        with open(os.path.join(out, k + ".html"), "w", encoding="utf-8") as f:
            f.write(frame(k, t, read(f"site/pages/{k}.html"), v))
    open(os.path.join(out, ".nojekyll"), "w").close()
    und = [p["play"] for p in ps if p["what"].startswith("New; not")]
    print(f"{out}: {len(PAGES)} pages, {len(ps)} plays, {len(Q)} quirks ({v['quirk_checked']} checked), {len(H)} hidden" + (f"; not described in site/plays.tsv: {' '.join(und)}" if und else ""))


def check(out):
    bad, ids, refs = [], {}, []
    for f in sorted(os.listdir(out)):
        p = os.path.join(out, f)
        if not f.endswith((".html", ".css", ".js")):
            continue
        t = open(p, encoding="utf-8").read()
        for m in PRIVATE.finditer(t):
            bad.append(f"{f}: private: {t[max(0, m.start() - 40):m.end() + 30]!r}")
        if f.endswith(".html"):
            i = re.findall(r'\bid="([^"]+)"', t)
            bad += [f"{f}: id {x} twice" for x, c in Counter(i).items() if c > 1]
            ids[f] = set(i)
            refs += [(f, x) for x in re.findall(r'(?:href|src)="([^"]+)"', t)]
    for f, x in refs:
        if re.match(r"https?:", x):
            continue
        a, _, h = x.partition("#")
        if a and not os.path.exists(os.path.join(out, a)):
            bad.append(f"{f}: dead link {x}")
        elif h and h not in ids.get(a or f, ()):
            bad.append(f"{f}: no such place {x}")
    tot = 0
    for f in os.listdir(os.path.join(out, "img")):
        s = os.path.getsize(os.path.join(out, "img", f))
        tot += s
        if s > 60 * 1024:
            bad.append(f"img/{f}: {s} bytes, limit 60 KB")
    if tot > 4 * 1024 * 1024:
        bad.append(f"img: {tot} bytes, limit 4 MB")
    if bad:
        sys.exit("\n".join(bad[:60]) + f"\ncheck: {len(bad)} errors")
    print(f"check: {len(refs)} links, {len(os.listdir(os.path.join(out, 'img')))} pictures ({tot // 1024} KB), nothing private")


def main():
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("--out", default=os.path.join(ROOT, "build", "site"))
    a.add_argument("--check", action="store_true")
    a = a.parse_args()
    build(a.out)
    if a.check:
        check(a.out)


if __name__ == "__main__":
    main()
