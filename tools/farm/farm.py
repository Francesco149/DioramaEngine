#!/usr/bin/env python3
"""farm.py — builds and headless rhost runs on a spare Linux box (wine), so neither maximus nor the Windows desktop carries them.

  farm.py setup                          once per host: wine + Xvfb (nix), directories, remote.sh, the wine prefix
  farm.py game ED                        copy a game's data there (ED: dx9 | ysf)
  farm.py sync                           this checkout's files (tracked + new, not ignored) → <root>/wt/<checkout name>
  farm.py build [CMD..]                  sync, then CMD (default: bash tools/rhost/build.sh) there in the flake's devshell; build/rhost/*.exe
                                         come back to build/rhost/
  farm.py batch DIR [-j N] [--limit S] [--exe PATH] [--fetch GLOB,..] [--keep]
                                         DIR = a batch directory (one directory per run, each with argv.json = rhost's arguments): run
                                         all of it, results into DIR (rhost.log, stdout.txt, stderr.txt + the --fetch globs); the host's
                                         copy goes afterwards unless --keep. `rhost.py .. --target farm` uses this.
  farm.py scen NAMES|RE [--hybrid|--standalone] [--extra ARGS] [-j N] [--fetch GLOB,..] [--exe PATH] [--compare]
                                         Ys VI scenarios headless (tests/scenarios; a regular expression when no name matches): prints each
                                         run's end; --hybrid = every port function replaces retail; --compare = pure AND hybrid (or
                                         standalone), end states compared with each other (the farm's own truth)
  (DE_ED=ysf farm.py build = Felghana's host, build/rhost-ysf/; scen --ed ysf runs it; scen boot boot2 …: runs without input)
  farm.py sh CMD..                       a shell command on the host with the wine environment
  farm.py gc [--hours H]                 delete run directories older than H (default 12) hours there

A batch and a build end with their caller: farm.py holds their ssh's stdin open, and remote.sh ends the work there when it closes (tools/job stop,
a killed farm.py or ssh). `sh` commands do not.

Host: $DE_FARM (default root@ampere), root directory $DE_FARM_ROOT (default /data/diorama). C:\\de-rhost there = <root>/de-rhost: the
Windows box's own layout, so retail sees the same absolute paths. Every run takes one of $DE_FARM_SLOTS (10) global slots (flock),
whoever started it; a batch and a build run under a hard memory cap (systemd scope). The one Xvfb (:91, unit de-xvfb-1080,
1920×1080 = the Windows box's desktop) is shared.
"""
import argparse
import hashlib
import json
import os
import shlex
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HOST = os.environ.get("DE_FARM", "root@ampere")
R = os.environ.get("DE_FARM_ROOT", "/data/diorama")
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
GAMES = {"dx9": os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), "ysf": os.path.join(EPHE, "game", "ysf")}
GAME_FILES = {"dx9": ["ys6_win_dx9.exe", "common.ini", "release"], "ysf": ["ysf_win_dx9.exe", "common.ini", "release"]}
SSH = ["ssh", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR"]
D3DX_SHA = "0b28546be22c71834501f7d7185ede5d79742457331c7ee09efc14490dd64f5f"
MSVCRT_SHA = "ba206a2fc14c9ad39dad6645b7ea1b366d2ec6444fe4f713dcba3f4eb3b9c241"   # the box's SysWOW64 (10.0.26100)
# the reference box's system DLLs beside the exe there: $DIORAMA_EPHE/exe/NAME (never committed) → the name beside it
REF_DLLS = (("d3dx9_43.dll", "d3dx9_43.dll", D3DX_SHA), ("msvcrt.dll", "msvcrt_ref.dll", MSVCRT_SHA))


def ssh(cmd, **kw):
    if "input" not in kw:
        kw.setdefault("stdin", subprocess.DEVNULL)      # a caller's stdin is not for the farm: `nix develop` there once left with a bare 255
    return subprocess.run(SSH + [HOST, cmd], **kw)


def rc(p, what):
    if p.returncode:
        sys.exit(f"farm: {what} failed ({p.returncode})")


def rsync(args, what="rsync"):
    rc(subprocess.run(["rsync", "-a", "--no-owner", "--no-group", "-e", " ".join(SSH)] + args), what)


def held(cmd, **kw):
    """CMD there, its stdin held open by this process: remote.sh batch / hold end their work when it closes (this process or its ssh
    gone: tools/job stop, a kill, a crash)"""
    return subprocess.Popen(SSH + [HOST, cmd], stdin=subprocess.PIPE, **kw)


def cap(gb, cmd, unit=None):
    # a unit name of our own: resmon (work repo, tools/resmon/rules.toml) knows de-* on ampere's GPU, not an anonymous run-p….scope
    return f"systemd-run --scope --quiet --unit={unit or unit_name()} -p MemoryMax={gb}G -p MemorySwapMax=0 -- bash -c {shlex.quote(cmd)}"


def unit_name():
    return f"de-rhost-{os.getpid()}-{time.time_ns() // 1000000}"


def wt():
    return f"{R}/wt/{os.path.basename(ROOT)}"


def setup(a):
    rc(ssh(f"mkdir -p {R}/de-rhost/game {R}/de-rhost/bin {R}/de-rhost/runs {R}/slots {R}/home {R}/wt && cd {R} && "
           "nix build --out-link wine nixpkgs#wineWow64Packages.unstable && nix build --out-link xorg nixpkgs#xvfb && "
           "nix build --out-link rsync nixpkgs#rsync"), "setup")
    stage()
    rc(ssh(f"bash {R}/remote.sh env wine --version"), "wine")


def stage_file(data, path):
    """data → path there, atomically"""
    rc(ssh(f"cat > {path}.$$ && mv {path}.$$ {path}", input=data), f"stage {path}")


def stage():
    stage_file(open(os.path.join(ROOT, "tools/farm/remote.sh"), "rb").read(), f"{R}/remote.sh")


_remote = None


def remote():
    """this checkout's remote.sh there, by content: a batch never runs another checkout's copy"""
    global _remote
    if not _remote:
        data = open(os.path.join(ROOT, "tools/farm/remote.sh"), "rb").read()
        path = f"{R}/remote-{hashlib.sha256(data).hexdigest()[:12]}.sh"
        if ssh(f"test -s {path}").returncode:
            stage_file(data, path)
        _remote = path
    return _remote


def stage_ref_dlls():
    """Microsoft's d3dx9_43.dll and msvcrt.dll (the Windows box's own) at <root>/: wine's compute other low bits
    (docs/findings/headless-devices.md §5)"""
    for name, _, sha in REF_DLLS:
        if ssh(f"echo '{sha}  {R}/{name}' | sha256sum -c --status").returncode == 0:
            continue
        src = os.path.join(EPHE, "exe", name)
        data = open(src, "rb").read() if os.path.exists(src) else b""
        if hashlib.sha256(data).hexdigest() != sha:
            sys.exit(f"farm: {src}: not the reference {name} (sha256 {sha[:12]}…; from the Windows box's C:\\Windows\\SysWOW64)")
        stage_file(data, f"{R}/{name}")


def game(a):
    src = GAMES[a.ed]
    d = f"{R}/de-rhost/game/{a.ed}"
    rc(ssh(f"mkdir -p {d} && chattr -R -i {d}"), "mkdir")
    rsync([os.path.join(src, f) for f in GAME_FILES[a.ed]] + [f"{HOST}:{d}/"], "game copy")
    rc(ssh(f"chattr -R +i {d}"), "lock")                              # every run shares it: an altered call once deleted common.ini


def sync(a=None):
    files = subprocess.run(["git", "ls-files", "-coz", "--exclude-standard"], cwd=ROOT, capture_output=True, check=True).stdout
    files = b"\0".join(f for f in files.split(b"\0") if f and os.path.exists(os.path.join(ROOT.encode(), f)))
    rc(ssh(f"mkdir -p {wt()}"), "mkdir")
    rc(subprocess.run(["rsync", "-a", "--no-owner", "--no-group", "--from0", "--files-from=-", "-e", " ".join(SSH), ROOT + "/", f"{HOST}:{wt()}/"],
                      input=files), "sync")
    # files deleted here since the last sync
    p = ssh(f"cd {wt()} && find . -path ./build -prune -o -path ./.git -prune -o -type f -printf '%P\\0'", capture_output=True)
    gone = set(p.stdout.split(b"\0")) - set(files.split(b"\0")) - {b""}
    if gone:
        rc(ssh(f"cd {wt()} && xargs -0 rm -f --", input=b"\0".join(sorted(gone))), "prune")


def shell_env():
    """flake.nix + flake.lock alone in a directory by content, the devshell kept from garbage collection by its profile there: `nix develop
    path:TREE` copies the whole tree into /nix/store at every build (590 copies of ~50 MB filled the farm's system disk)"""
    fs = {n: open(os.path.join(ROOT, n), "rb").read() for n in ("flake.nix", "flake.lock")}
    d = f"{R}/flake/{hashlib.sha256(b''.join(fs.values())).hexdigest()[:12]}"
    if ssh(f"test -e {d}/src/flake.lock").returncode:
        rc(ssh(f"mkdir -p {d}/src"), "mkdir")
        for n, data in fs.items():
            stage_file(data, f"{d}/src/{n}")
    return f"--profile {d}/profile path:{d}/src"


def build(a):
    sync()
    ed = "ED=ysf " if os.environ.get("DE_ED") == "ysf" else ""
    cmd = shlex.join(a.cmd) if a.cmd else ed + "bash tools/rhost/build.sh"
    u = unit_name()
    p = held(cap(12, f"cd {wt()} && bash {remote()} hold {u} nix develop {shell_env()} --command bash -c {shlex.quote(cmd)}", u))
    p.wait()
    rc(p, "build")
    subprocess.run(["rsync", "-a", "-m", "--no-owner", "--no-group", "-e", " ".join(SSH), "--include=rhost*/", "--include=*.exe", "--include=*.map",
                    "--exclude=*", f"{HOST}:{wt()}/build/", os.path.join(ROOT, "build") + "/"])


def stage_exe(path):
    """the binary + the reference DLLs beside it (remote.sh: d3dx9_43=n; rh_cpu.c: msvcrt_ref.dll) → its C: path"""
    stage_ref_dlls()
    sha = hashlib.sha256(open(path, "rb").read()).hexdigest()[:12] + "-" + D3DX_SHA[:4] + MSVCRT_SHA[:4]
    d = f"{R}/de-rhost/bin/{sha}"
    if ssh(" && ".join(f"test -s {d}/{n}" for n in ["de-rhost.exe"] + [to for _, to, _ in REF_DLLS])).returncode:
        rc(ssh(f"mkdir -p {d} && " + " && ".join(f"cp {R}/{n} {d}/{to}.$$ && mv {d}/{to}.$$ {d}/{to}" for n, to, _ in REF_DLLS)), "stage ref dlls")
        stage_file(open(path, "rb").read(), f"{d}/de-rhost.exe")
    return f"C:\\de-rhost\\bin\\{sha}\\de-rhost.exe"


_glyphs = {}


def stage_glyphs(path):
    """a glyph recording (rhost.py glyphs) there, by content → its C: path"""
    if path not in _glyphs:
        data = open(path, "rb").read()
        sha = hashlib.sha256(data).hexdigest()[:12]
        d = f"{R}/de-rhost/glyphs"
        if ssh(f"test -s {d}/{sha}.bin").returncode:
            ssh(f"mkdir -p {d}")
            stage_file(data, f"{d}/{sha}.bin")
        _glyphs[path] = f"C:\\de-rhost\\glyphs\\{sha}.bin"
    return _glyphs[path]


# a run's end state (rhost.py's names for what it fetches; remote.sh copies them aside under these names)
END_DIRS = ("appdata_end", "screenshot_end", "outbox_end")


def run_batch(bdir, exe=None, jobs=6, limit=3600, fetch=(), quiet=False, keep=False):
    """every run dir of bdir on the farm; its output lines ('=== name rc=… …s', then the log's RESULT / FATAL … lines)"""
    bdir = os.path.abspath(bdir)
    b = os.path.basename(bdir)
    win = stage_exe(exe or os.path.join(ROOT, "build", "rhost", "rhost.exe"))
    names = [n for n in sorted(os.listdir(bdir)) if os.path.exists(os.path.join(bdir, n, "argv.json"))]
    for n in names:
        words = [win] + json.load(open(os.path.join(bdir, n, "argv.json")))
        open(os.path.join(bdir, n, "cmd.txt"), "w").write("".join(w.encode("utf-8").hex() + "\n" for w in words))
    rsync([bdir, f"{HOST}:{R}/de-rhost/runs/"], "send batch")
    p = held(cap(4 + 3 * jobs, f"bash {remote()} batch {shlex.quote(b)} {jobs} {limit}"), stdout=subprocess.PIPE, text=True, errors="replace")
    out = []
    for line in p.stdout:
        out.append(line)
        if not quiet:
            print(line, end="", flush=True)
    p.wait()
    inc = ["rhost.log", "stdout.txt", "stderr.txt"] + list(fetch)
    rsync(["--include=*/"] + [f"--include={g}" for g in inc] + ["--exclude=*", "-m", f"{HOST}:{R}/de-rhost/runs/{b}/", bdir + "/"], "fetch results")
    if not keep:   # the host's disk is shared: what was asked for is here now
        ssh(f"rm -rf {shlex.quote(f'{R}/de-rhost/runs/{b}')}")
    return "".join(out)


def batch(a):
    run_batch(a.dir, a.exe, a.j, a.limit, [g for g in (a.fetch or "").split(",") if g], keep=a.keep)


def scen(a):
    import re
    if a.ed == "ysf":
        os.environ["DE_ED"] = "ysf"   # rhost.py: Felghana's exe, profile, scenarios
        a.exe = a.exe or os.path.join(ROOT, "build", "rhost-ysf", "rhost.exe")
    sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
    import rhost
    if not a.real:
        rhost.TARGET = "farm"   # --headless + the reference machine's glyphs
    else:
        rhost.TARGET = "win"    # no --headless of make_batch's (its default host is the farm); run_batch below runs it here all the same
        if os.path.exists(rhost.glyph_file(a.ed)):   # pictures: the reference machine's letters too, not wine's font
            a.extra = f"{a.extra or ''} --glyphs {shlex.quote(stage_glyphs(rhost.glyph_file(a.ed)))}".strip()
    known = rhost.all_scenarios()
    boots = [x for x in a.names if re.fullmatch(r"boot\d*", x)]   # boot, boot2, …: no input (3000 frames unless --frames)
    names = boots + [n for x in a.names if x not in boots for n in ([x] if x in known else [k for k in known if re.search(x, k)])]
    if not names:
        sys.exit("farm: no such scenario")
    runs = [(b, None, None, None) for b in boots] + rhost.resolve_runs(names[len(boots):])
    if a.repeat > 1:   # the determinism gate: every run N times (NAME, NAME~2, …), compared with the first below
        runs = [(n if i == 1 else f"{n}~{i}", *rest) for n, *rest in runs for i in range(1, a.repeat + 1)]
        names = [r[0] for r in runs]
    hooks = ",".join("replace:" + h for h in rhost.standalone_hooks())
    modes = [("pure", None)] if not (a.hybrid or a.standalone) else [("standalone" if a.standalone else "hybrid", hooks)]
    if a.compare and modes[0][0] != "pure":
        modes.insert(0, ("pure", None))
    ends, bad, all_runs = {}, 0, runs
    short = len(modes) == 2 and a.repeat == 1 and not (a.frames or a.extra or a.dump_at or a.coverage or a.real)   # pure retail: from expected.json, run only where that differs
    for mode, hook in reversed(modes) if short else modes:
        if short and mode == "pure":
            for n in names:
                p, r = os.path.join(rhost.SCEN, n, "expected.json"), ends.get(n, {}).get(modes[1][0], {})
                e = json.load(open(p)) if os.path.exists(p) else {}
                if e.get("d3d") and all(str(e.get(k)) == r.get(k) for k in ("frame", "mt", "state_sem", "d3d")):
                    ends[n]["pure"] = dict(r, status="ok", fps="(recorded) 0")
            runs = [x for x in all_runs if "pure" not in ends.get(x[0], {})]
            if not runs:
                break
        ns = argparse.Namespace(jobs=1, coverage_file=a.coverage, shot_at=a.shot_at, shot_every=a.shot_every, edition=None, frames=a.frames, hook=hook, dump_at=a.dump_at, d3d=True, extra=(("--fake-movie " if a.real else "--headless ") + (a.extra or "")).strip(),
                                standalone=mode == "standalone", funcs_file=rhost.write_funcs(None) if mode == "standalone" else None)
        _, bdir = rhost.make_batch(ns, runs, "farm-" + mode)
        out = run_batch(bdir, a.exe, a.j, a.limit, [g for g in (a.fetch or "").split(",") if g] + (["state_*.rhs"] if a.dump_at else []) + (["coverage.txt"] if a.coverage else []) + ([] if not (a.shot_at or a.shot_every) else ["shot_*"]), quiet=True)
        cur = None
        for l in out.splitlines():
            if l.startswith("=== "):
                cur = l.split()[1]
            elif l.startswith("RESULT "):
                ends.setdefault(cur, {})[mode] = dict(kv.split("=", 1) for kv in l.split()[1:] if "=" in kv)
            elif cur:
                print(f"  {cur} {mode}: {l}")
        for n in names:   # the runs print side by side (their lines may interleave): the logs decide
            p = os.path.join(bdir, n, "rhost.log")
            r = [l for l in open(p, errors="replace") if l.startswith("RESULT ")][-1:] if os.path.exists(p) else []
            if r:
                ends.setdefault(n, {})[mode] = dict(kv.split("=", 1) for kv in r[0].split()[1:] if "=" in kv)
        print(f"[{mode}: {bdir}]")
    for n in names:
        e = ends.get(n, {})
        for mode, _ in modes:
            r = e.get(mode, {})
            print(f"{n:28s} {mode:10s} {r.get('status', 'NO RESULT'):5s} f={r.get('frame')} mt={r.get('mt')} sem={r.get('state_sem')} d3d={r.get('d3d')} {r.get('fps')}fps")
            bad += r.get("status") not in ("ok", "exit")
        if "~" in n:
            k, first = ("frame", "mt", "rng", "state_sem", "d3d"), ends.get(n.split("~")[0], {})
            same = all(e.get(m, {}).get(x) == first.get(m, {}).get(x) for x in k for m, _ in modes)
            print(f"{n:28s} {'= run 1' if same else 'NOT = run 1'}")
            bad += not same
        if len(modes) == 2:
            k = ("frame", "mt", "rng", "state_sem", "d3d")
            same = all(e.get("pure", {}).get(x) == e.get(modes[1][0], {}).get(x) for x in k)
            print(f"{n:28s} {'SAME' if same else 'DIFFERENT'}")
            bad += not same
    print(f"FARM {'PASS' if not bad else 'FAIL'}: {len(names)} scenario(s)")
    sys.exit(1 if bad else 0)


def sh_(a):
    sys.exit(ssh(f"bash {R}/remote.sh env bash -c {shlex.quote(' '.join(a.cmd))}", stdin=None).returncode)


def gc(a):
    rc(ssh(f"find {R}/de-rhost/runs -mindepth 1 -maxdepth 1 -mmin +{a.hours * 60} -exec rm -rf {{}} + ; df -h {R} | tail -1"), "gc")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    s = ap.add_subparsers(dest="c", required=True)
    s.add_parser("setup").set_defaults(f=setup)
    p = s.add_parser("game"); p.add_argument("ed", choices=GAMES); p.set_defaults(f=game)
    s.add_parser("sync").set_defaults(f=sync)
    s.add_parser("stage").set_defaults(f=lambda a: stage())
    p = s.add_parser("build"); p.add_argument("cmd", nargs=argparse.REMAINDER); p.set_defaults(f=build)
    p = s.add_parser("batch"); p.add_argument("dir"); p.add_argument("-j", type=int, default=6); p.add_argument("--limit", type=int, default=3600)
    p.add_argument("--exe"); p.add_argument("--fetch"); p.add_argument("--keep", action="store_true"); p.set_defaults(f=batch)
    p = s.add_parser("scen"); p.add_argument("names", nargs="+"); p.add_argument("--hybrid", action="store_true"); p.add_argument("--standalone", action="store_true")
    p.add_argument("--compare", action="store_true"); p.add_argument("--extra"); p.add_argument("-j", type=int, default=6); p.add_argument("--fetch")
    p.add_argument("--exe"); p.add_argument("--limit", type=int, default=3600); p.add_argument("--frames", type=int); p.add_argument("--dump-at"); p.add_argument("--repeat", type=int, default=1, help="N runs of each, all equal (determinism)")
    p.add_argument("--ed", choices=GAMES, default="dx9", help="ysf: Felghana (tests/scenarios-ysf, build/rhost-ysf/rhost.exe)")
    p.add_argument("--real", action="store_true", help="a real device under wine (llvmpipe), not --headless: pictures (--shot-at / --shot-every)")
    p.add_argument("--shot-at"); p.add_argument("--shot-every", type=int)
    p.add_argument("--coverage", help="a file of function VAs, one per line: first-hit coverage (coverage.txt)"); p.set_defaults(f=scen)
    p = s.add_parser("sh"); p.add_argument("cmd", nargs=argparse.REMAINDER); p.set_defaults(f=sh_)
    p = s.add_parser("gc"); p.add_argument("--hours", type=int, default=12); p.set_defaults(f=gc)
    a = ap.parse_args()
    a.f(a)


if __name__ == "__main__":
    main()
