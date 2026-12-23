#!/usr/bin/env python3
"""symdis.py — one Felghana function as statements: the disassembly with registers, stack slots and the x87 stack followed inside a block.

  tools/cap python3 tools/port/symdis.py VA..         to the screen (decompiler output: never committed); a fifth of the listing's length

Reads: `a` = the actor (ECX or the first stack argument), a.NAME = ysf/gplayer.h's field, [0x…] a global, L10 a stack slot (entry ESP - 0x10), r1 = a call's
result (rnd1 = random_u15()), {..} what is in the slots an argument points to, `phi` = what a register / slot may hold where paths meet. Every fld / fst order is kept
as written, operands left to right as retail has them; `u32(x)` = the unsigned fild; x / 7 from a multiplication by a magic number. A guide like any
decompiler's: a value that crosses a loop's back edge is only named. The conditions are exact (NaN included: !(x > y) is not x <= y).
"""
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import enemystates as E                  # noqa: E402

cx = E.cx
R32 = ("eax", "ecx", "edx", "ebx", "ebp", "esi", "edi")
SUB = {"al": "eax", "ah": "eax", "ax": "eax", "cl": "ecx", "cx": "ecx", "ch": "ecx", "dl": "edx", "dx": "edx", "dh": "edx", "bl": "ebx", "bx": "ebx", "bh": "ebx", "si": "esi", "di": "edi"}
ABI = E.x86.load("ysf")
EXTERN = {0x52efa0: "cookie", 0x5456da: "atan2"}


def fields():
    f = {0x50: "pos", 0x90: "vel", 0x450: "move_v", 0x45c: "push_v", 0x468: "look_at", 0x470: "walk_to", 0x5fc: "spawn", 0x6f0: "ai.vec", 0x704: "ai.dir", 0x74c: "ai.home", 0x778: "ai.vel", 0x798: "ai.floor",
         0x820: "ai.at2", 0x48c: "walk3_to", 0x4d0: "safe", 0x4dc: "last_pos", 0x20: "rot", 0x3ac: "scr", 0x4e8: "plat_vel"}
    out = {k + 4 * i: f"{n}[{i}]" for k, n in f.items() for i in range(3)}
    for l in open(os.path.join(E.HERE, "../../src/ysf/gplayer.h"), encoding="utf-8"):
        for n, o in re.findall(r"YA\(([\w.]+), (0x[0-9a-f]+)\)", l):
            out.setdefault(int(o, 16), n)
    n4 = {0x6ac: "state prev_state move tick unk_680 wait aim idle unk_690 unk_694 unk_698 unk_69c unk_6a0 stun phase", 0x6fc: "unk_6bc spawn_d", 0x744: "ncrumb cap", 0x758: "timer timer2 timer3 cnt3 turn0 def0 unk_730 unk_734",
          0x7a4: "mv.turn mv.base mv.walk mv.run mv.adj mv.unk_758 mv.adj_up mv.adj_down hv.off hv.rise hv.fall hv.amp hv.rate hv.phase", 0x7e4: "parent child fx_on gold emel dead_t unk_79c stance hits hits6 frames bar_hp unk_7b4 target unk_81c",
          0x82c: "clock def_keep"}
    for k, v in n4.items():
        out.update({k + 4 * i: "ai." + n for i, n in enumerate(v.split())})
    out.update({0xd8: "stats.hp", 0xdc: "stats.max_hp", 0x108: "stats.level", 0xa0: "coll.flags", 0x928: "spr.id", 0x96b: "spr.nohit", 0x96c: "spr.unk_bc", 0x96a: "spr.unk_ba", 0x990: "spr.cue", 0x950: "spr.mark", 0x960: "spr.speed",
                0x424: "speed", 0x4a1: "wading", 0x4a6: "look", 0x4a5: "unk_470", 0x44c: "move_z", 0x444: "move_x", 0x480: "unk_44c", 0x5d4: "alpha_to", 0x5d8: "alpha_rate", 0x5cc: "hurt_t", 0x5ec: "ai_req", 0x5f0: "ai_flags", 0x170: "flags170",
                0x938: "spr.pc", 0x944: "spr.ent", 0x948: "spr.dir", 0x94c: "spr.frame", 0x478: "look_yaw", 0x514: "bob_t", 0x8b0: "spr"})
    return out


F = fields()


def number(v):
    """a constant as C can take it: 0.15f, for a double of that very value too; hex when no float has it"""
    if v == 4294967296.0:
        return "2^32"
    if struct.unpack("<f", struct.pack("<f", v))[0] != v:
        return f"{v.hex()}({v:.6g})"
    t = next(t for t in (f"{v:.{p}g}" for p in range(1, 10)) if struct.unpack("<f", struct.pack("<f", float(t)))[0] == v)
    if "e" in t and 1e-5 < abs(v) < 1e6:
        t = f"{float(t):.9f}".rstrip("0").rstrip(".")
    return t + ("f" if "." in t or "e" in t else ".0f")


def split(e):
    m = re.fullmatch(r"(.+)\+(0x[0-9a-f]+)", e)
    return (m[1], int(m[2], 16)) if m and m[1].count("(") == m[1].count(")") else (e, 0)


def plus(e, c):
    m = re.fullmatch(r"\((.+) - (\d+)\)", e)
    if m and m[1].count("(") == m[1].count(")"):
        e, c = m[1], c - int(m[2])
    if re.fullmatch(r"-?\d+", e):
        return str(int(e) + c)
    if re.fullmatch(r"&L-?[0-9a-f]+", e):
        return slot_name(int(e[2:], 16) - c, "&L")
    b, o = split(e)
    o += c
    return b if o == 0 else f"{b}+{o:#x}" if o > 0 else f"({b} - {-o})"


def times(e, n):
    """e = q * k as (q, k)"""
    m = re.fullmatch(r"\((.+) \* (\d+)\)", e)
    return (m[1], int(m[2]) * n) if m and m[1].count("(") == m[1].count(")") else (e, n)


def product(q, k):
    return q if k == 1 else f"({q} * {k})"


def slot_name(d, p="L"):
    return f"{p}{d:x}" if d >= 0 else f"{p}-{-d:x}"


def mem(e):
    b, o = split(e)
    if b == "a":
        return "a." + F.get(o, f"_{o:x}")
    if re.fullmatch(r"-?\d+", e):
        return f"[{int(e) & 0xffffffff:#x}]"
    return f"[{e}]"


class S:
    def __init__(self):
        self.r, self.st, self.sl, self.d = {r: r for r in R32}, [], {}, 0

    def copy(self):
        n = S()
        n.r, n.st, n.sl, n.d = dict(self.r), list(self.st), dict(self.sl), self.d
        return n


def run(va, out=print):
    ins = [i for i in E.MD.disasm(E.peek(va, E.SIZE[va]), va)]
    at = {i.address: k for k, i in enumerate(ins)}
    abi = ABI[va]
    isj = lambda i: i.mnemonic[0] == "j"
    imm = lambda i: i.operands and i.operands[0].type == cx.X86_OP_IMM
    pend, table = {}, {}
    for i in ins:                                                    # jump tables
        if i.mnemonic == "jmp" and i.operands[0].type == cx.X86_OP_MEM and i.operands[0].mem.index and i.operands[0].mem.disp:
            t, j = i.operands[0].mem.disp & 0xffffffff, []
            while len(j) < 64:
                v = struct.unpack("<I", E.peek(t + 4 * len(j), 4))[0]
                if not va <= v < va + E.SIZE[va] or v not in at:
                    break
                j.append(v)
            table[i.address] = j
    targets = {i.operands[0].imm for i in ins if isj(i) and imm(i)} | {v for j in table.values() for v in j}
    s, fsw = S(), ("?", "?")
    if "ecx" in abi["args"]:
        s.r["ecx"] = "a"
    else:
        s.sl[-4] = "a"
    n = {"t": 0, "r": 0}
    flags = ("?", "?", "?")
    live = True
    W = lambda t: out("    " + t)
    names = {i.reg_name(getattr(cx, "X86_REG_" + r.upper())): 1 << j for j, r in enumerate(R32) for i in ins[:1]}
    names.update({x: names[y] for x, y in SUB.items()})
    use, kill = [], []                                               # which registers are read later: a phi of the others says nothing
    for i in ins:
        rd, wr = i.regs_access()
        u = sum({names.get(i.reg_name(r), 0) for r in rd})
        w = sum({names.get(i.reg_name(r), 0) for r in wr if i.reg_name(r) in R32})
        if i.mnemonic == "xor" and i.operands[0].reg == i.operands[1].reg and i.operands[1].type == cx.X86_OP_REG:
            u = 0
        if i.mnemonic == "call":
            f = ABI.get(i.operands[0].imm, {"args": {}}) if i.operands[0].type == cx.X86_OP_IMM else {"args": {}}
            u, w = sum({names[r] for r in f["args"] if r in names}), names["eax"] | names["ecx"] | names["edx"]
        if i.mnemonic == "push" or i.mnemonic == "pop":
            u = 0 if i.mnemonic == "pop" else u
        if i.mnemonic == "ret":
            u = names["eax"] if "eax" in abi["out"] else 0
        use.append(u)
        kill.append(w)
    livein = [0] * (len(ins) + 1)
    changed = True
    while changed:
        changed = False
        for k in range(len(ins) - 1, -1, -1):
            i = ins[k]
            o_ = 0
            if i.mnemonic not in ("jmp", "ret"):
                o_ = livein[k + 1]
            if isj(i) and imm(i):
                o_ |= livein[at[i.operands[0].imm]] if i.operands[0].imm in at else 0
            for v in table.get(i.address, ()):
                o_ |= livein[at[v]]
            x = use[k] | o_ & ~kill[k]
            if x != livein[k]:
                livein[k], changed = x, True
    BITS = {r: 1 << j for j, r in enumerate(R32)}

    def spill(pred):
        """values that a store or a call would change get a name first"""
        for box in (s.r, s.sl, s.st):
            for k in (range(len(box)) if isinstance(box, list) else list(box)):
                e = box[k]
                if pred(e) and not re.fullmatch(r"t\d+", e):
                    n["t"] += 1
                    t = f"t{n['t']}"
                    W(f"{t} = {e}")
                    for b2 in (s.r, s.sl, s.st):
                        for k2 in (range(len(b2)) if isinstance(b2, list) else list(b2)):
                            if b2[k2] == e:
                                b2[k2] = t

    def addr(o):
        m = o.mem
        d = m.disp if m.disp < 0x80000000 else m.disp - (1 << 32)
        if m.base and i.reg_name(m.base) == "esp":
            e = slot_name(s.d - d, "&L")
            return e if not m.index else f"({e}+{val_reg(m.index)}*{m.scale})"
        e = val_reg(m.base) if m.base else ""
        if m.index:
            x = val_reg(m.index) + (f"*{m.scale}" if m.scale > 1 else "")
            e = f"({e}+{x})" if e else f"({x})"
        return plus(e, d) if e else str(m.disp & 0xffffffff)

    def val_reg(r):
        nm = i.reg_name(r)
        if nm == "esp":
            return slot_name(s.d, "&L")
        return s.r.get(SUB.get(nm, nm), nm)

    def load(o, fl=False):
        if o.type == cx.X86_OP_IMM:
            v = o.imm & 0xffffffff
            return str(v if v < 0x80000000 else v - (1 << 32))
        if o.type == cx.X86_OP_REG:
            return val_reg(o.reg)
        e = addr(o)
        if e.startswith("&L"):
            d = int(e[2:], 16)
            return s.sl.get(d, slot_name(d))
        if fl and re.fullmatch(r"\d+", e) and 0x54f000 <= int(e) < 0x579000:
            v = struct.unpack("<f" if o.size == 4 else "<d", E.peek(int(e), o.size))[0]
            return number(v)
        return {1: "(b)", 2: "(w)"}.get(o.size, "") + mem(e) + ("d" if fl and o.size == 8 else "")

    def store(o, v):
        if o.type == cx.X86_OP_REG:
            nm = i.reg_name(o.reg)
            s.r[SUB.get(nm, nm)] = v
            return
        e = addr(o)
        if e.startswith("&L"):
            d = int(e[2:], 16)
            old = slot_name(d)
            spill(lambda x: re.search(rf"(?<![\w&-]){re.escape(old)}\b", x) is not None)
            if len(v) > 64 and i.mnemonic[0] == "f":                  # a long value gets a name at once
                n["t"] += 1
                W(f"t{n['t']} = {v}")
                for b2 in (s.r, s.sl, s.st):
                    for k2 in (range(len(b2)) if isinstance(b2, list) else list(b2)):
                        if b2[k2] == v:
                            b2[k2] = f"t{n['t']}"
                v = f"t{n['t']}"
            s.sl[d] = v
            return
        t = mem(e)
        spill(lambda x: t in x and x != v)
        W({1: "(b)", 2: "(w)"}.get(o.size, "") + f"{t} = {v}")
        if t in v:                                                   # what still holds the value is the field's new one
            for b2 in (s.r, s.sl, s.st):
                for k2 in (range(len(b2)) if isinstance(b2, list) else list(b2)):
                    if b2[k2] == v:
                        b2[k2] = t

    def join(a, st, first):
        """state at a label: what all known ways agree on"""
        if first is None:
            return st, []
        note, m = [], first.copy()
        for box, nm in (("r", str), ("sl", slot_name)):
            x, y = getattr(first, box), getattr(st, box)
            for k in list(x):
                if x.get(k) != y.get(k):
                    v = nm(k)
                    if y.get(k, v) != x[k]:
                        note.append((v, x[k], y.get(k, v)))
                    if box == "sl":
                        del m.sl[k]
                    else:
                        m.r[k] = k
        for k in range(min(len(first.st), len(st.st))):
            if first.st[k] != st.st[k]:
                note.append((f"st{k}", first.st[k], st.st[k]))
                m.st[k] = f"F{k}_{a:x}"
        return m, note

    def put(l, last=[]):
        """X[0] = Y[0], X[1] = Y[1], X[2] = Y[2] in one line"""
        q = re.fullmatch(r"    (\S+)\[0\] = (\S+)\[0\]", l)
        if last:
            w = [f"    {last[0]}[{j}] = {last[1]}[{j}]" for j in range(3)]
            if l == w[len(last) - 1]:
                last.append(0)
                if len(last) == 4:
                    raw(f"    {last[0]}[3] = {last[1]}[3]")
                    last.clear()
                return
            for j in range(len(last) - 1):
                raw(w[j])
            last.clear()
        if q:
            last[:] = [q[1], q[2]]
        else:
            raw(l)

    raw, out = out, put

    def goto(t, st):
        pend.setdefault(t, []).append(st.copy())

    skip = None                                                      # the block many AIs start with (keep_out, src/ysf/enemy.c)
    g = [j for j, i in enumerate(ins) if i.mnemonic == "call" and imm(i) and i.operands[0].imm == 0x41fbb0]
    if len(g) > 2 and g[0] < 40:
        end = next(i.operands[0].imm for i in ins[g[0]:] if i.mnemonic == "je")
        skip = (next(j for j, i in enumerate(ins) if i.mnemonic == "je" and i.operands[0].imm == end), end)
    k = 0
    while k < len(ins):
        i = ins[k]
        if skip and k == skip[0]:
            W(f"keep_out(a)   [to {skip[1]:x}]")
            k = at[skip[1]]
            targets.discard(skip[1])
            continue
        m, a = i.mnemonic, i.address
        if a in targets or not live:
            ways = pend.get(a, []) + ([s] if live else [])
            if not ways and not live and a not in targets:
                k += 1
                continue
            if ways:
                st, notes = ways[0], {}
                for w in ways[1:]:
                    st, nn = join(a, w, st)
                    for v, x, y in nn:
                        notes.setdefault(v, [])
                        notes[v] += [z for z in (x, y) if z not in notes[v] and z != v]
                s = st.copy()
                txt = "; ".join(f"{v}: {' | '.join(z)}" for v, z in notes.items() if z and (v not in BITS or livein[k] & BITS[v]) and "?" not in z and v != "L4" and not any("^ esp" in q for q in z))
            else:
                s, txt = S(), "(back edge only)"
            out(f"{a:x}:" + (f"   phi {txt}" if txt else ""))
            live = True
        o = i.operands
        if m == "push":
            v = load(o[0]) if o else "?"
            s.d += 4
            s.sl[s.d] = v
        elif m == "pop":
            v = s.sl.get(s.d, slot_name(s.d))
            s.d -= 4
            store(o[0], v)
        elif m in ("mov", "movzx", "movsx"):
            v = load(o[1])
            store(o[0], v)
        elif m == "lea":
            s.r[i.reg_name(o[0].reg)] = addr(o[1])
        elif m in ("add", "sub") and o[0].type == cx.X86_OP_REG and i.reg_name(o[0].reg) == "esp":
            s.d += o[1].imm if m == "sub" else -o[1].imm
        elif m == "and" and i.reg_name(o[0].reg) == "esp" if o and o[0].type == cx.X86_OP_REG else False:
            pass
        elif m in ("add", "sub", "and", "or", "xor", "shl", "shr", "sar", "imul", "inc", "dec", "neg", "not"):
            if m == "imul" and len(o) == 1:
                w = [s.r["eax"], load(o[0])]
                w.sort(key=lambda x: not re.fullmatch(r"-?\d+", x))
                s.r["edx"] = f"mulhi({w[1]},{int(w[0]) & 0xffffffff if re.fullmatch(r'-?[0-9]+', w[0]) else w[0]})"
                s.r["eax"] = "lo?"
                k += 1
                continue
            x = load(o[0]) if len(o) < 3 else load(o[1])
            y = load(o[-1]) if len(o) > 1 else "1"
            c = {"add": "+", "sub": "-", "and": "&", "or": "|", "xor": "^", "shl": "<<", "shr": ">>u", "sar": ">>", "imul": "*", "inc": "+", "dec": "-"}.get(m)
            num = re.fullmatch(r"-?\d+", y)
            qx, qy = times(x, 1), times(y, 1)
            if m == "xor" and x == y or m == "and" and y == "0":
                v = "0"
            elif m == "or" and y == "-1":
                v = "-1"
            elif m in ("neg", "not"):
                v = f"{'-' if m == 'neg' else '~'}({x})"
            elif m == "shl" and num:
                v = product(*times(x, 1 << int(y)))
            elif m == "imul" and num:
                v = product(*times(x, int(y))) if int(y) > 0 else f"({x} * {y})"
            elif m in ("add", "sub") and not num and qx[0] == qy[0] and qx[1] + (qy[1] if m == "add" else -qy[1]) > 0:
                v = product(qx[0], qx[1] + (qy[1] if m == "add" else -qy[1]))
            elif m == "sub" and qy[0] == f"({x} / {qy[1]})":
                v = f"({x} % {qy[1]})"
            elif m == "sar" and num and re.fullmatch(r"\(mulhi\((.*),(\d+)\) \+ \1\)", x):
                b, mg = re.fullmatch(r"\(mulhi\((.*),(\d+)\) \+ \1\)", x).groups()
                v = f"({b} / {round(2 ** (32 + int(y)) / int(mg))})"
            elif m == "sar" and x.startswith("mulhi(") and num:
                b, mg = re.fullmatch(r"mulhi\((.*),(\d+)\)", x).groups()
                mg = int(mg)
                v = f"({b} / {round(2 ** (32 + int(y)) / mg)})"
            elif m == "add" and re.fullmatch(re.escape(y) + r">>u31|\(" + re.escape(y) + r" >>u 31\)", x):
                v = y
            elif m == "add" and (q := re.fullmatch(r"\((.+) - \(\((.+) / (\d+)\) \* \3\)\)", x if y in x else y)) and q[2] == (y if y in x else x):
                v = f"({q[1]} + ({q[2]} % {q[3]}))"
            elif m in ("add", "inc") and num and "(" != x[:1]:
                v = plus(x, int(y))
            elif m in ("sub", "dec") and num:
                v = plus(x, -int(y))
            elif m == "shr" and re.fullmatch(r"rnd\d+raw", x) and y == "17":
                v = x[:-3]
            elif m == "and" and num and int(y) not in range(0, 256):
                v = f"({x} & {int(y) & 0xffffffff:#x})"
            elif m == "or" and num:
                v = f"({x} | {int(y) & 0xffffffff:#x})"
            else:
                v = f"({x} {c} {y})"
            store(o[0], v)
            flags = ("cmp" if m != "sub" else "cmp", v, "0") if m != "sub" else ("cmp", x, y)
        elif m in ("cmp", "test"):
            x, y = load(o[0]), load(o[1])
            if m == "test" and o[0].type == cx.X86_OP_REG and i.reg_name(o[0].reg) == "ah":
                flags = ("fp", fsw, o[1].imm)
            else:
                flags = ("cmp", x, y) if m == "cmp" else ("cmp", x, "0") if x == y else ("test", x, f"{int(y) & 0xffffffff:#x}" if re.fullmatch(r"-?\d+", y) else y)
        elif m == "cdq":
            pass
        elif m in ("idiv", "div"):
            x, y = s.r["eax"], load(o[0])
            u = "u" if m == "div" else ""
            s.r["eax"], s.r["edx"] = f"({x} /{u} {y})", f"({x} %{u} {y})"
        elif m == "call":
            if o[0].type != cx.X86_OP_IMM:
                spill(lambda x: "[" in x or x.startswith("a."))
                n["r"] += 1
                W(f"r{n['r']} = call {load(o[0])}({', '.join(s.sl.get(s.d - 4 * j, '?') for j in range(4))} ..)")
                s.r["eax"] = f"r{n['r']}"
                k += 1
                continue
            t = o[0].imm
            f = ABI.get(t, {"args": {}, "nstk": 0, "pops": 0, "st_in": 0, "st_out": 0})
            nm = EXTERN.get(t) or E.name(t)
            if t == 0x5456da:                                        # _CIatan2(st1, st0)
                y, x = s.st[-2:] if len(s.st) > 1 else ("?", "?")
                s.st = s.st[:-2] + [f"atan2({y}, {x})"]
                k += 1
                continue
            places = [p for p in (E.ROWS[t][1] if t in E.ROWS and E.ROWS[t][1] else []) if p != "-"] or list(f["args"]) + [f"s{j}" for j in range(f["nstk"])]
            args = []
            for p in places:
                v = s.sl.get(s.d - 4 * int(p[1:]), "?") if re.fullmatch(r"s\d+", p) else s.st[-1] if p.startswith("st") and s.st else s.r.get(p, p)
                q = re.fullmatch(r"&L(-?[0-9a-f]+)", v)
                if q:
                    d = int(q[1], 16)
                    c = []
                    while d - 4 * len(c) in s.sl and len(c) < 4 and d - 4 * len(c) > s.d - 0:
                        c.append(s.sl[d - 4 * len(c)])
                    if not c and d in s.sl:
                        c = [s.sl[d - 4 * j] for j in range(3) if d - 4 * j in s.sl]
                    v += "{" + ", ".join(c[:3]) + "}" if c else ""
                args.append(v)
            for _ in range(f["st_in"]):
                if s.st:
                    s.st.pop()
            for r in ("eax", "ecx", "edx"):
                s.r[r] = r + "?"
            if nm not in ("ang_delta", "input_fcos", "input_fsin", "random_u32", "random_range", "actor_sqrt", "vec3_length", "vec3_normalize", "cookie", "ai_probe"):
                spill(lambda x: "[" in x and not x.startswith("a+") or x.startswith("a.") or " a." in x or "(a." in x)
            for v in args:                                           # out-pointers: what a call may have written is no longer known
                q = re.match(r"&L(-?[0-9a-f]+)", v)
                if q and nm in ("ray_init", "ray_cast_a", "ray_cast_c", "vec3_normalize"):
                    for j in range(3 if nm == "vec3_normalize" else 0x24):
                        s.sl.pop(int(q[1], 16) - 4 * j, None)
            n["r"] += 1
            if f["st_out"]:
                W(f"f{n['r']} = {nm}({', '.join(args)})")
                s.st.append(f"f{n['r']}")
                for r in ("eax", "ecx", "edx"):
                    s.r[r] = r + "?"
            elif nm == "random_u32":
                W(f"rnd{n['r']} = random_u15()")
                s.r["eax"] = f"rnd{n['r']}raw"
            elif nm != "cookie":
                res = "out" in f and "eax" in f["out"]
                W((f"r{n['r']} = " if res else "") + f"{nm}({', '.join(args)})")
                if res:
                    s.r["eax"] = f"r{n['r']}"
            s.d -= f["pops"]
        elif m == "ret":
            W("return" + (f" st0 = {s.st[-1]}" if s.st else ""))
            live = False
        elif m.startswith("rep movs"):
            W(f"memcpy({s.r['edi']}, {s.r['esi']}, 4*{s.r['ecx']})")
            s.r["ecx"] = "0"
        elif m == "jmp":
            if a in table:
                W(f"switch: " + ", ".join(f"{j}->{v:x}" for j, v in enumerate(table[a])) + f"   on {addr(o[0]).rsplit('+0x', 1)[0]}")
                for v in set(table[a]):
                    goto(v, s)
            elif imm(i):
                if o[0].imm in at and at[o[0].imm] == k + 1:
                    pass
                W(f"goto {o[0].imm:x}")
                goto(o[0].imm, s)
            live = False
        elif isj(i):
            kind, x, y = flags
            t = o[0].imm
            if kind == "fp":
                q = {(0x41, "jne"): "!({} > {})", (0x41, "je"): "{} > {}", (5, "jp"): "!({} < {})", (5, "jnp"): "{} < {}", (0x44, "jp"): "!({} == {})", (0x44, "jnp"): "{} == {}", (1, "je"): "{} >= {}",
                     (1, "jne"): "!({} >= {})", (0x41, "jp"): "({} > {} or NaN)"}.get((y, m), f"?? test ah,{y:#x} {m} {{}} {{}}")
                c = q.format(*x) if isinstance(x, tuple) else f"?? {x}"
            elif kind == "test":
                c = {"je": f"!({x} & {y})", "jne": f"({x} & {y})"}.get(m, f"{m} test {x},{y}")
            else:
                q = re.fullmatch(r"\((.+) - (\d+)\)", x) if m in ("je", "jne") and re.fullmatch(r"-?\d+", y) else None
                if q and q[1].count("(") == q[1].count(")"):
                    x, y = q[1], str(int(y) + int(q[2]))
                c = f"{x} " + {"je": "==", "jne": "!=", "jl": "<", "jle": "<=", "jg": ">", "jge": ">=", "jb": "<u", "jbe": "<=u", "ja": ">u", "jae": ">=u", "js": "< 0 of", "jns": ">= 0 of"}.get(m, m) + f" {y}"
            nx = ins[k + 1]
            if m == "jns" and nx.mnemonic == "dec" and x.endswith(" & 0x80000001)") and ins[k + 3].mnemonic == "inc":
                r = SUB.get(i.reg_name(nx.operands[0].reg), i.reg_name(nx.operands[0].reg))
                s.r[r] = f"({x[1:-14]} % 2)"
                k += 4
                continue
            if m in ("jge", "jns") and nx.mnemonic == "fadd" and nx.address + nx.size == t and s.st and nx.operands[0].type == cx.X86_OP_MEM and E.peek(nx.operands[0].mem.disp & 0xffffffff, 4) == struct.pack("<f", 4294967296.0):
                s.st[-1] = f"u32({s.st[-1]})"
                k += 2
                continue
            W(f"if {c} goto {t:x}")
            goto(t, s)
        elif m[0] == "f":
            F_ = s.st
            idx = lambda op: -1 - (op.reg - cx.X86_REG_ST0)
            if m in ("fld", "fild"):
                F_.append(F_[idx(o[0])] if o[0].type == cx.X86_OP_REG and len(F_) >= -idx(o[0]) else load(o[0], True) if o[0].type == cx.X86_OP_MEM else "?")
            elif m in ("fldz", "fld1", "fldpi"):
                F_.append({"fldz": "0.0", "fld1": "1.0", "fldpi": "pi"}[m])
            elif m in ("fst", "fstp", "fistp"):
                v = F_[-1] if F_ else "ST?"
                if o[0].type == cx.X86_OP_REG:
                    if len(F_) >= -idx(o[0]):
                        F_[idx(o[0])] = v
                else:
                    store(o[0], v)
                if m != "fst" and F_:
                    F_.pop()
            elif m == "fxch":
                j = idx(o[-1]) if o else -2
                if len(F_) >= -j:
                    F_[-1], F_[j] = F_[j], F_[-1]
            elif m in ("fchs", "fabs"):
                F_[-1:] = [f"-({F_[-1]})" if m == "fchs" else f"abs({F_[-1]})"] if F_ else []
            elif m.startswith(("fcom", "fucom")):
                y = (F_[-2] if len(F_) > 1 else "ST1?") if not o else F_[idx(o[-1])] if o[-1].type == cx.X86_OP_REG and len(F_) >= -idx(o[-1]) else load(o[-1], True)
                cmp_ = (F_[-1] if F_ else "ST?", y)
                for _ in range(2 if m.endswith("pp") else 1 if m.endswith("p") else 0):
                    if F_:
                        F_.pop()
            elif m in ("fnstsw", "fstsw"):
                s.r["eax"], fsw = "ah?", cmp_
            elif m[1:4] in ("add", "sub", "mul", "div") or m[1:5] in ("iadd", "isub", "imul", "idiv"):
                base = m.lstrip("f").lstrip("i")
                op, rev, pop = {"add": "+", "sub": "-", "mul": "*", "div": "/"}[base[:3]], "r" in base[3:], base.endswith("p")
                if not o or o[0].type == cx.X86_OP_REG:
                    regs = [idx(x) for x in o if x.type == cx.X86_OP_REG]
                    if pop:
                        dst, src = (regs[0] if regs and regs[0] != -1 else -2), -1
                    elif len(regs) == 2:
                        dst, src = regs
                    else:
                        dst, src = -1, regs[0]
                    if len(F_) >= max(-dst, -src):
                        x, y = F_[dst], F_[src]
                        F_[dst] = f"({y} {op} {x})" if rev else f"({x} {op} {y})"
                    if pop and F_:
                        F_.pop()
                else:
                    y = load(o[0], True)
                    x = F_[-1] if F_ else "ST?"
                    F_[-1:] = [f"({y} {op} {x})" if rev else f"({x} {op} {y})"]
            else:
                W(f"{m} {i.op_str}")
        elif m in ("nop", "int3", "leave"):
            pass
        elif m.startswith("set"):
            store(o[0], f"({flags[1]} {m[3:]} {flags[2]})")
        else:
            W(f"?? {m} {i.op_str}")
        k += 1


if __name__ == "__main__":
    for v in sys.argv[1:]:
        va = int(v, 16)
        print(f"== {va:#x} {E.name(va)}  {E.SIZE[va]} B")
        run(va)
