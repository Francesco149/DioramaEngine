#!/usr/bin/env python3
"""spdelta.py — the ESP depth at every call site of a retail function (for retail call gates).

  python3 tools/ida/spdelta.py 41dc20          # every call: site, callee, depth, args pushed since the depth was last flat
  python3 tools/ida/spdelta.py 41dc20 --all    # every instruction with its depth

depth = entry ESP (pointing at the return address) − ESP just before the `call` executes. A gate for a call site with n
argument dwords then runs at sp = entry − depth + 4n (rh_hooks.c gate_call's `sp`: the ESP before the arguments).
ESP is propagated along the control flow (both arms of a jcc, jmp targets, fall-through after calls); a callee's own
`ret N` (read from its bytes) is credited after the call; indirect calls are assumed to pop nothing unless --pops
SITE=N. Conflicting depths at a join, `and esp`, `mov esp, …` or a jump table are reported (the depth after them is
unknown: give it with --at VA=DEPTH).
"""
import argparse, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import show  # noqa: E402

EPHE = show.EPHE


def disasm(va, size):
    import io, contextlib
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        show.raw(va, size)
    ins = []
    for line in buf.getvalue().splitlines():
        m = re.match(r"\s*([0-9a-f]+):\t(?:[0-9a-f]{2} )+\s*\t(.*)$", line)
        if m:
            ins.append((int(m.group(1), 16), m.group(2).strip()))
    return ins


def exe_dwords(va, n):
    import struct
    exe = os.path.join(os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), "ys6_win_dx9.exe")
    img = open(exe, "rb").read()
    pe = struct.unpack_from("<I", img, 0x3c)[0]
    nsec, opt = struct.unpack_from("<H", img, pe + 6)[0], struct.unpack_from("<H", img, pe + 20)[0]
    base = struct.unpack_from("<I", img, pe + 52)[0]
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        vsize, sva, rsize, roff = struct.unpack_from("<IIII", img, o + 8)
        if base + sva <= va < base + sva + vsize:
            return list(struct.unpack_from("<%dI" % n, img, roff + va - base - sva))
    return []


_pops = {}


def callee_pops(funcs, va):
    if va in _pops:
        return _pops[va]
    n = 0
    if va in funcs:
        for a, t in disasm(va, int(funcs[va][1])):
            m = re.match(r"ret\s+0x([0-9a-f]+)", t)
            if m:
                n = int(m.group(1), 16)
                break
    _pops[va] = n
    return n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("key")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--pops", action="append", default=[], help="SITE=N bytes an indirect call pops")
    ap.add_argument("--at", action="append", default=[], help="VA=DEPTH known depth")
    a = ap.parse_args()
    funcs = show.load_funcs(os.path.join(EPHE, "decompiled-ida", "dx9"))
    fva = show.resolve(funcs, a.key)
    ins = disasm(fva, int(funcs[fva][1]))
    idx = {v: i for i, (v, _) in enumerate(ins)}
    extra_pops = {int(k, 16): int(v, 0) for k, v in (s.split("=") for s in a.pops)}
    depth = {int(k, 16): int(v, 0) for k, v in (s.split("=") for s in a.at)}
    notes = []
    work = [(fva, 0)] + list(depth.items())
    ebp = {}
    align = []
    while work:
        v, d = work.pop()
        while v in idx:
            if v in depth and v != fva and depth[v] != d and (v, d) not in ebp:
                if depth[v] != d:
                    notes.append("%08x: depth %#x vs %#x at a join" % (v, depth[v], d))
                break
            if v in depth and (v, 'seen') in ebp:
                break
            depth[v] = d
            ebp[(v, 'seen')] = 1
            t = ins[idx[v]][1]
            nxt = ins[idx[v] + 1][0] if idx[v] + 1 < len(ins) else None
            op = t.split()[0]
            if op == "push":
                d += 4
            elif op == "pop":
                d -= 4
            elif re.match(r"sub\s+esp,0x([0-9a-f]+)$", t):
                d += int(re.match(r"sub\s+esp,0x([0-9a-f]+)$", t).group(1), 16)
            elif re.match(r"add\s+esp,0x([0-9a-f]+)$", t):
                d -= int(re.match(r"add\s+esp,0x([0-9a-f]+)$", t).group(1), 16)
            elif re.match(r"lea\s+esp,\[esp\+0x0\]$", t):
                pass                                       # alignment padding
            elif re.match(r"and\s+esp,0x([0-9a-f]+)$", t) and not align:
                align.append((d, int(re.match(r"and\s+esp,0x([0-9a-f]+)$", t).group(1), 16)))
                d = 0                                      # depths below: from the aligned base
            elif re.match(r"(and|mov|lea)\s+esp,", t):
                notes.append("%08x: %s — depth unknown after (use --at)" % (v, t))
                break
            elif op == "call":
                m = re.match(r"call\s+0x([0-9a-f]+)$", t)
                d -= callee_pops(funcs, int(m.group(1), 16)) if m else extra_pops.get(v, 0)
            elif op in ("ret", "retn"):
                break
            elif op == "jmp":
                m = re.match(r"jmp\s+0x([0-9a-f]+)$", t)
                if m and int(m.group(1), 16) in idx:
                    v = int(m.group(1), 16)
                    continue
                jt = re.match(r"jmp\s+DWORD PTR \[\w+\*4\+0x([0-9a-f]+)\]$", t)
                if jt:                                     # a switch: every table entry inside the function
                    for tgt in exe_dwords(int(jt.group(1), 16), 64):
                        if tgt not in idx:
                            break
                        work.append((tgt, d))
                elif not m:
                    notes.append("%08x: %s — indirect jump (targets not followed)" % (v, t))
                break
            elif op.startswith("j") or op.startswith("loop"):
                m = re.search(r"0x([0-9a-f]+)$", t)
                if m and int(m.group(1), 16) in idx:
                    work.append((int(m.group(1), 16), d))
            v = nxt
    for v, t in ins:
        dd = depth.get(v)
        if a.all:
            print("%08x  %6s  %s" % (v, "?" if dd is None else "%#x" % dd, t))
        elif t.startswith("call"):
            m = re.match(r"call\s+0x([0-9a-f]+)$", t)
            name = funcs[int(m.group(1), 16)][2] if m and int(m.group(1), 16) in funcs else t[5:]
            print("%08x  depth %6s  %s" % (v, "?" if dd is None else "%#x" % dd, name))
    if align:
        print("NOTE depths after the `and esp` are below the aligned base ((entry - %#x) & %#x)" % align[0])
    for n in notes:
        print("NOTE", n)


if __name__ == "__main__":
    main()
