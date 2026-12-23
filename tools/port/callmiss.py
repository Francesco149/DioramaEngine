#!/usr/bin/env python3
"""callmiss.py — Felghana: functions with a row that retail calls from an already ported function and whose name (or the member bound to it) stands nowhere in that caller's C file.

  tools/cap python3 tools/port/consts.py --all > F; tools/cap python3 tools/port/callmiss.py F        run from the checkout's root; ~130 lines, most of them callees the C has inlined
                                                         (fx_spawn's three, a played sound's two)

It names the window procedure -> 0x408c70 (F1 .. F12 dead: 3463399). Not covered: calls by pointer, a callee named in the file but not on that path, rows nothing refers to, Ys VI."""
import sys
import collections
import glob
import json
import re

rows={}; mem=collections.defaultdict(set); va={}
for m in glob.glob("tools/rhost/ysf/ports/*.json"):
    t=open(m).read(); j=json.loads(t)
    for n,f in j.get("functions",{}).items():
        rows[n]=[f.get("fn",n)]+re.findall(r"\b([a-z_]\w+)\s*\(",f.get("call","") or ""); va["0x%x"%int(str(f["va"]),16)]=n
    B=re.findall(r'"g_\w+?\.([\w.\[\]]+)":\s*"([^"]+)"',t)
    for k,v in B:
        k=k.split("[")[0].split(".")[-1]
        if v.startswith("port:"): mem[v[5:]].add(k)
        elif v.lower() in va: mem[va[v.lower()]].add(k)
src={f:open(f,encoding="utf-8",errors="replace").read() for f in glob.glob("src/*.c")+glob.glob("src/ysf/*.c")+glob.glob("src/*.h")+glob.glob("src/ysf/*.h")}
def strip(t):
    t=re.sub(r"/\*.*?\*/","",t,flags=re.S)
    out=[];st=[]                                   # Felghana's side of the #ifs
    for l in t.split("\n"):
        s=l.strip()
        if s.startswith("#if"):
            c="DE_GAME_YSF" in s; st.append((c, not s.startswith("#ifndef") and "!defined" not in s))
        elif s.startswith("#el") and st: c,v=st[-1]; st[-1]=(c,not v)
        elif s.startswith("#endif") and st: st.pop()
        elif all(v or not c for c,v in st): out.append(l)
    return "\n".join(out)
src={f:strip(t) for f,t in src.items()}
defs={}
for f,t in src.items():
    if f.endswith(".c"):
        for m in re.finditer(r"^[A-Za-z_][\w \*]*?\b(\w+)\([^;{]*\)\s*\n?\{",t,re.M): defs.setdefault(m[1],f)
for l in open(sys.argv[1]):
    m=re.match(r"(\w+) (\S+) \((\w+)\): (.*)",l)
    if not m or m[3] in("crt","platform","zinflate","ogg","ini","textsub"): continue
    f=next((defs[x] for x in rows.get(m[2],[]) if x in defs),None)
    if not f: continue
    miss=[]
    for T,at in re.findall(r"(?:^|; )~?call:(\w+) @([\w,.]+)",m[4]):
        names=set(rows.get(T,[T]))|{T}|mem.get(T,set())
        for x in list(names): names|=mem.get(x,set())
        if T.startswith("crt_") or T in("rt_error_text","rt_format","rt_cxx_throw","rt_error","random_u32","input_fcos","input_fsin","alloc_effect","vec3_length","xx_pool_alloc","rc_find") or T.startswith("alloc_"): continue
        if not any(re.search(r"\b%s\b"%re.escape(x),src[f]) for x in names if len(x)>2): miss.append(f"{T}@{at.split(',')[0]}")
    if miss: print(m[1],m[2],f,"; ".join(miss))
