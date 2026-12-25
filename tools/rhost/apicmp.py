#!/usr/bin/env python3
"""apicmp.py — do the port and retail ask Windows for the same things? (rhost --api-log, rh_api.c)

  python3 tools/rhost/apicmp.py run [--ed ysf] [--only RE] [-j N] [--mode hybrid|standalone]      both on the farm, then cmp
  python3 tools/rhost/apicmp.py cmp PURE_BATCH PORT_BATCH [-v] [--counts]                        batch directories (or their names)
  nix develop --command python3 tools/rhost/apicmp.py args                                        api_args.inc again (the import libraries' @N)

cmp: per function the calls (name + arguments) one side makes and the other never does, over all plays: "-" retail only, "+" the port only,
with the plays and retail's calling address. A function whose list was cut on either side ("+" line in api.txt) is named, not compared.
Known and wanted differences: api_known.tsv (function, regex on the arguments, why)."""
import argparse
import glob
import os
import re
import subprocess
import sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
RUNS = os.path.join(EPHE, "rhost-runs")
KNOWN = os.path.join(HERE, "api_known.tsv")
# by ordinal, by hand; cdecl ones with the arguments that are always there
FIXED = {"DSOUND.dll#2": 2, "DSOUND.dll#11": 3, "wsprintfA": 2, "wsprintfW": 2}
WSOCK = {1: 3, 2: 3, 3: 1, 4: 3, 5: 3, 6: 3, 7: 5, 8: 1, 9: 1, 10: 1, 11: 1, 12: 3, 13: 2, 14: 1, 15: 1, 16: 4, 17: 6, 18: 5, 19: 4, 20: 6, 21: 5, 22: 2, 23: 3,
         51: 3, 52: 1, 57: 2, 111: 0, 115: 2, 116: 0, 151: 2}
OLEAUT = {2: 1, 4: 2, 6: 1, 7: 1, 8: 1, 9: 1, 10: 2, 12: 4, 149: 1, 150: 2, 200: 2, 201: 2, 202: 1}


def args():
    cc = "i686-w64-mingw32-gcc"
    lib = os.path.dirname(subprocess.run([cc, "-print-file-name=libkernel32.a"], capture_output=True, text=True, check=True).stdout.strip())
    n = {}
    for l in ("kernel32 user32 gdi32 winmm ole32 oleaut32 shell32 advapi32 imm32 dbghelp d3d9 d3dx9_43 dinput8 wsock32 version").split():
        p = os.path.join(lib, f"lib{l}.a")
        if os.path.exists(p):
            for m in re.finditer(r" [TI] _(\w+)@(\d+)$", subprocess.run([cc.replace("gcc", "nm"), p], capture_output=True, text=True).stdout, re.M):
                n.setdefault(m[1], int(m[2]) // 4)
    want = set()
    for ed in ("dx9", "ysf"):
        for row in open(os.path.join(EPHE, "decompiled-ida", ed, "imports_ida.tsv")).read().splitlines()[1:]:
            want.add(row.split("\t")[2])
    out = {k: v for k, v in n.items() if k in want}
    out.update(FIXED)
    out.update({f"WSOCK32.dll#{k}": v for k, v in WSOCK.items()})
    out.update({f"OLEAUT32.dll#{k}": v for k, v in OLEAUT.items()})
    with open(os.path.join(HERE, "api_args.inc"), "w") as f:
        f.write("/* derived: apicmp.py args (names retail's two exes import; arguments from the import libraries' stdcall names) */\n")
        f.write("".join(f'    {{ "{k}", {v} }},\n' for k, v in sorted(out.items())))
    print(f"{len(out)} functions; not found: {' '.join(sorted(w for w in want if w not in out))}")


# buffers a call fills (what lies in them before is garbage) and values that differ per run: argument numbers shown as "out" / "h"
OUT = {"WideCharToMultiByte": (4,), "MultiByteToWideChar": (2, 4), "ReadFileEx": (1, 3), "WriteFileEx": (3,), "GetModuleFileNameA": (1,), "GetCurrentDirectoryA": (1,), "GetUserNameA": (0, 1),
       "RegOpenKeyExA": (4,), "RegQueryValueExA": (4,), "GetSystemDirectoryA": (0,), "GetWindowsDirectoryA": (0,), "GetTempPathA": (1,), "GetFullPathNameA": (2,), "LCMapStringA": (4,), "LCMapStringW": (4,),
       "GetStringTypeW": (1, 3), "GetStringTypeA": (2, 4), "GetVolumeInformationA": (1, 6), "GetClassNameA": (1,), "GetVersionExW": (0,), "GetWindowTextA": (1,), "GetComputerNameA": (0,), "FindFirstFileA": (1,), "FindNextFileA": (1,),
       "IsWindow": (0,), "EnterCriticalSection": (0,), "LeaveCriticalSection": (0,), "GetLocaleInfoW": (2,), "GetProcessAffinityMask": (1, 2), "QueryPerformanceCounter": (0,), "QueryPerformanceFrequency": (0,),
       "IDirectSoundBuffer8.GetCurrentPosition": (1, 2), "IDirectSoundBuffer8.Lock": (3, 4, 5, 6), "GetGlyphOutlineA": (0, 3, 5), "GetGlyphOutlineW": (0, 3, 5), "ReadFile": (1, 3), "GetCPInfo": (1,), "GetLocaleInfoA": (2,), "GetStartupInfoA": (0,), "GetVersionExA": (0,), "InterlockedExchange": (1,)}


def split(s):
    """the arguments of one line: blanks part them, not inside "…" or {…}"""
    out, cur, q, d = [], "", 0, 0
    for ch in s:
        if ch == '"':
            q ^= 1
        elif not q:
            d += (ch == "{") - (ch == "}")
        if ch == " " and not q and not d:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    return out + [cur]


def norm(n, s):
    if n in OUT:
        a = split(s)
        for i in OUT[n]:
            if i < len(a) and a[i] != "0":
                a[i] = "out"
        s = " ".join(a)
    if n == "RegisterClassExA":              # hIcon, hIconSm: handles
        s = re.sub(r'image .* (\S+) (\S+) 0 "Falcom" .*\}$', r'image icon \1 \2 0 "Falcom" icon}', s)
    return s


def load(b):
    b = b if os.path.isdir(b) else os.path.join(RUNS, b)
    calls, cut = defaultdict(dict), set()
    for p in sorted(glob.glob(os.path.join(b, "*", "api.txt"))):
        play = os.path.basename(os.path.dirname(p))
        for l in open(p, encoding="cp932", errors="replace"):
            c = l.rstrip("\n").split("\t")
            if len(c) != 4:
                continue
            if c[1] == "+":
                cut.add(c[0])
            else:
                k = (c[0], norm(c[0], c[1]))
                calls[k][play] = (calls[k].get(play, (0, 0))[0] + int(c[2]), c[3])
    return calls, cut


def cmp_(a):
    (P, cp), (Q, cq) = load(a.pure), load(a.port)
    plays = {x for v in P.values() for x in v} & {x for v in Q.values() for x in v}
    known = [l.rstrip("\n").split("\t") for l in open(KNOWN)] if os.path.exists(KNOWN) else []
    known = [(k[0], re.compile(k[1])) for k in known if len(k) > 2 and k[0][0] != "#"]
    bad = defaultdict(list)
    nk = 0
    for k in sorted(set(P) | set(Q)):
        p, q = {x for x in P.get(k, ()) if x in plays}, {x for x in Q.get(k, ()) if x in plays}
        if k[0] in cp | cq or p == q and not a.counts:
            continue
        if any(re.fullmatch(n, k[0]) and r.search(k[1]) for n, r in known):
            nk += 1
            continue
        for sign, only in (("-", p - q), ("+", q - p)):
            if only:
                src = P if sign == "-" else Q
                bad[k[0]].append((sign, k[1], len(only), sorted(only)[0], src[k][sorted(only)[0]][1]))
        if a.counts:
            d = [x for x in sorted(p & q) if P[k][x][0] != Q[k][x][0]]
            if d:
                bad[k[0]].append(("#", k[1], len(d), d[0], f"{P[k][d[0]][0]} → {Q[k][d[0]][0]} at {P[k][d[0]][1]}"))
    for n in sorted(bad):
        print(f"{n}: {len(bad[n])}")
        for s, ar, c, pl, at in bad[n][:None if a.v else 6]:
            print(f"  {s} ({ar[:200]})  {c} play(s), e.g. {pl}, {at}")
    print(f"{len(plays)} plays; {len(P)} calls of {len({k[0] for k in P})} functions in retail; {len(bad)} functions differ; {nk} known differences; "
          f"cut, not compared: {' '.join(sorted(cp | cq)) or 'none'}")
    print("API: SAME" if plays and not bad else "API: DIFFERENT")
    return 0 if plays and not bad else 1


def run(a):
    b = {}
    for mode in ("", "--" + a.mode):
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "farm", "farm.py"), "scen", a.only, "--ed", a.ed, "-j", str(a.j), "--extra=--api-log", "--fetch", "api.txt"]
                           + ([mode] if mode else []), capture_output=True, text=True)
        m = re.search(r"\[\w+: (\S+)\]", r.stdout)
        print("\n".join(l for l in r.stdout.splitlines() if not re.search(r" (ok|exit) ", l))[-1500:])
        if not m:
            sys.exit(r.stdout + r.stderr)
        b[mode] = m[1]
    a.pure, a.port = b[""], b["--" + a.mode]
    return cmp_(a)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = ap.add_subparsers(required=True)
    p = s.add_parser("run"); p.set_defaults(f=run); p.add_argument("--ed", default="dx9"); p.add_argument("--only", default="."); p.add_argument("-j", type=int, default=6)
    p.add_argument("--mode", default="hybrid", choices=("hybrid", "standalone")); p.add_argument("-v", action="store_true"); p.add_argument("--counts", action="store_true")
    p = s.add_parser("cmp"); p.set_defaults(f=cmp_); p.add_argument("pure"); p.add_argument("port"); p.add_argument("-v", action="store_true"); p.add_argument("--counts", action="store_true")
    s.add_parser("args").set_defaults(f=lambda a: args())
    a = ap.parse_args()
    sys.exit(a.f(a))


if __name__ == "__main__":
    main()
