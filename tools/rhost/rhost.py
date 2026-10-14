#!/usr/bin/env python3
"""rhost.py — driver for the in-process retail host (tools/rhost) on the Windows box.

  rhost.py build                          build build/rhost/rhost.exe (nix devshell mingw)
  rhost.py stage                          upload de-rhost.exe + runner scripts to C:\\de-rhost
  rhost.py setup                          one-time: stage + install the runner task + copy game data
  rhost.py run SCEN|TRACE.jsonl [..]      replay scenario(s) (tests/scenarios/<SCEN>/trace.jsonl)
  rhost.py boot [--frames N]              no input: boot → title (smoke test)
  rhost.py det SCEN|boot [-n N] [--calibrate]   N runs, dump at end, diff (determinism gate)
  rhost.py corpus [--only RE] [--check|--bless] every scenario; expected.json gate
  rhost.py verify [--only RE]             every scenario × every shadow hook → evidence table
  rhost.py hybrid [--only RE]             every scenario with ALL port functions replacing retail → must equal expected.json
  rhost.py coverage [--only RE]           first-hit coverage of every IDA function over the corpus
  rhost.py diff A.rhs B.rhs               classify the differences between two dumps
  rhost.py record NAME [--save DIR|TGZ]   HUMAN PLAY on the Windows desktop (realtime) → trace
  rhost.py port [--frames N]              build + run the PORT (diorama-debug.exe) on the desktop, print its log

  --d3d: capture retail's D3D9 call stream (per-frame hashes → d3d_stream.txt; RESULT d3d=; det compares);
  --extra "--d3d-log A-B": a text log of every D3D call in frames A..B (d3d_log.txt)

Common opts: --frames N --hook SPEC --dump-at F,..|end --shot-at F,..|end --shot-every N
             --hash-every N -j J --extra "raw rhost args"
Windows: `ssh win` (OpenSSH, PowerShell) + the interactive-session queue runner `de-rhost-runner`
(C:\\de-rhost\\queue) — separate from openrecet's C:\\orc-rhost and OpenSummoners' C:\\oss-rhost.
Results: $DIORAMA_EPHE/rhost-runs/ (default /mnt/ephemeral/diorama-engine/rhost-runs).
"""
import argparse
import datetime
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
HERE = os.path.join(ROOT, "tools", "rhost")
SCEN = os.path.join(ROOT, "tests", "scenarios")
BUILD = os.path.join(ROOT, "build", "rhost")
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
LOCAL_RUNS = os.environ.get("RHOST_RUNS", os.path.join(EPHE, "rhost-runs"))
IDA_DIR = os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida"))
WIN = os.environ.get("RHOST_WIN", "win")
WROOT = "C:\\de-rhost"
WEXE = "de-rhost.exe"   # distinct process name from the siblings' rhost/oss-rhost
TASK = "de-rhost-runner"
EXES = {"dx9": "ys6_win_dx9.exe"}
SSH_NOISE = re.compile(r"post-quantum|pq\.html|may need to be upgraded|store now, decrypt later")
# the run's fake roaming AppData (rh_files.c): config + saves live under it
APPDATA_REL = "appdata"
INI_TEMPLATE = os.path.join(HERE, "ys6_win.ini")
INI_REL = os.path.join(APPDATA_REL, "FALCOM", "ys6_win", "ys6_win.ini")
sys.path.insert(0, HERE)


def volatile_file(ed):
    return os.path.join(HERE, f"volatile.{ed}.txt")


def sh(cmd, check=True):
    r = subprocess.run(cmd, shell=isinstance(cmd, str), text=True)
    if check and r.returncode:
        raise SystemExit(f"command failed ({r.returncode}): {cmd}")
    return r


def ssh_win(ps, timeout=7200):
    r = subprocess.run(["ssh", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR", WIN, ps], text=True, capture_output=True, timeout=timeout)
    err = "\n".join(l for l in r.stderr.splitlines() if not SSH_NOISE.search(l))
    if r.returncode != 0:
        raise SystemExit(f"ssh win failed ({r.returncode}): {ps[:300]}\n{err}")
    return r.stdout


def scp(src, dst, recursive=False, check=True):
    cmd = ["scp", "-q", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR"] + (["-r"] if recursive else []) + [src, dst]
    r = subprocess.run(cmd, text=True, capture_output=True)
    if check and r.returncode != 0:
        raise SystemExit(f"scp failed: {' '.join(cmd)}\n{r.stderr}")
    return r.returncode == 0


def win_job(job_id, ps_path_win, timeout=14400):
    """run C:\\...\\x.ps1 in the INTERACTIVE session through the de-rhost queue runner"""
    q = WROOT + "\\queue"
    ps = (f"if (!(Get-ScheduledTask -TaskName {TASK} -ErrorAction SilentlyContinue)) {{ 'NO RUNNER: rhost.py setup'; exit 3 }}; "
          f"Copy-Item '{ps_path_win}' '{q}\\{job_id}.tmp'; Move-Item '{q}\\{job_id}.tmp' '{q}\\{job_id}.job.ps1'; "
          f"while (!(Test-Path '{q}\\{job_id}.done')) {{ Start-Sleep -Milliseconds 200 }}; "
          f"Get-Content '{q}\\{job_id}.out'; Remove-Item '{q}\\{job_id}.*'")
    return ssh_win(ps, timeout=timeout)


# ---------------------------------------------------------------- build/stage
def cmd_build(a=None):
    sh(["nix", "develop", ROOT, "--command", "bash", os.path.join(HERE, "build.sh")])


def cmd_stage(a=None):
    ssh_win(f"New-Item -ItemType Directory -Force {WROOT}\\bin,{WROOT}\\runs,{WROOT}\\queue,{WROOT}\\game | Out-Null; exit 0")
    scp(os.path.join(BUILD, "rhost.exe"), f"{WIN}:C:/de-rhost/bin/{WEXE}")
    for f in ("runner.ps1", "install-runner.ps1", "stage-game.ps1", "port-run.ps1"):
        scp(os.path.join(HERE, "win", f), f"{WIN}:C:/de-rhost/{f}")
    print("staged", BUILD, "->", WROOT)


def cmd_setup(a):
    cmd_build()
    cmd_stage()
    print(ssh_win(f"powershell -NoProfile -ExecutionPolicy Bypass -File {WROOT}\\install-runner.ps1"))
    print(ssh_win(f"powershell -NoProfile -ExecutionPolicy Bypass -File {WROOT}\\stage-game.ps1 -Edition dx9"))


def rhost_stale():
    exe = os.path.join(BUILD, "rhost.exe")
    if not os.path.exists(exe):
        return True
    t = os.path.getmtime(exe)
    return any(os.path.getmtime(os.path.join(HERE, f)) > t for f in os.listdir(HERE) if f.endswith((".c", ".h", ".sh"))) or \
        any(os.path.getmtime(os.path.join(ROOT, "src", f)) > t for f in os.listdir(os.path.join(ROOT, "src")) if f.endswith((".c", ".h")))


def ensure_staged():
    exe = os.path.join(BUILD, "rhost.exe")
    stamp = os.path.join(BUILD, ".staged")
    if rhost_stale():
        cmd_build()
    if not os.path.exists(stamp) or os.path.getmtime(stamp) < os.path.getmtime(exe) or \
            os.path.getmtime(stamp) < max(os.path.getmtime(os.path.join(HERE, "win", f)) for f in os.listdir(os.path.join(HERE, "win"))):
        cmd_stage()
        open(stamp, "w").close()


# ---------------------------------------------------------------- scenarios
def scenario_inputs(name):
    """→ (trace path, save dir/tgz or None, edition)"""
    if name.endswith(".jsonl") and os.path.exists(name):
        return os.path.abspath(name), None, None
    d = os.path.join(SCEN, name)
    tr = os.path.join(d, "trace.jsonl")
    if not os.path.exists(tr):
        raise SystemExit(f"no trace: {tr}")
    save, ed = None, None
    for line in open(tr):
        line = line.strip()
        if line.startswith("{") and '"savefile"' in line:
            ref = re.search(r'"savefile"\s*:\s*"([^"]*)"', line).group(1)
            save = None if ref == "@fresh" else os.path.normpath(os.path.join(d, ref))
        if line.startswith("{") and '"edition"' in line:
            ed = re.search(r'"edition"\s*:\s*"([^"]*)"', line).group(1)
    return tr, save, ed


def stage_run_dir(save, rdir):
    """the run's AppData: the ini template, plus a save = the FALCOM\\ys6_win tree (dir or .tar.gz)"""
    if save:
        dst = os.path.join(rdir, APPDATA_REL, "FALCOM", "ys6_win")
        if os.path.isdir(save):
            shutil.copytree(save, dst)
        else:
            os.makedirs(dst)
            with tarfile.open(save) as t:
                t.extractall(dst, filter="data")
    ini = os.path.join(rdir, INI_REL)
    if os.path.exists(INI_TEMPLATE) and not os.path.exists(ini):
        os.makedirs(os.path.dirname(ini), exist_ok=True)
        shutil.copy(INI_TEMPLATE, ini)


def rhost_args(a, run_win, trace_win, edition):
    gd = f"{WROOT}\\game\\{edition}"
    args = ["--exe", f"{gd}\\{EXES[edition]}", "--game", gd, "--run", run_win]
    if trace_win:
        args += ["--trace", trace_win]
    for k, flag in (("frames", "--frames"), ("hook", "--hook"), ("dump_at", "--dump-at"),
                    ("hash_every", "--hash-every"), ("shot_at", "--shot-at"), ("shot_every", "--shot-every"),
                    ("log_every", "--log-every"), ("stall_ms", "--stall-ms")):
        v = getattr(a, k, None)
        if v is not None and v != "":
            args += [flag, str(v)]
    if getattr(a, "coverage_file", None):
        args += ["--coverage", f"{run_win}\\coverage_in.txt"]
    if getattr(a, "show", False):
        args += ["--show"]
    if getattr(a, "d3d", False):
        args += ["--d3d-stream"]
    if getattr(a, "extra", None):
        args += shlex.split(a.extra)
    return args


def make_batch(a, runs, tag):
    """runs: list of (run_name, trace_path|None, save|None, edition|None)"""
    batch = datetime.datetime.now().strftime("%Y%m%d-%H%M%S") + "-" + tag
    bdir = os.path.join(LOCAL_RUNS, batch)
    os.makedirs(bdir)
    lines = ["$ErrorActionPreference = 'Continue'", f"$J = {max(1, a.jobs)}", "$procs = @()"]
    names = []
    for name, trace, save, ed in runs:
        ed = getattr(a, "edition", None) or ed or "dx9"
        rdir = os.path.join(bdir, name)
        os.makedirs(rdir)
        if os.path.exists(volatile_file(ed)):
            shutil.copy(volatile_file(ed), os.path.join(rdir, "volatile.txt"))
        stage_run_dir(save, rdir)
        run_win = f"{WROOT}\\runs\\{batch}\\{name}"
        trace_win = None
        if trace:
            shutil.copy(trace, os.path.join(rdir, "trace.jsonl"))
            trace_win = f"{run_win}\\trace.jsonl"
        if getattr(a, "coverage_file", None):
            shutil.copy(a.coverage_file, os.path.join(rdir, "coverage_in.txt"))
        args = rhost_args(a, run_win, trace_win, ed)
        open(os.path.join(rdir, "argv.json"), "w").write(json.dumps(args))
        ps_args = ",".join("'" + x.replace("'", "''") + "'" for x in args)
        lines.append(f"while (@($procs | Where-Object {{ !$_.HasExited }}).Count -ge $J) {{ Start-Sleep -Milliseconds 50 }}")
        # a hidden launch would also hide the game window's first show (STARTUPINFO): visible runs launch Normal
        style = "Normal" if getattr(a, "show", False) else "Hidden"
        lines.append(f"$procs += Start-Process -FilePath '{WROOT}\\bin\\{WEXE}' -ArgumentList @({ps_args}) -PassThru "
                     f"-WindowStyle {style} -RedirectStandardOutput '{run_win}\\stdout.txt' -RedirectStandardError '{run_win}\\stderr.txt'")
        names.append(name)
    lines.append("$procs | ForEach-Object { $_.WaitForExit() }")
    for name in names:
        run_win = f"{WROOT}\\runs\\{batch}\\{name}"
        lines.append(f"Write-Output '=== {name}'")
        lines.append(f"if (Test-Path '{run_win}\\rhost.log') {{ Select-String -Path '{run_win}\\rhost.log' -Pattern 'RESULT|FATAL|DIVERGE|hook-result|MessageBox|STALL' | ForEach-Object {{ $_.Line }} }}")
        lines.append(f"if (Test-Path '{run_win}\\stderr.txt') {{ Get-Content '{run_win}\\stderr.txt' -TotalCount 5 }}")
    open(os.path.join(bdir, "go.ps1"), "w").write("\r\n".join(lines) + "\r\n")
    return batch, bdir


def run_batch(a, runs, tag, fetch=("rhost.log",)):
    ensure_staged()
    batch, bdir = make_batch(a, runs, tag)
    scp(bdir, f"{WIN}:C:/de-rhost/runs/", recursive=True)
    t0 = time.time()
    out = win_job(batch, f"{WROOT}\\runs\\{batch}\\go.ps1")
    results = {}
    cur = None
    for line in out.splitlines():
        if line.startswith("=== "):
            cur = line[4:].strip()
        elif cur and line.startswith("RESULT"):
            results[cur] = dict(kv.split("=", 1) for kv in line.split()[1:] if "=" in kv)
        elif cur and line.strip():
            results.setdefault(cur + "#notes", []).append(line.strip())
    for name, *_ in runs:
        for f in fetch:
            dst = os.path.join(bdir, name) if "*" in f else os.path.join(bdir, name, f)
            scp(f"{WIN}:C:/de-rhost/runs/{batch}/{name}/{f}", dst, check=False)
    print(f"[batch {batch}: {len(runs)} run(s) in {time.time() - t0:.1f}s (-j{a.jobs}) → {bdir}]")
    return batch, bdir, results, out


def resolve_runs(names):
    return [(os.path.splitext(os.path.basename(n))[0] if n.endswith(".jsonl") else n, *scenario_inputs(n)) for n in names]


def all_scenarios(only=None):
    if not os.path.isdir(SCEN):
        return []
    names = sorted(d for d in os.listdir(SCEN) if os.path.exists(os.path.join(SCEN, d, "trace.jsonl"))
                   and any('"keys"' in l for l in open(os.path.join(SCEN, d, "trace.jsonl"))))
    return [n for n in names if not only or re.search(only, n)]


def print_results(results, names):
    for n in names:
        r = results.get(n)
        if not r:
            print(f"{n:40s} NO RESULT  {' | '.join(results.get(n + '#notes', [])[:4])}")
            continue
        print(f"{n:40s} {r.get('status'):5s} {r.get('reason', ''):8s} f={r.get('frame'):>6s} mt={r.get('mt', '?'):>4s} "
              f"sem={r.get('state_sem')} {r.get('fps', '?')}fps cw={r.get('cw', '?')} complete={r.get('complete', '?')}")
        for note in results.get(n + "#notes", [])[:6]:
            print("    " + note)


# ---------------------------------------------------------------- commands
FETCH_RUN = ("rhost.log", "shot_*.png", "stdout.txt", "stderr.txt", "d3d_*.txt")


def cmd_run(a):
    runs = resolve_runs(a.scenarios)
    fetch = FETCH_RUN + (("state_*.rhs",) if a.dump_at else ())
    batch, bdir, res, out = run_batch(a, runs, "run", fetch=fetch)
    print_results(res, [r[0] for r in runs])
    return 0 if all(res.get(r[0], {}).get("status") == "ok" for r in runs) else 1


def cmd_boot(a):
    runs = [("boot", None, None, None)]
    a.frames = a.frames or 1500
    fetch = FETCH_RUN + (("state_*.rhs",) if a.dump_at else ()) + (("appdata",) if a.fetch_appdata else ())
    batch, bdir, res, out = run_batch(a, runs, "boot", fetch=fetch)
    if a.fetch_appdata:
        scp(f"{WIN}:C:/de-rhost/runs/{batch}/boot/appdata", os.path.join(bdir, "boot"), recursive=True, check=False)
    print_results(res, ["boot"])
    if not res.get("boot"):
        print(out[-3000:])
    return 0 if res.get("boot", {}).get("status") == "ok" else 1


def d3d_stream_diff(pa, pb):
    """two d3d_stream.txt files (frame calls hash per line) → 'identical' or the first differing frame"""
    if not (os.path.exists(pa) and os.path.exists(pb)):
        return "missing"
    A, B = open(pa).read().split("\n"), open(pb).read().split("\n")
    for x, y in zip(A, B):
        if x != y:
            return f"first difference at frame {x.split()[0] if x else '?'}: {x} | {y}"
    return "identical" if len(A) == len(B) else f"length {len(A)} vs {len(B)}"


def cmd_det(a):
    import rhs
    if a.scenario == "boot":
        tr, save, ed = None, None, None
        a.frames = a.frames or 1500
    else:
        tr, save, ed = scenario_inputs(a.scenario)
    a.dump_at = (a.dump_at + ",end") if a.dump_at else "end"
    runs = [(f"r{i}", tr, save, ed) for i in range(a.n)]
    batch, bdir, res, out = run_batch(a, runs, "det-" + os.path.basename(a.scenario), fetch=("rhost.log", "state_end.rhs", "d3d_*.txt"))
    print_results(res, [r[0] for r in runs])
    base = os.path.join(bdir, "r0", "state_end.rhs")
    bad, learned = 0, set()
    for i in range(1, a.n):
        other = os.path.join(bdir, f"r{i}", "state_end.rhs")
        if not (os.path.exists(base) and os.path.exists(other)):
            print(f"--- r0 vs r{i}: dump missing"); bad += 1; continue
        print(f"--- r0 vs r{i}")
        rows = rhs.diff(base, other, show=20)
        real = [r for r in rows if r[3] not in ("ext-ptr(both)", "ext-ptr(stale)", "volatile-addr", "hwnd")]
        bad += len(real)
        learned |= {r[0] for r in rows if r[3] in ("ext-ptr(both)", "ext-ptr(stale)", "hwnd")}
    if a.d3d:
        for i in range(1, a.n):
            d = d3d_stream_diff(os.path.join(bdir, "r0", "d3d_stream.txt"), os.path.join(bdir, f"r{i}", "d3d_stream.txt"))
            print(f"--- d3d stream r0 vs r{i}: {d}")
            bad += d != "identical"
    sems = {res.get(r[0], {}).get("state_sem") for r in runs}
    print(f"DETERMINISM {'PASS' if not bad else 'FAIL'}: {bad} non-pointer differing dwords; "
          f"semantic hashes: {len(sems)} distinct; external-pointer slots seen: {len(learned)}")
    if a.calibrate and learned:
        vol = volatile_file(a.edition or ed or "dx9")
        old = set()
        if os.path.exists(vol):
            old = {int(l.split()[0], 16) for l in open(vol) if l.strip() and not l.startswith("#")}
        new = sorted(old | learned)
        with open(vol, "w") as f:
            f.write("# rhost volatile addresses: slots that hold system-DLL/COM pointers or window handles (masked in\n"
                    "# state_sem). Learned by `rhost.py det SCEN --calibrate` (only diffs that are external pointers in\n"
                    "# BOTH runs, or copies of each run's HWND).\n")
            for v in new:
                f.write(f"{v:08x}\n")
        print(f"calibrated {vol}: {len(old)} → {len(new)} addresses")
    return 0 if not bad else 1


def cmd_corpus(a):
    a.d3d = True   # the D3D stream is part of the expected outcome
    names = all_scenarios(a.only)
    runs = resolve_runs(names)
    batch, bdir, res, out = run_batch(a, runs, "corpus", fetch=("rhost.log",))
    print_results(res, names)
    done = sum(1 for n in names if res.get(n, {}).get("complete") == "1")
    print(f"CORPUS: {done}/{len(names)} complete; results in {bdir}")
    keys = ("frame", "mt", "state_sem", "d3d")
    bad = 0
    for n in names:
        ep = os.path.join(SCEN, n, "expected.json")
        got = {k: res.get(n, {}).get(k) for k in keys}
        if a.bless and res.get(n, {}).get("status") == "ok":
            json.dump(got, open(ep, "w"), indent=1)
            continue
        if a.check and os.path.exists(ep):
            exp = json.load(open(ep))
            diff = {k: (exp.get(k), got[k]) for k in keys if exp.get(k) != got[k]}
            if diff:
                bad += 1
                print(f"  REGRESSION {n}: " + ", ".join(f"{k} {e}→{g}" for k, (e, g) in diff.items()))
    if a.check:
        print(f"CHECK: {'PASS' if not bad else 'FAIL'} ({bad} scenario(s) differ from expected.json)")
        return 1 if bad else 0
    return 0 if done == len(names) else 1


VERIFY_HOOKS = ["nnk_hash", "nnk_decrypt", "nnk_find", "pacer_init", "pacer_measure", "pacer_substep", "ini_int", "ini_float", "ini_str",
                "crandom_init", "crandom_reload", "random_u32", "random_u15", "random_discard",
                "draw_alloc", "draw_alloc_n", "draw_sort_depth", "draw_sort_batch"]


def cmd_verify(a):
    names = all_scenarios(a.only) or ["boot"]
    a.hook = ",".join("shadow:" + h for h in VERIFY_HOOKS)
    runs = resolve_runs([n for n in names if n != "boot"]) + ([("boot", None, None, None)] if "boot" in names else [])
    if "boot" in names:
        a.frames = a.frames or 1500
    batch, bdir, res, out = run_batch(a, runs, "verify")
    tot = {}
    for n, *_ in runs:
        for note in res.get(n + "#notes", []):
            m = re.match(r"hook-result shadow (\S+) calls=(\d+) diverge=(\d+) skipped=(\d+) compared=(\d+)(?: first: (.*))?", note)
            if m:
                t = tot.setdefault(m.group(1), [0, 0, 0, set(), ""])
                t[0] += int(m.group(5)); t[1] += int(m.group(3)); t[2] += int(m.group(4))
                if int(m.group(5)):
                    t[3].add(n)
                if m.group(6) and not t[4]:
                    t[4] = f"{n}: {m.group(6)}"
    print_results(res, [r[0] for r in runs])
    print(f"\nVERIFY ({len(runs)} scenario(s))")
    print(f"{'function':22s} {'compared':>9s} {'diverge':>8s} {'skipped':>8s} scenarios")
    for h in VERIFY_HOOKS:
        c, d, k, sc, first = tot.get(h, [0, 0, 0, set(), ""])
        print(f"{h:22s} {c:9d} {d:8d} {k:8d} {len(sc)}" + (f"  FIRST: {first}" if d else ""))
    return 0 if all(tot.get(h, [0, 0])[1] == 0 for h in VERIFY_HOOKS) else 1


# every port function that can stand in for retail (the differential ini getters cannot)
REPLACE_HOOKS = ["nnk_hash", "nnk_decrypt", "nnk_find", "nnk_open", "nnk_read", "pacer_init", "pacer_measure", "pacer_substep",
                 "crandom_init", "crandom_reload", "random_u32", "random_u15", "random_discard",
                 "draw_alloc", "draw_alloc_n", "draw_sort_depth", "draw_sort_batch",
                 "d3dvbuf_create", "d3dvbuf_lock_ring", "d3dvbuf_unlock", "d3dvbuf_release",
                 "d3dibuf_create", "d3dibuf_lock", "d3dibuf_lock_ring", "d3dibuf_unlock", "d3dibuf_release",
                 "rs_set_texture", "rs_set_tss", "rs_set_sampler", "rs_bind_shader", "rs_invalidate", "rs_defaults",
                 "rs_select", "rs_select_cached", "rs_load_shaders", "rs_release_shaders",
                 "rs_upload_world", "rs_upload_lights", "rs_upload_camera", "rs_upload_camera2", "rs_material_shader", "rs_mesh_end",
                 "rs_draw_mesh_rec", "rs_flush", "rs_mesh_material", "rs_set_stream",
                 "rs_draw_indexed", "rs_frustum_sphere", "rs_upload_light_world", "rs_draw_model", "rs_draw_model_culled",
                 "rs_walk_models", "rs_walk_models_culled", "rs_draw_tree", "rs_draw_tree_morphed",
                 "rs_bind_vb_tl_ds", "rs_bind_vb_tl_d_t1", "rs_bind_vb_tl_ds_t1", "rs_bind_vb_tl_ds_t2", "rs_bind_vb_quads",
                 "rs_set_indices_0", "rs_set_indices_1", "rs_set_indices_2", "rs_set_indices_3"]


def cmd_hybrid(a):
    """the hybrid gate: every scenario with ALL port functions replacing retail; frame, RNG position,
    state hash and D3D stream must equal expected.json (blessed from pure retail)"""
    names = all_scenarios(a.only)
    a.hook = ",".join("replace:" + h for h in REPLACE_HOOKS)
    a.d3d = True
    runs = resolve_runs(names)
    batch, bdir, res, out = run_batch(a, runs, "hybrid", fetch=("rhost.log", "d3d_*.txt"))
    print_results(res, names)
    bad = 0
    for n in names:
        ep = os.path.join(SCEN, n, "expected.json")
        if not os.path.exists(ep):
            print(f"  {n}: no expected.json (corpus --bless first)"); bad += 1; continue
        exp = json.load(open(ep))
        got = res.get(n, {})
        diff = {k: (exp.get(k), got.get(k)) for k in ("frame", "mt", "state_sem", "d3d") if exp.get(k) != got.get(k)}
        if diff:
            bad += 1
            print(f"  HYBRID DIFFERS {n}: " + ", ".join(f"{k} {e}→{g}" for k, (e, g) in diff.items()))
    print(f"HYBRID ({len(REPLACE_HOOKS)} port functions replacing retail): {'PASS' if not bad else 'FAIL'} — {len(names) - bad}/{len(names)} scenarios equal pure retail")
    return 1 if bad else 0


def cmd_coverage(a):
    tsv = os.path.join(IDA_DIR, a.edition or "dx9", "functions_ida.tsv")
    vas = [l.split("\t")[0] for l in open(tsv).readlines()[1:]]
    cov_in = os.path.join(LOCAL_RUNS, "coverage_in.txt")
    os.makedirs(LOCAL_RUNS, exist_ok=True)
    open(cov_in, "w").write("\n".join(vas) + "\n")
    a.coverage_file = cov_in
    names = a.scenarios or all_scenarios(a.only) or ["boot"]
    runs = [("boot", None, None, None) if n == "boot" else (n, *scenario_inputs(n)) for n in names]
    if "boot" in names:
        a.frames = a.frames or 1500
    batch, bdir, res, out = run_batch(a, runs, "coverage", fetch=("rhost.log", "coverage.txt"))
    print_results(res, [r[0] for r in runs])
    hit = {}
    for n, *_ in runs:
        p = os.path.join(bdir, n, "coverage.txt")
        if os.path.exists(p):
            for l in open(p):
                va, fr = l.split()
                hit.setdefault(va, []).append(n)
    rows = [l.rstrip("\n").split("\t") for l in open(tsv).readlines()[1:]]
    sizes = {r[0]: int(r[1]) for r in rows}
    game = [r[0] for r in rows if r[3] != "1"]
    gh = [v for v in game if v in hit]
    print(f"COVERAGE: {len(hit)}/{len(vas)} functions hit; game (non-FLIRT) {len(gh)}/{len(game)} = "
          f"{sum(sizes[v] for v in gh)}/{sum(sizes[v] for v in game)} bytes")
    with open(os.path.join(bdir, "coverage_union.tsv"), "w") as f:
        f.write("va\tsize\tscenarios\n")
        for v in vas:
            if v in hit:
                f.write(f"{v}\t{sizes[v]}\t{','.join(hit[v])}\n")
    print(f"→ {bdir}/coverage_union.tsv")


def cmd_diff(a):
    import rhs
    rows = rhs.diff(a.a, a.b, show=a.show)
    print(f"{len(rows)} differing dwords")


def cmd_record(a):
    """human play: visible window on the Windows desktop, realtime, real keyboard"""
    ensure_staged()
    name = a.name
    out_dir = os.path.join(SCEN, name)
    if os.path.exists(os.path.join(out_dir, "trace.jsonl")) and not a.force:
        raise SystemExit(f"{out_dir}/trace.jsonl exists (use --force)")
    a.show = True
    a.extra = ((a.extra or "") + " --record trace.jsonl").strip()
    a.jobs = 1
    runs = [(name, None, a.save, a.edition)]
    batch, bdir, res, out = run_batch(a, runs, "record-" + name, fetch=("rhost.log", "trace.jsonl"))
    print_results(res, [name])
    src = os.path.join(bdir, name, "trace.jsonl")
    if not os.path.exists(src):
        raise SystemExit("no trace recorded")
    if not any(json.loads(l).get("keys") for l in open(src) if l.strip().startswith("{")):
        raise SystemExit(f"the recording has no key presses — nothing saved (raw trace: {src}). "
                         "Was the game window visible and focused? (rhost.log 'window:' lines)")
    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "trace.jsonl"), "w") as f:
        f.write(f'{{"meta": {{"recorded": "{datetime.datetime.now().isoformat(timespec="seconds")}", "edition": "{a.edition or "dx9"}"}}}}\n')
        if a.save:
            f.write(f'{{"savefile": "{os.path.relpath(a.save, out_dir)}"}}\n')
        f.write(open(src).read())
    print(f"recorded → {out_dir}/trace.jsonl (verify: rhost.py det {name})")


def cmd_port(a):
    """the port on the Windows desktop (its own game dir, UserProfileHere=1, the rhost ini)"""
    ensure_staged()
    sh(["nix", "develop", ROOT, "--command", "make", "-s", "-C", os.path.join(ROOT, "src"), "-j16"])
    scp(os.path.join(ROOT, "build", "diorama-debug.exe"), f"{WIN}:C:/de-rhost/bin/diorama-debug.exe")
    scp(INI_TEMPLATE, f"{WIN}:C:/de-rhost/bin/ys6_win.ini")
    job = datetime.datetime.now().strftime("%Y%m%d-%H%M%S") + "-port"
    ps = os.path.join(LOCAL_RUNS, job + ".ps1")
    os.makedirs(LOCAL_RUNS, exist_ok=True)
    open(ps, "w").write(f"& powershell -NoProfile -ExecutionPolicy Bypass -File {WROOT}\\port-run.ps1 -Frames {a.frames or 300}\r\n")
    scp(ps, f"{WIN}:C:/de-rhost/{job}.ps1")
    print(win_job(job, f"{WROOT}\\{job}.ps1"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)

    def common(p):
        p.add_argument("--frames", type=int)
        p.add_argument("--hook")
        p.add_argument("--dump-at")
        p.add_argument("--shot-at")
        p.add_argument("--shot-every", type=int)
        p.add_argument("--hash-every", type=int)
        p.add_argument("--log-every", type=int)
        p.add_argument("--stall-ms", type=int)
        p.add_argument("--edition", choices=sorted(EXES))
        p.add_argument("--show", action="store_true")
        p.add_argument("--d3d", action="store_true", help="capture the D3D call stream (d3d_stream.txt; det compares it)")
        p.add_argument("-j", "--jobs", type=int, default=6)
        p.add_argument("--extra")
    sub.add_parser("build").set_defaults(fn=cmd_build)
    sub.add_parser("stage").set_defaults(fn=cmd_stage)
    sub.add_parser("setup").set_defaults(fn=cmd_setup)
    p = sub.add_parser("run"); p.add_argument("scenarios", nargs="+"); common(p); p.set_defaults(fn=cmd_run)
    p = sub.add_parser("boot"); common(p); p.add_argument("--fetch-appdata", action="store_true"); p.set_defaults(fn=cmd_boot)
    p = sub.add_parser("det"); p.add_argument("scenario"); p.add_argument("-n", type=int, default=3)
    p.add_argument("--calibrate", action="store_true"); common(p); p.set_defaults(fn=cmd_det)
    p = sub.add_parser("corpus"); p.add_argument("--only"); p.add_argument("--bless", action="store_true")
    p.add_argument("--check", action="store_true"); common(p); p.set_defaults(fn=cmd_corpus)
    p = sub.add_parser("verify"); p.add_argument("--only"); common(p); p.set_defaults(fn=cmd_verify)
    p = sub.add_parser("hybrid"); p.add_argument("--only"); common(p); p.set_defaults(fn=cmd_hybrid)
    p = sub.add_parser("coverage"); p.add_argument("--only"); p.add_argument("scenarios", nargs="*"); common(p); p.set_defaults(fn=cmd_coverage)
    p = sub.add_parser("diff"); p.add_argument("a"); p.add_argument("b"); p.add_argument("--show", type=int, default=40); p.set_defaults(fn=cmd_diff)
    p = sub.add_parser("port"); p.add_argument("--frames", type=int); p.set_defaults(fn=cmd_port)
    p = sub.add_parser("record"); p.add_argument("name"); p.add_argument("--save"); p.add_argument("--force", action="store_true")
    common(p); p.set_defaults(fn=cmd_record)
    a = ap.parse_args()
    if not hasattr(a, "jobs"):
        a.jobs = 1
    r = a.fn(a)
    sys.exit(r or 0)


if __name__ == "__main__":
    main()
