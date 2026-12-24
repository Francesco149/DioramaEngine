#!/usr/bin/env python3
r"""rd — drive retail Ys VI live, at savestate speed, and turn what you did into a verified trace.

One command per call; the run directory is the state. Behind a run sits a LIVE rhost process (retail on the headless
devices, `rhost --headless --serve`): it steps frames on demand, reads memory, takes in-process savestates and runs the
exploration search. That process is only a cache — a run is its MOVIE (every key level since boot); a dead session is
rebuilt by replaying it.

    rd new R --from fresh | SCENARIO[@F] | RUN[:CK|@F] | end:SCENARIO | save:DIGEST   [--force]
    rd play R "Z . Z*3 .*30 R*40 ent"  [--until EXPR] [--avoid EXPR] [--watch EXPR,..] [--every N] [--max N]
    rd tap R "ent" [--n 40] [--gap 8] [--until EXPR] [--avoid EXPR] [--max N]  press, release, repeat (--until: ≤ 3000 frames)
    rd walk R X Z [--n 600] [--tol 0.5] [--no-cam] [--stall N] [--sidestep]  the arrows toward (X, Z), in the camera's frame;
                                                                              a stall (no progress for N frames) is reported
    rd load-slot R N [--no-load]                                              load save No.N from the title, checked steps
    rd save-slot R N [--overwrite] [--no-save] [--keep-open]                  save to No.N at a monument, checked + verified
    rd collect R [--max N] [--radius U] [--ids I,J]                           walk over the floor drops, nearest first
    rd text R [--raw]                                                         the talk window (speaker, line) + dialog rows
    rd status R | rd eval R EXPR.. [--at CK | --at-frame F]
    rd ram R list | read VA [N] | dwords VA [N] | str VA [N] [--text] [--at CK | --at-frame F] | define NAME .. [--note TEXT]
              | mark | diff
    rd scan R --from F [--to T] --watch EXPR,.. [--every N] [--changes] [--where EXPR] [--at-run RUN] [--fresh]
    rd ck R save NAME | load NAME | list | drop NAME        rd undo R        rd rewind R --to F --yes
    rd search R --goal EXPR [--avoid EXPR] [--cell TUPLE] [--actions SPEC ..] [--score EXPR] [--hold N] [--settle N] [--apply|--apply-best [--min-score X]] [-j N]
              [--no-shorten] [--shorten-time S]       (--apply / --apply-best shorten the path first: loops and stray actions cut)
    rd map R [--radius U] [--level Y] [--png]  the walk map (room collision, exits, chests, actors, live GoMeshes)
              | rd map R names|exits|actors|dialog|drops
    rd look R [--at F,F..]      rd strip R --from F --to F [--every N]    pictures: a real-device replay (Windows queue)
    rd verify R [--real]        rd check R TASK.md      rd lint TASK.md --on RUN..
    rd endsave R                the FALCOM\ys6_win tree (saves) this run's session holds → save:DIGEST for the next run
    rd file R NAME [--force]    tests/scenarios/NAME/trace.jsonl (then: rhost.py corpus --only NAME --bless / hybrid)
    rd stop R | rd ls | rd wait JOB

Every command runs detached and no call blocks longer than $RD_CALL_BUDGET (default 110 s: an agent's prompt cache
lives ~5 min): past it rd prints `PENDING … rd wait JOB` and exits 75; the command keeps going (tools/job.py).

Hosts (RD_HOST, fixed per run at `rd new`): farm (default) | win (only when asked for: RD_HOST=win or RHOST_TARGET=win; ssh $RHOST_WIN, default win-wifi; sessions WMI-started in
session 0) | wine (local, exploration only: wine's D3DX / glyphs differ from Windows). Method and the full reference:
tools/drive/README.md; the one-page card for a driving agent: tools/drive/DRIVER.md.
"""
import argparse
import ast
import fcntl
import hashlib
import json
import math
import os
import re
import shlex
import shutil
import signal
import socket
import struct
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))


def _edition(argv):
    """dx9 | ysf: --ed X (rd new), the named run's own (meta.json "ed"), DE_ED; settled before rhost.py is imported (it keys its
    exe, profile folder and scenarios on DE_ED)"""
    for i, x in enumerate(argv):
        if x == "--ed" and i + 1 < len(argv):
            return argv[i + 1]
        if x.startswith("--ed="):
            return x[5:]
    base = os.environ.get("RD_RUNS", os.path.join(os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine"), "drive", "runs"))
    def run_meta(name):
        return os.path.join(base, name, "meta.json") if re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]*", name) else ""
    mp = run_meta(argv[1]) if len(argv) > 1 else ""
    if mp and argv[0] != "new" and os.path.exists(mp):
        return json.load(open(mp)).get("ed", "dx9")
    if argv[:1] == ["new"]:   # --from RUN[:CK|@F]: the edition of the run it forks
        src = next((x[7:] for x in argv if x.startswith("--from=")), None)
        src = argv[argv.index("--from") + 1] if src is None and "--from" in argv[:-1] else src
        mp = run_meta(re.split(r"[:@]", src or "")[0])
        if mp and os.path.exists(mp):
            return json.load(open(mp)).get("ed", "dx9")
    return os.environ.get("DE_ED") or ("ysf" if argv[:1] == ["gate"] else "dx9")   # (gate: Felghana's, on the farm)


ED = _edition(sys.argv[1:]) if __name__ == "__main__" else os.environ.get("DE_ED") or "dx9"
if ED not in ("dx9", "ysf"):
    raise SystemExit(f"--ed {ED!r}: dx9 (Ys VI) | ysf (Felghana)")
os.environ["DE_ED"] = ED
if "RHOST_WIN" not in os.environ:
    os.environ["RHOST_WIN"] = "win-wifi"                       # rd's default box until `win` is the wired name again
import rhost as RH  # noqa: E402
sys.path.insert(0, os.path.join(ROOT, "tools"))
import job as JOB  # noqa: E402

EPHE = RH.EPHE
DRIVE = os.path.join(EPHE, "drive")
RUNS = os.environ.get("RD_RUNS", os.path.join(DRIVE, "runs"))
WINE_SESS = os.path.join(DRIVE, "sessions")                     # wine sessions' rhost run dirs (+ local replays)
BIN = os.path.join(DRIVE, "bin")                                # content-addressed snapshots of build/rhost/rhost.exe
WINE_PREFIX = os.environ.get("RD_WINEPREFIX", os.path.join(EPHE, "prefix"))
GAME_LOCAL = RH.GAME_LOCAL
VARS = os.path.join(HERE, "vars-ysf.json" if ED == "ysf" else "vars.json")
EXE = os.path.join(ROOT, "build", "rhost-ysf" if ED == "ysf" else "rhost", "rhost.exe")
SCEN_SAVES = os.path.join(RH.SCEN, "_saves")
WIN_SESS = f"{RH.WROOT}\\runs\\drive"
WIN_GAME = f"{RH.WROOT}\\game\\{ED}"
RD_HOST = os.environ.get("RD_HOST", "win" if ED != "ysf" and os.environ.get("RHOST_TARGET") == "win" else "farm")
HOSTS = ("win", "wine", "farm")
FARM_MAX_SESSIONS = int(os.environ.get("RD_FARM_MAX_SESSIONS", "6"))
FARM_SESS_GB = int(os.environ.get("RD_FARM_SESS_GB", "5"))   # one session's memory cap (a 32-bit process: savestates included)
SAVE_FILE = RH.PROFILE.split("_")[0] + "_%02d.nacci"         # ys6_NN | ysf_NN

# retail's addresses, per edition: Ys VI's are read from the port's headers; Felghana's come through the crosswalk
# ($DIORAMA_EPHE/xgame/data-ysf-dx9.tsv), confirmed live where docs/game-ysf/state.md says so
VA = {"dx9": dict(maps=0x578bfc, entries=0x57980c, pools=0x559d38, kinds=0x578bf0, players=0x578a80, item_names=0x57dc08, yaw=0x5da660,
                  view_dir=0x5da674, busy=0x5a1d38, saveinfo=0x572e48, mt=0x5e6a9c),
      "ysf": dict(maps=0x59475c, entries=0x5c410c, pools=0x58eb40, kinds=0x594750, players=0x5945dc, item_names=0x5c8a08, yaw=0x5b6324,
                  view_dir=0x601460, busy=0x5948a0, saveinfo=0, mt=0x601abc)}[ED]
WIN_MAX_SESSIONS = int(os.environ.get("RD_WIN_MAX_SESSIONS", "8"))
CK_RETAKE = int(os.environ.get("RD_CK_RETAKE", "16"))   # a fresh session re-takes the savestates of the last N checkpoints
AUTO_EVERY = int(os.environ.get("RD_AUTO_EVERY", "1000"))  # an automatic savestate at a command's end when the last one is
AUTO_KEEP = int(os.environ.get("RD_AUTO_KEEP", "12"))      # this many frames back (0: off); the newest N kept — `eval --at` /
                                                           # `scan` restore the nearest one instead of a boot replay


def winpath(p):
    """a local path as wine sees it (Z: = /)"""
    return "Z:" + os.path.abspath(p).replace("/", "\\")


# ------------------------------------------------------------------ keys / input specs
# bit → DirectInput scancode: the SAME table as tools/rhost/rh_serve.c KEYMAP (a movie's masks are these bits)
KEYS = [("U", 0xc8), ("D", 0xd0), ("L", 0xcb), ("R", 0xcd), ("Z", 0x2c), ("X", 0x2d), ("C", 0x2e), ("V", 0x2f),
        ("sp", 0x39), ("sh", 0x2a), ("s", 0x1f), ("d", 0x20), ("1", 0x02), ("2", 0x03), ("3", 0x04),
        ("esc", 0x01), ("ent", 0x1c), ("bk", 0x0e), ("q", 0x10), ("w", 0x11), ("e", 0x12), ("a", 0x1e),
        ("f1", 0x3b), ("f2", 0x3c), ("f3", 0x3d), ("f4", 0x3e), ("tab", 0x0f), ("grv", 0x29), ("alt", 0x38),
        ("rctl", 0x9d), ("nent", 0x9c), ("lctl", 0x1d)]
BTN = {k: 1 << i for i, (k, _) in enumerate(KEYS)}             # name → mask bit
LETTERS = "UDLRZXCV"                                            # one-letter keys: combine as RZ, UX, ...
NAMED = [k for k, _ in KEYS if k not in LETTERS]
DIK_OF = {1 << i: dik for i, (_, dik) in enumerate(KEYS)}
BIT_OF_DIK = {dik: 1 << i for i, (_, dik) in enumerate(KEYS)}
assert len(KEYS) == 32


def mask_name(m):
    if not m:
        return "."
    letters = "".join(k for k in LETTERS if m & BTN[k])
    longs = [k for k in NAMED if m & BTN[k]]
    return "+".join(([letters] if letters else []) + longs)


def mask_keys(m):
    """mask → sorted DIK list (a trace line's "keys")"""
    return sorted(DIK_OF[b] for b in DIK_OF if m & b)


def keys_mask(keys):
    """DIK list → mask (a key outside KEYS: SystemExit — the movie could not hold it)"""
    m = 0
    for k in keys:
        if k not in BIT_OF_DIK:
            raise SystemExit(f"key 0x{k:02x} is not in the rd key table (tools/drive/drive.py KEYS = rh_serve.c KEYMAP)")
        m |= BIT_OF_DIK[k]
    return m


def parse_token(t):
    """one token → [(mask, n)]: Z  RZ*8  .*30  ent  R+ent  f1  sh+U*20  0x30*4"""
    m = re.fullmatch(r"([A-Za-z0-9.+]*?)(?:\*(\d+))?", t)
    if not m or not m.group(1):
        raise SystemExit(f"bad input token {t!r} (e.g. Z  RZ*8  .*30  ent  R+ent  sh+U*20  0x30*4)")
    body, n = m.group(1), int(m.group(2) or 1)
    if body.lower().startswith("0x"):
        return [(int(body, 16), n)]
    if body == ".":
        return [(0, n)]
    mask = 0
    for part in body.split("+"):
        if part in NAMED:
            mask |= BTN[part]
        elif part and all(ch in LETTERS for ch in part):
            for ch in part:
                mask |= BTN[ch]
        else:
            raise SystemExit(f"bad key {part!r} in {t!r} (letters {' '.join(LETTERS)} combine: RZ; named: "
                             f"{' '.join(NAMED)}; join with +: R+ent; . = none)")
    return [(mask, n)]


def parse_spec(spec):
    """"Z . (Z .*7)x12 R*40" → [(mask, n)]; {EXPR}*N → (("expr", EXPR), n)"""
    spec = spec.strip().strip("\"'`").strip()
    out, i = [], 0
    while i < len(spec):
        if spec[i].isspace():
            i += 1
        elif spec[i] == "{":                    # {EXPR}*N: the mask is the expression's value, read before each tick
            j = spec.find("}", i)
            if j < 0:
                raise SystemExit("unclosed { in the input spec: {pad(dx, dy) | Z}*12")
            m = re.match(r"\*(\d+)", spec[j + 1:])
            out.append((("expr", spec[i + 1:j]), int(m.group(1)) if m else 1))
            i = j + 1 + (m.end() if m else 0)
        elif spec[i] == "(":
            j, depth, brace = i, 0, 0            # the group's own ")": nested groups and {EXPR} parentheses skipped
            while j < len(spec):
                ch = spec[j]
                brace += (ch == "{") - (ch == "}")
                if not brace:
                    depth += (ch == "(") - (ch == ")")
                    if depth == 0:
                        break
                j += 1
            if j >= len(spec):
                raise SystemExit("unclosed ( in the input spec")
            m = re.match(r"x(\d+)", spec[j + 1:])
            if not m:
                raise SystemExit("a group needs a repeat count: (Z .*7)x12")
            out += parse_spec(spec[i + 1:j]) * int(m.group(1))
            i = j + 1 + m.end()
        else:
            j = i
            while j < len(spec) and not spec[j].isspace() and spec[j] != "(":
                j += 1
            out += parse_token(spec[i:j])
            i = j
    return out


def spec_to_run(items, prog=None):
    """[(mask, n)] → (segments "m:n,m:n", total); prog(expr) → program id, for {EXPR} masks"""
    segs, t = [], 0
    for mask, n in items:
        if n <= 0:
            continue
        if segs and segs[-1][0] == mask:
            segs[-1][1] += n
        else:
            segs.append([mask, n])
        t += n

    def one(m):
        if isinstance(m, tuple):
            if prog is None:
                raise SystemExit("{EXPR} masks need a live session (play / tap / search actions)")
            return f"p{prog(m[1])}"
        return f"{m:x}"
    return ",".join(f"{one(m)}:{n}" for m, n in segs), t


def segs_to_spec(path):
    """server path "10:2,0:8" → "Z*2 .*8\""""
    out = []
    for s in filter(None, path.split(",")):
        m, n = s.split(":")
        out.append(mask_name(int(m, 16)) + (f"*{n}" if n != "1" else ""))
    return " ".join(out)


# ------------------------------------------------------------------ expressions → postfix programs
# rh_serve.c limits: a command line is split into at most 600 tokens (`prog ID` + 598: a longer program is cut
# SILENTLY), the VM stack holds 64 values, NPROG 256 program ids (the client wraps its ids at 250), `eval` takes
# 64 ids, `run s=` 32, a command line 64 KiB.
MAX_PROG_TOKENS = 598
MAX_STACK = 64
EVAL_CHUNK = 48
MAX_SAMPLED = 32
MAX_LINE = 60000

_ARITY = {"r8": 1, "r16": 1, "r32": 1, "s8": 1, "s16": 1, "s32": 1, "f32": 1, "f64": 1, "~": 1, "not": 1, "neg": 1, "abs": 1,
          "sqrt": 1, "sin": 1, "cos": 1, "sel": 3, "frame": 0, "rng": 0}
_BINARY = {"+", "-", "*", "/", "//", "%", "&", "|", "^", "<<", ">>", "<", "<=", ">", ">=", "==", "!=", "and", "or", "min", "max",
           "atan2", "hypot", "pow"}


def stack_depth(tokens):
    sp = hi = 0
    for t in tokens:
        if t in _BINARY:
            sp -= 1
        elif t in _ARITY:
            sp += 1 - _ARITY[t]
        else:
            sp += 1
        hi = max(hi, sp)
    return hi


def prog_check(tokens, what="expression"):
    if len(tokens) > MAX_PROG_TOKENS:
        raise SystemExit(f"{what}: {len(tokens)} postfix tokens > {MAX_PROG_TOKENS} (the live server's limit). Values read by "
                         "eval / --watch / scan may be sums of programs (a top-level `+`, sum(..)); a stop condition "
                         "(--until, --avoid, --goal, --score, a task step) is one program: narrow it")
    if stack_depth(tokens) > MAX_STACK:
        raise SystemExit(f"{what}: needs a stack of {stack_depth(tokens)} values > {MAX_STACK}: nest less")
    return tokens


def split_top(s, sep=","):
    """"a, hypot(b, c), (d, e)" → ["a", "hypot(b, c)", "(d, e)"]"""
    out, depth, cur = [], 0, []
    for ch in s or "":
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        if ch == sep and depth == 0:
            out.append("".join(cur)); cur = []
        else:
            cur.append(ch)
    out.append("".join(cur))
    return [x.strip() for x in out if x.strip()]


TYPES = {"u8": "r8", "s8": "s8", "u16": "r16", "s16": "s16", "u32": "r32", "s32": "s32", "i32": "s32", "f32": "f32", "f64": "f64"}
BINOP = {ast.Add: "+", ast.Sub: "-", ast.Mult: "*", ast.Div: "/", ast.FloorDiv: "//", ast.Mod: "%", ast.BitAnd: "&",
         ast.BitOr: "|", ast.BitXor: "^", ast.LShift: "<<", ast.RShift: ">>"}
CMPOP = {ast.Lt: "<", ast.LtE: "<=", ast.Gt: ">", ast.GtE: ">=", ast.Eq: "==", ast.NotEq: "!="}


class Vars:
    """named state: tools/drive/vars.json (shared, committed) + <run>/vars.json (the run's own)"""

    def __init__(self, run_dir=None, also=()):
        self.exact = True   # 16-bit-halves + / − (_exact_add) — off once the run's server is known to compute at 53 bits
        self.split = True   # integer values read back as 16-bit halves (split_parts) — off once the server PRINTS exactly
        self.defs, self.local_path = {}, run_dir and os.path.join(run_dir, "vars.json")
        self._env = []      # pool builtins' bindings: [{"o": tokens}] (innermost last)
        for p in [VARS] + [os.path.join(d, "vars.json") for d in also] + [self.local_path]:
            if p and os.path.exists(p):
                self.defs.update({k: v for k, v in json.load(open(p)).items() if not k.startswith("_") or k == "_cell"})

    def define(self, name, d, shared=False):
        p = VARS if shared else self.local_path
        cur = json.load(open(p)) if os.path.exists(p) else {}
        cur[name] = d
        json.dump(cur, open(p + ".tmp", "w"), indent=1)
        os.replace(p + ".tmp", p)
        self.defs[name] = d

    def compile(self, expr, depth=0):
        try:
            tree = ast.parse(expr.strip(), mode="eval").body
        except SyntaxError as e:
            raise SystemExit(f"bad expression {expr!r}: {e.msg}")
        return self._c(tree, depth, expr)

    @staticmethod
    def _const(n):
        """the value of a constant subtree (numbers, + - * // % & | ^ << >> and unary −, ~ over them), else None"""
        if isinstance(n, ast.Constant) and isinstance(n.value, (int, float)) and not isinstance(n.value, bool):
            return n.value
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, (ast.USub, ast.UAdd, ast.Invert)):
            v = Vars._const(n.operand)
            if v is None or (isinstance(n.op, ast.Invert) and not isinstance(v, int)):
                return None
            return -v if isinstance(n.op, ast.USub) else v if isinstance(n.op, ast.UAdd) else ~v
        if isinstance(n, ast.BinOp) and isinstance(n.op, (ast.Add, ast.Sub, ast.Mult, ast.FloorDiv, ast.Mod, ast.BitAnd, ast.BitOr,
                                                         ast.BitXor, ast.LShift, ast.RShift)):
            a, b = Vars._const(n.left), Vars._const(n.right)
            if a is None or b is None:
                return None
            if not isinstance(n.op, (ast.Add, ast.Sub, ast.Mult)) and not (isinstance(a, int) and isinstance(b, int)):
                return None
            try:
                return {ast.Add: lambda: a + b, ast.Sub: lambda: a - b, ast.Mult: lambda: a * b, ast.FloorDiv: lambda: a // b,
                        ast.Mod: lambda: a % b, ast.BitAnd: lambda: a & b, ast.BitOr: lambda: a | b, ast.BitXor: lambda: a ^ b,
                        ast.LShift: lambda: a << b, ast.RShift: lambda: a >> b}[type(n.op)]()
            except (ZeroDivisionError, ValueError):
                return None
        return None

    def _c(self, n, depth, src):
        c = lambda x: self._c(x, depth, src)  # noqa: E731
        if not isinstance(n, ast.Constant):
            k = self._const(n)
            if k is not None:
                return [repr(float(k))] if isinstance(k, float) else self._int_tok(int(k))
        if isinstance(n, ast.Constant) and isinstance(n.value, (int, float, bool)):
            return [repr(float(n.value))] if isinstance(n.value, float) else self._int_tok(int(n.value))
        if isinstance(n, ast.Name):
            for env in reversed(self._env):
                if n.id in env:
                    return list(env[n.id])
            if n.id in ("frame", "rng"):
                return [n.id]
            if n.id == "pi" and "pi" not in self.defs:
                return [repr(math.pi)]
            if n.id not in self.defs and n.id.isupper() and all(ch in LETTERS for ch in n.id):
                return [str(sum({BTN[ch] for ch in n.id}))]         # a key mask: Z, UR, RZ
            if n.id not in self.defs:
                raise SystemExit(f"unknown name {n.id!r} in {src!r} — `rd ram R list`, or define it (`rd ram R define`)")
            if depth > 12:
                raise SystemExit(f"variable definitions recurse at {n.id!r}")
            d = self.defs[n.id]
            if "expr" in d:
                return self.compile(d["expr"], depth + 1)
            return self._int_tok(int(str(d["addr"]), 16)) + [TYPES[d.get("type", "s32")]]
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name):
            f = n.func.id
            if f in TYPES and len(n.args) == 1:
                return c(n.args[0]) + [TYPES[f]]
            if f in ("min", "max") and len(n.args) >= 2:
                out = c(n.args[0])
                for a in n.args[1:]:
                    out += c(a) + [f]
                return out
            if f == "sum":
                return self._fold([c(e) for e in self._sum_args(n, src)])
            if f == "abs" and len(n.args) == 1:
                return c(n.args[0]) + ["abs"]
            if f == "int" and len(n.args) == 1:
                return c(n.args[0]) + ["1", "//"]
            if f in ("sqrt", "sin", "cos") and len(n.args) == 1:
                return c(n.args[0]) + [f]
            if f in ("atan2", "hypot", "pow") and len(n.args) == 2:
                return c(n.args[0]) + c(n.args[1]) + [f]
            if f == "key" and n.args and all(isinstance(x, ast.Constant) and isinstance(x.value, str) for x in n.args):
                m = 0
                for x in n.args:
                    m |= parse_token(x.value)[0][0]
                return [str(m)]
            if f in ("toward", "pad"):
                return self._steer(n, f, depth, src)
            if f in self.POOL_FNS:
                return self._pool(n, f, depth, src)
            raise SystemExit(f"unknown function {f}() in {src!r} (u8 s8 u16 s16 u32 s32 f32 f64 min max abs int sqrt sin cos atan2 "
                             "hypot pow key toward pad sum count any total first last nearest)")
        if isinstance(n, ast.BinOp) and isinstance(n.op, (ast.Add, ast.Sub)) and self._is_int(n.left, depth) and self._is_int(n.right, depth):
            if not self.exact:
                return c(n.left) + c(n.right) + ["+" if isinstance(n.op, ast.Add) else "-"]
            return self._exact_add(c(n.left), c(n.right), "+" if isinstance(n.op, ast.Add) else "-")
        if isinstance(n, ast.BinOp) and isinstance(n.op, ast.Pow):
            return c(n.left) + c(n.right) + ["pow"]
        if isinstance(n, ast.BinOp) and type(n.op) in BINOP:
            return c(n.left) + c(n.right) + [BINOP[type(n.op)]]
        if isinstance(n, ast.UnaryOp):
            if isinstance(n.op, ast.USub):
                return c(n.operand) + ["neg"]
            if isinstance(n.op, ast.Not):
                return c(n.operand) + ["not"]
            if isinstance(n.op, ast.Invert):
                return c(n.operand) + ["~"]
            if isinstance(n.op, ast.UAdd):
                return c(n.operand)
        if isinstance(n, ast.BoolOp):
            out = c(n.values[0])
            for v in n.values[1:]:
                out += c(v) + ["and" if isinstance(n.op, ast.And) else "or"]
            return out
        if isinstance(n, ast.IfExp):
            b, e = self._const(n.body), self._const(n.orelse)
            if self._is_bool(n.test) and (b, e) in ((1, 0), (0, 1)):   # `1 if C else 0` = C (a comparison is 0 / 1): 3 tokens less
                return c(n.test) + ([] if b == 1 else ["not"])
            return c(n.test) + c(n.body) + c(n.orelse) + ["sel"]
        if isinstance(n, ast.Compare):
            out, left = None, n.left
            for op, right in zip(n.ops, n.comparators):
                if isinstance(op, (ast.In, ast.NotIn)):
                    if not isinstance(right, (ast.Tuple, ast.List)) or not right.elts:
                        raise SystemExit(f"`in` needs a tuple of values in {src!r}")
                    one = None
                    for e in right.elts:
                        t = c(left) + c(e) + ["=="]
                        one = t if one is None else one + t + ["or"]
                    if isinstance(op, ast.NotIn):
                        one += ["not"]
                elif type(op) in CMPOP:
                    one = c(left) + c(right) + [CMPOP[type(op)]]
                else:
                    raise SystemExit(f"unsupported comparison in {src!r}")
                out = one if out is None else out + one + ["and"]
                left = right
            return out
        raise SystemExit(f"unsupported syntax in {src!r}: {ast.dump(n)[:80]}")

    def _steer(self, n, f, depth, src):
        """toward(dx[, dead][, cam=1]) / pad(dx, dy[, cam=1]): the arrows that move the player along the WORLD vector
        (dx, −dy) — dx = +x (px), dy = −z (pz: D lowers pz on an unturned camera). The game moves along the input's screen
        angle minus the view yaw (0x5da660, gplstate.c pl_state: heading = ang − yaw), so the vector is turned by +yaw into
        screen axes first (as `rd walk` does), the yaw re-read on every evaluation: on map 35 (yaw ≈ π) the old forms walked
        backwards. cam=0: the old screen-axis forms (R = +dx, D = +dy, whatever the camera does).
        Compiled through the screen angle [rdfix4]: atan2(dy, dx) − yaw (the turn is a rotation: one atan2, each argument
        ONCE) → the octant round(φ / 45°) mod 8 → the arrows from a packed table (PAD_LUT). The old form (an 8-way pick by
        |x| > tan 22.5° · |y|, every argument 6 times) cost ~210 tokens for pad(X - px, pz - Z) and blew the 598-token limit
        with any pool expression inside (`pad(f32(gsura+0x50) - px, pz - f32(gsura+0x58))`: 751); now ~30 / ~100. The two
        agree except on an octant's exact boundary. A zero vector gives no arrows as before while both arguments together
        are ≤ 80 tokens (the guard repeats them); a longer pad drops the guard (a zero vector then reads as angle 0)."""
        kw = {k.arg: k.value for k in n.keywords}
        if set(kw) - {"cam"} or (f == "toward" and len(n.args) not in (1, 2)) or (f == "pad" and len(n.args) != 2):
            raise SystemExit(f"{f}() takes {'(dx[, dead][, cam=0|1])' if f == 'toward' else '(dx, dy[, cam=0|1])'} in {src!r}")
        cam = self._const(kw["cam"]) if "cam" in kw else 1
        if cam not in (0, 1):
            raise SystemExit(f"{f}(…, cam=0|1): a constant, in {src!r}")
        c = lambda x: self._c(x, depth, src)  # noqa: E731
        yaw = self._int_tok(VIEW_YAW) + ["f32"]
        if f == "toward":
            x = c(n.args[0])
            dead = c(n.args[1]) if len(n.args) == 2 else ["0"]
            if not cam:   # the arrow along dx (R = +dx); (dx, dead): 0 within ±dead
                return x + dead + [">", str(BTN["R"])] + x + dead + ["neg", "<", str(BTN["L"]), "0", "sel", "sel"]
            # world +x turned into the camera's frame: the angle atan2(0, dx) − yaw (0 or π, minus the yaw); 0 within ±dead
            return x + ["abs"] + dead + ["<=", "0"] + self._lut(["0"] + x + ["atan2"] + yaw + ["-"]) + ["sel"]
        x, y = c(n.args[0]), c(n.args[1])
        phi = y + x + ["atan2"] + (yaw + ["-"] if cam else [])
        out = self._lut(phi)
        if len(x) + len(y) <= 80:   # a zero vector: no arrows (as the old form)
            out = x + ["abs"] + y + ["abs", "+", "0", ">"] + out + ["*"]
        return out

    # the 8 arrows by screen octant o = round(atan2(down, right) / 45°) mod 8: 0 R, 1 DR, 2 D, 3 DL, 4 L, 5 UL, 6 U, 7 UR —
    # 4 bits each (U 1, D 2, L 4, R 8: the KEYS order)
    PAD_LUT = sum(m << (4 * o) for o, m in enumerate((8, 10, 2, 6, 4, 5, 1, 9)))

    def _lut(self, phi):
        return self._int_tok(self.PAD_LUT) + phi + [repr(math.pi / 4), "/", "0.5", "+", "1", "//", "8", "%", "4", "*", ">>", "15", "&"]

    # ---- pool builtins [rdfix4]: count / any / total / first / last / nearest over an object pool's live objects
    POOL_FNS = ("count", "any", "total", "first", "last", "nearest")
    POOL_SENT = 0xFFFFF000          # an address no 32-bit process maps (VirtualQuery fails: the VM reads 0 there)

    def _pool(self, n, f, depth, src, terms_only=False):
        """count(POOL, COND) / any(POOL, COND) / total(POOL, EXPR[, COND]) / first(POOL, COND) / last(POOL, COND) /
        nearest(POOL, COND) with `o` = each live object's address (POOL: the pool's index in 0x559d38's table, 0 actors, 12
        GoMesh, 16 GoXx, 18 GoWndDialog, …, or a pool record's address). Keywords: n=16 slots scanned (the first n of
        live[]; nearest: 8), newest=1 (the n newest instead). first / last / nearest → the object's address, 0 when none (the slot's
        ADDRESS is min'ed / max'ed and read once: no object expression repeats); nearest = the least x/z distance to
        (px, pz), to 1/16 unit. Each slot costs ~10 tokens + COND (a two-field COND ≈ 21 → count over 16 slots ≈ 430)"""
        kw = {k.arg: k.value for k in n.keywords}
        if set(kw) - {"n", "newest"}:
            raise SystemExit(f"{f}(): keywords n=SLOTS, newest=0|1 only ({src!r})")
        want = (2, 3) if f == "total" else (2,)
        if len(n.args) not in want:
            raise SystemExit(f"{f}(POOL, {'EXPR[, COND]' if f == 'total' else 'COND'}[, n=16][, newest=1]) in {src!r}")
        pool = self._const(n.args[0])
        if not isinstance(pool, int) or pool < 0:
            raise SystemExit(f"{f}(): POOL is a constant: a pool index (0 actors, 12 GoMesh, 16 GoXx, ...) or a pool record's "
                             f"address, in {src!r}")
        P = POOLS_VA + POOL_REC * pool if pool < 64 else pool
        slots = self._const(kw["n"]) if "n" in kw else (8 if f == "nearest" else 16)
        newest = self._const(kw["newest"]) if "newest" in kw else 0
        if not isinstance(slots, int) or not 1 <= slots <= 64 or newest not in (0, 1):
            raise SystemExit(f"{f}(): n=1..64 and newest=0|1 are constants ({src!r})")
        T = self._int_tok
        count_t = T(P + 0xC) + ["r32"]

        def addr(k):                    # &live[k] (or the k-th newest)
            if newest:
                return T(P + 8) + ["r32"] + count_t + ["4", "*", "+"] + T(4 + 4 * k) + ["-"]
            return T(P + 8) + ["r32"] + (T(4 * k) + ["+"] if k else [])

        cond_n = n.args[1] if f != "total" else (n.args[2] if len(n.args) == 3 else None)
        terms = []
        for k in range(slots):
            o = addr(k) + ["r32"]
            self._env.append({"o": o, "__o": o})
            try:
                g = count_t + T(k) + [">"]
                if cond_n is not None:
                    g = g + self._c(cond_n, depth, src) + ["and"]
                if f in ("count", "any"):
                    terms.append(g)
                elif f == "total":
                    terms.append(g + self._c(n.args[1], depth, src) + ["0", "sel"])
                elif f in ("first", "last"):
                    terms.append(g + addr(k) + T(self.POOL_SENT if f == "first" else 0) + ["sel"])
                else:   # nearest: floor(min(d, 4000) · 16) · 2^32 + &live[k] (exact in a double), the sentinel past any
                    d = self.compile(f"min(hypot(f32(__o + 0x50) - f32(u32({PLAYERS_VA:#x}) + 0x50), f32(__o + 0x58) - "
                                     f"f32(u32({PLAYERS_VA:#x}) + 0x58)), 4000)", depth + 1)
                    terms.append(g + d + ["16", "*", "1", "//"] + T(1 << 32) + ["*"] + addr(k) + ["+"]
                                 + T((1 << 52) + self.POOL_SENT) + ["sel"])
            finally:
                self._env.pop()
        if terms_only:
            return terms
        op = {"count": "+", "total": "+", "any": "or", "first": "min", "last": "max", "nearest": "min"}[f]
        out = list(terms[0])
        for t in terms[1:]:
            out += t + [op]
        if f in ("first", "last"):
            out += ["r32"]
        elif f == "nearest":
            out += T(1 << 32) + ["%", "r32"]
        return out

    @staticmethod
    def _is_bool(n):
        """does N evaluate to exactly 0 or 1 (a comparison, and / or / not over such, a pool's any())?"""
        if isinstance(n, ast.Compare) or (isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.Not)):
            return True
        if isinstance(n, ast.BoolOp):
            return True   # (the VM's and / or yield 0 / 1, not an operand)
        return isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "any"

    INT_TYPES = ("u8", "s8", "u16", "s16", "u32", "s32", "i32")

    @staticmethod
    def _int_tok(k):
        """an integer constant as tokens: past 2^24 in hex (old servers parsed decimals with strtod under retail's 24-bit
        x87 word — 4294967295 became 4294967296; hex goes through strtoull, exact), a negative one as hex + neg"""
        if abs(k) < 1 << 24:
            return [str(k)]
        return [hex(abs(k))] + (["neg"] if k < 0 else [])

    def is_int_expr(self, expr):
        try:
            return self._is_int(ast.parse(expr.strip(), mode="eval").body)
        except SyntaxError:
            return False

    def _is_int(self, n, depth=0):
        """is N an integer-valued expression (memory reads of integer types, int constants, names defined as such, and
        integer arithmetic over them)? — those get exact `+` / `-` (see _exact_add)"""
        if depth > 12:
            return False
        if isinstance(n, ast.Constant):
            return isinstance(n.value, (int, bool))
        if isinstance(n, ast.Name):
            if n.id == "frame":
                return True
            d = self.defs.get(n.id)
            if d is None:
                return n.id.isupper() and all(ch in LETTERS for ch in n.id)
            if "expr" in d:
                try:
                    return self._is_int(ast.parse(d["expr"].strip(), mode="eval").body, depth + 1)
                except SyntaxError:
                    return False
            return d.get("type", "s32") in self.INT_TYPES
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name):
            return n.func.id in self.INT_TYPES or n.func.id in ("key", "toward", "pad", "int", "count", "any", "first", "last",
                                                                  "nearest")
        if isinstance(n, ast.BinOp) and isinstance(n.op, (ast.Add, ast.Sub, ast.Mult, ast.FloorDiv, ast.Mod, ast.BitAnd, ast.BitOr,
                                                         ast.BitXor, ast.LShift, ast.RShift)):
            return self._is_int(n.left, depth) and self._is_int(n.right, depth)
        if isinstance(n, ast.IfExp):
            return self._is_int(n.body, depth) and self._is_int(n.orelse, depth)
        if isinstance(n, (ast.Compare, ast.BoolOp)) or (isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.Not)):
            return True
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, (ast.USub, ast.Invert)):
            return self._is_int(n.operand, depth)
        return False

    @staticmethod
    def _exact_add(a, b, op):
        """A op B for integers, exact although an OLD server's VM added under retail's x87 control word (24-bit precision
        after CreateDevice: 0x30002fa0 + 0 = 0x30002f80): 16-bit halves, every intermediate < 2^24, joined by << and |
        (integer ops: exact). rh_serve.c's vm_eval runs under 0x027F (53 bits) since the server's first commit: Run.attach
        probes each binary once (meta vm64) and turns this off — it tripled every operand (the token limit's main cost)."""
        lo = a + ["65535", "&"] + b + ["65535", "&", op]
        hi = a + ["16", ">>"] + b + ["16", ">>", op] + lo + ["16", ">>", "+"]
        return hi + ["16", "<<"] + lo + ["65535", "&", "|"]

    @staticmethod
    def _fold(terms):
        out = list(terms[0]) if terms else ["0"]
        for t in terms[1:]:
            out += t + ["+"]
        return out

    @staticmethod
    def _sum_args(n, src):
        if n.keywords:
            raise SystemExit(f"sum() takes no keywords in {src!r}")
        if len(n.args) == 1 and isinstance(n.args[0], (ast.Tuple, ast.List)):
            return n.args[0].elts
        if len(n.args) == 1 and not isinstance(n.args[0], ast.Constant):
            raise SystemExit(f"sum() takes the terms themselves: sum(a, b, c) or sum((a, b, c)) — no comprehensions ({src!r})")
        return n.args

    def _terms(self, n, depth, src):
        """the top-level summands of an expression: [(sign, tokens)]"""
        if isinstance(n, ast.BinOp) and isinstance(n.op, (ast.Add, ast.Sub)):
            right = self._terms(n.right, depth, src)
            if isinstance(n.op, ast.Sub):
                right = [(-s, t) for s, t in right]
            return self._terms(n.left, depth, src) + right
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id == "sum":
            return [x for e in self._sum_args(n, src) for x in self._terms(e, depth, src)]
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in ("count", "total"):
            return [(1, t) for t in self._pool(n, n.func.id, depth, src, terms_only=True)]   # (a slot per summand)
        if isinstance(n, ast.Name) and n.id in self.defs and "expr" in self.defs[n.id] and depth <= 12:
            d = self.defs[n.id]["expr"]
            try:
                return self._terms(ast.parse(d.strip(), mode="eval").body, depth + 1, d)
            except SyntaxError as e:
                raise SystemExit(f"bad expression {d!r}: {e.msg}")
        return [(1, self._c(n, depth, src))]

    def compile_parts(self, expr):
        """infix → [tokens, ..] whose values SUM to the expression's (an over-long sum split over programs)"""
        toks = self.compile(expr)
        if len(toks) <= MAX_PROG_TOKENS and stack_depth(toks) <= MAX_STACK:
            return [toks]
        terms = self._terms(ast.parse(expr.strip(), mode="eval").body, 0, expr)
        if len(terms) == 1:
            prog_check(toks, repr(expr))
        parts, cur = [], None
        for s, t in terms:
            if len(t) + 1 > MAX_PROG_TOKENS or stack_depth(t) + 1 > MAX_STACK:
                prog_check(["0"] + t + ["+"], f"a summand of {expr!r}")
            if cur is not None and len(cur) + len(t) + 1 <= MAX_PROG_TOKENS:
                cur += t + (["+"] if s > 0 else ["-"])
            else:
                if cur is not None:
                    parts.append(cur)
                cur = t + ([] if s > 0 else ["neg"])
        parts.append(cur)
        return parts

    def split_parts(self, expr):
        """compile_parts as [(tokens, scale)]: value = Σ scale · value(tokens). An old server formats its replies under
        retail's 24-bit x87 word (536990292 came back 536990291.2); there an integer expression's parts are read back as
        (v >> 16, v & 65535) — small numbers print exactly — and joined here (Run.vm_probe: meta fmt64)"""
        parts = self.compile_parts(expr)
        if not self.split or not self.is_int_expr(expr):
            return [(p, 1) for p in parts]
        out = []
        for p in parts:
            if len(p) + 2 > MAX_PROG_TOKENS:
                out.append((p, 1))
            else:
                out += [(p + ["16", ">>"], 65536), (p + ["65535", "&"], 1)]
        return out

    def program(self, expr, what=None):
        toks = self.compile(expr)
        if len(toks) > MAX_PROG_TOKENS:
            print(f"[{what or repr(expr)}: {len(toks)} tokens; {self.cost_note(expr)}]", file=sys.stderr)
        return prog_check(toks, what or repr(expr))

    def cost_note(self, expr):
        """what an over-long program spends its tokens on: each name / call it uses (× its uses): the VM has no variables, so
        every use of a name re-expands its definition inline"""
        try:
            tree = ast.parse(expr.strip(), mode="eval")
        except SyntaxError:
            return ""
        uses = {}
        for nd in ast.walk(tree):
            if isinstance(nd, ast.Name) and nd.id in self.defs and "expr" in self.defs[nd.id]:
                uses[nd.id] = uses.get(nd.id, 0) + 1
        cost = []
        for nm, k in uses.items():
            try:
                cost.append((len(self.compile(nm)) * k, nm, k))
            except SystemExit:
                pass
        cost.sort(reverse=True)
        return ("the biggest names: " + ", ".join(f"{nm} {c // k}" + (f" ×{k}" if k > 1 else "") for c, nm, k in cost[:5])
                + " — names expand inline at every use (no VM variables); a pool loop: count / any / total / first / last / "
                  "nearest(POOL, COND, n=N) with fewer slots, or eval / --watch (sums split over programs)") if cost else ""

    def compile_tuple(self, expr):
        tree = ast.parse(expr.strip(), mode="eval").body
        elts = tree.elts if isinstance(tree, ast.Tuple) else [tree]
        return [self._c(e, 0, expr) for e in elts]


# ------------------------------------------------------------------ the movie
class Movie:
    """every key level since boot: ops (frame, "m", mask) = from frame on, exactly mask's keys are held; + the start
    save as a trace "savefile" ref: "@fresh", "@scenario:NAME" (the profile NAME ends with), or a local path (a
    FALCOM\\ys6_win tree); + ini overrides and pokes ({"frame", "poke"}: the event menu's switch) the start scenario carried"""

    def __init__(self, ref="@fresh", ops=None, frame=0, ini=None, patch=None, pokes=None):
        self.ref, self.ops, self.frame, self.ini = ref or "@fresh", ops or [], frame, ini or {}
        self.pokes = pokes or []   # [(frame, "VA=V")]: all of the start scenario's, never cut (a session applies each at its frame)
        self.patch = patch or {}   # {"ys6_NN.nacci": {field: value}}: the start save's fields rewritten (rhost save_patch)

    def save_dir(self):
        """the local FALCOM\\ys6_win tree to stage (None: a new install)"""
        if self.ref == "@fresh":
            return None
        if self.ref.startswith("@scenario:"):
            return RH.ensure_profile(self.ref[len("@scenario:"):])
        return self.ref

    @staticmethod
    def from_server(text, like):
        kv = dict(t.split("=", 1) for t in text.split()[1:] if "=" in t)
        ops = []
        for o in filter(None, kv.get("ops", "").split(",")):
            f, v = o[1:].split(":")
            ops.append((int(f), "m", int(v, 16)))
        return Movie(like.ref, ops, int(kv["frame"]), like.ini, like.patch, like.pokes)

    @staticmethod
    def load(path):
        """an rd movie or any rhost trace (frame-keyed DIK levels)"""
        mv = Movie()
        for line in open(path):
            line = line.strip()
            if not line.startswith("{"):
                continue
            d = json.loads(line)
            if "savefile" in d:
                v = d["savefile"]
                mv.ref = v if v.startswith("@") else os.path.normpath(os.path.join(os.path.dirname(path), v))
            elif "ini" in d:
                mv.ini = d["ini"]
            elif "save_patch" in d:
                mv.patch = d["save_patch"]
            elif "frame" in d and "poke" in d:
                mv.pokes.append((int(d["frame"]), d["poke"]))
            elif "frame" in d and "keys" in d:
                m = keys_mask(d["keys"])
                if not mv.ops or mv.ops[-1][2] != m:
                    mv.ops.append((int(d["frame"]), "m", m))
            elif "end" in d:
                mv.frame = int(d["end"])
        if not mv.frame and mv.ops:
            mv.frame = max(o[0] for o in mv.ops)
        return mv

    def write(self, path, comment="", rel_to=None):
        """an rhost trace (rhost.py trace_header format): replays to exactly self.frame; {"end": F} marks the length"""
        with open(path + ".tmp", "w") as f:
            f.write(json.dumps({"meta": {"edition": ED, "rd": True}}) + "\n")
            ref = self.ref if self.ref.startswith("@") else os.path.relpath(self.ref, rel_to or os.path.dirname(path))
            f.write(json.dumps({"savefile": ref}) + "\n")
            if self.ini:
                f.write(json.dumps({"ini": self.ini}) + "\n")
            if self.patch:
                f.write(json.dumps({"save_patch": self.patch}) + "\n")
            f.write(f"# rhost trace (rd movie{': ' + comment if comment else ''}): DIK levels per Present, from boot\n")
            for fr, v in self.pokes:
                f.write(json.dumps({"frame": fr, "poke": v}) + "\n")
            for fr, k, v in self.ops:
                if fr > self.frame:
                    break
                f.write(json.dumps({"frame": fr, "keys": mask_keys(v)}) + "\n")
            f.write(json.dumps({"frame": self.frame, "keys": mask_keys(self.mask_at(self.frame))}) + "\n")
            f.write(json.dumps({"end": self.frame}) + "\n")
        os.replace(path + ".tmp", path)

    def truncated(self, frame):
        return Movie(self.ref, [o for o in self.ops if o[0] <= frame], min(frame, self.frame), self.ini, self.patch, self.pokes)

    @staticmethod
    def levels(ops, upto):
        """the key levels that decide the state at frame UPTO: frames < UPTO (an op AT upto is the next tick's input),
        no-change ops and a leading all-up level dropped"""
        out, cur = [], 0
        for fr, k, v in ops:
            if fr >= upto:
                break
            if v != cur:
                out.append((fr, v))
                cur = v
        return out

    @staticmethod
    def same_prefix(a_ops, b_ops, upto):
        """do two movies reach the same state at frame UPTO? (same inputs before it: deterministic replay)"""
        return Movie.levels(a_ops, upto) == Movie.levels(b_ops, upto)

    def mask_at(self, frame):
        m = 0
        for fr, k, v in self.ops:
            if fr > frame:
                break
            m = v
        return m

    def run_args(self, lo, hi):
        """the inputs of frames lo..hi-1 (the frames a `run` from frame lo plays) as a `run` command's segments"""
        segs = []
        cur, at = self.mask_at(lo), lo
        for fr, k, v in self.ops:
            if fr <= lo or fr >= hi:
                continue
            if fr > at:
                segs.append((cur, fr - at)); at = fr
            cur = v
        if hi > at:
            segs.append((cur, hi - at))
        return ",".join(f"{m:x}:{n}" for m, n in segs)

    def chunks(self, lo, hi, max_ticks=4000):
        out, a = [], lo
        while a < hi:
            b = min(hi, a + max_ticks)
            while b > a + 1 and len(self.run_args(a, b)) >= MAX_LINE:
                b = a + (b - a) // 2
            out.append((a, b))
            a = b
        return out


# ------------------------------------------------------------------ a live rhost process
class SessionEnded(Exception):
    """the rhost process went away mid-command: the game exited or crashed"""


class Live:
    def __init__(self, port, timeout=3600):
        last = None
        for _ in range(150):
            try:
                self.s = socket.create_connection(("127.0.0.1", port), timeout=5)
                break
            except OSError as e:
                last = e
                time.sleep(0.1)
        else:
            raise OSError(f"cannot connect to the live session on port {port}: {last}")
        self.s.settimeout(timeout)
        self.s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.f = self.s.makefile("rwb")
        self.nprog = 0

    def cmd(self, line, check=True):
        self.f.write(line.encode() + b"\n")
        self.f.flush()
        r = self.f.readline().decode(errors="replace").rstrip("\n")
        if not r:
            raise SessionEnded()
        if check and not r.startswith("ok"):
            raise SystemExit(f"live: {r}\n  (command: {line[:200]})")
        return r

    @staticmethod
    def kv(r):
        return dict(t.split("=", 1) for t in r.split()[1:] if "=" in t)

    def prog(self, tokens):
        prog_check(tokens, "program " + " ".join(tokens[:8]) + (" …" if len(tokens) > 8 else ""))
        if self.nprog >= 250:
            self.nprog = 0
        pid = self.nprog
        self.nprog += 1
        self.cmd(f"prog {pid} " + " ".join(tokens))
        return pid

    def close(self):
        try:
            self.s.close()
        except OSError:
            pass


def num(v):
    return int(v) if v == int(v) and abs(v) < 1e15 else v


def pnum(x):
    """a server number: an integer stays an exact int (no float round trip), else a float"""
    try:
        return int(x)
    except ValueError:
        return float(x)


def join_parts(vals, scales):
    """Σ scale · value; a split (scale ≠ 1) part is an integer half (an old server's 24-bit formatting: round it)"""
    if any(k != 1 for k in scales):
        vals = [round(v) for v in vals]
    return sum(k * v for k, v in zip(scales, vals))


def eval_exprs(lv, V, exprs):
    flat = [(i, p, k) for i, e in enumerate(exprs) for p, k in V.split_parts(e)]
    got = [([], []) for _ in exprs]
    for c in range(0, len(flat), EVAL_CHUNK):
        batch = flat[c:c + EVAL_CHUNK]
        ids = [lv.prog(p) for _, p, _ in batch]
        for (i, _, k), x in zip(batch, Live.kv(lv.cmd("eval " + ",".join(map(str, ids))))["v"].split(":")):
            got[i][0].append(pnum(x)); got[i][1].append(k)
    return [num(join_parts(v, k)) for v, k in got]


def sampled_cols(lv, V, exprs, room=MAX_SAMPLED):
    """→ ids, slices: column c's value = fold_row's join of the programs ids[a:b] (slice (a, b, scales))"""
    ids, slices = [], []
    for e in exprs:
        parts = V.split_parts(e)
        slices.append((len(ids), len(ids) + len(parts), [k for _, k in parts]))
        ids += [None] * len(parts)
        if len(ids) > room:
            raise SystemExit(f"at most {room} sampled programs per run (the live server's limit): {len(ids)}+ for "
                             f"{len(exprs)} columns — split the watch list over two calls")
        for k, (p, _) in enumerate(parts):
            ids[slices[-1][0] + k] = lv.prog(p)
    return ids, slices


def fold_row(vals, slices):
    return [num(join_parts(vals[a:b], ks)) for a, b, ks in slices]


def parse_samples(text):
    rows = []
    for row in filter(None, (text or "").split(";")):
        p = row.split(":")
        rows.append((int(p[0]), [pnum(x) for x in p[1:]]))
    return rows


# ------------------------------------------------------------------ the binary: snapshots, staging
def snapshot_exe():
    """build/rhost/rhost.exe → a content-addressed copy BIN/<sha12>/rhost.exe (another session rebuilds in place: gcc
    truncates the file a running process maps) → sha12. Builds only when there is no exe at all (RD_BUILD=1: when
    stale too — the tree may hold another session's half-done edits)"""
    exe = EXE
    if ED == "ysf" and not os.path.exists(exe):
        raise SystemExit(f"no {exe}: DE_ED=ysf python3 tools/farm/farm.py build")
    if not os.path.exists(exe) or (os.environ.get("RD_BUILD") == "1" and RH.rhost_stale()):
        RH.cmd_build()
    for _ in range(20):
        b = open(exe, "rb").read()
        time.sleep(0.3)
        if b == open(exe, "rb").read() and b[:2] == b"MZ" and len(b) > 100000:
            break
    else:
        raise SystemExit(f"{exe} keeps changing (a build is running): try again in a minute")
    sha = hashlib.sha256(b).hexdigest()[:12]
    dst = os.path.join(BIN, sha, "rhost.exe")
    if not os.path.exists(dst):
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst + f".tmp{os.getpid()}", "wb").write(b)
        os.replace(dst + f".tmp{os.getpid()}", dst)
    return sha


def bin_local(sha):
    p = os.path.join(BIN, sha, "rhost.exe")
    if not os.path.exists(p):
        raise SystemExit(f"binary {sha} is gone from {BIN} (RD_BIN=current moves the run to the current build)")
    return p


_win_staged = set()


def win_exe(sha):
    """the snapshot on the Windows box: C:\\de-rhost\\bin\\<sha12>\\de-rhost.exe (rhost.py win_exe's layout)"""
    if sha not in _win_staged:
        rc, out = win_ps(f"if (Test-Path '{RH.WROOT}\\bin\\{sha}\\{RH.WEXE}') {{ 'HAVE' }} else {{ New-Item -ItemType Directory -Force "
                         f"'{RH.WROOT}\\bin\\{sha}' | Out-Null; 'NEED' }}")
        if "NEED" in out:
            RH.scp(bin_local(sha), f"{RH.WIN}:C:/de-rhost/bin/{sha}/{RH.WEXE}.tmp")
            win_ps(f"if (!(Test-Path '{RH.WROOT}\\bin\\{sha}\\{RH.WEXE}')) {{ Move-Item -Force '{RH.WROOT}\\bin\\{sha}\\{RH.WEXE}.tmp' "
                   f"'{RH.WROOT}\\bin\\{sha}\\{RH.WEXE}' }} else {{ Remove-Item '{RH.WROOT}\\bin\\{sha}\\{RH.WEXE}.tmp' }}")
        _win_staged.add(sha)
    return f"{RH.WROOT}\\bin\\{sha}\\{RH.WEXE}"


def pin_rhost_py(sha):
    """rhost.py batches (verify, --real, look) run THIS binary, not whatever build/rhost holds now"""
    RH.exe_sha = lambda: sha
    RH.ensure_staged = lambda: win_exe(sha)


# ------------------------------------------------------------------ hosts
def win_ps(ps, host=None):
    """a PowerShell command on the Windows box → (rc, stdout); pre-connect ssh failures retried. The client is never
    killed or timed out (RH.SSH_OPTS: a dropped one orphans a spinning Windows sshd) — waits belong in PS"""
    r = RH.ssh_retrying(["ssh"] + RH.SSH_OPTS + ["-o", "LogLevel=ERROR", host or RH.WIN, ps])
    return r.returncode, r.stdout


def win_up(timeout=4):
    """does the Windows box's sshd answer — its TCP banner, no session"""
    try:
        cfg = dict(l.split(" ", 1) for l in subprocess.run(["ssh", "-G", RH.WIN], capture_output=True, text=True,
                                                           timeout=10).stdout.splitlines() if " " in l)
        with socket.create_connection((cfg.get("hostname", RH.WIN), int(cfg.get("port", 22))), timeout=timeout) as so:
            so.settimeout(timeout)
            return so.recv(64).startswith(b"SSH-")
    except (OSError, ValueError, subprocess.TimeoutExpired):
        return False


def local_listening(port):
    for f in ("/proc/net/tcp", "/proc/net/tcp6"):
        try:
            for l in open(f).readlines()[1:]:
                p = l.split()
                if p[3] == "0A" and int(p[1].rsplit(":", 1)[1], 16) == port:
                    return True
        except OSError:
            pass
    return False


def free_local_port():
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p


class NotAdmitted(SystemExit):
    pass


def win_spawn(name, ld, rhost_args, wait, tag, sha):
    """ld (a local dir with the session's files) → C:\\de-rhost\\runs\\drive\\NAME; start rhost there detached (WMI
    Win32_Process.Create: outside sshd's job, session 0 — headless needs no desktop), admitted by the box's gate
    (≤ queue\\procs.txt de-rhost processes, RAM floor, one Global\\de-rhost-admit mutex, ≤ RD_WIN_MAX_SESSIONS rd
    sessions, ≥ 20 GB free on C:) → (windows pid, its serve port)"""
    exe = win_exe(sha)
    rd = f"{WIN_SESS}\\{name}"
    dst = f"{RH.WIN}:{WIN_SESS.replace(chr(92), '/')}/{name}"       # explicit target: ld becomes NAME (never the parent)
    if not RH.scp(ld, dst, recursive=True, check=False):
        win_ps(f"New-Item -ItemType Directory -Force '{WIN_SESS}' | Out-Null")
        RH.scp(ld, dst, recursive=True)
    cl = " ".join([exe] + [f'"{x}"' if " " in x else x for x in rhost_args])
    ps = ("$ErrorActionPreference = 'Stop'\n"
          f"$rd = '{rd}'; $cl = '{cl.replace(chr(39), chr(39) * 2)}'\n"
          "if ((Get-PSDrive C).Free -lt 20GB) { \"DISKLOW $([int]((Get-PSDrive C).Free / 1GB)) GB free on C:\"; Remove-Item $rd -Recurse -Force -ErrorAction SilentlyContinue; exit 0 }\n"
          "$m = New-Object System.Threading.Mutex($false, 'Global\\de-rhost-admit')\n"
          f"$deadline = (Get-Date).AddSeconds({wait}); $wpid = 0\n"
          "while ($true) {\n"
          f"  $cap = 12; try {{ $cap = [int](Get-Content '{RH.WROOT}\\queue\\procs.txt' -TotalCount 1 -ErrorAction Stop) }} catch {{}}\n"
          "  try { [void]$m.WaitOne() } catch [System.Threading.AbandonedMutexException] {}\n"
          f"  $ours = @(Get-CimInstance Win32_Process -Filter \"Name='{RH.WEXE}'\" | Where-Object {{ $_.ExecutablePath -like '{RH.WROOT}\\*' }})\n"
          "  $n = $ours.Count; $mine = @($ours | Where-Object { $_.CommandLine -like '*\\runs\\drive\\*' }).Count\n"
          "  $free = (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory\n"
          f"  if ($mine -lt {WIN_MAX_SESSIONS} -and ($n -eq 0 -or ($n -lt $cap -and $free -gt 1500000))) {{\n"
          "    $r = Invoke-CimMethod -ClassName Win32_Process -MethodName Create -Arguments @{ CommandLine = $cl; CurrentDirectory = $rd }\n"
          "    $wpid = $r.ProcessId\n"
          "    if (!$wpid) { $m.ReleaseMutex(); \"NOSTART Win32_Process.Create returned $($r.ReturnValue)\"; exit 0 }\n"
          "    Start-Sleep -Milliseconds 300; $m.ReleaseMutex(); break }\n"
          "  $m.ReleaseMutex()\n"
          f"  if ((Get-Date) -gt $deadline) {{ \"NOADMIT $n de-rhost processes (cap $cap), $mine rd sessions (cap {WIN_MAX_SESSIONS}), $([int]($free / 1024)) MB free (floor 1465)\"; Remove-Item $rd -Recurse -Force -ErrorAction SilentlyContinue; exit 0 }}\n"
          "  Start-Sleep -Milliseconds 500 }\n"
          "$t0 = Get-Date\n"
          "while (!(Test-Path \"$rd\\serve.port\")) {\n"
          "  if (!(Get-Process -Id $wpid -ErrorAction SilentlyContinue) -or ((Get-Date) - $t0).TotalSeconds -gt 900) {\n"
          "    \"NOSTART pid $wpid\"; if (Test-Path \"$rd\\rhost.log\") { Get-Content \"$rd\\rhost.log\" -Tail 12 }; exit 0 }\n"
          "  Start-Sleep -Milliseconds 50 }\n"
          "\"LIVE $wpid \" + (Get-Content \"$rd\\serve.port\" -TotalCount 1)\n")
    rc, out = win_ps(ps)
    m = re.search(r"^LIVE (\d+) (\d+) ", out, re.M)
    if not m:
        if "DISKLOW" in out:
            print(f"DISK LOW on {RH.WIN}: {out.split('DISKLOW', 1)[1].strip()} — stop; free space under {RH.WROOT}\\runs", file=sys.stderr)
            sys.exit(5)
        if "NOADMIT" in out:
            raise NotAdmitted(f"live session {tag} on {RH.WIN}: not admitted — " + out.split("NOADMIT", 1)[1].strip() +
                              ". Stop idle sessions (`./rd ls`, `./rd stop R`) or wait.")
        raise SystemExit(f"the live session did not start on {RH.WIN} ({rd}, rc {rc})\n{out[-1500:]}")
    return int(m.group(1)), int(m.group(2))


def win_forward(wpid, wport):
    """an ssh local forward to the session's port, alive exactly as long as the Windows process → (ssh pid, local port)"""
    for attempt in range(4):
        lp = free_local_port()
        f = subprocess.Popen(["ssh"] + RH.SSH_OPTS + ["-o", "ExitOnForwardFailure=yes", "-o", "LogLevel=ERROR",
                              "-L", f"127.0.0.1:{lp}:127.0.0.1:{wport}", RH.WIN,
                              f"Wait-Process -Id {wpid} -ErrorAction SilentlyContinue"],
                             stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
        t0 = time.time()
        while f.poll() is None and time.time() - t0 < 30:
            if local_listening(lp):
                return f.pid, lp
            time.sleep(0.05)
        # not listening: abandon it, never kill it (its remote Wait-Process ends with the session's rhost)
        time.sleep(1 + 2 * attempt)
    raise SystemExit(f"no ssh forward to the live session (pid {wpid}, port {wport}) on {RH.WIN}")


def xvfb_num():
    """a display number no other X server holds (parallel `xvfb-run -a` races)"""
    for k in range(400):
        n = 400 + (os.getpid() * 13 + k * 7 + int(time.time() * 1000)) % 500
        if not os.path.exists(f"/tmp/.X{n}-lock") and not os.path.exists(f"/tmp/.X11-unix/X{n}"):
            return n
    raise SystemExit("no free X display number")


# ---- the farm (tools/farm/farm.py): rhost under wine on another Linux box
def farm():
    sys.path.insert(0, os.path.join(ROOT, "tools", "farm"))
    import farm as F
    return F


def farm_sh(cmd, timeout=None):
    F = farm()
    p = subprocess.run(F.SSH + [F.HOST, cmd], capture_output=True, text=True, errors="replace")
    return p.returncode, p.stdout + p.stderr


def farm_dir(rundir):
    """a session's C:\\de-rhost\\runs\\X as the farm's own path"""
    F = farm()
    if not re.fullmatch(re.escape(RH.WROOT) + r"\\runs\\drive-[A-Za-z0-9._-]+", rundir):
        raise SystemExit(f"not a farm session dir: {rundir!r}")
    return f"{F.R}/de-rhost/runs/{rundir.rsplit(chr(92), 1)[1]}"


def farm_spawn(ld, rdir, args, sha):
    """LD (a local dir) → the farm's RDIR; rhost started there as the unit de-rd-<name> (its own memory cap; only its main process
    ends with it: a wineserver it started serves the other runs) → {host, pid, wport, unit, rundir}. At most FARM_MAX_SESSIONS."""
    F = farm()
    exe = F.stage_exe(bin_local(sha))
    d = farm_dir(rdir)
    unit = "de-rd-" + os.path.basename(d)[len("drive-"):]
    F.rsync([ld + "/", f"{F.HOST}:{d}/"], "send session")
    rsh = F.remote()   # this checkout's remote.sh (the pins: d3dx9_43=n, the 1080 display), not the host's setup-time copy
    words = " ".join(shlex.quote(w) for w in ["bash", rsh, "env", "wine", exe] + args)
    rc, out = farm_sh(f"""set -u; cd {d} || exit 9
exec 8> {F.R}/.rd-admit.lock; flock 8
n=$(systemctl list-units --plain --no-legend --state=active 'de-rd-*' | wc -l)
if [ "$n" -ge {FARM_MAX_SESSIONS} ]; then echo "NOADMIT $n rd sessions (cap {FARM_MAX_SESSIONS})"; rm -rf {d}; exit 0; fi
bash {rsh} env true
systemd-run --quiet --collect --unit={unit} --working-directory={d} -p KillMode=process -p MemoryMax={FARM_SESS_GB}G -p MemorySwapMax=0 \\
  -p StandardOutput=file:{d}/stdout.txt -p StandardError=file:{d}/stderr.txt --setenv=PATH="$PATH" -- {words} || {{ echo NOSTART; exit 0; }}
flock -u 8
for i in $(seq 9000); do
  [ -s serve.port ] && break
  [ "$(systemctl show -p ActiveState --value {unit})" = active ] || {{ echo NOSTART; tail -12 rhost.log; tail -5 stderr.txt; exit 0; }}
  sleep 0.1
done
echo "LIVE $(systemctl show -p MainPID --value {unit}) $(cat serve.port)" """)
    m = re.search(r"^LIVE (\d+) (\d+) ", out, re.M)
    if not m:
        if "NOADMIT" in out:
            raise NotAdmitted("live session on the farm: not admitted — " + out.split("NOADMIT", 1)[1].strip() + " (`./rd ls`, `./rd stop R`)")
        raise SystemExit(f"the live session did not start on {F.HOST} ({d}, rc {rc})\n{out[-2000:]}")
    return {"host": "farm", "pid": int(m.group(1)), "wport": int(m.group(2)), "unit": unit, "rundir": rdir}


def farm_forward(pid, wport, rundir=""):
    """ssh -L to the session's port, alive as long as the farm's process PID. When it goes, what is left of the session (a wine process
    that still holds the socket: ssh would keep the connection open and the client wait for ever) is killed by the name of its run dir"""
    F = farm()
    name = rundir.rsplit(chr(92), 1)[-1]
    mop = f"; pkill -KILL -f -- '[d]{name[1:]}'" if re.fullmatch(r"drive-[A-Za-z0-9._-]{8,}", name) else ""
    for attempt in range(4):
        lp = free_local_port()
        f = subprocess.Popen(F.SSH + ["-o", "ExitOnForwardFailure=yes", "-o", "ControlPath=none", "-o", "ServerAliveInterval=30", "-L",
                                      f"127.0.0.1:{lp}:127.0.0.1:{wport}", F.HOST, f"while kill -0 {pid} 2>/dev/null; do sleep 1; done{mop}"],
                             stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
        t0 = time.time()
        while f.poll() is None and time.time() - t0 < 30:
            if local_listening(lp):
                return f.pid, lp
            time.sleep(0.05)
        if f.poll() is None:
            f.terminate()
        time.sleep(1 + attempt)
    raise SystemExit(f"no ssh forward to the farm session (pid {pid}, port {wport})")


def farm_glyphs(ed):
    """the reference machine's glyphs staged on the farm → their C: path. Without them wine rasterises the game's text and the
    run is not the reference's: no run goes on without the file"""
    f = RH.glyph_file(ed)
    if not os.path.exists(f):
        raise SystemExit(f"no {f} (rhost.py glyphs): a farm run without it rasterises text with wine")
    return farm().stage_glyphs(f)


def farm_batch(runs, tag, sha, fetch=(), **ns):
    """RUNS (rhost.py make_batch's (name, trace, save, edition)) headless on the farm with the binary SHA → (batch dir, {name:
    RESULT dict}). ns: frames, shot_at, extra"""
    a = argparse.Namespace(**dict(dict(jobs=1, frames=None, shot_at=None, extra="--headless", d3d=True, edition=ED), **ns))
    pin_rhost_py(sha)
    RH.ensure_staged = lambda: f"{RH.WROOT}\\bin\\{sha}\\{RH.WEXE}"
    # headless: + the reference's glyphs. Pictures: "win" even under RHOST_TARGET=farm (make_batch adds --headless for "farm")
    was, RH.TARGET = RH.TARGET, "farm" if "--headless" in a.extra.split() else "win"
    if RH.TARGET == "farm":
        farm_glyphs(a.edition)
    try:
        _, bd = RH.make_batch(a, runs, tag)
    finally:
        RH.TARGET = was
    farm().run_batch(bd, bin_local(sha), jobs=min(4, len(runs)), fetch=fetch, quiet=True)
    res = {}
    for n, *_ in runs:
        lp = os.path.join(bd, n, "rhost.log")
        r = [x for x in open(lp, errors="replace") if x.startswith("RESULT ")][-1:] if os.path.exists(lp) else []
        res[n] = dict(kv.split("=", 1) for kv in r[0].split()[1:] if "=" in kv) if r else {}
    return bd, res


PROFILE_GLOBS = ("*.nacci", RH.PROFILE + ".ini", "record.ta*")


def farm_ensure_profile(name, chain=()):
    """rhost.py ensure_profile, its replay on the farm: the stored profile when it is the blessed one, else NAME replayed"""
    store, ep = os.path.join(RH.PROFILES, name), os.path.join(RH.SCEN, name, "expected.json")
    want = json.load(open(ep)).get("profile") if os.path.exists(ep) else None
    have = RH.profile_hashes(store)
    if have and (want is None or have == want):
        return store
    print(f"[profile {name}: {'stale' if have else 'missing'} → replaying it on the farm]")
    tr, save, ed = RH.scenario_inputs(name, chain)
    bd, res = farm_batch([(name, tr, save, ed)], "profile-" + name, snapshot_exe(), fetch=PROFILE_GLOBS)
    end = os.path.join(bd, name, RH.PROFILE_REL)   # (the farm's results come back over the staged input)
    if not RH.ended_ok(res[name]) or not RH.profile_hashes(end):
        raise SystemExit(f"replaying {name} for its profile failed: {res[name]} ({bd})")
    if want is not None and RH.profile_hashes(end) != want:
        raise SystemExit(f"replaying {name} no longer ends with its blessed profile ({want} → {RH.profile_hashes(end)})")
    return RH.store_profile(name, end)


if ED == "ysf":
    RH.ensure_profile = farm_ensure_profile


def wine_env():
    return dict(os.environ, WINEPREFIX=WINE_PREFIX, WINEDEBUG="-all")


def wine_cmd(sha, args):
    return ["xvfb-run", "-n", str(xvfb_num()), "-s", "-screen 0 1280x800x24", "wine", bin_local(sha)] + args


def stage_dir(ld, movie, src_trace=None):
    """a run dir's files: volatile.txt, appdata (ini + the start save), the trace + its ini overrides"""
    os.makedirs(ld, exist_ok=True)
    if os.path.exists(RH.volatile_file(ED)):
        shutil.copy(RH.volatile_file(ED), os.path.join(ld, "volatile.txt"))
    RH.stage_run_dir(movie.save_dir(), ld)
    RH.apply_save_patch(ld, movie.patch)
    ini = dict(movie.ini)
    if src_trace:
        RH.write_trace(src_trace, os.path.join(ld, "trace.jsonl"))
        for sec, kv in RH.trace_header(src_trace)["ini"].items():
            ini.setdefault(sec, {}).update(kv)
        RH.stage_scenario_files(RH.trace_header(src_trace), ld)   # {"common"} / {"profile_copy"}
    if ini:
        RH.apply_ini(os.path.join(ld, RH.INI_REL), ini)


def session_args(rdir, game, has_trace, upto, idle):
    args = ["--exe", f"{game}\\{RH.EXES[ED]}", "--game", game, "--run", rdir, "--headless", "--serve", "0", "--serve-idle", str(idle)]
    if has_trace:
        args += ["--trace", rdir + "\\trace.jsonl"] + (["--serve-until", str(upto)] if upto else [])
    return args


def spawn_live(tag, movie, host, sha, upto=None, idle=1800, wait=300, src_trace=None, limit=None):
    """a live rhost (--headless --serve) on HOST: replays MOVIE to frame UPTO first — or SRC_TRACE up to LIMIT — →
    the session dict {host, pid, port, rundir[, fwd, wport, ssh]}: `port` is always a local one"""
    name = f"{tag}-{os.getpid()}-{int(time.time() * 1000) % 10 ** 9}"
    upto = movie.frame if upto is None else upto
    if host == "win":
        ld = os.path.join(DRIVE, ".winstage", name)
        rdir, game = f"{WIN_SESS}\\{name}", WIN_GAME
    elif host == "farm":
        ld = os.path.join(DRIVE, ".winstage", name)
        rdir, game = f"{RH.WROOT}\\runs\\drive-{name}", WIN_GAME
    else:
        ld = os.path.join(WINE_SESS, name)
        rdir, game = winpath(ld), winpath(GAME_LOCAL)
    try:
        if src_trace:
            stage_dir(ld, movie, src_trace)
        else:
            stage_dir(ld, movie)
            if upto > 0:
                movie.truncated(upto).write(os.path.join(ld, "trace.jsonl"))
        args = session_args(rdir, game, bool(src_trace) or upto > 0, limit if src_trace else upto, idle)
        if host == "farm":
            args += ["--glyphs", farm_glyphs(ED)]
        if src_trace:   # {"user"}: the scenario's user name / code page (a later restart replays the movie: keys only)
            args += [x for x in RH.scenario_args(RH.trace_header(src_trace)) if x != "--headless"]
    except BaseException:
        shutil.rmtree(ld, ignore_errors=True)
        raise
    if host == "win":
        try:
            wpid, wport = win_spawn(name, ld, args, wait, tag, sha)
        finally:
            shutil.rmtree(ld, ignore_errors=True)
        s = {"host": "win", "ssh": RH.WIN, "pid": wpid, "wport": wport, "rundir": rdir}
        try:
            s["fwd"], s["port"] = win_forward(wpid, wport)
        except BaseException:
            kill_session(s)
            raise
        return s
    if host == "farm":
        try:
            s = farm_spawn(ld, rdir, args, sha)
        finally:
            shutil.rmtree(ld, ignore_errors=True)
        try:
            s["fwd"], s["port"] = farm_forward(s["pid"], s["wport"], s.get("rundir") or "")
        except BaseException:
            kill_session(s)
            raise
        return s
    p = subprocess.Popen(wine_cmd(sha, args), stdout=open(os.path.join(ld, "stdout.txt"), "w"), stderr=subprocess.STDOUT,
                         env=wine_env(), start_new_session=True, cwd=ld)
    pf = os.path.join(ld, "serve.port")
    t0 = time.time()
    while not os.path.exists(pf):
        if p.poll() is not None or time.time() - t0 > 900:
            tail = open(os.path.join(ld, "rhost.log"), errors="replace").read()[-1200:] if os.path.exists(os.path.join(ld, "rhost.log")) else ""
            out = open(os.path.join(ld, "stdout.txt"), errors="replace").read()[-600:]
            s = {"host": "wine", "pid": p.pid, "rundir": ld}
            kill_session(s, keep=True)
            raise SystemExit(f"the live session did not start ({ld})\n{tail}\n{out}")
        time.sleep(0.05)
    return {"host": "wine", "pid": p.pid, "port": int(open(pf).read().split()[0]), "rundir": ld}


def kill_session(s, keep=False):
    """end OUR session (never by name): wine — its process group (xvfb-run, Xvfb, the wine process); win — the Windows
    process by PID after checking its command line names this session's dir (the ssh forward then exits by itself);
    drop its dir"""
    if not s:
        return
    if s.get("host") == "win":
        # the rhost first: the forward's remote Wait-Process then returns and its ssh exits (never killed)
        rd = s.get("rundir", "")
        if not rd.startswith(WIN_SESS + "\\") or not s.get("pid"):
            return
        win_ps(host=s.get("ssh"), ps=f"$p = Get-CimInstance Win32_Process -Filter 'ProcessId={int(s['pid'])}'; "
               f"if ($p -and $p.Name -eq '{RH.WEXE}' -and $p.CommandLine -like '*{rd}*') {{ Stop-Process -Id {int(s['pid'])} -Force; "
               f"Wait-Process -Id {int(s['pid'])} -Timeout 10 -ErrorAction SilentlyContinue }}; "
               + ("" if keep else f"Remove-Item '{rd}' -Recurse -Force -ErrorAction SilentlyContinue; ") + "exit 0")
        if s.get("fwd"):
            wait_exit(s["fwd"], 30)
        return
    if s.get("host") == "farm":
        d, pid = farm_dir(s["rundir"]), int(s["pid"])
        farm_sh(f"if tr '\\0' ' ' < /proc/{pid}/cmdline 2>/dev/null | grep -qF {shlex.quote(os.path.basename(d))}; then kill -9 {pid}; "
                f"for i in $(seq 50); do kill -0 {pid} 2>/dev/null || break; sleep 0.1; done; fi; " + ("" if keep else f"rm -rf {d}"))
        if s.get("fwd"):
            wait_exit(s["fwd"], 10)
        return
    try:
        os.killpg(s["pid"], signal.SIGKILL)               # its own group (start_new_session): xvfb-run, Xvfb, the wine process
        for _ in range(50):
            os.killpg(s["pid"], 0)
            time.sleep(0.02)
    except (ProcessLookupError, PermissionError):
        pass
    rundir = s.get("rundir")
    if not keep and rundir and os.path.realpath(rundir).startswith(os.path.realpath(WINE_SESS) + os.sep):
        shutil.rmtree(rundir, ignore_errors=True)


def wait_exit(pid, limit):
    """wait up to LIMIT s for PID to end by itself (reaped when it is our child); never signals it"""
    t0 = time.time()
    while time.time() - t0 < limit:
        try:
            if os.waitpid(pid, os.WNOHANG)[0]:
                return
        except ChildProcessError:
            if not pid_alive(pid):
                return
        time.sleep(0.2)


def pid_alive(pid):
    try:
        os.kill(pid, 0)
        return True
    except (ProcessLookupError, PermissionError):
        return False


def sess_alive(s):
    """win: the forward lives exactly as long as the Windows process (its remote command waits on it)"""
    return bool(s) and pid_alive(s["fwd"] if s.get("host") in ("win", "farm") else s["pid"])


def sess_file(s, f, dst):
    """copy file (or dir) F of the session's run dir to DST → True when it exists"""
    if s.get("host") == "win":
        return RH.scp(f"{s.get('ssh', RH.WIN)}:{s['rundir'].replace(chr(92), '/')}/{f}", dst, recursive=True,
                      check=False) and os.path.exists(dst)
    if s.get("host") == "farm":
        F = farm()
        src = f"{F.HOST}:{farm_dir(s['rundir'])}/{f.replace(chr(92), '/')}"
        for tail in ("/", ""):                                  # a directory's contents become DST, else a file
            if subprocess.run(["rsync", "-a", "--no-owner", "--no-group", "-e", " ".join(F.SSH), src + tail, dst + tail],
                              stderr=subprocess.DEVNULL).returncode == 0:
                return os.path.exists(dst)
        return False
    src = os.path.join(s["rundir"], f)
    if not os.path.exists(src):
        return False
    if os.path.isdir(src):
        shutil.copytree(src, dst)
    else:
        shutil.copy(src, dst)
    return True


# ------------------------------------------------------------------ a non-serving replay (verify, --real, look)
def replay_result(movie, host, sha, stop, headless=True, shot_at=None, tag="rd-verify", near=0):
    """MOVIE replayed from boot by a plain rhost (no server) to `--frames STOP` on HOST → (RESULT dict, local dir with
    rhost.log [+ shot_*.png]). win: rhost.py's batch on the queue runner (the interactive session); wine: here"""
    tr_dir = os.path.join(DRIVE, ".replay", f"{tag}-{os.getpid()}-{int(time.time() * 1000) % 10 ** 9}")
    os.makedirs(tr_dir)
    tr = os.path.join(tr_dir, "trace.jsonl")
    movie.write(tr, comment=tag)
    if host == "win":
        pin_rhost_py(sha)
        extra = "--headless" if headless else ""
        ns = argparse.Namespace(jobs=1, frames=stop, extra=extra, shot_at=shot_at)
        save = movie.save_dir()
        _, bd, res, out = RH.run_batch(ns, [("r", tr, save, ED)], tag, fetch=("rhost.log", "shot_*.png"))
        shutil.rmtree(tr_dir, ignore_errors=True)
        r = res.get("r") or {}
        if not r:
            print(out[-1500:])
        return r, os.path.join(bd, "r")
    if host == "farm":   # pictures: a real device under wine (llvmpipe), the movies' stand-in on (--fake-movie)
        bd, res = farm_batch([("r", tr, movie.save_dir(), ED)], tag, sha, fetch=("shot_*",) if shot_at else (), frames=stop, shot_at=shot_at,
                             extra="--headless" if headless else "--fake-movie" + (f" --draw-near {near}" if near else ""))
        shutil.rmtree(tr_dir, ignore_errors=True)
        return res["r"], os.path.join(bd, "r")
    ld = os.path.join(WINE_SESS, os.path.basename(tr_dir))
    stage_dir(ld, movie)
    shutil.copy(tr, os.path.join(ld, "trace.jsonl"))
    shutil.rmtree(tr_dir, ignore_errors=True)
    rdir = winpath(ld)
    args = ["--exe", f"{winpath(GAME_LOCAL)}\\{RH.EXES[ED]}", "--game", winpath(GAME_LOCAL), "--run", rdir,
            "--trace", rdir + "\\trace.jsonl", "--frames", str(stop)] + (["--headless"] if headless else []) + \
        (["--shot-at", shot_at] if shot_at else [])
    p = subprocess.Popen(wine_cmd(sha, args), stdout=open(os.path.join(ld, "stdout.txt"), "w"), stderr=subprocess.STDOUT,
                         env=wine_env(), start_new_session=True, cwd=ld)
    try:
        p.wait()
    finally:
        try:
            os.killpg(p.pid, signal.SIGKILL)
        except (ProcessLookupError, PermissionError):
            pass
    res = {}
    lp = os.path.join(ld, "rhost.log")
    for line in (open(lp, errors="replace").read().splitlines() if os.path.exists(lp) else []):
        if line.startswith("RESULT"):
            res = dict(kv.split("=", 1) for kv in line.split()[1:] if "=" in kv)
    if res and not shot_at:
        shutil.rmtree(ld, ignore_errors=True)            # kept only when the replay failed (its rhost.log) or holds pictures
    return res, ld


# ------------------------------------------------------------------ string columns for --watch (read by the client)
STR_EVERY = 10          # --watch with a string column and no --every: the strings are read every this many frames
_STR_FN = ("str", "text", "speaker", "shown", "dialog")


def is_str_watch(e):
    return bool(re.match(r"\s*(" + "|".join(_STR_FN) + r")\s*\(", e))


def str_watch(lv, V, e):
    """a string column's value now: text() the talk window's line (decoded, lines joined by ' / '), speaker() its name,
    shown() the part revealed so far, dialog() the open GoWndDialog's rows ('>' marks the cursor), str(VA[, N]) the
    marked-up string at VA (an expression, evaluated here) decoded — '' when there is none"""
    try:
        t = ast.parse(e.strip(), mode="eval").body
    except SyntaxError as x:
        raise SystemExit(f"bad --watch string column {e!r}: {x.msg}")
    if not (isinstance(t, ast.Call) and isinstance(t.func, ast.Name) and t.func.id in _STR_FN):
        raise SystemExit(f"bad --watch string column {e!r}: {' '.join(f + '()' for f in _STR_FN[1:])} or str(VA[, N])")
    f = t.func.id
    if f == "str":
        if not 1 <= len(t.args) <= 2:
            raise SystemExit(f"str(VA[, N]) in {e!r}")
        va = eval_exprs(lv, V, [ast.unparse(t.args[0])])[0]
        cap = int(V._const(t.args[1]) or 4096) if len(t.args) == 2 else 4096
        if va != int(va) or not 0x10000 <= va < 1 << 32:
            return ""
        sp, tx, _ = rt_text(read_cstr(lv, int(va), cap))
        return ((sp + ": ") if sp else "") + tx.replace("\n", " / ")
    if t.args:
        raise SystemExit(f"{f}() takes no arguments ({e!r})")
    if f == "dialog":
        d = dialog_state(lv)
        return "" if not d else " | ".join(("> " if k == d[1] else "") + x for k, x in enumerate(d[2]))
    w = wndtext_state(lv)
    if not w:
        return ""
    return {"text": w["text"], "speaker": w["speaker"], "shown": w["part"]}[f].replace("\n", " / ")


_STR_HELP = ("lower", "len")


def has_str(e):
    """does the expression call a string function (text() speaker() shown() dialog() str(VA[, N])) or hold a string literal?
    — then the CLIENT evaluates it (client_eval), between run chunks"""
    if not e:
        return False
    try:
        t = ast.parse(e.strip(), mode="eval")
    except SyntaxError:
        return False
    return any((isinstance(x, ast.Call) and isinstance(x.func, ast.Name) and x.func.id in _STR_FN + _STR_HELP)
               or (isinstance(x, ast.Constant) and isinstance(x.value, str)) for x in ast.walk(t))


def client_eval(lv, V, e):
    """an expression with string parts, evaluated here [rdfix4]: the string functions as --watch reads them (str_watch),
    string literals, `in` / `not in` (substring) / == / != on strings, lower(s), len(s), and / or / not / if-else; every
    subtree without a string part is one server eval (numbers as the VM computes them). → a str or a number"""
    try:
        tree = ast.parse(e.strip(), mode="eval").body
    except SyntaxError as x:
        raise SystemExit(f"bad expression {e!r}: {x.msg}")

    def ev(n):
        src = ast.unparse(n)
        if isinstance(n, ast.Constant):
            return n.value
        if not has_str(src):
            return eval_exprs(lv, V, [src])[0]
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in _STR_FN:
            return str_watch(lv, V, src)
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in _STR_HELP and len(n.args) == 1:
            v = ev(n.args[0])
            return str(v).lower() if n.func.id == "lower" else len(str(v))
        if isinstance(n, (ast.Tuple, ast.List)):
            return tuple(ev(x) for x in n.elts)
        if isinstance(n, ast.BoolOp):
            v = None
            for x in n.values:
                v = ev(x)
                if isinstance(n.op, ast.And) and not v or isinstance(n.op, ast.Or) and v:
                    return v
            return v
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.Not):
            return int(not ev(n.operand))
        if isinstance(n, ast.IfExp):
            return ev(n.body) if ev(n.test) else ev(n.orelse)
        if isinstance(n, ast.Compare):
            left = ev(n.left)
            for op, rn in zip(n.ops, n.comparators):
                right = ev(rn)
                ok = {ast.In: lambda: left in right, ast.NotIn: lambda: left not in right, ast.Eq: lambda: left == right,
                      ast.NotEq: lambda: left != right, ast.Lt: lambda: left < right, ast.LtE: lambda: left <= right,
                      ast.Gt: lambda: left > right, ast.GtE: lambda: left >= right}.get(type(op))
                if ok is None:
                    raise SystemExit(f"unsupported comparison in {e!r}")
                try:
                    if not ok():
                        return 0
                except TypeError:
                    raise SystemExit(f"{ast.unparse(n)!r}: compares a string with a number ({left!r}, {right!r})")
                left = right
            return 1
        raise SystemExit(f"{src!r}: string expressions take text() speaker() shown() dialog() str(VA[, N]), lower() len(), "
                         "'literals', in / == / !=, and / or / not / if-else (numbers inside them go to the server)")
    return ev(tree)


def split_until(e):
    """an --until with string parts → (server part or None, client part or None): a top-level `or`'s numeric operands
    stay exact on the server (checked every frame), the string ones are checked here between chunks"""
    if not has_str(e):
        return e, None
    t = ast.parse(e.strip(), mode="eval").body
    if isinstance(t, ast.BoolOp) and isinstance(t.op, ast.Or):
        num = [ast.unparse(x) for x in t.values if not has_str(ast.unparse(x))]
        txt = [ast.unparse(x) for x in t.values if has_str(ast.unparse(x))]
        return (" or ".join(f"({x})" for x in num) or None), " or ".join(f"({x})" for x in txt)
    return None, e


def split_segs(segs, k):
    """a `run` command's segments "m:n,m:n" → chunks of at most K frames each (same inputs, in order)"""
    out, cur, room = [], [], k
    for sg in filter(None, segs.split(",")):
        m, n = sg.rsplit(":", 1)
        n = int(n)
        while n > 0:
            t = min(n, room)
            cur.append(f"{m}:{t}"); n -= t; room -= t
            if room == 0:
                out.append(",".join(cur)); cur, room = [], k
    if cur:
        out.append(",".join(cur))
    return out


# ------------------------------------------------------------------ a run
class Run:
    def __init__(self, name, create=False, lock=True):
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9._-]*", name):
            raise SystemExit(f"bad run name {name!r}")
        self.name, self.dir = name, os.path.join(RUNS, name)
        if create:
            os.makedirs(self.dir, exist_ok=True)
        elif not os.path.exists(os.path.join(self.dir, "meta.json")):
            raise SystemExit(f"no run {name!r} (rd ls; rd new {name} --from ..)")
        self.lock = None
        if lock:
            self.lock = open(os.path.join(self.dir, ".lock"), "w")
            try:
                fcntl.flock(self.lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError:
                self.lock.close()
                js = [j for j in JOB.running_for("rd_run", name) if j != os.environ.get("JOB_ID")]
                raise SystemExit(f"run {name} is busy: " + (f"job {js[-1]} holds it — `rd wait {js[-1]}`" if js else
                                                           "another rd command is working on it — wait for it"))
        self.meta_p, self.sess_p, self.movie_p = (os.path.join(self.dir, f) for f in ("meta.json", "session.json", "movie.jsonl"))
        self.meta = json.load(open(self.meta_p)) if os.path.exists(self.meta_p) else {"checkpoints": {}, "poked": False}
        self.movie = Movie.load(self.movie_p) if os.path.exists(self.movie_p) else Movie()
        self.vars = Vars(self.dir)
        self.vars.exact = not self.meta.get("vm64", {}).get(self.meta.get("bin") or "", False)
        self.vars.split = not self.meta.get("fmt64", {}).get(self.meta.get("bin") or "", False)
        self.live, self.sess = None, None

    @property
    def host(self):
        return self.meta.get("host") or RD_HOST

    @property
    def sha(self):
        if os.environ.get("RD_BIN") == "current" or not self.meta.get("bin"):
            self.meta["bin"] = snapshot_exe()
        return self.meta["bin"]

    # ---- persistence
    def save_meta(self):
        self.meta["frame"] = self.movie.frame
        json.dump(self.meta, open(self.meta_p + ".tmp", "w"), indent=1)
        os.replace(self.meta_p + ".tmp", self.meta_p)

    def save_sess(self):
        json.dump(self.sess, open(self.sess_p + ".tmp", "w"))
        os.replace(self.sess_p + ".tmp", self.sess_p)

    def sync_movie(self):
        """the server's movie is the truth after any step / restore"""
        r = self.live.cmd("movie")
        self.movie = Movie.from_server(r, self.movie)
        self.movie.write(self.movie_p, comment=self.name, rel_to=self.dir)
        if "poked=1" in r:
            self.meta["poked"] = True
        self.save_meta()
        self.auto_snap()

    def auto_snap(self):
        """an automatic savestate at the head when the newest one at or before it is AUTO_EVERY frames back (the ring keeps
        AUTO_KEEP; binaries since rdfix3 keep every savestate across a search's re-anchor, older ones drop them all, as
        they drop the checkpoints' — epoch_check). `rd eval --at` /
        `rd scan` restore the nearest one at or before the frame they read (scan_frames) instead of a boot replay"""
        if AUTO_EVERY <= 0 or AUTO_KEEP <= 0 or not self.live or not self.sess:
            return
        f = self.movie.frame
        auto = [x for x in self.sess.setdefault("auto", []) if x[1] <= f]
        if any(f - x[1] < AUTO_EVERY for x in auto):
            return
        r = self.live.cmd("snap", check=False)
        if not r.startswith("ok"):
            return                                       # (pool exhausted: the checkpoints come first)
        self.epoch_check(r)
        self.sess.setdefault("auto", []).append([int(Live.kv(r)["id"]), f])
        self._auto_trim(AUTO_KEEP)
        self.save_sess()

    def _auto_trim(self, keep):
        auto = sorted(self.sess.get("auto", []), key=lambda x: x[1])
        busy = {v[0] for v in self.sess.get("snaps", {}).values()} | {self.sess.get("mark")} | \
               {u.get("sid") for u in self.meta.get("undo", []) if self.sid_ok(u)}
        while len(auto) > keep:
            sid, _ = auto.pop(0)
            if sid not in busy:
                self.live.cmd(f"free {sid}", check=False)
        self.sess["auto"] = auto

    def held_snaps(self):
        """the savestates this session holds for frames of the movie: [(frame, label, sid)] — checkpoints', the automatic
        ones, the undo stack's (each still to be checked against the movie's prefix after the restore)"""
        if not self.sess:
            return []
        cks = self.meta.get("checkpoints", {})
        out = [(sf, f"checkpoint {n}", sid) for n, (sid, sf) in (self.sess.get("snaps") or {}).items()
               if n in cks and cks[n]["frame"] == sf]
        out += [(sf, "an automatic savestate", sid) for sid, sf in self.sess.get("auto", [])]
        out += [(u["frame"], "an undo savestate", u["sid"]) for u in self.meta.get("undo", []) if self.sid_ok(u)]
        return [x for x in out if x[0] <= self.movie.frame]

    def vm_probe(self, lv):
        """does this binary's server compute at 53 bits? (0x30002fa0 + 0: 0x30002f80 under retail's 24-bit word) — once per
        binary, kept in meta; exact integer + / − (Vars._exact_add) only where it does not"""
        known = self.meta.setdefault("vm64", {})
        if self.sha not in known:
            pid = lv.prog(["805318560", "0", "+"])
            known[self.sha] = float(Live.kv(lv.cmd(f"eval {pid}"))["v"]) == 805318560.0
            self.save_meta()
        self.vars.exact = not known[self.sha]
        fmt = self.meta.setdefault("fmt64", {})
        if self.sha not in fmt:   # does it PRINT exactly? (old servers formatted under retail's 24-bit word: 536990291.2)
            pid = lv.prog(["0x2001d254"])
            fmt[self.sha] = Live.kv(lv.cmd(f"eval {pid}"))["v"] == "536990292"
            self.save_meta()
        self.vars.split = not fmt[self.sha]

    # ---- the session
    def attach(self, cached_only=False):
        """a live session at the movie's head: the cached one if it is still there and in step, else a fresh replay"""
        if self.live:
            return self.live
        lv = self._attach(cached_only)
        if lv:
            self.vm_probe(lv)
        return lv

    def _attach(self, cached_only=False):
        s = json.load(open(self.sess_p)) if os.path.exists(self.sess_p) else None
        if s and sess_alive(s) and s.get("bin") == self.sha:
            try:
                lv = Live(s["port"])
                if int(Live.kv(lv.cmd("ping"))["frame"]) == self.movie.frame:
                    self.live, self.sess = lv, s
                    return lv
                lv.close()
            except (OSError, SessionEnded):
                pass
        if cached_only:
            return None
        if s:
            kill_session(s)
            if s.get("mark") is not None:
                print("[the session was rebuilt (it ended, or the run moved to another build): `ram mark` has to be taken again]")
        t0 = time.time()
        # the checkpoints' savestates are re-taken on the way: replay to the earliest of the last CK_RETAKE, then step
        # checkpoint to checkpoint to the head (same inputs ⇒ same state: as valid as the ones the old session held)
        cks = self.meta.get("checkpoints", {})
        retake = sorted({c["frame"] for c in cks.values() if 1 <= c["frame"] <= self.movie.frame})[-CK_RETAKE:] if CK_RETAKE > 0 else []
        # … and the automatic savestates: every AUTO_EVERY frames back from the head (the newest AUTO_KEEP)
        autos = [self.movie.frame - AUTO_EVERY * k for k in range(1, AUTO_KEEP + 1)] if AUTO_EVERY > 0 and AUTO_KEEP > 0 else []
        autos = sorted(f for f in autos if f >= 1)
        retake = sorted(set(retake) | set(autos))
        h = spawn_live(self.name, self.movie, self.host, self.sha, upto=retake[0] if retake else None)
        try:
            self.live = Live(h["port"])
            k = Live.kv(self.live.cmd("ping"))
        except BaseException:
            kill_session(h)
            raise
        want = retake[0] if retake else self.movie.frame
        if int(k["frame"]) != want:
            kill_session(h, keep=True)
            raise SystemExit(f"the replayed session is at frame {k['frame']}, expected {want} (movie f{self.movie.frame}; "
                             f"see {h['rundir']}\\rhost.log on {h['host']})")
        self.sess = dict(h, epoch=int(k["epoch"]), snaps={}, auto=[], mark=None, bin=self.sha)
        if retake:
            try:
                got = self._retake(retake, cks, set(autos))
            except BaseException:
                self.live.close(); self.live = None
                kill_session(h)
                raise
            if got:
                print(f"[checkpoint savestates re-taken on the replay: {', '.join(got)}]")
        self.save_sess()
        self.save_meta()
        dt = time.time() - t0
        self.meta["last_spawn_s"] = round(dt, 1)
        if self.movie.frame > 2000 or os.environ.get("RD_VERBOSE"):
            print(f"[session started on {self.host} by replaying {self.movie.frame} frames in {dt:.1f}s]")
        return self.live

    def _retake(self, frames, cks, autos=()):
        """the fresh session stands at frames[0]: snap there and at every later frame in FRAMES, then run to the head
        (AUTOS: frames that become automatic savestates)"""
        lv, at, got, full = self.live, frames[0], [], False
        for f in frames + [self.movie.frame]:
            for a, b in self.movie.chunks(at, f):
                k = Live.kv(lv.cmd("run " + self.movie.run_args(a, b)))
                if int(k["frame"]) != b:
                    raise SystemExit(f"the replay stopped at frame {k['frame']} (run {a}..{b}: {k.get('stop')})")
            at = f
            names = sorted(n for n, c in cks.items() if c["frame"] == f)
            if not (names or f in autos) or full:
                continue
            r = lv.cmd("snap", check=False)
            if not r.startswith("ok"):
                full = True   # (pool exhausted: the rest load by replay)
                print(f"[re-taking checkpoint savestates stopped at f{f}: {r}]")
                continue
            self.epoch_check(r)
            sid = int(Live.kv(r)["id"])
            for n in names:
                self.sess["snaps"][n] = [sid, f]
            if f in autos:
                self.sess["auto"].append([sid, f])
            got += names
        return got

    def stop(self):
        s = json.load(open(self.sess_p)) if os.path.exists(self.sess_p) else None
        if s:
            kill_session(s)
            os.remove(self.sess_p)

    def epoch_check(self, r):
        e = Live.kv(r).get("epoch")
        if e and int(e) != self.sess["epoch"]:
            pinned = self.sess.get("mark_pinned") and self.sess.get("mark") is not None
            if self.sess.get("mark") is not None and not pinned:
                print("[the search re-anchored the savestates: the `ram mark` is gone — mark again]")
            # a pinned mark survives on the server (rebased: diffable, no longer an id): -1 here
            self.sess.update(epoch=int(e), snaps={}, auto=[], mark=-1 if pinned else None)

    def restart(self, why):
        """end this session and replay the movie into a fresh one (its savestates re-taken on the way)"""
        print(f"[{why}: restarting the session (a replay of {self.movie.frame} frames)]")
        if self.live:
            self.live.close()
        self.live = None
        self.stop()
        return self.attach()

    def snap(self):
        r = self.live.cmd("snap", check=False)
        if "anchor failed" in r:
            # rh_snap could not set up its base copy (binaries before rdfix3: a 300 MB contiguous block in a fragmented
            # address space; leg 13 f33752) — the session has no savestates until it restarts
            self.restart("the session's savestate store failed to re-anchor (rhost.log: 'cannot allocate the … base copy')")
            r = self.live.cmd("snap", check=False)
        if "pool exhausted" in r and self.sess and self._free_orphans():
            r = self.live.cmd("snap", check=False)           # savestates of checkpoints a load / rewind dropped go first
        if "pool exhausted" in r and self.sess and self.sess.get("auto"):
            self._auto_trim(0)                               # then the automatic ones
            self.save_sess()
            r = self.live.cmd("snap", check=False)
        if "pool exhausted" in r and self.sess and self._free_undo():
            r = self.live.cmd("snap", check=False)           # then the undo stack's (rd undo replays without them)
        if "pool exhausted" in r:
            cks = (self.sess or {}).get("snaps", {})
            raise SystemExit("savestate pool exhausted: free some with `rd ck " + self.name + " drop NAME` (live: "
                             + (", ".join(cks) or "none") + "), or `rd stop` + a replay")
        if not r.startswith("ok"):
            raise SystemExit(f"live: {r}  (command: snap)")
        self.epoch_check(r)
        return int(Live.kv(r)["id"])

    def _free_orphans(self):
        """free the savestates of checkpoints no longer listed (a `ck load` / rewind cut them; kept so far for `rd undo`,
        which replays without them) → how many"""
        cks, snaps = self.meta.get("checkpoints", {}), self.sess.get("snaps") or {}
        gone = [n for n in snaps if n not in cks]
        sids = {snaps.pop(n)[0] for n in gone}
        busy = {v[0] for v in snaps.values()} | {self.sess.get("mark")} | {x[0] for x in self.sess.get("auto", [])} | \
               {u.get("sid") for u in self.meta.get("undo", []) if self.sid_ok(u)}
        for sid in sids - busy:
            self.live.cmd(f"free {sid}", check=False)
        if gone:
            self.save_sess()
        return len(sids - busy)

    def _free_undo(self):
        """free the undo stack's savestates (not those a checkpoint or the mark shares) → how many"""
        busy = {v[0] for v in self.sess.get("snaps", {}).values()} | {self.sess.get("mark")} | {x[0] for x in self.sess.get("auto", [])}
        n = 0
        for u in self.meta.get("undo", []):
            if self.sid_ok(u) and u["sid"] not in busy:
                self.live.cmd(f"free {u['sid']}", check=False)
                u["sid"] = None
                n += 1
        if n:
            self.save_meta()
        return n

    def sid_ok(self, u):
        return bool(self.sess and u.get("sid") is not None and u.get("pid") == self.sess["pid"] and u.get("epoch") == self.sess["epoch"])

    def push_undo(self, tail=False):
        sid = None
        if self.live:
            try:
                sid = self.snap()
            except SystemExit as e:     # the undo savestate is only a shortcut: a full pool must not stop a `ck load` or rewind
                if "pool exhausted" not in str(e):
                    raise
                print("[savestate pool full: no undo savestate (`rd undo` will replay)]")
        u = {"sid": sid, "pid": self.sess and self.sess["pid"], "epoch": self.sess and self.sess["epoch"],
             "frame": self.movie.frame, "cks": dict(self.meta.get("checkpoints", {})), "tail": None}
        if tail:
            os.makedirs(os.path.join(self.dir, "undo"), exist_ok=True)
            u["tail"] = f"undo/{int(time.time() * 1000)}-f{self.movie.frame}.jsonl"
            self.movie.write(os.path.join(self.dir, u["tail"]), comment=self.name + " (undo copy)")
        stack = self.meta.setdefault("undo", [])
        stack.append(u)
        while len(stack) > 8:
            old = stack.pop(0)
            if self.sid_ok(old) and old["sid"] not in ({v[0] for v in self.sess["snaps"].values()} | {self.sess.get("mark")}
                                                       | {x[0] for x in self.sess.get("auto", [])}):
                self.live.cmd(f"free {old['sid']}", check=False)
            if old.get("tail") and os.path.exists(os.path.join(self.dir, old["tail"])):
                os.remove(os.path.join(self.dir, old["tail"]))
        self.save_meta()

    def drop_undo(self):
        stack = self.meta.get("undo", [])
        if not stack:
            return
        u = stack.pop()
        if self.live and self.sid_ok(u) and u["sid"] not in ({v[0] for v in self.sess["snaps"].values()} | {self.sess.get("mark")}
                                                              | {x[0] for x in self.sess.get("auto", [])}):
            self.live.cmd(f"free {u['sid']}", check=False)
        if u.get("tail") and os.path.exists(os.path.join(self.dir, u["tail"])):
            os.remove(os.path.join(self.dir, u["tail"]))
        self.save_meta()

    # ---- reading state
    def ev(self, *exprs):
        return eval_exprs(self.attach(), self.vars, exprs)

    def status_line(self):
        lv = self.attach()
        k = Live.kv(lv.cmd("ping"))
        names = [n for n, d in self.vars.defs.items() if d.get("status")]
        vals = self.ev(*names) if names else []
        s = f"frame {k['frame']}  rng {k['rng']}  " + "  ".join(f"{n}={fmt(v)}" for n, v in zip(names, vals))
        if self.meta.get("poked"):
            s += "  [POKED: memory was written by hand — this run's movie does not reproduce it]"
        return s

    # ---- acting
    def play(self, spec, until=None, avoid=None, watch=(), every=0, quiet=False, rows=40, undo=True, max_frames=None):
        lv = self.attach()
        items, capped = parse_spec(spec), False
        if max_frames:                                  # --max: the spec cut after this many frames
            total0 = sum(k for _m, k in items)
            if total0 > max_frames:
                cut, left = [], max_frames
                for m, k in items:
                    if left <= 0:
                        break
                    cut.append((m, min(k, left))); left -= k
                items, capped = cut, True
        segs, total = spec_to_run(items, lambda e: lv.prog(self.vars.compile(e)))
        if not total:
            raise SystemExit("empty input spec")
        if avoid and has_str(avoid):
            raise SystemExit("--avoid is numbers only (the server judges it every frame); strings go in --until")
        srv_until, cli_until = split_until(until) if until else (None, None)
        if cli_until:
            client_eval(lv, self.vars, cli_until)                       # (bad syntax fails before anything runs)
        swatch = [i for i, e in enumerate(watch) if is_str_watch(e)]   # string columns: read by the client between chunks
        nwatch = [e for i, e in enumerate(watch) if i not in swatch]
        if swatch:
            for i in swatch:
                str_watch(lv, self.vars, watch[i])                       # (bad syntax fails before anything runs)
        if swatch or cli_until:
            every = every or STR_EVERY
        if undo:
            self.push_undo()
        tail = ""
        if srv_until:
            tail += f" u={lv.prog(self.vars.program(srv_until))}"
        if avoid:
            tail += f" a={lv.prog(self.vars.program(avoid))}"
            if not quiet and self.ev(avoid)[0]:
                print(f"  [--avoid {avoid!r} already holds at f{self.movie.frame}: the play stops after its first frame]")
        ids, wsl = sampled_cols(lv, self.vars, nwatch)
        ev_names = [n for n, d in self.vars.defs.items() if d.get("event")]
        if len(ids) + len(ev_names) > MAX_SAMPLED:
            if not quiet:
                print(f"[--watch takes {len(ids)} of the {MAX_SAMPLED} sampled programs: events not tracked this call: "
                      f"{' '.join(ev_names[MAX_SAMPLED - len(ids):])}]")
            ev_names = ev_names[:MAX_SAMPLED - len(ids)]
        ids += [lv.prog(self.vars.program(e)) for e in ev_names]
        nw = len(ids) - len(ev_names)
        cols = list(nwatch) + ev_names
        if cols:
            tail += " s=" + ",".join(map(str, ids))
            tail += f" e={every if (every and nwatch and not swatch) else 1}"
        t0 = time.time()
        start = self.movie.frame
        # one `run` — or, with string columns, one per EVERY frames (the strings read after each, as the state stands)
        chunks = split_segs(segs, every) if (swatch or cli_until) else [segs]
        k, ran, samples, strs = {}, 0, [], {}
        for ch in chunks:
            k = Live.kv(lv.cmd(f"run {ch}{tail}"))
            ran += int(k["ran"])
            if k.get("samples"):
                samples.append(k["samples"])
            if swatch:
                strs[int(k["frame"])] = [str_watch(lv, self.vars, watch[i]) for i in swatch]
            if k["stop"] in ("until", "avoid"):
                break
            if cli_until and client_eval(lv, self.vars, cli_until):
                k = dict(k, stop="until")
                break
        dt = time.time() - t0
        self.sync_movie()
        self.save_sess()
        out = {"ran": ran, "stop": k["stop"], "frame": int(k["frame"]), "rows": [], "events": [], "wall": dt, "capped": capped,
               "until_every": every if cli_until else 0}
        if cols and samples:
            prev = None
            for f, vals in parse_samples(";".join(samples)):
                if nwatch and not swatch and (not every or (f - start) % every == 0):
                    out["rows"].append((f, fold_row(vals[:nw], wsl)))
                if swatch and f in strs:
                    strs[f] = (fold_row(vals[:nw], wsl), strs[f])
                evs = vals[nw:]
                if prev is not None:
                    for n, x, y in zip(ev_names, prev, evs):
                        if x != y:
                            out["events"].append((f, n, x, y))
                prev = evs
        if swatch:                                   # the rows: numbers + strings in --watch order, repeats folded
            last, same = None, 0
            for f in sorted(strs):
                v = strs[f]
                nums, sv = v if isinstance(v, tuple) else ([None] * len(nwatch), v)
                it_n, it_s, row = iter(nums), iter(sv), []
                for i in range(len(watch)):
                    row.append(next(it_s) if i in swatch else next(it_n))
                if row == last:
                    same += 1
                    continue
                out["rows"].append((f, row))
                last = row
            out["folded"] = same
        if not quiet:
            print(f"ran {out['ran']} ticks ({out['stop']}) in {dt:.2f}s = {out['ran'] / max(dt, 1e-3):.0f}/s  " + self.status_line())
            if cli_until:
                print(f"  [--until's string part checked every {every} frames (--every N; the numeric `or` operands every frame)]")
            if capped and out["stop"] not in ("until", "avoid"):
                print(f"  [STOPPED at the --max cap: {max_frames} frames of the spec played"
                      + (f"; --until {until!r} never turned true" if until else "") + "]")
            by = {}
            for f, n, x, y in out["events"]:
                by.setdefault(n, []).append((f, x, y))
            busy = {n for n, v in by.items() if len(v) > 8}
            for n in sorted(busy):
                v = by[n]
                vals = [x[1] for x in v] + [v[-1][2]]
                print(f"  {n}: {len(v)} changes f{v[0][0]}..f{v[-1][0]}, {fmt(v[0][1])} → {fmt(v[-1][2])} (range {fmt(min(vals))}..{fmt(max(vals))})")
            sparse = [e for e in out["events"] if e[1] not in busy]
            for f, n, x, y in sparse[:60]:
                print(f"  f{f}: {n} {fmt(x)} → {fmt(y)}")
            if len(sparse) > 60:
                print(f"  … {len(sparse) - 60} more events")
            if watch:
                print("  frame  " + "  ".join(watch) + (f"   (strings read every {every} frames; unchanged rows folded: "
                                                        f"{out.get('folded', 0)})" if swatch else ""))
                if len(out["rows"]) > rows:
                    print(f"  … {len(out['rows']) - rows} earlier rows not shown (--rows N)")
                for f, vals in out["rows"][-rows:]:
                    print(f"  {f:6d} " + "  ".join(repr(v) if isinstance(v, str) else "?" if v is None else fmt(v) for v in vals))
        return out

    def load_frame(self, frame, sid=None, movie=None):
        """go to FRAME of this movie (or of MOVIE: an undo's copy): by savestate when one is held, else by replay"""
        if sid is not None and self.live:
            t0 = time.time()
            r = self.live.cmd(f"restore {sid}", check=False)
            dt = time.time() - t0
            if r.startswith("ok") and int(Live.kv(r)["frame"]) == frame:
                self.sync_movie()
                return f"savestate, {dt * 1000:.1f} ms round trip"
        if self.live:
            self.live.close()
        self.stop()
        self.live = None
        self.movie = (movie or self.movie).truncated(frame)
        self.movie.write(self.movie_p, comment=self.name, rel_to=self.dir)
        self.save_meta()
        t0 = time.time()
        self.attach()
        return f"replay, {time.time() - t0:.1f}s"

    def close(self):
        if self.live:
            self.live.close()
            self.live = None
        if self.lock:
            self.lock.close()
            self.lock = None


def fmt(v):
    if isinstance(v, float) and v != int(v):
        return f"{v:.4f}".rstrip("0").rstrip(".")
    return str(int(v))


# ------------------------------------------------------------------ earlier frames: rd scan / rd eval --at-frame
def replay_window(lv, movie, at, lo, hi, V, exprs, probe=None):
    """LV stands at frame AT (≤ LO) of MOVIE: feed it MOVIE's inputs to LO, then sample EXPRS after every tick LO..HI
    (PROBE(lv) instead, with LO == HI: [(LO, its result)] — any reads at that frame: rd ram read --at)"""
    k = Live.kv(lv.cmd("ping"))
    if int(k["frame"]) != at:
        raise SystemExit(f"scan: the session is at frame {k['frame']}, expected {at}")
    for a, b in movie.chunks(at, lo):
        k = Live.kv(lv.cmd("run " + movie.run_args(a, b)))
        if int(k["frame"]) != b:
            raise SystemExit(f"scan: the replay stopped at frame {k['frame']} (run {a}..{b}: {k.get('stop')})")
    if probe is not None:
        return [(lo, probe(lv))]
    if lo == hi:
        return [(lo, eval_exprs(lv, V, exprs))]
    ids, sl = sampled_cols(lv, V, exprs)
    first = [x if isinstance(x, int) else float(f"{x:.9g}")      # (as the samples print: 9 digits for non-integers)
             for x in map(pnum, Live.kv(lv.cmd("eval " + ",".join(map(str, ids))))["v"].split(":"))]
    rows = [(lo, fold_row(first, sl))]
    for a, b in movie.chunks(lo, hi):
        k = Live.kv(lv.cmd(f"run {movie.run_args(a, b)} s={','.join(map(str, ids))} e=1"))
        got = parse_samples(k.get("samples"))
        if int(k["frame"]) != b or len(got) != b - a:
            raise SystemExit(f"scan: run {a}..{b} ended at frame {k['frame']} with {len(got)} rows")
        rows += [(f, fold_row(v, sl)) for f, v in got]
    return rows


def scan_frames(movie, V, lo, hi, exprs, host, sha, live_run=None, tag="scan", probe=None):
    """EXPRS at every frame LO..HI of MOVIE's replay → (rows, info). Never changes a run: the run's live session from the
    nearest savestate it holds at or before LO — a checkpoint's, an automatic one (Run.auto_snap), an undo one — then back
    to its head; else a fresh side session replaying from boot"""
    t0, info = time.time(), {}
    if live_run is not None:
        # no live savestate at or before LO at least as near as a restart would give (the session ended, or a search
        # re-anchored the savestates): (re)start the run's own session — it re-takes the last CK_RETAKE checkpoints' and the
        # automatic savestates (every AUTO_EVERY frames, the last AUTO_KEEP) on its replay — when that costs at most twice a
        # side replay to LO; this look and every later one are then restores, not boot replays
        cks = live_run.meta.get("checkpoints", {})
        lv = live_run.attach(cached_only=True)
        head = live_run.movie.frame
        held = [x[0] for x in live_run.held_snaps() if x[0] <= lo] if lv else []
        ck_frames = sorted({c["frame"] for c in cks.values() if 1 <= c["frame"] <= head})[-CK_RETAKE:] if CK_RETAKE > 0 else []
        after = [f for f in ck_frames if f <= lo]
        if AUTO_EVERY > 0 and AUTO_KEEP > 0:
            after += [head - AUTO_EVERY * k for k in range(1, AUTO_KEEP + 1) if 1 <= head - AUTO_EVERY * k <= lo]
        gain = max(after, default=None)                 # the nearest savestate a restart would hold
        if gain is not None and not (held and max(held) >= min(gain, lo - 2 * AUTO_EVERY)) \
                and not (lv and (head <= lo or live_run.meta.get("poked"))) and head - lo <= lo:
            if lv:
                print("[the run's session holds no savestate near the frame: restarting it to re-take them]")
                live_run.live.close(); live_run.live = None
                live_run.stop()
            live_run.attach()
    if live_run is not None and live_run.live:
        r, lv = live_run, live_run.live
        if r.movie.frame <= lo:
            rows = replay_window(lv, movie, r.movie.frame, lo, hi, V, exprs, probe)
            return rows, dict(how="the run's live session at its head", host=r.sess.get("host"), reach=lo - r.movie.frame,
                              wall=time.time() - t0)
        cands = sorted((x for x in r.held_snaps() if x[0] <= lo), reverse=True)
        if cands:
            sr = lv.cmd("snap", check=False)
            if sr.startswith("ok") and int(Live.kv(sr).get("epoch", -1)) == r.sess.get("epoch"):
                here = int(Live.kv(sr)["id"])
                try:
                    for sf, what, sid in cands[:4]:
                        rr = lv.cmd(f"restore {sid}", check=False)
                        if rr.startswith("ok") and int(Live.kv(rr)["frame"]) == sf and \
                                Movie.same_prefix(Movie.from_server(lv.cmd("movie"), movie).ops, movie.ops, sf):
                            rows = replay_window(lv, movie, sf, lo, hi, V, exprs, probe)
                            return rows, dict(how=f"the run's live session from {what} (f{sf})", host=r.sess.get("host"),
                                              reach=lo - sf, wall=time.time() - t0)
                        print(f"[{what}'s savestate (f{sf}) is not this movie's any more: trying an older one]")
                finally:
                    lv.cmd(f"restore {here}")
                    lv.cmd(f"free {here}")
                    k = Live.kv(lv.cmd("ping"))
                    if int(k["frame"]) != r.movie.frame:
                        raise SystemExit(f"scan: the run's session did not return to its head (f{k['frame']}, movie f{r.movie.frame})")
            elif sr.startswith("ok"):
                lv.cmd(f"free {Live.kv(sr)['id']}", check=False)
                r.epoch_check(sr)
                r.save_sess()
    lo = max(lo, 1)                                     # a session starts serving after the first Present: frame 1
    h = spawn_live(tag, movie.truncated(hi), host, sha, upto=lo, idle=300)
    try:
        lv = Live(h["port"])
        try:
            lv.cmd("ping")
            t1 = time.time()
            rows = replay_window(lv, movie, lo, lo, hi, V, exprs, probe)
            t2 = time.time()
        finally:
            lv.close()
    finally:
        kill_session(h)
    return rows, dict(how="a fresh session replaying from boot", host=h["host"], reach=lo, wall=time.time() - t0,
                      spawn=t1 - t0, sample=t2 - t1)


# ------------------------------------------------------------------ start points, saves
def save_digest(d):
    """content digest of a FALCOM\\ys6_win tree (file names + bytes), 12 hex"""
    return hashlib.sha256(json.dumps(RH.profile_hashes(d), sort_keys=True).encode()).hexdigest()[:12]


def save_slots(d):
    return sorted(f for f in os.listdir(d) if re.fullmatch(r"ys[6f]_\d\d\.nacci", f, re.I)) if os.path.isdir(d) else []


def store_save(src):
    """a FALCOM\\ys6_win tree → tests/scenarios/_saves/<digest>/ (user data, gitignored) → (digest, path)"""
    digest = save_digest(src)
    dst = os.path.join(SCEN_SAVES, digest)
    if not os.path.isdir(dst):
        os.makedirs(SCEN_SAVES, exist_ok=True)
        tmp = dst + f".tmp{os.getpid()}"
        shutil.copytree(src, tmp)
        os.replace(tmp, dst)
    return digest, dst


def save_path(arg):
    if os.path.isdir(arg):
        return os.path.abspath(arg)
    hits = [d for d in (os.listdir(SCEN_SAVES) if os.path.isdir(SCEN_SAVES) else []) if d.startswith(arg) and os.path.isdir(os.path.join(SCEN_SAVES, d))]
    if len(hits) != 1:
        raise SystemExit(f"save:{arg}: {'no' if not hits else 'ambiguous'} match in {SCEN_SAVES}")
    return os.path.join(SCEN_SAVES, hits[0])


def scenario_ref(name):
    """the "savefile" ref scenario NAME starts from ("inputs" variants: their base's), as a Movie ref"""
    tr = os.path.join(RH.SCEN, name, "trace.jsonl")
    h = RH.trace_header(tr)
    ref, base_dir = h["savefile"], os.path.dirname(tr)
    while h["inputs"] and ref is None:
        btr = os.path.join(RH.SCEN, RH.scenario_ref(h["inputs"], tr), "trace.jsonl")
        h = RH.trace_header(btr)
        ref, base_dir = h["savefile"], os.path.dirname(btr)
    if not ref or ref == "@fresh":
        return "@fresh"
    if ref.startswith("@scenario:"):
        return ref
    return os.path.normpath(os.path.join(base_dir, ref))


def resolve_start(src):
    """--from → (Movie, replay source trace or None, frame limit)"""
    if src == "fresh":
        return Movie("@fresh", [], 1), None, None
    if src.startswith("end:"):
        name = src[4:]
        if not os.path.exists(os.path.join(RH.SCEN, name, "trace.jsonl")):
            raise SystemExit(f"--from {src}: no scenario {name}")
        RH.ensure_profile(name)
        return Movie(f"@scenario:{name}", [], 1), None, None
    if src.startswith("save:"):
        return Movie(save_path(src[5:]), [], 1), None, None
    m = re.fullmatch(r"([^:@]+)(?::([^@]+))?(?:@(\d+))?", src)
    if not m:
        raise SystemExit(f"--from {src!r}: fresh | SCENARIO[@F] | RUN[:CHECKPOINT|@F] | end:SCENARIO | save:DIGEST")
    name, ck, fr = m.group(1), m.group(2), m.group(3) and int(m.group(3))
    rd = os.path.join(RUNS, name)
    if os.path.exists(os.path.join(rd, "movie.jsonl")):
        mv = Movie.load(os.path.join(rd, "movie.jsonl"))
        if ck:
            cks = json.load(open(os.path.join(rd, "meta.json"))).get("checkpoints", {})
            if ck not in cks:
                raise SystemExit(f"run {name} has no checkpoint {ck!r} ({', '.join(cks) or 'none'})")
            fr = cks[ck]["frame"]
        return (mv.truncated(fr) if fr is not None else mv), None, None
    tr = os.path.join(RH.SCEN, name, "trace.jsonl")
    if os.path.exists(tr):
        return Movie(scenario_ref(name), [], 0, RH.trace_header(tr)["ini"], RH.trace_header(tr)["save_patch"], Movie.load(tr).pokes), tr, fr
    raise SystemExit(f"--from {src!r}: no such run or scenario")


# ------------------------------------------------------------------ commands
def cmd_new(a):
    if RD_HOST not in HOSTS:
        raise SystemExit(f"RD_HOST={RD_HOST!r}: win | wine | farm")
    rd = os.path.join(RUNS, a.run)
    if os.path.exists(os.path.join(rd, "meta.json")):
        if not a.force:
            raise SystemExit(f"run {a.run} exists (--force replaces it)")
        r = Run(a.run); r.stop(); r.close()
        shutil.rmtree(rd)
    mv, trace, limit = resolve_start(a.src)
    for o in a.ini or ():   # a crafted precondition (e.g. config.GameClearFlag=1): an {"ini": …} line in the filed trace
        k, _, v = o.partition("=")
        sec, _, key = k.rpartition(".")
        if not key or not _:
            raise SystemExit(f"--ini {o!r}: SECTION.KEY=VALUE (SECTION empty = before the first section: .KEY=VALUE)")
        mv.ini = dict(mv.ini); mv.ini.setdefault(sec, {})[key] = v
    for o in a.save_patch or ():   # a crafted start save (e.g. ys6_37.nacci:difficulty=2): {"save_patch": …} in the filed trace
        fn, _, kv = o.partition(":")
        k, _, v = kv.partition("=")
        if not fn.endswith(".nacci") or not k or not v:
            raise SystemExit(f"--save-patch {o!r}: ys6_NN.nacci:FIELD=VALUE (tools/formats/nacci.py FIELDS)")
        mv.patch = json.loads(json.dumps(mv.patch)); mv.patch.setdefault(fn, {})[k] = int(v, 0)
    r = Run(a.run, create=True)
    r.meta.update(created=time.strftime("%Y-%m-%d %H:%M:%S"), start=a.src, ed=ED, host=RD_HOST, bin=snapshot_exe())
    r.movie = mv
    t0 = time.time()
    if trace:
        lost = sorted({k for l in open(trace) if l.startswith("{") for k in ("pad", "mouse", "blur", "post", "fps") if k in json.loads(l)})
        if lost:   # the movie holds keys and pokes only: a session rebuilt from it, and a filed copy, would play something else
            r.meta["lost"] = lost
            print(f"[note: {a.src} has {', '.join(lost)} events the movie does not carry: this run cannot be filed]")
        h = spawn_live(a.run + "-new", mv, r.host, r.sha, src_trace=trace, limit=limit)
        try:
            r.live = Live(h["port"])
            k = Live.kv(r.live.cmd("ping"))
        except BaseException:
            kill_session(h)
            raise
        r.sess = dict(h, epoch=int(k["epoch"]), snaps={}, mark=None, bin=r.sha)
        r.sync_movie()
        r.save_sess()
    else:
        r.movie.write(r.movie_p, comment=a.run, rel_to=r.dir)
        r.save_meta()
        r.attach()
    dt = time.time() - t0
    r.meta["start_s"] = round(dt, 1)
    r.save_meta()
    print(f"[session up on {r.host} ({r.sess['rundir']}) in {dt:.1f}s, frame {r.movie.frame}, binary {r.sha}]")
    print(f"run {a.run}: {r.status_line()}")
    r.close()


def cmd_play(a):
    r = Run(a.run)
    r.play(a.spec, until=a.until, avoid=a.avoid, watch=split_top(a.watch), every=a.every, rows=a.rows, max_frames=a.max)
    r.close()


TAP_N = 40       # rd tap: taps when --n is not given
TAP_MAX = 3000   # rd tap --until: the default frame cap (`--max N`; 0 = none). Without --until, only an explicit --max caps


def cmd_tap(a):
    """(KEY .*gap) x n — capped at --max frames (default TAP_MAX): an --until that never turns true (`wscr == 0` on a map
    with an ambient script: wscr stays 1 there while Adol is free) ran 10,400 frames twice in leg 12. Whatever ends it
    early or late is said: the --until, the --avoid, the --max cap, or the --n taps (default 40)"""
    r = Run(a.run)
    nn = TAP_N if a.n is None else a.n
    per = sum(n for _m, n in parse_spec(f"{a.spec} .*{a.gap}"))     # frames per tap
    n, cap = nn, (a.max if a.max is not None else (TAP_MAX if a.until else 0))
    if cap and per and n * per > cap:
        n = max(1, cap // per)
    out = r.play(f"({a.spec} .*{a.gap})x{n}", until=a.until, avoid=a.avoid, watch=split_top(a.watch), every=a.every, rows=a.rows)
    if out["stop"] == "avoid":
        print(f"  [--avoid {a.avoid!r} fired at f{out['frame']}, after {out['ran']} frames: the taps stopped there]")
    elif out["stop"] != "until" and n < nn:
        print(f"  [STOPPED at the --max cap: {out['ran']} frames ({n} of the {nn} taps) and "
              + (f"--until {a.until!r} never turned true" if a.until else "no --until")
              + ". Read state before tapping on (rd status / rd map R dialog); `wscr` stays ≥ 1 on maps with an ambient "
              f"script — test the dialog instead. More: --max {cap * 2} (0 = no cap)]")
    elif out["stop"] != "until" and a.until:
        print(f"  [STOPPED at the --n cap: {n} taps{' (the default --n ' + str(TAP_N) + ')' if a.n is None else ''} = "
              f"{out['ran']} frames, and --until {a.until!r} never turned true. More taps: --n {n * 4}"
              + (f" (the --max cap {cap} frames still applies)" if cap else "") + "]")
    r.close()


def cmd_text(a):
    """the open talk window's text (GoWndText: speaker, the line decoded from its markup, how much is revealed) and the
    open GoWndDialog's rows — what the screen shows in words. --raw: the marked-up bytes too"""
    r = Run(a.run)
    lv = r.attach()
    t, d = wndtext_state(lv), dialog_state(lv)
    if not t and not d:
        print("no text window and no dialog open (rd map R actors / rd status / rd look for the rest)")
    if t:
        print(f"text window {t['obj']:08x}: {t['shown']}/{t['total']} glyphs revealed" + (", all shown" if t["whole"] else "")
              + (", ended" if t["done"] else ""))
        if t["speaker"]:
            print(f"  speaker: {t['speaker']}")
        for ln in (t["text"] or "").splitlines():
            print(f"  | {ln}")
        if t["part"] != t["text"]:
            print(f"  (shown so far: …{t['part'][-60:]!r})")
        if a.raw:
            print(f"  raw: {t['raw']!r}")
    if d:
        w, curs, rows = d
        print(f"dialog {w:08x}: cursor {curs}")
        for k, x in enumerate(rows):
            print(f"  {'>' if k == curs else ' '}{k:2d} {x}")
    r.close()


def cmd_status(a):
    r = Run(a.run)
    print(r.status_line())
    if a.hash:
        k = Live.kv(r.attach().cmd("hash"))
        print("hash " + "  ".join(f"{x}={k[x]}" for x in ("full", "sem", "d3d", "bytes") if x in k))
    s = r.sess or {}
    print(f"host {r.host}  session {s.get('rundir')}  binary {r.sha}" + (f"  start {r.meta['start']}" if r.meta.get("start") else ""))
    cks = r.meta.get("checkpoints", {})
    if cks:
        print("checkpoints: " + "  ".join(f"{n}@{c['frame']}" for n, c in sorted(cks.items(), key=lambda kv: kv[1]["frame"])))
    r.close()


def cmd_eval(a):
    r = Run(a.run)
    if a.at or a.at_frame is not None:
        cks = r.meta.get("checkpoints", {})
        if a.at and a.at not in cks:
            raise SystemExit(f"no checkpoint {a.at!r} ({', '.join(cks) or 'none'})")
        fr = cks[a.at]["frame"] if a.at else a.at_frame
        if not 0 <= fr <= r.movie.frame:
            raise SystemExit(f"frame {fr} is outside the movie (0..{r.movie.frame})")
        strs = any(has_str(e) for e in a.exprs)
        probe = (lambda lv: [client_eval(lv, r.vars, e) if has_str(e) else eval_exprs(lv, r.vars, [e])[0] for e in a.exprs]) \
            if strs else None
        rows, info = scan_frames(r.movie, r.vars, fr, fr, [] if strs else a.exprs, r.host, r.sha, live_run=r, tag=f"{r.name}-at",
                                 probe=probe)
        vals = rows[0][1]
        print(f"at {'checkpoint ' + a.at + ', ' if a.at else ''}frame {fr} ({info['how']}, {info['host']}, {info['wall']:.1f}s); "
              f"the run stays at frame {r.movie.frame}")
    else:
        lv = r.attach()
        vals = [client_eval(lv, r.vars, e) if has_str(e) else None for e in a.exprs]
        num = [e for e, v in zip(a.exprs, vals) if not has_str(e)]
        got = iter(eval_exprs(lv, r.vars, num) if num else [])
        vals = [v if has_str(e) else next(got) for e, v in zip(a.exprs, vals)]
    for e, v in zip(a.exprs, vals):
        if isinstance(v, str):
            print(f"{e} = {v!r}")
            continue
        if not a.raw and isinstance(v, float) and r.vars.is_int_expr(e):
            v = int(round(v))   # (an integer expression: a float here is a sum of parts or an old server's rounding)
        print(f"{e} = {repr(v) if a.raw else fmt(v)}" + (f"  (0x{int(v) & 0xffffffff:x})" if isinstance(v, int) and abs(v) > 9 else ""))
    r.close()


def scan_filter(rows, lo, nw, every=0, changes=False, where=False):
    out, prev = [], None
    for f, v in rows:
        if every and (f - lo) % every:
            continue
        if where and not v[nw]:
            continue
        if changes and prev is not None and v[:nw] == prev:
            continue
        out.append((f, v[:nw]))
        prev = v[:nw]
    return out


def cmd_scan(a):
    exprs = split_top(a.watch)
    if not exprs:
        raise SystemExit("--watch EXPR,EXPR..: what to read at each frame")
    if any(is_str_watch(e) for e in exprs):
        raise SystemExit("scan reads numbers: string columns (text() speaker() shown() dialog() str(VA)) work in play / tap / "
                         "walk --watch; at an earlier frame: rd ram R str VA --text --at-frame F")
    view = Run(a.run, lock=False)
    src = Run(a.at_run, lock=False) if a.at_run else view
    V = Vars(view.dir, also=[src.dir] if a.at_run else ())
    V.exact, V.split = src.vars.exact, src.vars.split
    live_run = None
    if not a.fresh and not a.at_run:
        try:
            live_run = Run(a.run)
        except SystemExit:
            live_run = None
    try:
        movie = (live_run or src).movie
        lo, hi = a.frm, movie.frame if a.to is None else a.to
        if not 0 <= lo <= hi <= movie.frame:
            raise SystemExit(f"--from {lo} --to {hi}: the movie of {src.name} is 0..{movie.frame}")
        cols = exprs + ([a.where] if a.where else [])
        rows, info = scan_frames(movie, V, lo, hi, cols, src.host, src.meta.get("bin") or snapshot_exe(), live_run=live_run, tag=f"{a.run}-scan")
    finally:
        if live_run:
            live_run.close()
    shown = scan_filter(rows, lo, len(exprs), a.every, a.changes, bool(a.where))
    sampled = len(rows)
    print(f"scan {src.name} f{rows[0][0]}..f{hi}: {sampled} frames in {info['wall']:.1f}s — {info['how']} on {info['host']}, "
          f"{info['reach']} ticks to f{rows[0][0]}" + (f" (spawn + replay {info['spawn']:.1f}s, sampling {info['sample']:.2f}s = "
                                                     f"{sampled / max(info['sample'], 1e-3):.0f} frames/s)" if "spawn" in info else "")
          + (f"; {len(shown)} rows shown" if len(shown) != len(rows) else ""))
    print("  frame  " + "  ".join(exprs))
    show = (lambda x: repr(x)) if a.raw else fmt
    for f, v in shown:
        print(f"  {f:6d} " + "  ".join(show(x) for x in v))


def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


def addr_arg(r, s):
    """a VA: hex (0x optional: `578a80`, `0x578a80`) or any expression (`u32(0x578bfc) + 232*22 + 0x54`, a name)"""
    if re.fullmatch(r"(0x)?[0-9a-fA-F]+", s.strip()):
        return int(s, 16)
    v = r.ev(s)[0]
    if v != int(v) or not 0 <= v < 1 << 32:
        raise SystemExit(f"{s!r} = {v}: not an address")
    return int(v)


def cmd_ram(a):
    r = Run(a.run)
    if a.op == "list":
        for n, d in sorted(r.vars.defs.items()):
            what = d.get("expr") or f"{d.get('type', 's32')} @ {d['addr']}"
            flags = "".join(f" [{f}]" for f in ("status", "event", "unvalidated") if d.get(f))
            line = f"{n:16s} {what:44s}{flags}"
            note = d.get("note", "")
            if note and len(line) + len(note) > 200:
                print(f"{line}\n{'':17s}— {note}")             # (a long expression: the note on its own line)
            else:
                print(f"{line}  {note}" if note else line)
    elif a.op == "status":
        print(r.status_line())
    elif a.op in ("read", "dwords", "str"):
        if not a.args:
            raise SystemExit(f"rd ram R {a.op} VA [N] [--at CK | --at-frame F]" + (" [--text] [--raw]" if a.op == "str" else ""))
        V = r.vars

        def probe(lv):
            """the reads at this state: the address expression evaluated HERE (a pointer moves with the frame)"""
            s0 = a.args[0]
            if re.fullmatch(r"(0x)?[0-9a-fA-F]+", s0.strip()):
                va = int(s0, 16)
            else:
                v = eval_exprs(lv, V, [s0])[0]
                if v != int(v) or not 0 <= v < 1 << 32:
                    raise SystemExit(f"{s0!r} = {v}: not an address")
                va = int(v)
            if a.op == "str":
                cap = int(a.args[1], 0) if len(a.args) > 1 else 4096
                if va < 0x10000:
                    return va, None
                return va, read_cstr(lv, va, cap)
            n = int(a.args[1], 0) if len(a.args) > 1 else (64 if a.op == "read" else 16)
            r_ = lv.cmd(f"r {va:x} {n if a.op == 'read' else n * 4}", check=False)
            if not r_.startswith("ok"):
                raise SystemExit(f"{a.args[0]} = 0x{va:x}: unreadable ({r_})" + (" — a null pointer: is the window open?" if va < 0x10000 else ""))
            return va, bytes.fromhex(r_.split()[1])
        if a.at or a.at_frame is not None:
            cks = r.meta.get("checkpoints", {})
            if a.at and a.at not in cks:
                raise SystemExit(f"no checkpoint {a.at!r} ({', '.join(cks) or 'none'})")
            fr = cks[a.at]["frame"] if a.at else a.at_frame
            if not 0 <= fr <= r.movie.frame:
                raise SystemExit(f"frame {fr} is outside the movie (0..{r.movie.frame})")
            rows, info = scan_frames(r.movie, r.vars, fr, fr, [], r.host, r.sha, live_run=r, tag=f"{r.name}-at", probe=probe)
            va, h = rows[0][1]
            print(f"at {'checkpoint ' + a.at + ', ' if a.at else ''}frame {fr} ({info['how']}, {info['host']}, {info['wall']:.1f}s); "
                  f"the run stays at frame {r.movie.frame}")
        else:
            va, h = probe(r.attach())
        if a.op == "read":
            for i in range(0, len(h), 16):
                row = h[i:i + 16]
                dw = " ".join(f"{int.from_bytes(row[j:j + 4], 'little'):08x}" for j in range(0, len(row) - 3, 4))
                print(f"{va + i:08x}  {dw}  {''.join(chr(b) if 32 <= b < 127 else '.' for b in row)}")
        elif a.op == "dwords":
            for i in range(len(h) // 4):
                u = int.from_bytes(h[i * 4:i * 4 + 4], "little")
                f = struct.unpack("<f", h[i * 4:i * 4 + 4])[0]
                print(f"{va + i * 4:08x}  [{i:3d}]  {u:08x}  {s32(u):>11d}" + (f"  {f:.6g}" if u and 1e-6 < abs(f) < 1e9 else ""))
        elif h is None:
            raise SystemExit(f"{a.args[0]} = 0x{va:x}: a null pointer (no such object now: is the window open?)")
        elif a.text:
            sp, tx, total = rt_text(h)
            print((f"speaker: {sp}\n" if sp else "") + "\n".join(f"| {ln}" for ln in tx.splitlines())
                  + f"\n({len(h)} bytes, {total} counted glyphs)")
            if a.raw:
                print(repr(h.decode("cp932", errors="replace")))
        else:
            print(repr(h.decode("cp932", errors="replace")))
            if len(h) >= (int(a.args[1], 0) if len(a.args) > 1 else 4096):
                print(f"  [cut at {len(h)} bytes: no NUL yet — `str VA N` reads more]")
    elif a.op == "define":
        if not a.args:
            raise SystemExit("rd ram R define NAME --addr HEX [--type u8|s8|u16|s16|u32|s32|f32|f64] | --expr EXPR [--status] [--event] [--note ..]")
        d = {}
        old = r.vars.defs.get(a.args[0])
        shared = a.shared
        if a.expr:
            d["expr"] = a.expr
        elif a.addr:
            d.update(addr=f"0x{int(a.addr, 16):x}", type=a.type)
            if a.type not in TYPES:
                raise SystemExit(f"--type: one of {' '.join(TYPES)}")
        elif old is not None and (a.note is not None or a.status or a.event):
            # a note / flags added to a name as it is: kept where it lives (tools/drive/vars.json or the run's)
            d = dict(old)
            shared = shared or a.args[0] in json.load(open(VARS))
        else:
            raise SystemExit("define needs --addr or --expr (or, for an existing name, only --note TEXT / --status / --event)")
        for f in ("status", "event"):
            if getattr(a, f):
                d[f] = True
        if a.note is not None:
            d["note"] = a.note
        elif old and old.get("note") and "note" not in d and (old.get("expr"), old.get("addr")) == (d.get("expr"), d.get("addr")):
            d["note"] = old["note"]                              # (redefined unchanged: the note stays)
        r.vars.defs[a.args[0]] = d
        try:
            r.vars.compile_parts(a.args[0])
            if d.get("status") or d.get("event"):
                r.vars.program(a.args[0], f"{a.args[0]} (a --status / --event name is one program)")
        except SystemExit:
            if old is None:
                r.vars.defs.pop(a.args[0], None)
            else:
                r.vars.defs[a.args[0]] = old
            raise
        r.vars.define(a.args[0], d, shared=shared)
        v = r.ev(a.args[0])[0]
        print(f"{a.args[0]} = {fmt(v)}  ({'tools/drive/vars.json' if shared else 'this run'})" + (f"  — {d['note']}" if d.get("note") else ""))
    elif a.op == "mark":
        lv = r.attach()
        r.sess["mark"] = r.snap()
        r.sess["mark_pinned"] = lv.cmd(f"mark {r.sess['mark']}", check=False).startswith("ok")   # (old servers: no `mark`)
        r.save_sess()
        print(f"marked frame {r.movie.frame}: now act (rd play ..), then `rd ram {a.run} diff`")
    elif a.op == "diff":
        lv = r.attach()
        if not r.sess.get("mark"):
            raise SystemExit("no mark (rd ram R mark) — or a search / anchor since dropped it")
        cmd = f"diff {'mark' if r.sess.get('mark_pinned') else r.sess['mark']} max={a.max}"
        if a.lo:
            cmd += f" lo={int(a.lo, 16):x}"
        if a.hi:
            cmd += f" hi={int(a.hi, 16):x}"
        k = Live.kv(lv.cmd(cmd))
        rows = [tuple(int(x, 16) for x in t.split(":")) for t in filter(None, k.get("d", "").split(","))]
        minus = set()
        if a.minus:
            minus = {int(l.split()[0], 16) for l in open(os.path.join(r.dir, a.minus + ".diff")) if l.strip()}
        rows = [x for x in rows if x[0] not in minus]
        if a.save:
            with open(os.path.join(r.dir, a.save + ".diff"), "w") as f:
                for va, was, now in rows:
                    f.write(f"{va:08x} {was:08x} {now:08x}\n")
        print(f"{k['n']} dwords differ from the mark" + (f" ({len(rows)} after --minus {a.minus})" if a.minus else "") +
              (f" → saved as {a.save}" if a.save else ""))
        for va, was, now in rows[:a.show]:
            fw, fn = struct.unpack("<f", struct.pack("<I", was))[0], struct.unpack("<f", struct.pack("<I", now))[0]
            fl = f"  f32 {fw:.4g} → {fn:.4g}" if all(1e-6 < abs(x) < 1e7 or x == 0 for x in (fw, fn)) else ""
            print(f"  {va:08x}  {was:08x} → {now:08x}  ({s32(was)} → {s32(now)}){fl}")
        if len(rows) > a.show:
            print(f"  … {len(rows) - a.show} more (--show N, --lo/--hi VA to narrow, --minus NAME to drop a noise set)")
    else:
        raise SystemExit("rd ram R list | status | read VA [NBYTES] | dwords VA [N] | str VA [N] [--text] | define NAME .. | mark | "
                         "diff (VA: hex or an expression; read / dwords / str take --at CK | --at-frame F)")
    r.close()


# ------------------------------------------------------------------ the map: names, exits, actors, the dialog; walking
MAPS_VA, MAP_REC, MAP_NAME = VA["maps"], 232, 0x54            # the map records (gload.h): name at +0x54
ENTRIES_VA, ENTRY_REC, ENTRY_MAX = VA["entries"], 252, 32        # the map's entries (gregion.h gentry): exits, kill zones
POOLS_VA, POOL_REC = VA["pools"], 0x24                         # the object pools (gobj.h gpool): +8 live[], +0xc n
GP_ACTOR, GP_WNDDIALOG, GP_MESH = 0, 18, 12
MAP_DIR = 4                                                   # the map record's directory ("s_20\\s_2007\\": gload.h)
KINDS_VA, KIND_REC = VA["kinds"], 512 if ED == "ysf" else 128                            # the actor kinds' records (gactnew.h gakind): name +0, side +0x6C
SIDES = {2: "player", 4: "npc", 16: "enemy"}
PLAYERS_VA = VA["players"]                                         # players[3] (gmlist.h): Adol, then the companions (Olha kind 82 /
                                                              # kind 83 after Lanaluna: 0x578a84 / 0x578a88, party 0x579c10)
CLS_NAME = {"A": "ally", "M": "hostile", "N": "npc", "?": "other", "@": "Adol"}


def actor_class(p, coll, players):
    """what retail treats the actor as, live: players[1..2] = an ally (A, the companions); else by its collision volume's
    flags (+0xA0, gregion.h gcoll): the player's attacks hit actors sharing a bit with mask 0x38 (ghit.c hit_start side 0:
    flags 0x82 mask 0x38; gactnew.c: an enemy kind spawns 0x88, an NPC 0x84, the player 0x81; scripts switch them: sa_solid
    0x88 / 0x84) → M hostile; bit 2 (0x04) → N; bits 0-1 → A. NOT the kind record's side (+0x6C): the Romun soldiers'
    kind says NPC (4) while their volume is 0x88, Olha's says enemy (16) while hers is 0x84"""
    if p == players[0]:
        return "@"
    if p in players[1:]:
        return "A"
    if coll & 0x38:
        return "M"
    if coll & 0x04:
        return "N"
    if coll & 0x03:
        return "A"
    return "?"


def ram_bytes(lv, va, n):
    return bytes.fromhex(lv.cmd(f"r {va:x} {n}").split()[1])


def cstr(b):
    return b.split(b"\0")[0].decode("cp932", errors="replace")


# ---- the game's marked-up text (SJIS + <tags>), read the way the text layout reads it (rtext.c rt_layout, FUN_004df9c0;
# the tags rt_tag 0x4df7b0 / rt_tag_names 0x56a040)
RT_TAGS = ["color", "rot", "scale", "stpos", "ldpos", "code", "font", "ruby", "endruby", "count", "nocount"]


def sjis_lead(c):
    return 0x81 <= c <= 0x9f or 0xe0 <= c <= 0xfc


def rt_glyphs(b):
    """bytes → [(char, counted)]: what the layout draws, in order. A SJIS lead byte takes two (0x8140, the full-width space:
    a space); controls ≤ 0x20 drawn as nothing but ' ' / '\\t' (a space) and '\\n' (a line); `<tag>` (up to the next '>',
    SJIS-aware) changes the pen and draws nothing — but `<code:N>` draws glyph N; `<<` (or a '<' with no '>') draws '<';
    a glyph counts towards the reveal unless inside `<nocount>` .. `<count>` or `<ruby:..>` .. `<endruby>` (furigana).
    Spaces / lines carry counted=None (never counted)."""
    out, i, nocount, ruby = [], 0, False, False
    n = len(b)
    while i < n:
        c = b[i]; i += 1
        if sjis_lead(c):
            if i >= n:
                break
            c = c << 8 | b[i]; i += 1
            if c == 0x8140:
                out.append((" ", None)); continue
            out.append((bytes([c >> 8, c & 255]).decode("cp932", errors="replace"), not (nocount or ruby)))
            continue
        if c <= 0x20:
            if not c:
                break
            if c in (0x20, 0x09):
                out.append((" ", None))
            elif c == 0x0a:
                out.append(("\n", None))
            continue
        if c == 0x3c and i < n and b[i] != 0x3c:
            j = i
            while j < n and b[j] and b[j] != 0x3e:
                j += 2 if sjis_lead(b[j]) else 1
            if j < n and b[j] == 0x3e:
                tag = b[i:j].decode("cp932", errors="replace").strip()
                i = j + 1
                low = tag.lower()
                name = next((t for t in RT_TAGS if low.startswith(t)), None) if low[:1] not in ("x", "y") else low[:1]
                arg = tag[len(name):].strip().lstrip(":").strip() if name else ""
                if name == "nocount":
                    nocount = True
                elif name == "count":
                    nocount = False
                elif name == "ruby":
                    ruby = True; out.append(("(", None))
                elif name == "endruby":
                    ruby = False; out.append((")", None))
                elif name == "code":
                    try:
                        v = int(arg.split(",")[0], 0)
                    except ValueError:
                        continue
                    if v in (0x20, 0x8140):
                        continue
                    ch = bytes([v >> 8, v & 255]).decode("cp932", errors="replace") if v > 255 else chr(v)
                    out.append((ch, not (nocount or ruby)))
                continue
        out.append((chr(c) if c < 0x80 else bytes([c]).decode("cp932", errors="replace"), not (nocount or ruby)))
    return out


def rt_text(b, shown=None):
    """marked-up text → (speaker, text, counted glyphs): the speaker = the leading uncounted run (the talk window's name
    line: `<nocount>…Kevin<count>`), the text = the rest (lines kept); SHOWN (the window's reveal >> 16): only that many
    counted glyphs (+ the spaces among them) — what the screen shows so far"""
    gl = rt_glyphs(b)
    k = 0
    while k < len(gl) and gl[k][1] is not True and (gl[k][1] is False or gl[k][0] in " \n"):
        k += 1
    head = gl[:k] if any(g[1] is False for g in gl[:k]) else []
    body = gl[len(head):]
    total = sum(1 for _, cnt in body if cnt)
    if shown is not None:
        cut, seen = len(body), 0
        for j, (_, cnt) in enumerate(body):
            if cnt:
                if seen == shown:
                    cut = j
                    break
                seen += 1
        body = body[:cut]
    sp = "".join(ch for ch, _ in head).strip()
    tx = "".join(ch for ch, _ in body).strip()
    return sp, tx, total


def read_cstr(lv, va, cap=4096, chunk=256):
    """the bytes at VA up to the NUL (at most CAP): read in CHUNK-byte steps, never across an unreadable end"""
    out = b""
    while len(out) < cap:
        n = min(chunk, cap - len(out))
        r = lv.cmd(f"r {va + len(out):x} {n}", check=False)
        if not r.startswith("ok"):
            if n > 16:
                chunk = 16
                continue
            break
        b = bytes.fromhex(r.split()[1])
        z = b.find(b"\0")
        if z >= 0:
            return out + b[:z]
        out += b
    return out


GP_WNDTEXT_IDX = 21                                          # gobj.h GP_WNDTEXT: the talk window's pool (0x559d38 + 21·0x24)


def wndtext_state(lv):
    """the open talk window (GoWndText, rwndtext.h; Felghana: the text one byte later, +0x2B7, a flag at +0x2B6): None, or {obj, raw, speaker, text, shown, total, done}. The text at
    +0x2B6 (marked-up SJIS, 0x286 bytes to the object's end), reveal +0x28C (>> 16 = glyphs shown), glyphs +0x290 (<< 16:
    the reveal's end), shown +0x2AC (the whole text revealed), done +0x2B1"""
    pool = POOLS_VA + POOL_REC * GP_WNDTEXT_IDX
    hdr = ram_bytes(lv, pool + 8, 8)
    live, n = struct.unpack("<II", hdr)
    if not n or not live:
        return None
    w = struct.unpack("<I", ram_bytes(lv, live, 4))[0]
    o = ram_bytes(lv, w + 0x28C, 0x2B6 - 0x28C + 0x286)
    reveal, glyphs = struct.unpack_from("<Ii", o, 0)
    raw = o[(0x2B7 if ED == "ysf" else 0x2B6) - 0x28C:].split(b"\0")[0]
    sp, full, total = rt_text(raw)
    _, part, _ = rt_text(raw, reveal >> 16)
    return {"obj": w, "raw": raw, "speaker": sp, "text": full, "part": part, "shown": reveal >> 16, "total": glyphs >> 16,
            "whole": o[0x2AC - 0x28C], "done": o[0x2B1 - 0x28C]}


def dialog_state(lv):
    """the open GoWndDialog (pool 18): None, or (object, cursor, [rows decoded]) — rows at +0x160 + 348·k (120 bytes),
    the count +0x1880, the cursor +0x18cc"""
    pool = POOLS_VA + POOL_REC * GP_WNDDIALOG
    live, n = struct.unpack("<II", ram_bytes(lv, pool + 8, 8))
    if not n or not live:
        return None
    w = struct.unpack("<I", ram_bytes(lv, live, 4))[0]
    cnt, curs = struct.unpack("<I", ram_bytes(lv, w + 0x1880, 4))[0], struct.unpack("<I", ram_bytes(lv, w + 0x18cc, 4))[0]
    rows = []
    for k in range(min(cnt, 16)):
        _, t, _ = rt_text(ram_bytes(lv, w + 0x160 + 348 * k, 120).split(b"\0")[0])
        rows.append(t.replace("\n", " / "))
    return w, curs, rows


def map_exits(lv, f32, u32):
    """this map's entries table (0x57980c): [(index, on, next, kind, kill, origin, box, angle, land)] up to the first bad
    record; land = (x, y, z, yaw, label): the entrance record +0x48 (gregion.h gentry.spawn → 0x5796a0 → gvisit.spawn: where
    the player is placed in NEXT — the same map for an intra-map warp; +0x5C its label, e.g. 部屋３)"""
    base = u32(ENTRIES_VA)
    if not base:
        return None
    b, out = ram_bytes(lv, base, ENTRY_REC * ENTRY_MAX), []
    for i in range(ENTRY_MAX):
        e = b[i * ENTRY_REC:(i + 1) * ENTRY_REC]
        on, nxt, kind, kill = e[4], struct.unpack_from("<i", e, 0x40)[0], struct.unpack_from("<i", e, 0x44)[0], e[0x38]
        if on not in (0, 1) or not -2 <= nxt < 400 or not 0 <= kind < 256:   # kind: junk past the last record passes the rest
            break
        land = (f32(e, 0x48), f32(e, 0x4c), f32(e, 0x50), f32(e, 0x54), cstr(e[0x5c:0x5c + 0x50]))
        out.append((i, on, nxt, kind, kill, [f32(e, 0x20 + 4 * k) for k in range(3)], [f32(e, 8 + 4 * k) for k in range(6)], f32(e, 0x30),
                    land))
    return out


def map_actors(lv, f32, u32):
    """the live actors (pool 0): [(object, kind, state, (x, y, z), hp, kind name, side, cls, coll)]; side = the kind record's
    (0x578bf0 + 128 · kind: name +0, side +0x6C: 16 enemy, 4 NPC, 2 Adol — what it spawned as); cls = actor_class (what it
    is now: A / M / N / ?), coll = its volume's flags (+0xA0)"""
    players = [int.from_bytes(ram_bytes(lv, PLAYERS_VA, 12)[k:k + 4], "little") for k in (0, 4, 8)]
    pool = POOLS_VA + POOL_REC * GP_ACTOR
    live, n = u32(pool + 8), u32(pool + 0xC)
    kinds = u32(KINDS_VA)
    ptrs = [int.from_bytes(b[k:k + 4], "little") for b in [ram_bytes(lv, live, 4 * n)] for k in range(0, 4 * n, 4)] if n else []
    out = []
    for p in ptrs:
        o = ram_bytes(lv, p, 0x170)
        kind = struct.unpack_from("<i", o, 0x164)[0]
        rec = ram_bytes(lv, kinds + KIND_REC * kind, KIND_REC) if kinds and 0 <= kind < 1024 else b""
        coll = struct.unpack_from("<I", o, 0xA0)[0]
        out.append((p, kind, o[0x11], (f32(o, 0x50), f32(o, 0x54), f32(o, 0x58)), f32(o, 0xd8),
                    cstr(rec[:0x30]) if rec else "?", struct.unpack_from("<i", rec, 0x6C)[0] if rec else -1,
                    actor_class(p, coll, players), coll))
    return out


GP_XX = 16                                                    # gobj.h GP_XX: GoXx (effects, pickups) — 0x559f78
ITEM_NAMES_VA, ITEM_NAME_REC = VA["item_names"], 184                   # the item names (184-byte records: 1 Brillante, 68..72 Emel, ...)


def map_drops(lv, u32, everything=False):
    """the floor drops: GoXx pool 16 objects of sub 1 (gxxnew.h: +0x12 the sub, 0x4a8250 xx_item_setup: +0x178 the id,
    +0x181 the bits, +0x50 the position) — pickups are the ones with bit 4 (xx_pickups 0x4a87a0: bits 5 / 0xd, 690 frames
    to live; Emel crystals 68..72 = 1 / 5 / 30 / 150 / 800, items by their id); the rest of sub 1 are a death's blood /
    debris (xx_pickups_rgb 0x4a8850: bits 0 / 8) — shown with EVERYTHING. → [(object, id, name, (x, y, z), bits)]"""
    pool = POOLS_VA + POOL_REC * GP_XX
    n, base = u32(pool + 0xC), u32(pool + 8)
    if not n or not base:
        return []
    out = []
    for p in struct.unpack(f"<{n}I", ram_bytes(lv, base, 4 * n)):
        h = ram_bytes(lv, p + 0x10, 4)
        if struct.unpack_from("<H", h, 2)[0] != 1:
            continue
        b = ram_bytes(lv, p + 0x50, 0x184 - 0x50)
        iid, bits = struct.unpack_from("<i", b, 0x178 - 0x50)[0], b[0x181 - 0x50]
        if not (bits & 4) and not everything:
            continue
        name = cstr(ram_bytes(lv, ITEM_NAMES_VA + ITEM_NAME_REC * iid, 48)) if 0 <= iid < 200 else ""
        out.append((p, iid, name or f"#{iid}", struct.unpack_from("<3f", b, 0), bits))
    return out


def cmd_map(a):
    r = Run(a.run)
    lv = r.attach()
    u32 = lambda va: int.from_bytes(ram_bytes(lv, va, 4), "little")  # noqa: E731
    f32 = lambda b, o: struct.unpack_from("<f", b, o)[0]  # noqa: E731
    cur = r.ev("map", "px", "py", "pz")
    print(f"map {fmt(cur[0])}  player ({fmt(cur[1])}, {fmt(cur[2])}, {fmt(cur[3])})  frame {r.movie.frame}")
    if a.what == "names":
        lo = a.lo if a.lo is not None else max(0, int(cur[0]) - 5)
        hi = a.hi if a.hi is not None else lo + 20
        base = u32(MAPS_VA)
        for i in range(lo, hi):
            print(f"  {i:4d}  {cstr(ram_bytes(lv, base + MAP_REC * i + MAP_NAME, 64))}")
    elif a.what == "exits":
        ex = map_exits(lv, f32, u32)
        if ex is None:
            raise SystemExit("no entries table (0x57980c = 0: no map loaded)")
        here = int(cur[0])
        print("  #  next  kind kill  origin (x, y, z)              x range           y range           z range          angle  "
              "lands at (x, y, z) yaw (in next; * = this map)")
        for i, on, nxt, kind, kill, org, box, ang, land in ex:
            if not on and not a.all:
                continue
            print(f"  {i:2d} {nxt:5d} {kind:5d} {kill:4d}  ({org[0]:7.1f}, {org[1]:6.1f}, {org[2]:7.1f})   "
                  f"[{org[0] + box[0]:7.1f}, {org[0] + box[3]:7.1f}]  [{org[1] + box[1]:7.1f}, {org[1] + box[4]:7.1f}]  "
                  f"[{org[2] + box[2]:7.1f}, {org[2] + box[5]:7.1f}]  "
                  f"{ang:<5.3g}  {'*' if nxt == here else ' '}({land[0]:.1f}, {land[1]:.1f}, {land[2]:.1f}) {land[3]:.2f}"
                  + (f" {land[4]}" if land[4] else "") + ("" if on else "  (off)"))
    elif a.what == "actors":
        acts = map_actors(lv, f32, u32)
        print(f"  {len(acts)} live actors (pool {POOLS_VA + POOL_REC * GP_ACTOR:#x}); class = what retail treats it as now (players[1..2] "
              f"= ally; else the volume's flags +0xA0: & 0x38 hostile, & 4 npc), kind = what its kind record says\n"
              "   i  object    kind  state  pos (x, y, z)                hp     class    vol  kind name (kind's side)")
        for i, (p, kind, state, pos, hp, kname, side, cls, coll) in enumerate(acts):
            print(f"  {i:2d} {p:08x} {kind:5d} {state:5d}  ({pos[0]:7.1f}, {pos[1]:6.1f}, {pos[2]:7.1f})  {hp:<6.4g} "
                  f"{CLS_NAME[cls] + ('' if coll & 0x80 else ' off'):8s} {coll:02x}  {kname} ({SIDES.get(side, side)})")
    elif a.what == "drops":
        ds = map_drops(lv, u32, a.all)
        px, pz = float(cur[1]), float(cur[3])
        ds.sort(key=lambda d: math.hypot(d[3][0] - px, d[3][2] - pz))
        print(f"  {len(ds)} floor drop(s) (GoXx pool 16, sub 1" + (", every one: blood / debris have no bit 4" if a.all else
              ", pickups: bit 4") + "), nearest first; walk over one to take it (they fade ~690 frames after the kill): "
              f"`rd collect {r.name}`")
        for p, iid, name, (x, y, z), bits in ds:
            print(f"  {p:08x}  id {iid:4d} {name:22s} ({x:7.2f}, y{y:6.2f}, {z:7.2f})  d {math.hypot(x - px, z - pz):5.1f}"
                  + ("" if bits & 4 else f"  (bits {bits:#x}: not a pickup)"))
    elif a.what == "dialog":
        d = dialog_state(lv)
        if not d:
            print("  no dialog window open")
        else:
            w, curs, rows = d
            print(f"  GoWndDialog {w:08x}: {len(rows)} entries, cursor {curs}")
            for k, t in enumerate(rows):
                print(f"  {'>' if k == curs else ' '}{k:2d} {t}")
    else:                                                       # floor: the walk map
        walk_map(r, lv, a, cur, f32, u32)
    r.close()


def live_meshes(lv, u32):
    """the GoMesh pool's (12) live objects: [{obj, name (+0x20C), world (+0x160: 16 f32, row 3 = the position), collides
    (+0x2BC)}] in live order (gupdate.h gmeshobj; walkmap.room places the .SOB records by them)"""
    mp = POOLS_VA + POOL_REC * GP_MESH
    n, base = u32(mp + 0xC), u32(mp + 8)
    if not n or not base:
        return []
    ptrs = struct.unpack(f"<{n}I", ram_bytes(lv, base, 4 * n))
    out = []
    for p in ptrs:
        b = ram_bytes(lv, p + 0x160, 0x2C0 - 0x160)
        out.append({"obj": p, "world": struct.unpack_from("<16f", b, 0), "name": cstr(b[0x20C - 0x160:]),
                    "collides": b[0x2BC - 0x160]})
    return out


VIEW_DIR = VA["view_dir"]     # rview.h g_view->dir[3]: at − eye, normalised (the camera's look direction)
SIDE_STACKED = 0.25     # walkmap.stacked above this: a side-view shaft (54 / 55: 0.77; ordinary rooms ~0)


def walk_map(r, lv, a, cur, f32, u32):
    """rd map R [floor]: the room's .YCO solid set (walkmap.py) around the player, with exits, chests, actors"""
    import walkmap as WM
    m, px, py, pz = (float(v) for v in cur)
    mapdir = cstr(ram_bytes(lv, u32(MAPS_VA) + MAP_REC * int(m) + MAP_DIR, 64))
    if not mapdir:
        raise SystemExit(f"map {fmt(cur[0])} has no directory (no room loaded?)")
    meshes = live_meshes(lv, u32) if not a.file_pos else None
    geo = WM.room(mapdir, GAME_LOCAL, live=meshes)
    acts = []
    for p, kind, state, pos, hp, kname, side, cls, coll in map_actors(lv, f32, u32):
        if cls == "@":
            continue
        acts.append((pos[0], pos[1], pos[2], cls, f"{CLS_NAME[cls]} kind {kind} {kname} hp {hp:.4g} state {state}"
                     + ("" if coll & 0x80 else " (volume off)")))
    exits = []
    lands = []
    for i, on, nxt, kind, kill, org, box, ang, land in map_exits(lv, f32, u32) or []:
        if on and not kill:
            same = nxt == int(m)
            exits.append((org[0] + box[0], org[0] + box[3], org[2] + box[2], org[2] + box[5],
                          f"{i} → map {nxt}  x [{org[0] + box[0]:.1f}, {org[0] + box[3]:.1f}] y [{org[1] + box[1]:.1f}, "
                          f"{org[1] + box[4]:.1f}] z [{org[2] + box[2]:.1f}, {org[2] + box[5]:.1f}]"
                          f"  → lands ({land[0]:.1f}, y{land[1]:.1f}, {land[2]:.1f})" + (" here (+ " + str(i) + ")" if same else f" in map {nxt}")))
            if same:
                lands.append((land[0], land[2], f"{i}"))
    center = tuple(float(v) for v in a.center.split(",")) if a.center else None
    under = WM.feet(geo, px, py, pz)
    ref = a.level if a.level is not None else under
    lines, legend = WM.grid(geo, (px, py, pz), acts, exits, step=a.step, radius=a.radius, width=a.width, center=center, lands=lands,
                            level=a.level)
    # retail's pick (walkmap.room_files: the map's script → its .sob → record 0's model) against the live room: the GoMesh
    # pool's first object (pool 12; its model name at +0x20C, mesh_setup 0x48f1c0) is that record's mesh
    mp = POOLS_VA + POOL_REC * GP_MESH
    live0 = cstr(ram_bytes(lv, u32(u32(mp + 8)), 0x20C + 128)[0x20C:]) if u32(mp + 0xC) else ""
    same = live0 and WM.Archive.norm(live0) == geo["model"]
    print(f"  room {geo['model']} (map {int(m)}: {geo['dir']} → {geo['sob'].rsplit(chr(92), 1)[-1]} record 0"
          + ("; = the live GoMesh" if same else f"; the live GoMesh[0] is {live0 or 'none'} — NOT this model: the map is "
             "changing, or a script swapped it") + f"), {len(geo['tris'])} collision triangles, {geo['objects']} objects "
          f"added" + (" at their LIVE places (GoMesh pool 12)" if geo.get("live") else " at their file places (--file-pos)")
          + (f"; heights relative to y {ref:.2f} (--level)" if a.level is not None else f"; heights relative to Adol's floor y {ref:.2f}"))
    if py - WM.FEET > under + 0.5 and a.level is None:
        print(f"  [Adol is in the air: feet y {py - WM.FEET:.2f}, {py - WM.FEET - under:.2f} above the floor under him (y {under:.2f}) — "
              "drawn relative to that floor; ledges at his height: --level Y]")
    st = WM.stacked(geo)
    if st > SIDE_STACKED:
        dy = f32(ram_bytes(lv, VIEW_DIR, 12), 4)
        lvls = sorted({round(y) for t in geo["tris"] if t[3][1] >= WM.FLOOR_NY for y in (t[0][1],)})
        print(f"  [SIDE VIEW / a SHAFT: {st:.0%} of this room's floor cells hold 3+ ledges stacked over each other (a side-on "
              f"shaft like Kishgal 46 / 54 / 55; camera dir y {dy:.2f}) — the top-down map draws them on top of each other: take a "
              f"picture (`rd look {r.name}`), and draw one ledge with --level Y (floor heights here: "
              f"{', '.join(str(v) for v in lvls[:12])}{' …' if len(lvls) > 12 else ''})]")
    for lab, (x0, y0, z0), (x1, y1, z1) in geo.get("moved", []):
        print(f"  [moved: {lab} file ({x0:.1f}, y{y0:.1f}, {z0:.1f}) → live ({x1:.1f}, y{y1:.1f}, {z1:.1f})]")
    for lab, (x0, y0, z0) in geo.get("off", []):
        print(f"  [collision off: {lab} at ({x0:.1f}, y{y0:.1f}, {z0:.1f}) — not drawn]")
    for lab, (x0, y0, z0), drawn in geo.get("extra", []):
        print(f"  [live GoMesh no .SOB record placed: {lab} at ({x0:.1f}, y{y0:.1f}, {z0:.1f})" + ("" if drawn else ", no __C set") + "]")
    print("\n".join(lines))
    print("  " + WM.GLYPHS)
    for ln in legend:
        print("  " + ln)
    if a.png is not None:
        out = a.png or os.path.join(r.dir, "view", f"map-{int(m)}-f{r.movie.frame}.png")
        os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
        print(f"  png: {WM.png(geo, (px, py, pz), acts, exits, out, scale=a.scale)}  (Read it: colour = absolute height, legend top left)")
    if a.side is not None:
        out = a.side or os.path.join(r.dir, "view", f"side-{int(m)}-f{r.movie.frame}.png")
        os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
        ex = [(org[0] + box[0], org[0] + box[3], org[1] + box[1], org[1] + box[4], f"{i}>{nxt}")
              for i, on, nxt, kind, kill, org, box, ang, land in map_exits(lv, f32, u32) or [] if on and not kill]
        print(f"  side: {WM.side_png(geo, (px, py, pz), acts, ex, out, scale=a.scale)}  (Read it: x right, height up; magenta = exits)")


VIEW_YAW = VA["yaw"]     # rview.h g_view->yaw (f32): the camera's yaw; 0 = U raises pz, π/4 in the fleet's S rooms


WALK_CHUNK = 10        # rd walk steps this many frames per round trip (stall detection's resolution)
WALK_NUDGES = (12, 24, 36, 48)   # --sidestep: frames of each perpendicular nudge (both sides tried; the better kept)
WALK_RESUME = 40                 # … and the frames walked on toward the goal after it, before the sides are compared


def walk_mask(x, z, t, no_cam, vec=None):
    """the arrows toward (X, Z) — or along the world vector VEC = (vx, vz) — as a mask expression: in the camera's frame
    (the view yaw 0x5da660, re-read every frame) unless NO_CAM"""
    if vec is not None:
        return f"pad({vec[0]!r}, {-vec[1]!r}" + (", cam=0)" if no_cam else ")")
    if no_cam:
        return (f"(R if px < {x} - {t} else (L if px > {x} + {t} else 0)) + "
                f"(D if pz > {z} + {t} else (U if pz < {z} - {t} else 0))")
    dx, dz = f"({x} - px)", f"({z} - pz)"      # pad() turns the world vector by the yaw itself (one atan2: rdfix4)
    return f"(0 if (abs{dx} <= {t} and abs{dz} <= {t}) else pad({dx}, -{dz}))"


_GEO = {}


def room_geo(r, lv):
    """the current room's walk geometry (walkmap.room with the live GoMeshes), cached per map + frame in this process"""
    import walkmap as WM
    u32 = lambda va: int.from_bytes(ram_bytes(lv, va, 4), "little")  # noqa: E731
    m = int(r.ev("map")[0])
    key = (m, r.movie.frame)
    if key not in _GEO:
        mapdir = cstr(ram_bytes(lv, u32(MAPS_VA) + MAP_REC * m + MAP_DIR, 64))
        _GEO.clear()
        _GEO[key] = WM.room(mapdir, GAME_LOCAL, live=live_meshes(lv, u32)) if mapdir else None
    return _GEO[key]


LEDGE_STEP, LEDGE_DROP, LEDGE_UP, LEDGE_BACK = 0.25, 0.6, 1.2, 0.4   # rd walk's ledge check: sample spacing, the fall one
                                                      # sample may make (slopes, stairs), the rise (steps; higher = a wall,
                                                      # the walk stalls there as before), how far before the edge to stop


def ledge_stop(geo, px, py, pz, x, z, boxes=()):
    """the straight line (px, pz) → (x, z) over the room's floors from Adol's: None when the floor goes on to the target
    (slopes / stairs: ≤ LEDGE_DROP down or LEDGE_UP up per LEDGE_STEP; a wall ahead: left to the stall check), else
    (x', z', why) — LEDGE_BACK before the point where the floor drops away (a ledge, a pit, a gap); a drop inside an exit
    box (BOXES: (x0, x1, z0, z1)) is a way out, not a ledge"""
    import walkmap as WM
    h = WM.feet(geo, px, py, pz)
    if py - WM.FEET > h + 0.5:
        return None                                     # (in the air: no ledge check)
    d = math.hypot(x - px, z - pz)
    n = max(1, int(d / LEDGE_STEP))
    last = (px, pz)
    for k in range(1, n + 1):
        qx, qz = px + (x - px) * k / n, pz + (z - pz) * k / n
        fl = WM.floors_at(geo, qx, qz)
        hs = [y for y in fl if h - LEDGE_DROP <= y <= h + LEDGE_UP]
        if not hs:
            if any(y > h + LEDGE_UP for y in fl):
                return None                             # a wall / a ledge above: the walk stalls there (as before)
            if any(x0 <= qx <= x1 and z0 <= qz <= z1 for x0, x1, z0, z1 in boxes):
                return None                             # an exit's box: the map changes there
            back = max(0.0, math.hypot(last[0] - px, last[1] - pz) - LEDGE_BACK)
            ex, ez = px + (x - px) / d * back, pz + (z - pz) / d * back
            there = WM.floors_at(geo, x, z)
            at_h = [y for y in there if abs(y - h) <= 1.0]
            low = max([y for y in fl if y < h], default=None)
            why = (f"the floor at y {h:.2f} drops away {math.hypot(qx - px, qz - pz):.1f} along the way, at ({qx:.1f}, {qz:.1f}) "
                   + (f"(below: y {low:.2f})" if low is not None else "(no floor below: a pit)")
                   + ("; the target's floor is at his height beyond it: a GAP — jump it" if at_h else
                      "; the target: " + (f"floors y {', '.join(f'{y:.2f}' for y in sorted(set(round(v, 2) for v in there)))}"
                                          if there else "no floor")))
            return ex, ez, why
        h = min(hs, key=lambda y: abs(y - h))
        last = (qx, qz)
    return None


LOCKED = f"(s32({VA['busy']:#x}) + s32({VA['busy'] + 4:#x})) != 0"   # the player's input is dropped (player_live 0x452550: busy counters)


def walk_core(r, a):
    """rd walk's body on an open run (cmd_walk; rd collect walks with it) → (stop, distance left)"""
    x, z, t = a.x, a.z, a.dead
    lv = r.attach()
    lock, menu = r.ev(LOCKED, "main2_state" if "main2_state" in r.vars.defs else "-1")
    if lock or menu != -1:
        b = r.ev(f"s32({VA['busy']:#x})", f"s32({VA['busy'] + 4:#x})")
        txt = wndtext_state(lv)
        print(f"  NOT UNDER CONTROL at f{r.movie.frame}: " + (f"a menu is open (main2_state {fmt(menu)}): the arrows would move "
              "its cursor" if menu != -1 else f"a scene / script holds Adol (busy 0x5a1d38 = {fmt(b[0])}, 0x5a1d3c = {fmt(b[1])}"
              + (f", a text window: {txt['speaker'] or ''} {txt['text'][:50]!r}" if txt else "") + ")")
              + " — nothing walked. " + (f"Close it: rd tap {r.name} X --n 3 --until \"main2_state == -1\"" if menu != -1 else
                                         f"Wait it out: rd play {r.name} \".*30\" --until \"not pl_locked\" (rd tap for text)"))
        return "locked", None
    if not a.no_cam:
        yaw = r.ev(f"f32({VIEW_YAW:#x})")[0]
        if abs(yaw) > 0.01:
            print(f"  [camera yaw {yaw:.4f} rad ({math.degrees(yaw):.0f}°): arrows turned into the camera's frame]")
    px, py, pz = r.ev("px", "py", "pz")
    if not getattr(a, "off_ledge", False) and "py" in r.vars.defs:
        try:
            geo = room_geo(r, lv)
        except SystemExit as e:
            geo = None
            print(f"  [no ledge check: {str(e)[:120]}]")
        boxes = []
        u32 = lambda va: int.from_bytes(ram_bytes(lv, va, 4), "little")  # noqa: E731
        for _i, on, _n, _k, kill, org, box, _a, _l in (map_exits(lv, lambda bb, o: struct.unpack_from("<f", bb, o)[0], u32) or []):
            if on and not kill:
                boxes.append((org[0] + box[0], org[0] + box[3], org[2] + box[2], org[2] + box[5]))
        cut = ledge_stop(geo, px, py, pz, x, z, boxes) if geo else None
        if cut and math.hypot(cut[0] - px, cut[1] - pz) < 0.3:
            print(f"  [LEDGE: {cut[2]} — Adol already stands at the edge ({px:.2f}, {pz:.2f}): nothing walked (--off-ledge walks off)]")
            return "ledge", math.hypot(x - px, z - pz)
        if cut:
            print(f"  [LEDGE on the way to ({x:g}, {z:g}): {cut[2]} — walking to the last floor before it, ({cut[0]:.2f}, "
                  f"{cut[1]:.2f}); --off-ledge walks off the edge]")
            x, z = round(cut[0], 3), round(cut[1], 3)
    mask = walk_mask(x, z, t, a.no_cam)
    near = f"(abs(px - ({x})) < {a.tol} and abs(pz - ({z})) < {a.tol})"
    m0 = r.ev("map")[0] if "map" in r.vars.defs else None
    # a map change ends the walk (X, Z are this map's coordinates: the old walk went on steering by them in the next map)
    until = near + (f" or ({a.until})" if a.until else "") + (f" or map != {fmt(m0)}" if m0 is not None and not a.keep_map else "")
    watch = split_top(a.watch)
    d0 = best = math.hypot(x - px, z - pz)
    since, ran, first, rows, nudges, stop, wall = 0, 0, True, [], 0, "end", 0.0
    stalls, sides, f0 = [], [], r.movie.frame
    while ran < a.n:
        n = min(WALK_CHUNK, a.n - ran)
        out = r.play(f"{{{mask}}}*{n}", until=until, avoid=a.avoid, watch=watch, every=0, quiet=True, undo=first)
        first = False
        ran += out["ran"]; rows += out["rows"]; stop = out["stop"]; wall += out["wall"]
        if stop in ("until", "avoid"):
            break
        px, pz = r.ev("px", "pz")
        d = math.hypot(x - px, z - pz)
        if d < best - 0.1:
            best, since = d, 0
        else:
            since += out["ran"]
        if a.stall and since >= a.stall:
            if r.ev(LOCKED)[0]:
                stop = "locked"                         # a scene took Adol mid-walk: not a stall
                break
            stalls.append((r.movie.frame, px, pz, d))
            if d < WALK_NEAR:
                stop = "near"                           # < 1 unit short: something solid AT the target, not an obstacle
                break
            if not a.sidestep or nudges >= len(WALK_NUDGES):
                stop = "stall"
                break
            # perpendicular to the goal, both sides tried from a savestate: nudge K frames, walk on WALK_RESUME frames; the
            # side that ends nearer (or arrives) is kept; no gain of 0.5 → the next, longer nudge
            ux, uz = (x - px) / max(d, 1e-6), (z - pz) / max(d, 1e-6)
            k = min(WALK_NUDGES[nudges], a.n - ran)
            nudges += 1
            if k <= 0:
                stop = "stall"
                break
            sid = r.snap()
            tries = []

            def branch(side):
                o1 = r.play(f"{{{walk_mask(x, z, t, a.no_cam, vec=(round(-uz * side, 4), round(ux * side, 4)))}}}*{k}",
                            until=until, avoid=a.avoid, watch=watch, every=0, quiet=True, undo=False)
                o2 = o1 if o1["stop"] in ("until", "avoid") else \
                    r.play(f"{{{mask}}}*{min(WALK_RESUME, max(1, a.n - ran - o1['ran']))}", until=until, avoid=a.avoid,
                           watch=watch, every=0, quiet=True, undo=False)
                qx, qz = r.ev("px", "pz")
                return {"side": side, "stop": o2["stop"], "ran": o1["ran"] + (o2["ran"] if o2 is not o1 else 0),
                        "rows": o1["rows"] + (o2["rows"] if o2 is not o1 else []), "wall": o1["wall"] + (o2["wall"] if o2 is not o1 else 0),
                        "d": math.hypot(x - qx, z - qz)}
            for side in (1, -1):
                if tries:
                    r.live.cmd(f"restore {sid}"); r.sync_movie()
                tries.append(branch(side))
                if tries[-1]["stop"] == "until":
                    break
            pick = min(tries, key=lambda b: (b["stop"] != "until", b["stop"] == "avoid", b["d"]))
            if pick is not tries[-1]:
                r.live.cmd(f"restore {sid}"); r.sync_movie()
                pick = branch(pick["side"])
            r.live.cmd(f"free {sid}", check=False)
            ran += pick["ran"]; rows += pick["rows"]; stop = pick["stop"]; wall += pick["wall"]
            sides.append((r.movie.frame, "left" if pick["side"] > 0 else "right", k, pick["d"]))
            if stop in ("until", "avoid"):
                break
            if pick["d"] < d - 0.5:
                best, since = pick["d"], 0
            else:
                best, since = min(best, pick["d"]), a.stall     # no gain: stalled again at once → a longer nudge
    px, pz = r.ev("px", "pz")
    d = math.hypot(x - px, z - pz)
    m1 = r.ev("map")[0] if m0 is not None else None
    if stop == "until" and m1 != m0:
        stop = "map"
    print(f"walked {ran} frames ({stop}) in {wall:.2f}s: ({px:.2f}, {pz:.2f}), {d:.2f} from ({x:g}, {z:g}) (was {d0:.2f})"
          + (f"; {nudges} sidestep(s)" if nudges else "") + "  " + r.status_line())
    for (f, sx, sz, sd), sd2 in zip(stalls, sides):
        print(f"  stalled at f{f} ({sx:.2f}, {sz:.2f}), {sd:.2f} short → sidestep {sd2[1]} {sd2[2]} frames + {WALK_RESUME} on: "
              f"{sd2[3]:.2f} short at f{sd2[0]}")
    if stop == "stall":
        f, sx, sz, sd = stalls[-1]
        print(f"  STALLED at f{f}: ({sx:.2f}, {sz:.2f}), {sd:.2f} short of ({x:g}, {z:g}) — no progress for {a.stall} frames"
              + (f" after {nudges} sidesteps" if nudges else "") + f". Blocked: `rd map {r.name} --radius 8`, walk through a "
              "waypoint" + ("" if a.sidestep else ", or --sidestep"))
    elif stop == "near":
        print(f"  [stopped {d:.2f} short of ({x:g}, {z:g}): no progress within {WALK_NEAR:g} unit of it — something solid stands at the "
              "target (an NPC, a chest, the monument): not a stall; --tol to accept it]")
    elif stop == "locked":
        print(f"  [NOT UNDER CONTROL from ~f{r.movie.frame - a.stall}: a scene / script took Adol mid-walk (busy counters 0x5a1d38 / "
              f"0x5a1d3c) — not a stall; wait: rd play {r.name} \".*30\" --until \"not pl_locked\"]")
    elif stop == "end":
        print(f"  [not there after {ran} frames: blocked? `rd map {r.name} exits`, or walk through a waypoint]")
    elif stop == "avoid":
        print(f"  [--avoid {a.avoid!r} fired]")
    elif stop == "map":
        print(f"  [the map changed: {fmt(m0)} → {fmt(m1)} at f{r.movie.frame} (an exit on the way); the walk stops there "
              "(--keep-map: walk on by the same coordinates)]")
    if watch:
        rows = [(f, v) for f, v in rows if not a.every or (f - f0) % a.every == 0]
        print("  frame  " + "  ".join(watch))
        if len(rows) > a.rows:
            print(f"  … {len(rows) - a.rows} earlier rows not shown (--rows N)")
        for f, vals in rows[-a.rows:]:
            print(f"  {f:6d} " + "  ".join(repr(v) if isinstance(v, str) else "?" if v is None else fmt(v) for v in vals))
    return stop, d


def cmd_collect(a):
    """walk over the floor drops, nearest first (rd map R drops): each one's position by `rd walk` (the same stall / ledge /
    control checks), re-read after every walk (a pickup vanishes when taken, they fade ~690 frames after the kill); stops
    after --max pickups, when none is left within --radius, or when a walk cannot get on"""
    r = Run(a.run)
    try:
        lv = r.attach()
        u32 = lambda va: int.from_bytes(ram_bytes(lv, va, 4), "little")  # noqa: E731
        have = [x for x in ("emel", "gold") if x in r.vars.defs]
        v0 = r.ev(*have) if have else []
        got, tried, f0 = [], set(), r.movie.frame
        ids = {int(x) for x in a.ids.split(",")} if a.ids else None
        while len(got) < a.max:
            px, pz = r.ev("px", "pz")
            ds = [d for d in map_drops(lv, u32) if d[0] not in tried and (ids is None or d[1] in ids)
                  and math.hypot(d[3][0] - px, d[3][2] - pz) <= a.radius]
            if not ds:
                break
            p, iid, name, (x, y, z), _b = min(ds, key=lambda d: math.hypot(d[3][0] - px, d[3][2] - pz))
            print(f"→ {name} (id {iid}) at ({x:.2f}, y{y:.2f}, {z:.2f}), {math.hypot(x - px, z - pz):.1f} away")
            w = argparse.Namespace(x=x, z=z, dead=0.05, tol=a.tol, no_cam=False, n=a.n, until=None, avoid=a.avoid, watch=None,
                                   every=0, rows=0, stall=30, sidestep=True, keep_map=False, off_ledge=a.off_ledge)
            stop, _d = walk_core(r, w)
            gone = all(d[0] != p for d in map_drops(lv, u32))
            if gone:
                got.append(name)
            else:
                tried.add(p)                            # (not taken from there: try the others, not this one again)
            if stop in ("locked", "avoid", "map"):
                break
        v1 = r.ev(*have) if have else []
        print(f"collected {len(got)}: {', '.join(got) or 'nothing'} in {r.movie.frame - f0} frames"
              + "".join(f"; {n} {fmt(x)} → {fmt(y)}" for n, x, y in zip(have, v0, v1))
              + (f"; {len(tried)} not taken (walked there, still on the floor)" if tried else ""))
    finally:
        r.close()


WALK_NEAR = 1.0         # a stall closer than this to the target is "near" (something solid there), not a stall


def cmd_walk(a):
    """steer the player to (X, Z) through 8-way arrows: until within --tol, --until, or --n frames. The arrows are chosen
    in the camera's frame, as the game turns them into movement: the input's screen angle (0 R, π/2 U) minus the view yaw
    (0x5da660) is the world heading, vx = cos, vz = sin (gplstate.c pl_state, FUN_00450ad0) — so the world vector
    (dx, dz) to the goal is turned by +yaw into screen axes and pad() picks the nearest of the 8 directions; re-read every
    frame (camera regions can turn the view mid-walk). `--no-cam`: the old world-axis arrows (U = +z, R = +x).
    A STALL — the distance to the goal not shrinking by 0.1 for --stall N frames (a pillar, a door frame at 45°, the
    monument) — ends the walk with a report (where, how far short); `--sidestep`: nudge perpendicular to the goal (12, 24,
    36, 48 frames; both sides tried from a savestate, each followed by 40 frames toward the goal; the nearer one kept) and
    walk on, up to 4 times. A map change ends the walk too. Stepped WALK_CHUNK frames per round trip.
    [rdfix4] Not under control (a scene's busy counters, a menu open) → says so and walks nothing; a stall within 1 unit
    of the target = "near" (something solid there), not STALLED / no sidestep; the target without floor at Adol's height
    (a ledge's drop, a pit) → walks to the last floor before it (--off-ledge: walk off)."""
    r = Run(a.run)
    try:
        stop, _d = walk_core(r, a)
    finally:
        r.close()
    return 2 if stop == "locked" else 0


SAVEINFO_VA, SAVEINFO_REC = 0x572e48, 168      # rmenu.h rm_saveinfo [8]: the SHOWN page's summaries (+4 level, +0x74 status, +0x78 place)


def bot_world(r):
    import bot as B
    adr = {}
    for nm in ("map", "maxhp"):   # vars: "s32(0x…)" / "f32(0x…)"
        adr[nm] = int(re.search(r"0x[0-9a-fA-F]+", r.vars.defs[nm]["expr"]).group(0), 16)
    return B, B.World(sys.modules[__name__], r, adr)


def bot_geo(r, w):
    """→ the room's geometry now (walkmap, room_geo), for bot's planner"""
    import walkmap as WM

    def geo():
        r.movie.frame = w.frame
        return WM, room_geo(r, r.live)
    return geo


def exit_boxes(r, B):
    """{exit index: (bot.Box, next map)} of this room's live exits"""
    u32 = lambda va: int.from_bytes(ram_bytes(r.live, va, 4), "little")  # noqa: E731
    f32 = lambda b, o: struct.unpack_from("<f", b, o)[0]  # noqa: E731
    boxes = {}
    for i, on, nxt, kind, kill, org, box, ang, land in map_exits(r.live, f32, u32) or []:
        if on and (org[0] or org[2] or box[0] or box[3]):
            boxes[i] = (B.Box(org, box, ang), nxt)               # turned by its angle about the origin (S_2003's 69: only so on the way)
    return boxes


def bot_done(r, a, why):
    r.sync_movie()
    r.save_sess()
    print(f"  {why}  " + r.status_line())
    txt = wndtext_state(r.live)
    if txt:
        print(f"  text: {txt['speaker']}: {txt['text']!r}")
    r.close()


def cmd_fight(a):
    """rd fight R: the hostile actors within --radius killed by rollouts (bot.fight): per --seg frames the best of --tries random policies"""
    r = Run(a.run)
    r.attach()
    r.push_undo()
    B, w = bot_world(r)
    if a.target:
        w.target = tuple(int(k) for k in a.target.split(","))
    if not w.foes(a.radius, 6):
        print(f"  no foe within {a.radius:g} (rd map {r.name} actors)")
    if a.volley:
        why = B.volley(w, frames=a.max, tries=a.tries, anchor=tuple(a.volley), seed=a.seed)
    else:
        why = B.fight(w, tries=a.tries, seg=a.seg, radius=a.radius, maxf=a.max, seed=a.seed, magic=a.magic, hpw=a.hpw, minhp=a.min_hp, boss=a.boss, geo_of=bot_geo(r, w), dy=a.dy,
                      avoid=[b[0] for b in exit_boxes(r, B).values()], hover=a.hover)
    bot_done(r, a, why)
    return 0 if why in ("clear", "locked (a scene)") else 1


def cmd_go(a):
    """rd go R X Z | exit N | actor I | chest I | save: a path over the walk map (bot.Nav), walked closed-loop; --fight D: every foe that
    comes within D is fought on the way (bot.fight)"""
    import walkmap as WM
    r = Run(a.run)
    r.attach()
    r.push_undo()
    B, w = bot_world(r)
    if w.x is None or w.locked or w.text or w.dlg:
        raise SystemExit("not under control (a scene / text): rd tap it through first")
    u32 = lambda va: int.from_bytes(ram_bytes(r.live, va, 4), "little")  # noqa: E731
    f32 = lambda b, o: struct.unpack_from("<f", b, o)[0]  # noqa: E731
    boxes = exit_boxes(r, B)

    geo = bot_geo(r, w)
    g = geo()[1]
    what, tol, box, y = a.to[0], a.tol, None, a.y
    if what == "exit":
        i = int(a.to[1])
        if i not in boxes:
            i = next((k for k, b in boxes.items() if b[1] == i), None)
        if i is None:
            raise SystemExit(f"no exit {a.to[1]} here: {', '.join(f'{k} → {b[1]}' for k, b in boxes.items())}")
        box = boxes.pop(i)[0]
        gx, gz = box.center
    elif what in ("actor", "chest", "save"):
        if what == "actor":
            pp = [(q["x"], q["y"], q["z"]) for q in w.acts]
            al = map_actors(r.live, f32, u32)
            pp = {k: q[3] for k, q in enumerate(al)}
        else:
            pp = dict(enumerate(g["chests" if what == "chest" else "saves"]))
        k = int(a.to[1]) if len(a.to) > 1 else 0
        if k not in pp:
            raise SystemExit(f"no {what} {k} ({len(pp)} here)")
        gx, y, gz = pp[k][:3]
        fl = [h for h in WM.floors_at(g, gx, gz) if h <= y + 0.8]   # its own floor (not a storey above it)
        y, tol = max(fl) if fl else None, max(tol, 1.6)
    else:
        gx, gz = float(a.to[0]), float(a.to[1])
    nav0 = B.Nav(WM, g)
    if box:
        def goal(n):
            x, z = nav0.pos(n)
            return est(n) <= 1.4 and box.y0 - 0.7 <= n[2] + WM.FEET <= box.y1 + 1     # (a door's box starts behind its wall)

        def est(n):
            x, z = nav0.pos(n)
            return box.dist(x, z)
    else:
        def goal(n):
            x, z = nav0.pos(n)
            return math.hypot(x - gx, z - gz) <= tol and (y is None or abs(n[2] - y) < 1.2)

        def est(n):
            x, z = nav0.pos(n)
            return max(0.0, math.hypot(x - gx, z - gz) - tol)
    kw = dict(tries=a.tries, magic=a.magic)
    if a.plan:                                                  # the planned way as waypoints x,z,floor (ysf.sh wps); nothing walked
        st = nav0.near(w.x, w.y - WM.FEET, w.z)
        for drop, jump in [s for s in B.LADDER if ED == "ysf" or s[1] != 2]:
            nav = B.Nav(WM, g, drop, jump, [b[0] for b in boxes.values()])
            path = nav.path(st, goal, est)
            if path:
                break
        out, last = [], None
        for k, n in enumerate(path or ()):
            x, z = nav.pos(n)
            if last is None or math.hypot(x - last[0], z - last[1]) > 7 or abs(n[2] - last[2]) >= 3 or k == len(path) - 1:
                last = (x, z, n[2])
                out.append(f"{x:.1f},{z:.1f},{n[2]:.1f}")
        print(" ".join(out[1:]) if path else "no path")
        r.close()
        return 0 if path else 1
    why = B.go(w, geo, goal, est, avoid=[b[0] for b in boxes.values()], drop=a.drop, jump=a.jump, maxf=a.max, fightr=a.fight, fight_kw=kw, djump=ED == "ysf")
    if why == "there" and box:
        n0, warped = w.map, False                               # warped: an exit into its own map moves Adol, the map stays
        for side in (0, 5, -10, 15, -20):                       # on into the box until the map changes; a door ajar of the line: aside
            if side and w.x is not None:
                dx, dz = gx - w.x, gz - w.z
                w.step(B.pad(-dx, -dz, w.yaw), 4)
                w.step(B.pad(-dz * side, dx * side, w.yaw), abs(side))
            for _ in range(26):
                was = (w.x, w.z)
                w.step(B.pad(gx - w.x, gz - w.z, w.yaw), 4)
                warped = w.x is not None and math.hypot(w.x - was[0], w.z - was[1]) > 4
                if warped or w.locked or w.x is None or w.map != n0 or math.hypot(gx - w.x, gz - w.z) < 0.4:
                    break
            if warped or w.locked or w.x is None or w.map != n0:
                break
        for _ in range(60):                                     # the next map's load and its fade
            if not w.locked and w.x is not None and _ > 5:
                break
            w.step(0, 4)
        why = f"map {w.map}" + (" (warped)" if warped else " (still here)" if w.map == n0 else "")
    elif why == "there" and what in ("actor", "chest", "save"):  # face it
        p0 = al[int(a.to[1]) if len(a.to) > 1 else 0][0] if what == "actor" else None
        for k in range(6 if a.talk else 1):
            q = next((q for q in w.acts if q["p"] == p0), None)
            if q:
                gx, gz = q["x"], q["z"]
            w.step(B.pad(gx - w.x, gz - w.z, w.yaw), 3 + k)
            w.step(0, 2)
            if a.talk:                                           # one Z, then: did a text / scene open?
                w.step(B.Z, 3)
                w.step(0, 14)
                if w.text or w.dlg or w.locked or r.ev("menu")[0]:
                    why = "talking"
                    break
        else:
            why = "there" + (" (Z opened nothing)" if a.talk else "")
    bot_done(r, a, why)
    return 0 if why.split()[0] in ("there", "map", "until", "text", "locked", "talking") else 1


def cmd_gate(a):
    """rd gate SCENARIO.. : each filed scenario replayed twice on the farm (headless, pure) with the current build; equal → expected.json
    (frame, mt, state_sem, d3d, the end profile's hashes) written — a different one already there is refused without --bless — and
    the end profile stored for `end:` chains"""
    if ED != "ysf":
        raise SystemExit("rd gate is Felghana's (its expectations are the farm's); Ys VI: rhost.py corpus --only NAME --bless")
    sha = snapshot_exe()
    bad = 0
    for name in a.names:
        tr, save, ed = RH.scenario_inputs(name)
        bd, res = farm_batch([(name, tr, save, ed), (name + "~2", tr, save, ed)], "gate-" + name, sha, fetch=PROFILE_GLOBS)
        r1, r2 = res[name], res[name + "~2"]
        ks = ("frame", "mt", "state_sem", "d3d")
        end = [os.path.join(bd, n, RH.PROFILE_REL) for n in (name, name + "~2")]
        h1, h2 = (RH.profile_hashes(e) for e in end)
        if r1.get("glyph_miss") != "0" or r2.get("glyph_miss") != "0":
            print(f"{name}: REFUSED, glyph_miss {r1.get('glyph_miss')} / {r2.get('glyph_miss')} (None = run without --glyphs)\n  {bd}")
            bad += 1
            continue
        if not RH.ended_ok(r1) or not RH.ended_ok(r2) or any(r1.get(k) != r2.get(k) for k in ks) or h1 != h2 or not h1:
            print(f"{name}: NOT EQUAL / FAILED\n  {r1}\n  {r2}\n  {h1}\n  {h2}\n  {bd}")
            bad += 1
            continue
        new = {**{k: r1[k] for k in ks}, "profile": h1}
        ep = os.path.join(RH.SCEN, name, "expected.json")
        old = json.load(open(ep)) if os.path.exists(ep) else None
        if old == new:
            print(f"{name}: = expected ({r1['frame']} frames, sem {r1['state_sem']}, 2 runs)")
        elif old and not a.bless:
            print(f"{name}: DIFFERS from expected.json (--bless replaces it)\n  was {old}\n  now {new}")
            bad += 1
            continue
        else:
            with open(ep, "w") as f:
                f.write(json.dumps(new, indent=1) + "\n")
            print(f"{name}: 2 runs equal, expected.json written: {r1['frame']} frames mt {r1['mt']} sem {r1['state_sem']} d3d {r1['d3d']}")
        RH.store_profile(name, end[0])
    return 1 if bad else 0


def cmd_load_slot(a):
    """load save No.N (1..64: page (N−1)//8, row (N−1)%8) from the title, one checked step at a time: the title dialog's
    cursor onto `Load Game` (found by its row text), ONE Z, wait for the list to take input (`loadlist`: GoWndMain2's state
    21 at the title / 19 in-game, the save list panel 0x5b1bf8 state 1 picking, the title dialog gone — input sent before
    that is eaten, input after it acts: leg 13's extra Zs loaded No.01), page / row by single presses until `loadslot` =
    N, the slot's summary checked (status 1 = a good file; its place and level printed), ONE Z → the confirm panel
    (`loadconfirm`: state 22, RM_PANEL3A 0x5b2820 open, its row 0 = load), ONE Z, then the map load."""
    r = Run(a.run)
    N = a.slot
    if not 1 <= N <= 64:
        raise SystemExit("rd load-slot R N: N = 1..64 (No.01 .. No.64)")
    page, row = (N - 1) // 8, (N - 1) % 8
    for nm in ("loadlist", "loadslot", "loadconfirm", "loadconfirm_row", "dlg_cursor", "wdlg", "savepage", "loadcur", "map", "player"):
        if nm not in r.vars.defs:
            raise SystemExit(f"load-slot needs the shared name {nm!r} (tools/drive/vars.json)")
    lv = r.attach()
    r.push_undo()
    m, ll = r.ev("map", "loadlist")
    if not ll:
        if m not in (0, 1):
            raise SystemExit(f"not at the title (map {fmt(m)}) and no load list open: load-slot starts from the title screen "
                             "(a fresh `--from save:` session) — in game use the camp menu")
        if not r.ev("map == 1 and wdlg >= 1 and dlg_cursor >= 1")[0]:
            out = r.play(".*1500", until="map == 1 and wdlg >= 1 and dlg_cursor >= 1", quiet=True, undo=False)
            if out["stop"] != "until":
                raise SystemExit(f"no title menu after {out['ran']} frames (map {fmt(r.ev('map')[0])})")
            print(f"  title menu up at f{r.movie.frame}")
        d = dialog_state(lv)
        k = next((i for i, t in enumerate(d[2] if d else []) if "load" in t.lower()), None)
        if k is None:
            raise SystemExit(f"the title menu has no Load entry (rows: {d[2] if d else None}): no saves in this profile?")
        if r.ev("dlg_cursor")[0] != k:
            out = r.play(f"{{(D if dlg_cursor < {k} else U) if frame % 8 == 0 else 0}}*200", until=f"dlg_cursor == {k}",
                         quiet=True, undo=False)
            if out["stop"] != "until":
                raise SystemExit(f"the title cursor did not reach {d[2][k]!r} (row {k}) in 200 frames")
        # Z pulses while no menu is up (an accepted one opens it at once: main2_state 21 stops them — a Z that reached the
        # list once it takes input would pick its cursor's slot, No.01)
        out = r.play(".*2 {Z if (main2_state == -1 and frame % 12 == 0) else 0}*300", until="loadlist", quiet=True, undo=False)
        if out["stop"] != "until":
            raise SystemExit(f"the load list did not open in {out['ran']} frames after Z on {d[2][k]!r}")
        print(f"  {d[2][k]!r}: the list takes input at f{r.movie.frame}")
    if r.ev("loadslot")[0] != N:
        out = r.play(f"{{(R if savepage != {page} else (D if loadcur != {row} else 0)) if frame % 8 == 0 else 0}}*400",
                     until=f"loadlist and savepage == {page} and loadcur == {row}", quiet=True, undo=False)
        if out["stop"] != "until":
            raise SystemExit(f"the list cursor did not reach No.{N:02d} (page {page + 1}, row {row + 1}) in 400 frames: "
                             f"at No.{fmt(r.ev('loadslot')[0])}")
    info = ram_bytes(lv, SAVEINFO_VA + SAVEINFO_REC * row, SAVEINFO_REC)
    status, level = struct.unpack_from("<i", info, 0x74)[0], struct.unpack_from("<i", info, 4)[0]
    _, place, _ = rt_text(info[0x78:].split(b"\0")[0])
    if status != 1:
        print(f"  No.{N:02d} is {'empty' if status == 0 else 'broken (status %d)' % status}: the list stays open on it at "
              f"f{r.movie.frame} (`rd undo` goes back)")
        r.close()
        return 1
    print(f"  No.{N:02d}: Lv{level} {place!r}")
    if a.no_load:
        print(f"  --no-load: the cursor rests on it at f{r.movie.frame}; Z loads")
        r.close()
        return 0
    m0 = r.ev("map")[0]
    # Z on the slot → the menu's state 22 and the confirm panel (RM_PANEL3A 0x5b2820: state 1 = open, +4 the row, 0 = load)
    # Z pulses on the slot until the menu leaves state 21 (21 → 22: the slot taken)
    out = r.play(f". {{Z if (main2_state == 21 and loadslot == {N} and frame % 12 == 0) else 0}}*300", until="loadconfirm",
                 quiet=True, undo=False)
    if out["stop"] != "until":
        raise SystemExit(f"Z on No.{N:02d}: no load confirm in {out['ran']} frames (main2_state {fmt(r.ev('main2_state')[0])})")
    print(f"  confirm up at f{r.movie.frame} (row {fmt(r.ev('loadconfirm_row')[0])})")
    if r.ev("loadconfirm_row")[0] != 0:
        out = r.play("{U if frame % 8 == 0 else 0}*100", until="loadconfirm and loadconfirm_row == 0", quiet=True, undo=False)
        if out["stop"] != "until":
            raise SystemExit("the confirm's cursor did not reach its first row (load)")
    # the confirm ignores input for ~10 frames after it opens (title No.30: Z on the tick to f596 ignored, f597 loaded; no
    # state word found that marks it): Z pulses every 12 frames while it is up on row 0 — the first one taken loads
    out = r.play(f". {{Z if (loadconfirm and loadconfirm_row == 0 and frame % 12 == 0) else 0}}*{a.max}",
                 until=f"map != {fmt(m0)} and map > 1 and player != 0", quiet=True, undo=False)
    if out["stop"] != "until":
        raise SystemExit(f"Z on No.{N:02d}'s confirm did not load a map in {out['ran']} frames ({r.status_line()})")
    print(f"  loaded No.{N:02d} at f{r.movie.frame}  " + r.status_line())
    r.close()
    return 0


SAVE_OW = 0x5b2b90          # RM_PANEL3B (g_rm_menu + 0x10de0): the "Overwrite this save file?" Yes / No panel: +0 state (1 open),
                            # +4 the row (0 Yes, 1 No: it opens on No)


def save_rows(lv):
    """the shown page's 8 slot summaries (rm_saveinfo 0x572e48 + 168·row) as raw bytes"""
    return [ram_bytes(lv, SAVEINFO_VA + SAVEINFO_REC * k, SAVEINFO_REC) for k in range(8)]


def save_summary(b):
    """a summary record → (status, level, place, time): +0x74 status (0 no file, 1 good, else broken), +4 level, +0x78 the
    place, +0x30 the save's date and time ('04/12/2018 12:00:15': the virtual clock, 1/60 s a frame under rhost)"""
    st, lvl = struct.unpack_from("<i", b, 0x74)[0], struct.unpack_from("<i", b, 4)[0]
    _, place, _ = rt_text(b[0x78:].split(b"\0")[0])
    when = b[0x30:0x30 + 0x14].replace(b"\0", b" ").decode("latin1", "replace").strip()
    return st, lvl, place, when


def cmd_save_slot(a):
    """save to No.N at a monument, checked like load-slot [rdfix4]: the save list opened by facing the monument and ONE Z
    (unless it is open: GoWndMain2 state 17, RM_SAVES state 1), page / row by single R / D presses until `loadslot` = N,
    the slot's summary read: an EMPTY slot → Z writes; an OCCUPIED one → refused unless --overwrite, which answers the
    "Overwrite this save file?" panel (RM_PANEL3B 0x5b2b90, it opens on No) with L to Yes, checked, then Z. Verified from
    the list's summaries after the write: row N now good, its level / place / time changed, the page's other rows as they
    were. The list is closed with X afterwards (--keep-open: not). Leg 16 nearly overwrote No.25: Z on the cursor's row
    without reading it."""
    r = Run(a.run)
    N = a.slot
    if not 1 <= N <= 64:
        raise SystemExit("rd save-slot R N: N = 1..64 (No.01 .. No.64)")
    page, row = (N - 1) // 8, (N - 1) % 8
    lv = r.attach()
    is_open = "main2_state == 17 and saves_state == 1"
    if not r.ev(is_open)[0]:
        st = r.ev("main2_state", LOCKED, "map")
        if st[0] != -1 or st[1]:
            raise SystemExit(f"a menu (main2_state {fmt(st[0])}) or a scene (busy) is up: save-slot opens the save list from the "
                             "field, at a monument")
        geo = room_geo(r, lv)
        px, py, pz = r.ev("px", "py", "pz")
        sv = min(geo["saves"], key=lambda q: math.hypot(q[0] - px, q[2] - pz)) if geo and geo["saves"] else None
        if not sv or math.hypot(sv[0] - px, sv[2] - pz) > a.reach:
            raise SystemExit(f"no monument within {a.reach:g} units of Adol ({px:.2f}, {pz:.2f})"
                             + (f": the nearest S is at ({sv[0]:.1f}, {sv[2]:.1f}), {math.hypot(sv[0] - px, sv[2] - pz):.1f} away"
                                if sv else " (this room has none: `rd map R`)") + " — walk next to it first")
        r.push_undo()
        # face it (2 frames of the arrows toward it), then Z pulses while nothing is open
        r.play(f"{{pad({sv[0]!r} - px, pz - ({sv[2]!r}))}}*2 .*2", quiet=True, undo=False)
        out = r.play(f"{{Z if (main2_state == -1 and frame % 12 == 0) else 0}}*{a.open_max}",
                     until=f"({is_open}) or wtext >= 1 or wdlg >= 1", quiet=True, undo=False)
        if not r.ev(is_open)[0]:
            raise SystemExit(f"Z facing the monument at ({sv[0]:.1f}, {sv[2]:.1f}) opened no save list in {out['ran']} frames "
                             f"(main2_state {fmt(r.ev('main2_state')[0])}" + (", a text / dialog window opened" if out["stop"] == "until"
                             else "") + f"): stand closer, facing it (`rd undo {r.name}` goes back)")
        print(f"  the save list is open at f{r.movie.frame} (No.{fmt(r.ev('loadslot')[0]):0>2})")
    else:
        r.push_undo()
    if r.ev("loadslot")[0] != N:
        out = r.play(f"{{(R if savepage != {page} else (D if loadcur != {row} else 0)) if frame % 8 == 0 else 0}}*400",
                     until=f"{is_open} and savepage == {page} and loadcur == {row}", quiet=True, undo=False)
        if out["stop"] != "until":
            raise SystemExit(f"the list cursor did not reach No.{N:02d} (page {page + 1}, row {row + 1}) in 400 frames: at "
                             f"No.{fmt(r.ev('loadslot')[0])}")
    before = save_rows(lv)
    st0, lv0, pl0, t0 = save_summary(before[row])
    print(f"  No.{N:02d} now: " + ({0: "empty", 1: f"Lv{lv0} {pl0!r} {t0}"}.get(st0, f"broken (status {st0})")))
    if a.no_save:
        print(f"  --no-save: the cursor rests on No.{N:02d} at f{r.movie.frame} (the list open)")
        r.close()
        return 0
    if st0 not in (0, 1) and not a.overwrite:
        r.close()
        raise SystemExit(f"No.{N:02d} holds a broken file: --overwrite to write over it (the cursor rests on it)")
    if st0 == 1 and not a.overwrite:
        r.close()
        raise SystemExit(f"No.{N:02d} is OCCUPIED (Lv{lv0} {pl0!r}, {t0}): NOT written — --overwrite to replace it, or pick an empty "
                         f"slot (the cursor rests on No.{N:02d}, the list open; `rd undo {r.name}` goes back)")
    # Z on the slot: an empty one writes at once (RM_SAVES 1 → 3 → 1); an occupied one opens the overwrite panel on No
    out = r.play(f". {{Z if ({is_open} and loadslot == {N} and frame % 12 == 0) else 0}}*120",
                 until=f"saves_state != 1 or u32({SAVE_OW:#x}) == 1", quiet=True, undo=False)
    if out["stop"] != "until":
        raise SystemExit(f"Z on No.{N:02d}: the list did not take it in {out['ran']} frames")
    if r.ev(f"u32({SAVE_OW:#x}) == 1")[0]:
        if st0 != 1:
            raise SystemExit(f"an overwrite question on No.{N:02d}, which read as empty: stopped there (rd text / rd look)")
        out = r.play(f"{{L if (u32({SAVE_OW:#x}) == 1 and s32({SAVE_OW + 4:#x}) != 0 and frame % 8 == 0) else 0}}*120",
                     until=f"u32({SAVE_OW:#x}) == 1 and s32({SAVE_OW + 4:#x}) == 0", quiet=True, undo=False)
        if out["stop"] != "until":
            raise SystemExit("the overwrite question's cursor did not reach Yes: nothing written")
        print(f"  'Overwrite this save file?' → Yes (row 0) at f{r.movie.frame}")
        out = r.play(f". {{Z if (u32({SAVE_OW:#x}) == 1 and s32({SAVE_OW + 4:#x}) == 0 and frame % 12 == 0) else 0}}*120",
                     until=f"u32({SAVE_OW:#x}) != 1", quiet=True, undo=False)
        if out["stop"] != "until":
            raise SystemExit("Z on Yes: the overwrite question did not close")
    out = r.play(".*300", until=f"{is_open} and u32({SAVE_OW:#x}) != 1", quiet=True, undo=False)
    if out["stop"] != "until":
        raise SystemExit(f"the save list did not come back after the write ({r.status_line()})")
    after = save_rows(lv)
    st1, lv1, pl1, t1 = save_summary(after[row])
    others = [k for k in range(8) if k != row and after[k] != before[k]]
    ok = st1 == 1 and (after[row] != before[row]) and not others and r.ev(f"savepage == {page} and loadcur == {row}")[0]
    print(f"  {'WROTE' if ok else 'CHECK FAILED:'} No.{N:02d}: Lv{lv1} {pl1!r} {t1}" + (f" (was {t0})" if st0 == 1 else " (was empty)")
          + (f"; other rows changed: {', '.join(f'No.{page * 8 + k + 1:02d}' for k in others)}" if others else "")
          + ("" if after[row] != before[row] else "; the row's summary did not change"))
    fn = SAVE_FILE % (N - 1)                          # the file: slot N = ys6_<N-1>.nacci in the session's profile
    if r.sess.get("host") == "win":
        rel = RH.PROFILE_REL.replace("/", "\\")
        _rc, o = win_ps(f"$f = Get-Item '{r.sess['rundir']}\\{rel}\\{fn}' -ErrorAction SilentlyContinue; "
                        "if ($f) { 'SIZE ' + $f.Length } else { 'NOFILE' }", host=r.sess.get("ssh"))
    else:
        q = os.path.join(r.sess["rundir"], RH.PROFILE_REL, fn)
        o = f"SIZE {os.path.getsize(q)}" if os.path.exists(q) else "NOFILE"
    print(f"  the file {fn}: " + (o.strip().replace("SIZE ", "") + " bytes on disk" if "SIZE" in o else "NOT FOUND in the session's profile"))
    ok = ok and "SIZE" in o
    if not a.keep_open:
        out = r.play("{X if (main2_state == 17 and frame % 12 == 0) else 0}*120", until="main2_state == -1", quiet=True, undo=False)
        print(f"  the list closed at f{r.movie.frame}" if out["stop"] == "until" else "  [the list did not close: X it]")
    print("  " + r.status_line())
    r.close()
    return 0 if ok else 1


def cmd_ck(a):
    r = Run(a.run)
    cks = r.meta.setdefault("checkpoints", {})
    if a.op == "list":
        for n, c in sorted(cks.items(), key=lambda kv: kv[1]["frame"]):
            print(f"{n:20s} frame {c['frame']:>7d}  {c.get('note', '')}")
    elif a.op == "save":
        if not a.name:
            raise SystemExit("rd ck R save NAME")
        r.attach()
        sid = r.snap()
        cks[a.name] = {"frame": r.movie.frame, "note": " ".join(a.note)}
        old = (r.sess["snaps"].pop(a.name, None) or [None])[0]   # a name saved again: its old savestate goes
        if old is not None and old not in {v[0] for v in r.sess["snaps"].values()} | {x[0] for x in r.sess.get("auto", [])} \
                | {u.get("sid") for u in r.meta.get("undo", []) if r.sid_ok(u)}:
            r.live.cmd(f"free {old}", check=False)
        r.sess["snaps"][a.name] = [sid, r.movie.frame]
        r.save_meta(); r.save_sess()
        print(f"checkpoint {a.name} at frame {r.movie.frame}")
    elif a.op == "drop":
        if a.name not in cks:
            raise SystemExit(f"no checkpoint {a.name!r} ({', '.join(cks) or 'none'})")
        r.attach(cached_only=True)   # r.sess is None until attached: without this nothing was ever freed
        sid = ((r.sess or {}).get("snaps", {}).pop(a.name, None) or [None])[0]
        if sid is not None and (any(v[0] == sid for v in r.sess["snaps"].values()) or any(x[0] == sid for x in r.sess.get("auto", []))):
            sid = None   # (another checkpoint at the same frame, or an automatic savestate re-taken there, shares it)
        if sid is not None and r.live:
            r.live.cmd(f"free {sid}", check=False)
        del cks[a.name]
        r.save_meta()
        if r.sess:
            r.save_sess()
        print(f"dropped checkpoint {a.name}" + (f" (savestate {sid} freed)" if sid is not None else " (it had no live savestate)"))
    elif a.op == "load":
        if a.name not in cks:
            raise SystemExit(f"no checkpoint {a.name!r} ({', '.join(cks) or 'none'})")
        fr = cks[a.name]["frame"]
        was = r.movie.frame
        r.attach(cached_only=True)
        r.push_undo(tail=True)
        how = r.load_frame(fr, (r.sess["snaps"].get(a.name) or [None])[0] if r.sess else None)
        dropped = [n for n, c in cks.items() if c["frame"] > fr]
        for n in dropped:
            del cks[n]
        r.save_meta(); r.save_sess()
        print(f"loaded {a.name} ({how})  " + r.status_line())
        if was > fr:
            print(f"  the movie now ends at f{fr} (was f{was})" + (f"; checkpoints dropped: {' '.join(dropped)}" if dropped else "") +
                  f" — `rd undo {a.run}` brings it all back. To only LOOK at an earlier state: rd eval {a.run} EXPR --at {a.name}")
    r.close()


def cmd_undo(a):
    r = Run(a.run)
    stack = r.meta.get("undo", [])
    if not stack:
        raise SystemExit("nothing to undo (rd rewind R --to F replays a prefix)")
    u = stack.pop()
    tail = os.path.join(r.dir, u["tail"]) if u.get("tail") else None
    movie = Movie.load(tail) if tail and os.path.exists(tail) else None
    if movie:
        movie.ref, movie.ini, movie.patch, movie.pokes = r.movie.ref, r.movie.ini, r.movie.patch, r.movie.pokes
    if u["frame"] > r.movie.frame and not movie:
        raise SystemExit(f"the undo copy of the movie is gone ({u.get('tail')}): cannot return to f{u['frame']}")
    r.attach(cached_only=True)
    how = r.load_frame(u["frame"], u["sid"] if r.sid_ok(u) else None, movie=movie)
    r.meta["checkpoints"] = {n: c for n, c in u["cks"].items() if c["frame"] <= u["frame"]}
    if tail and os.path.exists(tail):
        os.remove(tail)
    r.save_meta(); r.save_sess()
    print(f"undone ({how})  " + r.status_line())
    r.close()


def cmd_rewind(a):
    r = Run(a.run)
    fr = a.to if a.to is not None else r.movie.frame - a.frames
    if fr < 1 or fr > r.movie.frame:
        raise SystemExit(f"frame {fr} is outside the movie (1..{r.movie.frame})")
    gone = sorted((c["frame"], n) for n, c in r.meta.get("checkpoints", {}).items() if c["frame"] > fr)
    if fr < r.movie.frame and not a.yes:
        r.close()
        raise SystemExit(f"rewind CUTS the movie: frames {fr + 1}..{r.movie.frame} ({r.movie.frame - fr}) go"
                         + (f", and {len(gone)} checkpoint(s) after f{fr}: {' '.join(f'{n}@{f}' for f, n in gone)}" if gone else "")
                         + f" (`rd undo` brings them back).\n  To only LOOK at f{fr}: rd eval {a.run} EXPR --at-frame {fr}  |  "
                         f"rd scan {a.run} --from {fr} --to T --watch EXPR,..  (the run stays put)\n"
                         f"  To cut anyway: rd rewind {a.run} {'--to ' + str(a.to) if a.to is not None else '--frames ' + str(a.frames)} --yes")
    r.attach(cached_only=True)
    r.push_undo(tail=True)
    held = sorted((sf, sid) for n, (sid, sf) in ((r.sess or {}).get("snaps") or {}).items()
                  if r.live and r.meta.get("checkpoints", {}).get(n, {}).get("frame") == sf and sf <= fr)
    how = None
    if held:   # the nearest checkpoint savestate at or before F, then the movie's own inputs to F
        sf, sid = held[-1]
        t0, mv = time.time(), r.movie
        rr = r.live.cmd(f"restore {sid}", check=False)
        if rr.startswith("ok") and int(Live.kv(rr)["frame"]) == sf and Movie.same_prefix(Movie.from_server(r.live.cmd("movie"), mv).ops, mv.ops, sf):
            for x, y in mv.chunks(sf, fr):
                k = Live.kv(r.live.cmd("run " + mv.run_args(x, y)))
                if int(k["frame"]) != y:
                    raise SystemExit(f"rewind: the replay stopped at frame {k['frame']} (run {x}..{y}: {k.get('stop')})")
            r.sync_movie()
            how = f"savestate f{sf} + {fr - sf} ticks, {time.time() - t0:.1f}s"
    if how is None:
        how = r.load_frame(fr, None)
    cks = r.meta.get("checkpoints", {})
    for n in [n for n, c in cks.items() if c["frame"] > fr]:
        del cks[n]
    r.save_meta()
    print(f"rewound ({how})  " + r.status_line())
    if gone:
        print(f"  checkpoints dropped: {' '.join(n for _, n in gone)} — `rd undo {a.run}` brings them back")
    r.close()


# ------------------------------------------------------------------ search
# a 3-D action game: 8-way walks, attack, jump, wait
DEFAULT_ACTIONS = ["U*8", "D*8", "L*8", "R*8", "UL*8", "UR*8", "DL*8", "DR*8", "Z .*7", "X*12", ".*8"]
HOLD_ACTIONS = ["."]


def action_arg(specs, prog=None):
    acts = []
    for s in specs:
        seg, total = spec_to_run(parse_spec(s), prog)
        if not total:
            raise SystemExit(f"empty action {s!r}")
        acts.append(seg.replace(",", "+"))
    return "|".join(acts)


def search_progs(V, a):
    P = {"goal": V.program(a.goal, f"--goal {a.goal!r}"),
         "cell": [prog_check(t, f"--cell {a.cell!r}") for t in V.compile_tuple(a.cell)],
         "avoid": a.avoid and V.program(a.avoid, f"--avoid {a.avoid!r}"),
         "score": a.score and V.program(a.score, f"--score {a.score!r}")}
    check = lambda e: (V.program(e, f"action mask {{{e}}}"), 0)[1]  # noqa: E731
    action_arg(a.actions or DEFAULT_ACTIONS, check)
    if a.hold:
        if a.hold < 0:
            raise SystemExit("--hold N: N ≥ 0 ticks")
        action_arg(a.hold_actions or HOLD_ACTIONS, check)
    return P


def explore_cmd(lv, V, a, seed, apply, P):
    g = lv.prog(P["goal"])
    cells = [lv.prog(t) for t in P["cell"]]
    cmd = f"explore g={g} c={','.join(map(str, cells))} acts={action_arg(a.actions or DEFAULT_ACTIONS, lambda e: lv.prog(V.compile(e)))}"
    if P["avoid"]:
        cmd += f" a={lv.prog(P['avoid'])}"
    if P["score"]:
        cmd += f" score={lv.prog(P['score'])} greed={a.greed}"
    if a.hold:
        cmd += f" hold={a.hold} hacts={action_arg(a.hold_actions or HOLD_ACTIONS, lambda e: lv.prog(V.compile(e)))}"
        if a.hold_no_goal:
            cmd += " hgoal=0"
    cmd += f" t={int(a.search_time * 1000)} refine={int(min(a.refine, max(1.0, a.search_time / 5)) * 1000)} seed={seed} maxlen={a.max_len} sticky={a.sticky} apply={1 if apply else 0}"
    return cmd


def hold_report(results, a):
    if not a.hold:
        return
    rej = sum(int(k.get("rejected", 0)) for k, _ in results)
    held = sum(int(k.get("held", 0)) for k, _ in results)
    print(f"  hold {a.hold}: {rej} goal arrival(s) rejected, {held} survived")


def cmd_search(a):
    if a.min_score is not None and not (a.apply_best and a.score):
        raise SystemExit("--min-score goes with --score EXPR --apply-best")
    if a.apply_best:
        a.apply = True
    if a.settle:
        if a.settle < 0:
            raise SystemExit("--settle N: N ≥ 0 frames")
        # every macro-action ends with N idle frames, so each cell (and its --score) is the state N frames after the
        # action's inputs end (knockback, falls, landings done); a goal arrival counts only after N more idle frames
        # with --avoid clear (the server's hold tail: = --hold N --hold-actions "."; an explicit --hold keeps its own)
        a.actions = [f"{x} .*{a.settle}" for x in (a.actions or DEFAULT_ACTIONS)]
        if not a.hold:
            a.hold, a.hold_actions, a.hold_no_goal = a.settle, ["."], False
    # --time-limit is the whole call [rdfix4]: with --apply / --apply-best (and the shortening on) the search gets it minus
    # a reserve of min(--shorten-time, a quarter of it); the shortening gets what is left (at least that reserve), so a
    # 120 s call no longer runs 150 s
    shorten = a.apply and not a.no_shorten
    a.reserve = min(a.shorten_time, a.time_limit / 4) if shorten else 0.0
    a.search_time = max(1.0, a.time_limit - a.reserve)
    a.t_start = time.time()
    r = Run(a.run)
    if not a.cell:
        a.cell = r.vars.defs.get("_cell", {}).get("expr") or "(map, px // 1, pz // 1, menu)"
    P = search_progs(r.vars, a)
    lv = r.attach()
    if r.ev(a.goal)[0]:
        print("the goal already holds here — nothing to search")
        r.close()
        return
    if a.avoid and r.ev(a.avoid)[0]:
        r.close()
        raise SystemExit(f"--avoid already holds at the start (frame {r.movie.frame}): every step from here counts as a loss, "
                         "so the search cannot leave its first cell — act first (or loosen --avoid), then search")
    r.push_undo()
    st = {"applied": False}
    try:
        return search_body(r, lv, a, P, st)
    finally:
        if not st["applied"]:
            try:
                r.drop_undo()
            except (OSError, SessionEnded):
                pass
        r.save_sess()
        r.close()


# ------------------------------------------------------------------ search: shortening the path found
def parse_path(path):
    """a server path "m:n,m:n" (hex masks) → [[mask, n]] with neighbours of one mask merged"""
    out = []
    for sg in filter(None, path.split(",")):
        m, n = sg.split(":")
        m, n = int(m, 16), int(n)
        if n <= 0:
            continue
        if out and out[-1][0] == m:
            out[-1][1] += n
        else:
            out.append([m, n])
    return out


def path_str(segs):
    return ",".join(f"{m:x}:{n}" for m, n in segs if n > 0)


def path_frames(segs):
    return sum(n for _, n in segs)


def take_frames(segs, k):
    """the first K frames of SEGS"""
    out = []
    for m, n in segs:
        if k <= 0:
            break
        out.append([m, min(n, k)]); k -= n
    return out


def skip_frames(segs, k):
    """SEGS after their first K frames"""
    out = []
    for m, n in segs:
        if k >= n:
            k -= n
            continue
        out.append([m, n - k]); k = 0
    return out


class Shortener:
    """greedy path shortening on the live session, from the search's start state (savestate ROOT), each change kept only
    when the re-checked path still does what the found one did: the TARGET program turns true (`run u=`) with --avoid
    clear on that frame and before, then the TAIL (the found hold tail of --hold / --settle; with a score: the --settle
    idle frames) runs avoid-free (and, for a goal with --hold, the goal still holds after it); the path is cut at the
    arrival. TARGET = the goal, or for --apply-best `score >= the best score found and map == its map`.
      1. loops: the path's states at its segment boundaries, by the search's --cell; a cell met again later = a loop: cut
         the longest one from each boundary (left to right; the path re-sampled after each cut kept)
      2. stray actions: drop each segment without arrows (Z combos, jumps, waits), then halve each long arrow one
    Each trial replays only the suffix, from a savestate of the accepted prefix. Stops at --shorten-time seconds."""

    def __init__(self, r, lv, a, P, root, target, tail=None, tail_goal=False):
        self.r, self.lv, self.a, self.root = r, lv, a, root
        self.tail, self.tail_goal = tail or [], tail_goal
        self.g = lv.prog(target)
        self.av = lv.prog(P["avoid"]) if P["avoid"] else None
        self.cells = [lv.prog(t) for t in P["cell"]]
        self.trials = self.kept = self.loops = self.ticks = 0

    def _run(self, segs, until=False, sample=False):
        cmd = "run " + path_str(segs) + (f" u={self.g}" if until else "") + (f" a={self.av}" if self.av is not None else "") \
            + (f" s={','.join(map(str, self.cells))} e=1" if sample else "")
        k = Live.kv(self.lv.cmd(cmd))
        self.ticks += int(k["ran"])
        return k

    def _ev(self, *ids):
        return [pnum(x) for x in Live.kv(self.lv.cmd("eval " + ",".join(map(str, ids))))["v"].split(":")]

    def check(self, segs):
        """from the current state (the prefix's): does SEGS still reach the target? → SEGS cut at the arrival, or None"""
        self.trials += 1
        if not segs:
            return None
        k = self._run(segs, until=True)
        if k["stop"] != "until" or (self.av is not None and self._ev(self.av)[0]):
            return None
        got = take_frames(segs, int(k["ran"]))
        if self.tail:
            k2 = self._run(self.tail)
            if k2["stop"] == "avoid" or (self.tail_goal and not self._ev(self.g)[0]):
                return None
        return got

    def snap(self):
        r = self.lv.cmd("snap", check=False)
        if not r.startswith("ok"):
            return None
        self.r.epoch_check(r)
        return int(Live.kv(r)["id"])

    def restore(self, sid):
        rr = self.lv.cmd(f"restore {sid}", check=False)
        if not rr.startswith("ok"):
            raise SystemExit(f"search: shortening lost its savestate {sid}: {rr}")

    def cells_at(self, segs):
        """from the current state: the cell after every frame of SEGS ([0] = here, [t] = after t frames)"""
        first = tuple(self._ev(*self.cells))
        k = self._run(segs, sample=True)
        f0 = int(k["frame"]) - int(k["ran"])
        out = [first] + [None] * path_frames(segs)
        for f, v in parse_samples(k.get("samples")):
            if 0 < f - f0 < len(out):
                out[f - f0] = tuple(v)
        return out

    def run(self, segs, budget):
        """SEGS (the found path, without the tail) → the shortest version kept"""
        t0 = time.time()
        left = lambda: budget - (time.time() - t0)   # noqa: E731
        cur = [list(x) for x in segs]
        # 1. loops: from each segment boundary, the latest later boundary in the same cell
        i, at, S, owned = 0, 0, self.root, False
        self.restore(S)
        fc = self.cells_at(cur)                          # fc[t]: the cell t frames into the path (an estimate after cuts)
        self.restore(S)
        while i < len(cur) and left() > 0:
            here = fc[at] if at < len(fc) else None
            bounds, acc = [], at                           # the later segment boundaries (a cut lands where an action starts:
            for m_, n_ in cur[i:]:                         # mid-action states loop back less often — measured, see README)
                acc += n_
                bounds.append(acc)
            ts = [t for t in reversed(bounds) if t < len(fc) and fc[t] is not None and fc[t] == here] if here is not None else []
            done, tried = False, 0
            for t in ts:
                if tried >= 2 or left() <= 0:
                    break
                if t >= path_frames(cur):
                    continue
                tried += 1
                got = self.check(skip_frames(cur[i:], t - at))
                self.restore(S)
                if got is not None:
                    cur = cur[:i] + got
                    self.kept += 1; self.loops += 1
                    fc = fc[:at] + fc[t:t + path_frames(got) + 1]
                    fc += [None] * (path_frames(cur) + 1 - len(fc))
                    done = True
                    break
            if done:
                continue
            self._run(cur[i:i + 1])
            n2 = self.snap()
            if n2 is None:
                break
            if owned:
                self.lv.cmd(f"free {S}", check=False)
            S, owned, at, i = n2, True, at + cur[i][1], i + 1
        if owned:
            self.lv.cmd(f"free {S}", check=False)
        # 2. stray actions: segments without arrows dropped, then long arrows halved
        for halve in (False, True):
            i, S, owned = 0, self.root, False
            self.restore(S)
            while i < len(cur) and left() > 0:
                m, n = cur[i]
                cand = None
                if not halve and not m & 0xF:
                    cand = cur[i + 1:]
                elif halve and m & 0xF and n >= 8:
                    cand = [[m, n // 2]] + cur[i + 1:]
                if cand is not None:
                    got = self.check(cand)
                    self.restore(S)
                    if got is not None:
                        cur = cur[:i] + got
                        self.kept += 1
                        continue
                self._run(cur[i:i + 1])
                n2 = self.snap()
                if n2 is None:
                    break
                if owned:
                    self.lv.cmd(f"free {S}", check=False)
                S, owned, i = n2, True, i + 1
            if owned:
                self.lv.cmd(f"free {S}", check=False)
        self.restore(self.root)
        self.wall = time.time() - t0
        self.timed_out = left() <= 0
        return cur


def shorten_budget(a):
    """the shortening's seconds: what --time-limit leaves after the search, at least the reserve, at most --shorten-time"""
    left = a.time_limit - (time.time() - a.t_start)
    return max(min(a.reserve, a.shorten_time), min(a.shorten_time, left))


def shorten_report(sh, f0, f1, a=None):
    print(f"  shortened: {f0} → {f1} frames ({f0 - f1} dropped; {sh.trials} re-checks, {sh.kept} kept ({sh.loops} loops), {sh.ticks} ticks, "
          f"{sh.wall:.1f}s" + (", stopped at its budget" if sh.timed_out else "") + "; --no-shorten keeps the path as found)"
          + (f"\n  time: {time.time() - a.t_start:.1f}s of --time-limit {a.time_limit:g}: the search {time.time() - a.t_start - sh.wall:.1f}s "
             f"(its share {a.search_time:g}s to a first goal; each better path found then buys {min(a.refine, max(1.0, a.search_time / 5)):g}s "
             f"more: the server's refine), the shortening {sh.wall:.1f}s (what was left, ≥ {a.reserve:g}s)" if a is not None else ""))


def avoid_diag(r, lv, a):
    """a search that never left its first cells with --avoid pruning: from a savestate of the start, each action once with
    the goal and the avoid judged per frame — says whether the avoid fires inside every first action, or on a goal frame
    (the server's explore lets the avoid win there: an arrival with the avoid true is a loss)"""
    sid = r.snap()
    g, av = lv.prog(r.vars.program(a.goal)), lv.prog(r.vars.program(a.avoid))
    rows, at_goal, quick = [], 0, 0
    try:
        for spec in a.actions or DEFAULT_ACTIONS:
            segs, total = spec_to_run(parse_spec(spec), lambda e: lv.prog(r.vars.compile(e)))
            kk = Live.kv(lv.cmd(f"run {segs} u={g} a={av}"))
            stop, ran = kk["stop"], int(kk["ran"])
            gv = Live.kv(lv.cmd(f"eval {g},{av}"))["v"].split(":")
            goal_now, avoid_now = float(gv[0]) != 0, float(gv[1]) != 0
            if stop == "avoid" or (stop == "until" and avoid_now):
                quick += 1
                at_goal += goal_now
            rows.append(f"{spec!r}: " + ({"avoid": f"--avoid fires at +{ran}" + (" — on a GOAL frame (the goal holds too)" if goal_now else ""),
                                          "until": f"goal at +{ran}" + (", the avoid TRUE there too" if avoid_now else ""),
                                          "end": f"{total} frames, neither"}[stop]))
            lv.cmd(f"restore {sid}")
    finally:
        lv.cmd(f"restore {sid}", check=False)
        lv.cmd(f"free {sid}", check=False)
    n = len(rows)
    if at_goal:
        print(f"  --avoid holds on the goal's own frame ({at_goal} of {n} first actions reach the goal with the avoid true): the "
              "search counts an arrival with --avoid true as a loss (the avoid wins). Loosen the avoid at the goal, e.g. "
              f"--avoid \"({a.avoid}) and not ({a.goal})\"")
    elif quick == n:
        print(f"  --avoid fires inside EVERY first action from here ({n} of {n}): the search cannot leave its start cell — the "
              "avoid, not your actions. Check its parts now: rd eval R … (an avoid already near its edge: a hit, a fall)")
    else:
        print(f"  --avoid fired in {quick} of {n} first actions; the rest change no cell coordinate: split the goal, add the "
              "missing action, or put the mechanic's state in --cell")
    for x in rows:
        print("    " + x)


def goal_avoid_probe(r, lv, a, P):
    """a search that pruned on --avoid and found nothing: is the goal reachable with the avoid TRUE on its frame? A short
    explore for `GOAL and AVOID` without the avoid (≤ 5 s): found = the avoid holds where the goal does (explore lets the
    avoid win on the goal's frame: every such arrival was a loss)"""
    import copy
    a2 = copy.copy(a)
    a2.search_time, a2.hold, a2.score = min(5.0, max(1.0, a.time_limit / 6)), 0, None
    P2 = dict(P, goal=r.vars.program(f"({a.goal}) and ({a.avoid})", "the goal-and-avoid probe"), avoid=None, score=None)
    res = lv.cmd(explore_cmd(lv, r.vars, a2, a.seed + 17, False, P2), check=False)
    if not res.startswith("ok"):
        return
    r.epoch_check(res)
    k = Live.kv(res)
    if k.get("found") == "1":
        print(f"  --avoid holds ON the goal: a {a2.search_time:g} s probe reached `goal and avoid` in {k['frames']} frames — the "
              "search counts an arrival with --avoid true as a loss (the avoid wins). Loosen the avoid where the goal holds, e.g. "
              f"--avoid \"({a.avoid}) and not ({a.goal})\"")


def keep_best(rdir, results):
    """the search's best path → RUN/search-best.txt (a spec for `rd play`), before the shortening and the applying: a session that ends
    there does not take it along"""
    f = [(0, int(k["frames"]), k["path"]) for k, _ in results if k.get("found") == "1"] or \
        [(-float(k["bscore"]), int(k["bframes"]), k["bpath"]) for k, _ in results if k.get("bpath") and k.get("bscore")]
    p = os.path.join(rdir, "search-best.txt")
    if f:
        open(p, "w").write(segs_to_spec(min(f)[2]) + "\n")
    elif os.path.exists(p):
        os.remove(p)


def salvage_best(rdir, s, t0):
    """after a session ended inside a search (this command began at T0): what it had found, for the user → a line, or ''. The client's own
    file when the search was over, else the one the server writes as it goes (rh_serve.c best_file)"""
    p, q = os.path.join(rdir, "search-best.txt"), os.path.join(rdir, ".search_best.srv")
    if os.path.exists(p) and os.path.getmtime(p) >= t0:
        return f"  the search's best path was kept: rd play {os.path.basename(rdir)} \"$(cat {p})\""
    if not sess_file(s, "search_best.txt", q) or os.path.getmtime(q) < t0 - 5:   # (an earlier search's)
        return ""
    k = dict(t.split("=", 1) for t in open(q).read().split() if "=" in t)
    os.remove(q)
    if not k.get("path"):
        return ""
    open(p, "w").write(segs_to_spec(k["path"]) + "\n")
    return (f"  the search's best path so far was kept ({'the goal reached' if k.get('found') == '1' else 'score ' + k.get('score', '?')}, {k.get('frames')} frames "
            f"from frame {k.get('from')}): rd play {os.path.basename(rdir)} \"$(cat {p})\"")


def search_body(r, lv, a, P, st):
    t0 = time.time()
    results = []
    if a.jobs <= 1:
        res = lv.cmd(explore_cmd(lv, r.vars, a, a.seed, a.apply and a.no_shorten, P), check=False)
        if "anchor failed" in res:
            lv = r.restart("the search's re-anchor failed (rh_snap: no room for its base copy)")
            res = lv.cmd(explore_cmd(lv, r.vars, a, a.seed, a.apply and a.no_shorten, P), check=False)
        if not res.startswith("ok"):
            raise SystemExit("search: " + res)
        r.epoch_check(res)
        results.append((Live.kv(res), "main"))
        if Live.kv(res).get("applied") == "1":
            st["applied"] = True
    else:
        workers, errs = [], []

        def boot(i):
            try:
                workers.append((i, spawn_live(f"{r.name}-w{i}", r.movie, r.host, r.sha, idle=600, wait=0)))
            except BaseException as e:  # noqa: B902
                errs.append(str(e))
        ts = [threading.Thread(target=boot, args=(i,)) for i in range(1, a.jobs)]
        [t.start() for t in ts]

        def one(lvx, seed, tag):
            try:
                res = lvx.cmd(explore_cmd(lvx, r.vars, a, seed, False, P), check=False)
            except BaseException as e:  # noqa: B902
                res = f"err {type(e).__name__}: {e}"
            results.append((Live.kv(res) if res.startswith("ok") else {"found": "0", "err": res}, tag))
        try:
            [t.join() for t in ts]
            if errs:
                print(f"[{len(errs)} worker(s) did not start: {errs[0][:160]}]")
            workers.sort()
            print(f"[{len(workers) + 1} sessions at frame {r.movie.frame} on {r.host}, {time.time() - t0:.1f}s to start the extra ones]")
            ths = [threading.Thread(target=one, args=(lv, a.seed, "main"))]
            lvs = []
            for i, h in workers:
                lx = Live(h["port"]); lvs.append(lx)
                ths.append(threading.Thread(target=one, args=(lx, a.seed + i * 7919, f"w{i}")))
            [t.start() for t in ths]
            [t.join() for t in ths]
            [lx.close() for lx in lvs]
        finally:
            ks = [threading.Thread(target=kill_session, args=(h,)) for i, h in workers]
            [t.start() for t in ks]
            [t.join() for t in ks]
        r.epoch_check(lv.cmd("ping"))
    errs = [(k["err"], tag) for k, tag in results if "err" in k]
    if errs and len(errs) == len(results):
        raise SystemExit(f"search: {errs[0][0]}  [{errs[0][1]}]")
    for e, tag in errs:
        print(f"[session {tag} failed: {e[:300]}]")
    results = [(k, tag) for k, tag in results if "err" not in k]
    keep_best(r.dir, results)
    found = [(int(k["frames"]), k, tag) for k, tag in results if k.get("found") == "1"]
    ticks = sum(int(k.get("ticks", 0)) for k, _ in results)
    cells = max(int(k.get("cells", 0)) for k, _ in results)
    wall = time.time() - t0
    srv_ms = max(float(k.get("ms", 0)) for k, _ in results)
    rate = f"{ticks / max(srv_ms / 1000, 0.01):.0f} ticks/s searching" if srv_ms else ""
    if not found:
        k = results[0][0]
        iters = sum(int(x.get("iters", 0)) for x, _ in results)
        pruned = sum(int(x.get("pruned", 0)) for x, _ in results)
        print(f"found: false   {cells} cells, {ticks} ticks searched in {wall:.1f}s ({rate})"
              + (f"; --avoid ended {pruned} of {iters} expansions" if a.avoid else ""))
        print(f"  newest cells (frames@{a.cell}): " + "  ".join(k.get("newest", "").split(";")))
        if cells <= 2 and a.avoid and pruned:
            avoid_diag(r, lv, a)
        elif a.avoid and pruned and a.jobs <= 1:
            goal_avoid_probe(r, lv, a, P)
        elif cells <= 2:
            print(f"  {cells} cell(s) only = your actions change nothing the cell sees; split the goal, add the missing action, "
                  "or put the mechanic's state in --cell")
        hold_report(results, a)
        if a.score:
            s0 = float(results[0][0].get("score0", "nan"))
            cands = [(float(k["bscore"]), -int(k["bframes"]), i) for i, (k, _) in enumerate(results)
                     if k.get("bpath") and float(k["bscore"]) > s0 + 1e-9 * max(1.0, abs(s0))]
            if not cands:
                print(f"  score: nothing scored above the start ({results[0][0].get('score0', '?')})"
                      + (" — --apply-best applied NOTHING: the run stays at the start" if a.apply_best else ""))
            else:
                bs, _, i = max(cands)
                k = results[i][0]
                if a.apply_best and not a.no_shorten and not (a.min_score is not None and bs < a.min_score):
                    # the best cell's path, shortened while its score (and the map, the avoid, the settle) still holds
                    root = r.snap()
                    try:
                        tgt = f"({a.score}) >= {bs - 1e-6 * max(1.0, abs(bs))!r}"   # (bs as the server printed it: 9 digits)
                        if "map" in r.vars.defs:
                            lv.cmd("run " + k["bpath"])
                            tgt += f" and map == {fmt(r.ev('map')[0])}"
                            lv.cmd(f"restore {root}")
                        sh = Shortener(r, lv, a, P, root, r.vars.program(tgt, "the shortening's target"),
                                       tail=[[0, a.settle]] if a.settle else None)
                        segs0 = parse_path(k["bpath"])
                        segs1 = sh.run(segs0, shorten_budget(a))
                    finally:
                        lv.cmd(f"restore {root}", check=False)
                        lv.cmd(f"free {root}", check=False)
                    shorten_report(sh, path_frames(segs0), path_frames(segs1), a)
                    k = dict(k, bpath=path_str(segs1), bframes=str(path_frames(segs1)))
                spec = segs_to_spec(k["bpath"])
                print(f"  best score {fmt(bs)} (start {fmt(float(k['score0']))}) after {k['bframes']} frames")
                if a.save:
                    open(a.save, "w").write(spec + "\n")
                # where the path ends: play it from a savestate (kept only when it is applied)
                has_map = "map" in r.vars.defs
                m0 = r.ev("map")[0] if has_map else None
                sid = r.snap()
                lv.cmd("run " + k["bpath"])
                m1 = r.ev("map")[0] if has_map else None
                if has_map and m1 != m0:
                    print(f"  WARNING: the best cell is on map {fmt(m1)}, the search started on map {fmt(m0)} — a score written in "
                          f"map {fmt(m0)}'s coordinates (px, pz, a distance) means something else there: its 'best' may be no "
                          "progress at all. Make the map part of the score or the goal (e.g. a stepping-stone goal `map != "
                          f"{fmt(m0)}`), or --avoid \"map != {fmt(m0)}\"")
                low = a.min_score is not None and bs < a.min_score
                doomed = False
                if a.settle:                            # the cell is N idle frames past its last input; look N more
                    sid2 = r.snap()
                    cmd = f"run 0:{a.settle}" + (f" a={lv.prog(P['avoid'])}" if P["avoid"] else "")
                    kk = Live.kv(lv.cmd(cmd))
                    s2 = r.ev(a.score)[0]
                    doomed = kk.get("stop") == "avoid"
                    if doomed:
                        print(f"  WARNING: from the best cell, --avoid fires {kk['ran']} idle frames later (a fall / hit the "
                              f"{a.settle}-frame settle did not outlast): a longer --settle, or --avoid the fall itself (e.g. "
                              "`py < LEVEL`)" + (" — NOT applied" if a.apply_best else ""))
                    else:
                        print(f"  settle check: {a.settle} more idle frames from the best cell: --avoid clear, score {fmt(s2)}")
                    lv.cmd(f"restore {sid2}", check=False)
                    lv.cmd(f"free {sid2}", check=False)
                if a.apply_best and not low and not doomed:
                    lv.cmd(f"free {sid}", check=False)
                    st["applied"] = True
                    r.sync_movie()
                    print(f"  applied the path to that cell (--apply-best): score now {fmt(r.ev(a.score)[0])}  " + r.status_line())
                    return 1
                rr = lv.cmd(f"restore {sid}", check=False)
                lv.cmd(f"free {sid}", check=False)
                if not rr.startswith("ok"):
                    raise SystemExit(f"search: could not return to the start after measuring the best path: {rr}")
                if a.apply_best and low:
                    print(f"  NOT applied: best score {fmt(bs)} < --min-score {fmt(a.min_score)} (the run stays at the start)")
                print(f"  path to it: {spec if len(spec) < 600 else spec[:600] + ' …'}" + ("" if a.apply_best else "\n  (--apply-best plays it"
                      + ("" if a.min_score is None else f" when the best score reaches --min-score {fmt(a.min_score)}") + ")"))
        r.sync_movie()
        return 1
    frames, k, tag = min(found, key=lambda x: x[0])
    spec = segs_to_spec(k["path"])
    print(f"found: true   {frames} frames  ({cells} cells, {ticks} ticks in {wall:.1f}s; {rate}"
          + (f", best of {len(found)}/{len(results)} sessions [{tag}]" if len(results) > 1 else "") + ")")
    if k.get("arrive"):
        hs = (a.hold_actions or HOLD_ACTIONS)[int(k.get("tail", 0))]
        if a.settle and a.hold_actions == ["."]:
            print(f"  goal reached at +{k['arrive']} and still held {a.hold} idle frames later (--settle; the path includes them)")
        else:
            print(f"  goal reached at +{k['arrive']}, then held {a.hold} ticks on hold action {hs!r} (the path includes them)")
    hold_report(results, a)
    if a.apply and not a.no_shorten:
        segs0 = parse_path(k["path"])
        arrive = int(k.get("arrive") or path_frames(segs0))
        pre, tail = take_frames(segs0, arrive), []
        rest = path_frames(segs0) - arrive
        if rest > 0:                                   # the hold tail: the frames after the arrival, as found
            tail = skip_frames(segs0, arrive)
        root = r.snap()
        try:
            sh = Shortener(r, lv, a, P, root, P["goal"], tail=tail, tail_goal=bool(tail) and not a.hold_no_goal)
            pre1 = sh.run(pre, shorten_budget(a))
        finally:
            lv.cmd(f"restore {root}", check=False)
            lv.cmd(f"free {root}", check=False)
        new = parse_path(path_str(pre1 + tail))
        shorten_report(sh, path_frames(segs0), path_frames(new), a)
        k = dict(k, path=path_str(new), applied="0")
        spec = segs_to_spec(k["path"])
    print(f"  path: {spec if len(spec) < 900 else spec[:900] + ' …'}")
    if a.save:
        open(a.save, "w").write(spec + "\n")
    if a.apply:
        if a.jobs > 1 or k.get("applied") != "1":
            lv.cmd("run " + k["path"])
        st["applied"] = True
        holds, *av = r.ev(a.goal, *([a.avoid] if a.avoid else []))
        r.sync_movie()
        print(f"  applied: goal {'holds' if holds else 'DOES NOT HOLD'}" + (f", avoid {'TRUE' if av[0] else 'clear'}" if av else "")
              + "  " + r.status_line())
    else:
        r.sync_movie()
        print("  not applied (--apply plays it; --save FILE keeps it: rd play R \"$(cat FILE)\")")
    return 0


# ------------------------------------------------------------------ pictures: a real-device replay with shots
def real_shots(r, frames, tag="look"):
    """PNGs of the movie at FRAMES (live frame F = after F Presents = rhost --shot-at F-1) from a real-device replay on
    the farm or the Windows queue (headless renders nothing) → [local paths]. Farm: only the 120 frames before each picture are drawn
    (a background captured earlier, as a menu's, is black: RD_DRAW_ALL=1 draws everything)"""
    frames = sorted(set(frames))
    if any(f > r.movie.frame or f < 1 for f in frames):
        raise SystemExit(f"frames outside the movie (1..{r.movie.frame})")
    if r.host != "farm" and not win_up():
        raise SystemExit(f"pictures need the Windows box (ssh {RH.WIN})")
    t0 = time.time()
    res, d = replay_result(r.movie.truncated(frames[-1]), "farm" if r.host == "farm" else "win", r.sha, frames[-1] - 1, headless=False,
                           shot_at=",".join(str(f - 1) for f in frames), tag=f"rd-{tag}", near=0 if os.environ.get("RD_DRAW_ALL") else 120)
    out_dir = os.path.join(r.dir, "view")
    os.makedirs(out_dir, exist_ok=True)
    paths = []
    for f in frames:
        src = os.path.join(d, f"shot_f{f - 1:06d}.png")
        if not os.path.exists(src):
            raise SystemExit(f"no picture for frame {f} ({src}; RESULT {res})")
        dst = os.path.join(out_dir, f"{tag}_f{f:06d}.png")
        shutil.copy(src, dst)
        paths.append(dst)
    print(f"[real-device replay of {frames[-1]} frames on {farm().HOST if r.host == 'farm' else RH.WIN}: {time.time() - t0:.1f}s]")
    return paths


def sheet(paths, out, cols=4, scale=0.375, labels=None):
    from PIL import Image, ImageDraw
    ims = [Image.open(p).convert("RGB") for p in paths]
    w, h = int(ims[0].width * scale), int(ims[0].height * scale)
    rows = -(-len(ims) // cols)
    sh = Image.new("RGB", (cols * w, rows * h), (20, 20, 20))
    d = ImageDraw.Draw(sh)
    for i, im in enumerate(ims):
        x, y = (i % cols) * w, (i // cols) * h
        sh.paste(im.resize((w, h), Image.LANCZOS), (x, y))
        if labels:
            d.rectangle([x, y, x + 8 + 7 * len(labels[i]), y + 14], fill=(0, 0, 0))
            d.text((x + 3, y + 1), labels[i], fill=(255, 255, 0))
    sh.save(out)
    return out


def cmd_look(a):
    r = Run(a.run, lock=False)
    frames = [int(x) for x in a.at.split(",")] if a.at else [r.movie.frame]
    ps = real_shots(r, frames)
    # every picture's own path (full size, look_fNNNNNN.png), then the contact sheet of several [rdfix4: leg 17/18 read
    # only the one line printed — the sheet — and looked for it under the frames' names]
    for f, p in zip(sorted(set(frames)), ps):
        print(f"f{f}: {p}")
    if len(ps) > 1:
        out = os.path.join(r.dir, "view", f"look-sheet-f{min(frames)}-f{max(frames)}-{int(time.time())}.png")
        sheet(ps, out, cols=min(4, len(ps)), labels=[f"f{f}" for f in sorted(set(frames))])
        print(f"sheet (the {len(ps)} pictures at 3/8 size): {out}")


def cmd_strip(a):
    r = Run(a.run, lock=False)
    to = a.to if a.to is not None else r.movie.frame
    frames = list(range(max(1, a.frm), to + 1, a.every or max(1, (to - a.frm) // 15)))
    ps = real_shots(r, frames, tag="strip")
    out = os.path.join(r.dir, "view", f"strip-{a.frm}-{to}.png")
    sheet(ps, out, cols=a.cols, labels=[f"f{f}" for f in frames])
    print(out)


# ------------------------------------------------------------------ verify / check / lint
def cmd_verify(a):
    """the movie replayed from boot in a FRESH session on the run's host (rhost --trace inside --serve: no savestates, no
    restores) reaches the live session's frame, RNG (index + fold) and semantic state hash.
    --batch: also a plain rhost replay (no server) — its end boundary sits BEFORE the boundary's sound-fiber step that a
    serving session has already run, so the sound thread's clock 0x5dd598 (and, with sound playing, more) differs by one
    step: reported, not gated (an rhost change aligns them: tools/drive/README.md "Open").
    --real: a Windows real-device replay reaches the same frame and RNG index (RESULT carries `mt`, not the fold)"""
    r = Run(a.run)
    lv = r.attach()
    k = Live.kv(lv.cmd("hash"))
    mt, = r.ev(f"u32({VA['mt']:#x})")
    live = {"frame": int(k["frame"]), "mt": int(mt), "sem": k["sem"], "full": k["full"], "rng": k["rng"]}
    host = r.host
    print(f"live session:   frame {live['frame']} mt {live['mt']} rng {live['rng']} sem {live['sem']} full {live['full']}  [{host}]")
    t0 = time.time()
    h = spawn_live(f"{r.name}-verify", r.movie, host, r.sha, idle=300)
    try:
        lx = Live(h["port"])
        kx = Live.kv(lx.cmd("hash"))
        mx, = eval_exprs(lx, r.vars, [f"u32({VA['mt']:#x})"])
        lx.close()
    finally:
        kill_session(h)
    fresh = {"frame": int(kx["frame"]), "mt": int(mx), "sem": kx["sem"], "full": kx["full"], "rng": kx["rng"]}
    same = all(fresh[x] == live[x] for x in ("frame", "mt", "rng", "sem"))
    print(f"fresh replay:   frame {fresh['frame']} mt {fresh['mt']} rng {fresh['rng']} sem {fresh['sem']} full {fresh['full']}  "
          f"[{host}, {time.time() - t0:.1f}s incl. start]")
    if not same and fresh["frame"] == live["frame"] and fresh["mt"] == live["mt"]:
        print("(game state differs, frame + RNG equal: the SESSION drifted — savestate restores across branches, or a host "
              "word a restore misses: report it with `rd ram` evidence; the movie is what is filed)")
    print("MATCH" if same else "MISMATCH")
    stop = max(0, r.movie.frame - 1)      # a session at frame F has seen F Presents; `--frames N` ends at Present N+1
    if a.batch:
        t0 = time.time()
        v, _ = replay_result(r.movie, host, r.sha, stop, headless=True, tag="rd-verify")
        print(f"plain replay:   frame {int(v.get('frame', -2)) + 1} mt {v.get('mt')} sem {v.get('state_sem')}  [{host}, "
              f"{time.time() - t0:.1f}s, {v.get('fps', '?')} fps; sem {'equal' if v.get('state_sem') == live['sem'] else 'differs (the boundary offset: 0x5dd598)'}]")
    if a.real:
        if not win_up():
            raise SystemExit(f"--real needs the Windows box (ssh {RH.WIN})")
        t0 = time.time()
        w, _ = replay_result(r.movie, "win", r.sha, stop, headless=False, tag="rd-verify-real")
        real = int(w.get("frame", -2)) + 1 == live["frame"] and int(w.get("mt", -1)) == live["mt"]
        print(f"real device:    frame {int(w.get('frame', -2)) + 1} mt {w.get('mt')} sem {w.get('state_sem')}  "
              f"[Windows queue, D3D9, {time.time() - t0:.1f}s, {w.get('fps', '?')} fps, {w.get('reason', 'no RESULT')}]")
        print("REAL MATCH" if real else "REAL MISMATCH")
        same = same and real
    r.close()
    return 0 if same else 1


def load_task(path):
    txt = open(path).read()
    m = re.match(r"---\n(.*?)\n---\n?(.*)", txt, re.S)
    if not m:
        raise SystemExit(f"{path}: needs a --- header ---")
    t = {"name": os.path.splitext(os.path.basename(path))[0], "start": "fresh", "steps": [], "forbid": [], "text": m.group(2).strip()}
    in_list = None
    for line in m.group(1).splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        s = re.match(r"\s+-\s*(.+)$", line)
        if in_list and s:
            item, hit = s.group(1), None
            for c in re.finditer(r":\s+", item):
                try:
                    ast.parse(item[c.end():].strip(), mode="eval")
                except SyntaxError:
                    continue
                hit = (item[:c.start()].strip(), item[c.end():].split("#")[0].strip())
                break
            if not hit:
                raise SystemExit(f"{path}: cannot read step {line.strip()!r} (\"- label: EXPRESSION\")")
            t[in_list].append(hit)
            continue
        k = re.match(r"(\w+):\s*(.*?)\s*(?:#.*)?$", line)
        if not k:
            raise SystemExit(f"{path}: cannot read header line {line!r}")
        in_list = k.group(1) if k.group(1) in ("steps", "forbid") else None
        if not in_list:
            t[k.group(1)] = k.group(2)
    if not t["steps"]:
        raise SystemExit(f"{path}: no steps")
    return t


def start_frame(task):
    """steps are judged only after the task's start prefix"""
    mv, trace, limit = resolve_start(task["start"])
    if trace:
        return limit or 0
    return mv.frame


def walk_movie(movie, V, preds, host, sha):
    """a fresh live session fed the movie tick by tick → for each predicate the frames where it holds"""
    h = spawn_live("check", movie, host, sha, upto=min(1, movie.frame), idle=300)
    try:
        lv = Live(h["port"])
        at = int(Live.kv(lv.cmd("ping"))["frame"])
        ids = [lv.prog(V.program(e)) for _, e in preds]
        truth = [[] for _ in preds]
        for i, x in enumerate(Live.kv(lv.cmd("eval " + ",".join(map(str, ids))))["v"].split(":")):
            if float(x) != 0:
                truth[i].append(at)
        for lo, hi in movie.chunks(at, movie.frame):
            k = Live.kv(lv.cmd(f"run {movie.run_args(lo, hi)} s={','.join(map(str, ids))} e=1"))
            for row in filter(None, k.get("samples", "").split(";")):
                p = row.split(":")
                f = int(p[0])
                for i, x in enumerate(p[1:]):
                    if float(x) != 0:
                        truth[i].append(f)
        lv.close()
        return truth
    finally:
        kill_session(h)


def cmd_check(a):
    r = Run(a.run, lock=False)
    t = load_task(a.task)
    after = start_frame(t)
    preds = t["steps"] + t["forbid"]
    truth = walk_movie(r.movie, r.vars, preds, r.host, r.sha)
    ns, at, ok, first_step = len(t["steps"]), after, True, None
    print(f"task {t['name']}: {ns} steps, {len(t['forbid'])} forbids; movie {r.movie.frame} frames; steps judged after frame {after}")
    for i, (name, expr) in enumerate(t["steps"]):
        hit = next((f for f in truth[i] if f > at), None)
        if hit is None:
            ok = False
            print(f"  step {i + 1} NOT REACHED: {name}: {expr}")
            break
        if first_step is None:
            first_step = hit
        print(f"  step {i + 1} at frame {hit}: {name}")
        at = hit
    for j, (name, expr) in enumerate(t["forbid"]):
        bad = [f for f in truth[ns + j] if first_step is not None and f >= first_step]
        if bad:
            ok = False
            print(f"  FORBIDDEN at frame {bad[0]} ({len(bad)} frames): {name}: {expr}")
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


def cmd_lint(a):
    t = load_task(a.task)
    after = start_frame(t)
    for name in a.on:
        r = Run(name, lock=False)
        truth = walk_movie(r.movie, r.vars, t["steps"] + t["forbid"], r.host, r.sha)
        print(f"{name} ({r.movie.frame} frames; the task's start prefix ends at {after}):")
        for (label, expr), fs in zip(t["steps"] + t["forbid"], truth):
            if not fs:
                print(f"  never      {label}: {expr}")
            else:
                pre = sum(1 for f in fs if f <= after)
                print(f"  {len(fs):6d} f  first {fs[0]:>7d} last {fs[-1]:>7d}" + (f"  [{pre} inside the start prefix]" if pre else "") + f"  {label}")


# ------------------------------------------------------------------ filing, saves
def cmd_file(a):
    r = Run(a.run, lock=False)
    if r.meta.get("poked"):
        raise SystemExit("this run was POKED: its movie does not reproduce its state — not filed")
    if r.meta.get("lost"):
        raise SystemExit(f"the start scenario's {', '.join(r.meta['lost'])} events are not in this run's movie — not filed")
    if not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9._-]*", a.name) or a.name == "_saves":
        raise SystemExit(f"bad scenario name {a.name!r}")
    d = os.path.join(RH.SCEN, a.name)
    p = os.path.join(d, "trace.jsonl")
    if os.path.exists(p) and not a.force:
        raise SystemExit(f"{os.path.relpath(p, ROOT)} exists (--force overwrites it)")
    if not r.movie.ref.startswith("@") and not os.path.realpath(r.movie.ref).startswith(os.path.realpath(SCEN_SAVES) + os.sep):
        print(f"[note: the start save {r.movie.ref} is outside tests/scenarios/_saves: the filed trace points at it by a relative path]")
    if a.last:   # the input that ends the process (Exit / Quit): it cannot be played live without losing the session
        m = parse_token(a.last)[0][0]
        r.movie.ops = [o for o in r.movie.ops if o[0] < r.movie.frame] + [(r.movie.frame, "m", m)]
    os.makedirs(d, exist_ok=True)
    r.movie.write(p, comment=f"{a.name}: rd run {r.name}" + (f" — {' '.join(a.note)}" if a.note else ""), rel_to=d)
    print(f"filed {os.path.relpath(p, ROOT)} ({r.movie.frame} frames). Next: " + (f"rd gate {a.name}" if ED == "ysf" else f"rhost.py run {a.name}; "
          f"rhost.py corpus --only '^{a.name}$' --bless; rhost.py hybrid --only '^{a.name}$'"))


def cmd_endsave(a):
    """the FALCOM\\ys6_win tree this run's session holds (config + the saves the game wrote) → a _saves dir:
    `rd new R2 --from save:DIGEST` starts from it"""
    r = Run(a.run)
    r.attach()
    sp = os.path.join(r.dir, ".endsave")
    shutil.rmtree(sp, ignore_errors=True)
    rel = RH.PROFILE_REL.replace(os.sep, "/")
    if not sess_file(r.sess, rel if r.host == "win" else RH.PROFILE_REL, sp) or not save_slots(sp):
        shutil.rmtree(sp, ignore_errors=True)
        raise SystemExit("this run has no slot save (ys6_NN.nacci): save in the game first")
    digest, path = store_save(sp)
    shutil.rmtree(sp, ignore_errors=True)
    start = r.movie.save_dir()
    if start and os.path.isdir(start) and save_digest(start) == digest:
        raise SystemExit("this run has not written a save of its own (the tree is its start save)")
    r.meta["endsave"] = {"digest": digest, "frame": r.movie.frame, "slots": save_slots(path)}
    r.save_meta()
    print(f"end save {digest} (frame {r.movie.frame}, slots {' '.join(save_slots(path))}): rd new NEXT --from save:{digest}")
    r.close()


def cmd_stop(a):
    r = Run(a.run)
    r.stop()
    print(f"stopped the live session of {a.run} (the run and its movie stay; the next command replays)")
    r.close()


def cmd_ls(a):
    if not os.path.isdir(RUNS):
        return
    for n in sorted(os.listdir(RUNS)):
        mp = os.path.join(RUNS, n, "meta.json")
        if not os.path.exists(mp):
            continue
        m = json.load(open(mp))
        sp = os.path.join(RUNS, n, "session.json")
        s = json.load(open(sp)) if os.path.exists(sp) else None
        live = sess_alive(s)
        print(f"{n:28s} frame {m.get('frame', 0):>7d}  from {m.get('start', '?'):28s} {m.get('host', '?'):5s} "
              f"{'live' if live else '-':5s} {' '.join(sorted(m.get('checkpoints', {})))}")


def call_budget():
    return float(os.environ.get("RD_CALL_BUDGET", os.environ.get("JOB_BUDGET", "110")))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    p = sp.add_parser("new"); p.add_argument("run"); p.add_argument("--from", dest="src", required=True); p.add_argument("--ed", choices=("dx9", "ysf"), help="ysf: Felghana (host farm by default)"); p.add_argument("--force", action="store_true")
    p.add_argument("--ini", action="append", metavar="SECTION.KEY=VALUE", help="override the run's ys6_win.ini (repeatable; filed with the trace)")
    p.add_argument("--save-patch", action="append", metavar="ys6_NN.nacci:FIELD=VALUE", help="rewrite a start save's field (difficulty, catastrophe; repeatable; filed with the trace)")
    p.set_defaults(fn=cmd_new)
    p = sp.add_parser("play"); p.add_argument("run"); p.add_argument("spec"); p.add_argument("--until"); p.add_argument("--avoid")
    p.add_argument("--watch", help="EXPR,EXPR..: print these per sampled tick"); p.add_argument("--every", type=int, default=0)
    p.add_argument("--rows", type=int, default=40)
    p.add_argument("--max", type=int, help="play at most this many frames of the spec (it says so when the cap stops it)")
    p.set_defaults(fn=cmd_play)
    p = sp.add_parser("tap"); p.add_argument("run"); p.add_argument("spec"); p.add_argument("--n", type=int, help=f"taps (default {TAP_N})"); p.add_argument("--gap", type=int, default=8)
    p.add_argument("--max", type=int, help=f"at most this many frames in all (default with --until: {TAP_MAX}; 0 = no cap)")
    p.add_argument("--until"); p.add_argument("--avoid"); p.add_argument("--watch", help="EXPR,EXPR..: print these per sampled tick")
    p.add_argument("--every", type=int, default=0); p.add_argument("--rows", type=int, default=40); p.set_defaults(fn=cmd_tap)
    p = sp.add_parser("fight", help="kill the foes around: rollouts of small policies on savestates (bot.py)"); p.add_argument("run")
    p.add_argument("--volley", type=float, nargs=2, metavar=("X", "Z"), help="a ranged boss: charged C shots from around (X, Z), the dodge searched (bot.volley)")
    p.add_argument("--radius", type=float, default=14.0); p.add_argument("--tries", type=int, default=10); p.add_argument("--seg", type=int, default=240)
    p.add_argument("--max", type=int, default=6000); p.add_argument("--seed", type=int, default=0); p.add_argument("--magic", action="store_true")
    p.add_argument("--hpw", type=float, default=1.5, help="weight of Adol's HP share against the foes' HP share taken"); p.add_argument("--min-hp", type=float, default=0.0)
    p.add_argument("--boss", action="store_true", help="also circling / shield-window policies"); p.add_argument("--dy", type=float, help="height difference a foe still counts within (default 4)")
    p.add_argument("--hover", action="store_true", help="Ventus worn: policies that charge C, jump onto the foe and let go above it")
    p.add_argument("--target", help="actor kinds aimed at first, comma separated (a boss's weak part: 77,76)")
    p.set_defaults(fn=cmd_fight)
    p = sp.add_parser("go", help="walk a planned path: X Z | exit N (index or next map) | actor I | chest I | save [I]"); p.add_argument("run"); p.add_argument("to", nargs="+")
    p.add_argument("--talk", action="store_true", help="actor / chest / save: Z once there, until something opens")
    p.add_argument("--fight", type=float, default=0.0, metavar="D"); p.add_argument("--jump", action="store_true"); p.add_argument("--plan", action="store_true", help="print the planned way as waypoints x,z,floor and walk nothing"); p.add_argument("--drop", type=float, help="ledge drops up to this (default: none, then 2.3, jumps, 4.5, 9 as the way needs)")
    p.add_argument("--tol", type=float, default=0.6); p.add_argument("--y", type=float, help="the target's floor height"); p.add_argument("--max", type=int, default=6000)
    p.add_argument("--tries", type=int, default=10); p.add_argument("--magic", action="store_true"); p.set_defaults(fn=cmd_go)
    p = sp.add_parser("gate", help="farm: a filed scenario twice, equal → expected.json"); p.add_argument("names", nargs="+"); p.add_argument("--bless", action="store_true")
    p.set_defaults(fn=cmd_gate)
    p = sp.add_parser("status"); p.add_argument("run"); p.add_argument("--hash", action="store_true", help="the state hashes (full / semantic / D3D stream)"); p.set_defaults(fn=cmd_status)
    p = sp.add_parser("text", help="the open talk window (speaker, line, reveal) and dialog rows, decoded")
    p.add_argument("run"); p.add_argument("--raw", action="store_true"); p.set_defaults(fn=cmd_text)
    p = sp.add_parser("endsave"); p.add_argument("run"); p.set_defaults(fn=cmd_endsave)
    p = sp.add_parser("eval"); p.add_argument("run"); p.add_argument("exprs", nargs="+")
    p.add_argument("--at"); p.add_argument("--at-frame", type=int); p.add_argument("--raw", action="store_true"); p.set_defaults(fn=cmd_eval)
    p = sp.add_parser("scan"); p.add_argument("run"); p.add_argument("--from", dest="frm", type=int, required=True); p.add_argument("--to", type=int)
    p.add_argument("--watch", required=True); p.add_argument("--every", type=int, default=0); p.add_argument("--changes", action="store_true")
    p.add_argument("--where"); p.add_argument("--at-run"); p.add_argument("--fresh", action="store_true"); p.add_argument("--raw", action="store_true")
    p.set_defaults(fn=cmd_scan)
    p = sp.add_parser("ram"); p.add_argument("run"); p.add_argument("op"); p.add_argument("args", nargs="*")
    p.add_argument("--addr"); p.add_argument("--type", default="s32"); p.add_argument("--expr"); p.add_argument("--status", action="store_true")
    p.add_argument("--event", action="store_true"); p.add_argument("--note"); p.add_argument("--shared", action="store_true")
    p.add_argument("--max", type=int, default=4000); p.add_argument("--show", type=int, default=60); p.add_argument("--lo"); p.add_argument("--hi")
    p.add_argument("--minus"); p.add_argument("--save")
    p.add_argument("--at", help="read / dwords / str: at this checkpoint's frame (the run stays put)")
    p.add_argument("--at-frame", type=int, help="read / dwords / str: at frame F of the movie (the run stays put)")
    p.add_argument("--text", action="store_true", help="str: decode the game's markup (speaker, lines; tags dropped)")
    p.add_argument("--raw", action="store_true", help="str --text: also the raw string")
    p.set_defaults(fn=cmd_ram)
    p = sp.add_parser("ck"); p.add_argument("run"); p.add_argument("op", choices=("save", "load", "list", "drop")); p.add_argument("name", nargs="?"); p.add_argument("note", nargs="*"); p.set_defaults(fn=cmd_ck)
    p = sp.add_parser("undo"); p.add_argument("run"); p.set_defaults(fn=cmd_undo)
    p = sp.add_parser("rewind"); p.add_argument("run"); p.add_argument("--to", type=int); p.add_argument("--frames", type=int, default=0)
    p.add_argument("--yes", action="store_true", help="cut the movie (and drop later checkpoints) without asking"); p.set_defaults(fn=cmd_rewind)
    p = sp.add_parser("search"); p.add_argument("run"); p.add_argument("--goal", required=True); p.add_argument("--avoid"); p.add_argument("--cell")
    p.add_argument("--actions", nargs="+"); p.add_argument("--time-limit", type=float, default=60); p.add_argument("--refine", type=float, default=6)
    p.add_argument("--apply", action="store_true"); p.add_argument("--save"); p.add_argument("--seed", type=int, default=1); p.add_argument("--max-len", type=int, default=8)
    p.add_argument("--sticky", type=int, default=60); p.add_argument("-j", "--jobs", type=int, default=1)
    p.add_argument("--score"); p.add_argument("--greed", type=float, default=3.0); p.add_argument("--apply-best", action="store_true")
    p.add_argument("--min-score", type=float, help="--apply-best only when the best cell's score is at least this")
    p.add_argument("--hold", type=int, default=0); p.add_argument("--hold-actions", nargs="+"); p.add_argument("--hold-no-goal", action="store_true")
    p.add_argument("--settle", type=int, default=0, help="judge every cell / score / goal N idle frames after the inputs end "
                   "(each action gets a `.*N` tail; a goal arrival must still hold N idle frames later)")
    p.add_argument("--no-shorten", action="store_true", help="--apply / --apply-best: keep the path as found (no shortening pass)")
    p.add_argument("--shorten-time", type=float, default=30, help="seconds the shortening pass may take (default 30)")
    p.set_defaults(fn=cmd_search)
    p = sp.add_parser("look"); p.add_argument("run"); p.add_argument("--at"); p.set_defaults(fn=cmd_look)
    p = sp.add_parser("strip"); p.add_argument("run"); p.add_argument("--from", dest="frm", type=int, required=True); p.add_argument("--to", type=int)
    p.add_argument("--every", type=int); p.add_argument("--cols", type=int, default=4); p.set_defaults(fn=cmd_strip)
    p = sp.add_parser("verify"); p.add_argument("run"); p.add_argument("--real", action="store_true"); p.add_argument("--batch", action="store_true"); p.set_defaults(fn=cmd_verify)
    p = sp.add_parser("check"); p.add_argument("run"); p.add_argument("task"); p.set_defaults(fn=cmd_check)
    p = sp.add_parser("lint"); p.add_argument("task"); p.add_argument("--on", nargs="+", required=True); p.set_defaults(fn=cmd_lint)
    p = sp.add_parser("file"); p.add_argument("--last", metavar="KEYS", help="the keys held on the last frame: the press that ends the game (title Exit, Quit)"); p.add_argument("run"); p.add_argument("name"); p.add_argument("note", nargs="*"); p.add_argument("--force", action="store_true"); p.set_defaults(fn=cmd_file)
    p = sp.add_parser("stop"); p.add_argument("run"); p.set_defaults(fn=cmd_stop)
    sp.add_parser("ls").set_defaults(fn=cmd_ls)
    p = sp.add_parser("wait", help="the rest of a PENDING command's output (same budget)"); p.add_argument("job")
    p.set_defaults(fn=lambda a: JOB.wait(a.job, call_budget(), hint=f"rd wait {a.job}"))
    p = sp.add_parser("map", help="[floor] (the walk map) | names [--lo --hi] | exits [--all] | actors | dialog | drops [--all]")
    p.add_argument("run"); p.add_argument("what", nargs="?", default="floor", choices=("floor", "names", "exits", "actors", "dialog", "drops"))
    p.add_argument("--lo", type=int); p.add_argument("--hi", type=int); p.add_argument("--all", action="store_true")
    p.add_argument("--step", type=float, default=1.0, help="floor: units per cell (raised to fit --width)")
    p.add_argument("--radius", type=float, help="floor: a window of ± this many units around Adol (or --center)")
    p.add_argument("--center", help="floor: X,Z the window is centred on (default Adol)")
    p.add_argument("--width", type=int, default=120, help="floor: at most this many columns")
    p.add_argument("--png", nargs="?", const="", default=None, help="floor: also a PNG (default the run's view/map-M-fF.png)")
    p.add_argument("--side", nargs="?", const="", default=None, help="floor: also a SIDE view PNG (x / height): stacked rooms, shafts")
    p.add_argument("--scale", type=float, default=8.0, help="floor: PNG pixels per unit")
    p.add_argument("--level", type=float, help="floor: draw heights relative to this floor y (default: the floor under Adol)")
    p.add_argument("--file-pos", action="store_true", help="floor: .SOB objects at their file places (not the live GoMeshes')")
    p.set_defaults(fn=cmd_map)
    p = sp.add_parser("save-slot", help="save to No.N at a monument: list opened, cursor, occupied slots refused (--overwrite), verified")
    p.add_argument("run"); p.add_argument("slot", type=int)
    p.add_argument("--overwrite", action="store_true", help="an occupied slot: answer Overwrite? with Yes (checked)")
    p.add_argument("--no-save", action="store_true", help="stop with the cursor on the slot (nothing written)")
    p.add_argument("--keep-open", action="store_true", help="leave the save list open after the write")
    p.add_argument("--reach", type=float, default=3.0, help="a monument within this many units (when the list is not open)")
    p.add_argument("--open-max", type=int, default=60, help="frames of Z pulses to open the list")
    p.set_defaults(fn=cmd_save_slot)
    p = sp.add_parser("collect", help="walk over the floor drops (rd map R drops), nearest first")
    p.add_argument("run"); p.add_argument("--max", type=int, default=20, help="at most this many pickups")
    p.add_argument("--radius", type=float, default=30.0, help="only drops within this many units")
    p.add_argument("--ids", help="only these item ids (e.g. 68,69,70,71,72 = the Emel crystals)")
    p.add_argument("--n", type=int, default=300, help="frames per walk"); p.add_argument("--tol", type=float, default=0.4)
    p.add_argument("--avoid"); p.add_argument("--off-ledge", action="store_true")
    p.set_defaults(fn=cmd_collect)
    p = sp.add_parser("load-slot", help="load save No.N from the title, one checked step at a time")
    p.add_argument("run"); p.add_argument("slot", type=int); p.add_argument("--no-load", action="store_true",
                                                                           help="stop with the cursor on the slot")
    p.add_argument("--max", type=int, default=600, help="frames to wait for the map after the last Z")
    p.set_defaults(fn=cmd_load_slot)
    p = sp.add_parser("walk"); p.add_argument("run"); p.add_argument("x", type=float); p.add_argument("z", type=float)
    p.add_argument("--n", type=int, default=600); p.add_argument("--tol", type=float, default=0.5); p.add_argument("--dead", type=float, default=0.3)
    p.add_argument("--no-cam", action="store_true", help="world-axis arrows (U = +z, R = +x), ignoring the camera's yaw")
    p.add_argument("--until"); p.add_argument("--avoid"); p.add_argument("--watch"); p.add_argument("--every", type=int, default=0)
    p.add_argument("--rows", type=int, default=40)
    p.add_argument("--stall", type=int, default=30, help="frames without 0.1 of progress that count as a stall (0: never)")
    p.add_argument("--sidestep", action="store_true", help="on a stall, nudge perpendicular to the goal and walk on (4 tries)")
    p.add_argument("--keep-map", action="store_true", help="do not stop when the map changes")
    p.add_argument("--off-ledge", action="store_true", help="walk to the target even when it has no floor at Adol's height")
    p.set_defaults(fn=cmd_walk)
    # an expression may start with "-" (--score "-dist"): hand it to argparse as --flag=VALUE
    argv, i = [], 1
    while i < len(sys.argv):
        t = sys.argv[i]
        if t in ("--goal", "--avoid", "--until", "--score", "--cell", "--watch", "--expr", "--where", "--center", "--level") and i + 1 < len(sys.argv) \
                and sys.argv[i + 1].startswith("-") and not sys.argv[i + 1].startswith("--"):
            argv.append(f"{t}={sys.argv[i + 1]}"); i += 2
        else:
            argv.append(t); i += 1
    a = ap.parse_args(argv)
    if not os.environ.get("RD_INNER") and a.cmd not in ("wait", "ls", "lint"):
        # detached: a budget-capped call; `rd wait JOB` continues (tools/job.py)
        env = dict(os.environ, RD_INNER="1")
        sys.exit(JOB.run([sys.executable, "-u", os.path.abspath(__file__)] + argv, call_budget(),
                         label="rd " + " ".join(argv)[:110], env=env, meta={"rd_run": getattr(a, "run", None)},
                         hint="rd wait {id}"))
    t_cmd = time.time()
    try:
        sys.exit(a.fn(a) or 0)
    except SessionEnded:
        rd = os.path.join(RUNS, getattr(a, "run", "") or "", "session.json")
        why = best = ""
        if os.path.exists(rd):
            s = json.load(open(rd))
            best = salvage_best(os.path.dirname(rd), s, t_cmd) if a.cmd == "search" else ""
            log = os.path.join(os.path.dirname(rd), f"ended-{time.strftime('%Y%m%d-%H%M%S')}.log")
            if sess_file(s, "rhost.log", log):
                tail = open(log, errors="replace").read()[-1500:]
                why = " | ".join(l[:160] for l in tail.splitlines() if l.startswith(("game:", "exception", "FATAL", "RESULT", "AV ")))
                why = (why + " | " if why else "") + f"log kept: {log}"
            else:
                why = f"(the session's rhost.log is gone with its run dir: {s.get('rundir')} on {s.get('host')})"
        print(f"the live session ended during this command: the game exited or crashed.\n  {why}\n"
              "  The run is unchanged (its movie ends before this command); the next rd command replays it." + (f"\n{best}" if best else ""), file=sys.stderr)
        sys.exit(3)


if __name__ == "__main__":
    main()
