#!/usr/bin/env python3
"""enemystates.py — Felghana's 85 actor updates by state (.data 0x591350) against one template: state 3's (0x43d4e0).

  tools/port/enemystates.py show [STATE..]    what each update has beside the template, as instructions (to the screen: decompiler output, never committed)
  tools/port/enemystates.py table KINDS.json SCT.json COVERAGE.tsv..
                                              docs/findings/ysf-enemy-states.tsv: names and numbers only. KINDS: [number, name, _, kind, state, ..] of the kinds'
                                              records (0x594750 in a dump), SCT: {kind name: [.sct files]}, COVERAGE: rhost.py coverage's coverage_union.tsv
"""
import collections
import difflib
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
os.environ["DE_ED"] = "ysf"
sys.path[:0] = [HERE] + [os.path.join(os.path.dirname(HERE), p) for p in ("rhost/ysf", "rhost", "xgame")]
import capstone                          # noqa: E402
import capstone.x86 as cx                # noqa: E402
import x86                               # noqa: E402

TABLE, N, REF = 0x591350, 85, 0x43d4e0
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
MD.detail = True


def sizes():
    out = {}
    with open(os.path.join(x86.xlib.EPHE, "decompiled-ida/ysf/functions_ida.tsv"), encoding="utf-8") as f:
        next(f)
        for l in f:
            c = l.split("\t")
            out[int(c[0], 16)] = int(c[1])
    out[0x452c60] = 0x452f53 - 0x452c60                               # IDA cuts it at a jump over alignment bytes
    return out


_EXE = {}


def peek(va, n):
    if not _EXE:
        _EXE["ysf"] = x86.xlib.Exe("ysf")
    return _EXE["ysf"].bytes(va, n)


def rows_args():
    """{VA: (C name, [where the arguments are])}: the registry's files read as they are (portreg reads every header too: a minute)"""
    out = {}
    d = os.path.join(HERE, "../rhost/ysf/ports")
    for f in sorted(os.listdir(d)):
        if f.endswith(".json"):
            for k, r in json.load(open(os.path.join(d, f), encoding="utf-8")).get("functions", {}).items():
                out.setdefault(int(r["va"], 16), (k, [str(a) for a in r.get("args", ())]))
    return out


SIZE, ROWS = sizes(), rows_args()
PORTED = {va: r[0] for va, r in ROWS.items()}


def name(va):
    return PORTED.get(va, f"{va:#x}")


def body(va):
    """[(token, text, instruction)]: the token has jump targets inside the function removed, call targets named"""
    n, out = SIZE.get(va, 1), []
    for i in MD.disasm(peek(va, n), va):
        t = i.op_str
        if i.mnemonic == "call" and i.operands[0].type == cx.X86_OP_IMM:
            t = name(i.operands[0].imm)
        elif i.group(capstone.CS_GRP_JUMP) and i.operands[0].type == cx.X86_OP_IMM:
            d = i.operands[0].imm
            t = "" if va <= d < va + n else name(d)
        m = i.mnemonic
        if m in ("jmp", "je", "jne", "ja") and not t:
            pass
        out.append((f"{m} {t}".strip(), i))
    return out


def states():
    t = peek(TABLE, 4 * N)
    return struct.unpack(f"<{N}I", t)


def delta(va, ref):
    b = body(va)
    s = difflib.SequenceMatcher(None, [x[0] for x in ref], [x[0] for x in b], autojunk=False)
    return b, [(op, ref[i:j], b[k:l]) for op, i, j, k, l in s.get_opcodes() if op != "equal"], s


def show(which):
    ref = body(REF)
    groups = collections.OrderedDict()
    for st, va in enumerate(states()):
        if which and st not in which:
            continue
        b, d, s = delta(va, ref)
        key = tuple((op, tuple(x[0] for x in r), tuple(x[0] for x in n)) for op, r, n in d)
        groups.setdefault(key, []).append((st, va, len(b), s.ratio()))
    for key, who in groups.items():
        print("== " + ", ".join(f"{st}:{va:#x}" for st, va, _, _ in who) + f"   {who[0][2]} instructions, {who[0][3]:.2f}")
        if who[0][3] < 0.35:
            print("   not the template")
            continue
        for op, r, n in key:
            print("   - " + "; ".join(r) + "\n   + " + "; ".join(n))


def ai_of(b):
    """the call the template has at 0x43d56f: the one before ai_prestep"""
    t = [x[1] for x in b if x[1].mnemonic == "call"]
    n = [name(i.operands[0].imm) if i.operands[0].type == cx.X86_OP_IMM else "" for i in t]
    return t[n.index("ai_prestep") - 1].operands[0].imm if "ai_prestep" in n else None


def reach(va):
    return list(MD.disasm(peek(va, SIZE[va]), va))


def literal(ins, k, places):
    """the literal arguments of the call ins[k]: pushes and register loads before it, back to the last jump target's distance (60 instructions)"""
    want = {p: None for p in places}
    depth = 0
    regs = {p for p in places if not p.startswith("s")}
    for i in reversed(ins[max(0, k - 60):k]):
        if i.mnemonic == "push":
            p = f"s{depth}"
            if p in want and want[p] is None:
                want[p] = i.operands[0].imm if i.operands[0].type == cx.X86_OP_IMM else "?"
            depth += 1
        elif i.mnemonic == "call":
            break
        elif i.operands and i.operands[0].type == cx.X86_OP_REG:
            r = i.reg_name(i.operands[0].reg)
            if r in regs and want[r] is None:
                want[r] = i.operands[1].imm if i.mnemonic == "mov" and i.operands[1].type == cx.X86_OP_IMM else 0 if i.mnemonic == "xor" else "?"
    return want


def floats(ins, out):
    for i in ins:
        if not i.mnemonic.startswith("f"):
            continue
        for o in i.operands:
            if o.type == cx.X86_OP_MEM and not o.mem.base and not o.mem.index and 0x562000 <= o.mem.disp & 0xffffffff < 0x579000:
                b = peek(o.mem.disp & 0xffffffff, o.size)
                if o.size in (4, 8):
                    v = struct.unpack("<f" if o.size == 4 else "<d", b)[0]
                    if v not in (0.0, 4294967296.0):
                        out[f"{v:.6g}"] += 1


def facts():
    abi = x86.load("ysf")
    ref = body(REF)
    out = []
    for st, va in enumerate(states()):
        b, d, s = delta(va, ref)
        ai = ai_of(b)
        r = {"state": st, "update": va, "size": SIZE.get(va, 1), "ai": ai, "delta": d}
        if ai:
            ins = reach(ai)
            f = abi[ai]
            r["at"] = "ecx" if "ecx" in f["args"] else "s0"
            r["ai_size"] = SIZE[ai]
            recs = []
            for k, i in enumerate(ins):                              # what it copies from the enemies' records (*0x5945fc) at its start
                if not (i.mnemonic == "mov" and i.op_str.endswith("[0x5945fc]")):
                    continue
                for j in ins[k + 1:k + 12]:
                    for o in j.operands:
                        v = o.imm if o.type == cx.X86_OP_IMM and j.mnemonic == "add" else o.mem.disp if o.type == cx.X86_OP_MEM and j.mnemonic == "lea" else 0
                        if v % 0x108 in (0x90, 0xb0) and v < 0x108 * 81:
                            recs.append(("mv" if v % 0x108 == 0x90 else "hv") + str(v // 0x108))
            r["rec"] = list(dict.fromkeys(recs))
            sts, evs = [], []
            for i in ins:
                if i.mnemonic == "mov" and i.operands[0].type == cx.X86_OP_MEM and i.operands[1].type == cx.X86_OP_IMM:
                    {0x6ac: sts, 0x6cc: evs}.get(i.operands[0].mem.disp, []).append(i.operands[1].imm)
            r["states"], r["events"] = sorted(set(sts)), sorted(set(evs))
            mot, fx, snd, un, calls = [], [], [], [], collections.Counter()
            for k, i in enumerate(ins):
                if i.mnemonic != "call":
                    continue
                if i.operands[0].type != cx.X86_OP_IMM:
                    calls["indirect"] += 1
                    continue
                t = i.operands[0].imm
                calls[name(t)] += 1
                if t not in PORTED and not name(t).startswith("_") and t < 0x52efa0:
                    un.append(t)
                nm, ar = ROWS.get(t, ("", []))
                n = {"chan_motion": 1, "chan_set": 1, "fx_spawn": 0, "gs_play_at": 0}.get(nm)
                if n is not None and len(ar) > n:
                    v = literal(ins, k, ar)[ar[n]]
                    (mot if nm.startswith("chan") else fx if nm == "fx_spawn" else snd).append(v)
            u = lambda l: list(dict.fromkeys("?" if v in ("?", None) else v for v in l))
            r["motions"], r["fx"], r["sounds"], r["unported"], r["calls"] = u(mot), u(fx), u(snd), u(un), calls
            k = collections.Counter()
            floats(ins, k)
            r["consts"] = list(k)
        out.append(r)
    return out


# what an update has beside the template (state 3's), read in the disassembly; no entry = the template
EXTRA = {
    0: "the player's: ported (yactor_state0)", 1: "a townsperson's: ported (yactor_state1)", 2: "a bare ret",
    5: "unfrozen, first of all: ai.unk_730 += [0x57c774]",
    13: "dying: a death in the air: 180 calls (ai.timer), then the usual one",
    24: "dying: a hit (touch & 0x1200) throws a child once (kind 0x26, ai.timer2)",
    25: "own body (1198 B), not the template",
    27: "dying: flags16c |= 1 first",
    37: "after the body, in a boss fight ([0x5c5678]): z kept in -4 .. 7.325 (as Ys VI's AS_CLAMPZ)",
    42: "live, before its AI: motion 5's step 1 throws effects (an EH frame)",
    43: "own form: a death it comes back from (ai +0x760, 600 calls)",
    44: "as 43; its body effect (ai +0x81C) freed at the death, alpha back by ai.turn0",
    46: "after the body, in a boss fight: z >= -2.75 (AS_ZMIN)",
    47: "after the body: ai.turn0 = yaw",
    60: "before the body: the three's parts (0x45b0e0, 0); dying: 0x5c5684's digits; after: x kept in the room", 61: "as 60 (0x45b0e0, 1)", 62: "as 60 (0x45b0e0, 2)",
    63: "state 1's while 0x5c5610 is 0; after the body, in a boss fight: the player's and its own box",
    67: "after the body: z >= [0x5631a4]",
    69: "state 1's while 0x5c5610 is 0; after the body, in a boss fight: a box by [0x5c567c] (1, 2)",
    70: "dying, first frame: kills the kinds 0x3a, 0x3f; after the body: z bounded",
    71: "state 1's while 0x5c5610 is 0 and it has no parent; after the body, in a boss fight: the player's and its own z",
    72: "a partner's (kinds 0x56, 0x57, 0x81): state 1's unless it is along (0x5c58e0 [3])",
    76: "dying: held at 0xfd while ai +0x760; the motion only while so; then falling debris",
    83: "own body, not the template",
}


def table(cov, kinds, sct):
    hit = {}
    for p in cov:
        for l in list(open(p))[1:]:
            v, _, n = l.rstrip("\n").split("\t")
            hit.setdefault(int(v, 16), []).extend(n.split(","))
    ks = json.load(open(kinds))
    maps = {k: sorted({m.split("\\")[-1].split(".")[0] for m in v}) for k, v in json.load(open(sct)).items()}
    sh = lambda va: " ".join(sorted({n.replace("leg-", "") for n in hit.get(va, ())})) if va else ""
    print("\t".join("state update bytes ai ai_bytes ai_arg record kinds maps ran ran_ai states events motions sounds effects unported extra constants".split()))
    for r in facts():
        st = r["state"]
        kk = [k for k in ks if k[4] == st and k[0]] + ([[123, "CAST_C570"]] if st == 84 else [])
        ai = r["ai"]
        mm = sorted({m for k in kk for m in maps.get(k[1], ())})
        if st in (1, 2):
            kk, mm = [], []
        c = r.get("calls", {})
        L = lambda k, f=str: " ".join(f(v) for v in r.get(k, ()))
        ev = lambda v: str(v) if v < 0x80000000 else str(v - (1 << 32))
        print("\t".join([str(st), f"{r['update']:#x}", str(r["size"]), f"{ai:#x}" if ai else "", str(r.get("ai_size", "")), r.get("at", ""), L("rec"), " ".join(f"{k[0]:#x}" for k in kk),
                         " ".join(mm), sh(r["update"]), sh(ai), L("states"), L("events", ev), L("motions"), L("sounds"), str(c.get("alloc_effect", 0) + c.get("fx_spawn", 0) or ""),
                         L("unported", hex), EXTRA.get(st, "" if len(r["delta"]) <= 1 else "?"), L("consts")]))


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "show":
        show([int(x) for x in a[1:]])
    elif a and a[0] == "table":
        table([x for x in a[3:]], a[1], a[2])
    else:
        sys.exit(__doc__)
