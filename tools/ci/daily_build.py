#!/usr/bin/env python3
"""Daily build: the rolling `nightly` pre-release on GitHub is never more than a day behind master — ONCE THE
STANDALONE EXISTS.

Owner rule (2026-11-28; copied from ../OpenSummoners' tools/ci/daily_build.py): publish a build whenever the latest
release is > 24 h old, but only once the port builds to a standalone exe that runs no retail code
(docs/plans/standalone.md). So FIRST: tools/ci/standalone_ready (the gate: product exe declared + a fresh
`rhost.py corpus --check --standalone` PASS record). Not ready → one log line, exit 0: no build, no push, no dispatch.

Then DUE when master differs from the sha the newest nightly run built AND that run started more than
DAILY_BUILD_MAX_AGE_H hours ago (default 24): `tools/ci/build_all.sh` → fast-forward push of master →
`gh workflow run nightly.yml` (re-checks the gate, builds, asset gate, clobbers the `nightly` release assets).

What goes out: Ys VI always (its gate is the one above); Ys: The Oath in Felghana beside it only when its own record is ready
(standalone_ready --ed ysf; nightly.yml's tools/ci/nightly_felghana.sh decides again there). It never makes a build due nor holds one up;
the log says which of the two.

The age rule is only for the hook's automatic runs. A session with something worth shipping and fresh records releases at once with --force
(owner 2026-12-25: on demand, never wait for the 24 h).

Called by tools/git-hooks/post-commit in the background after every commit (flock; log .git/daily-build.log).
Idempotent and cheap when nothing is due.

  python3 tools/ci/daily_build.py            # check, act if due
  python3 tools/ci/daily_build.py --dry-run  # say what it would do
  python3 tools/ci/daily_build.py --force    # ignore the age rule (still needs new commits unless --rebuild)

Rules: a build running / queued = not due; a FAILED newest build of the same sha is not retried (look at it:
gh run view ID --log-failed); only a clean fast-forward push of `master`, never force, never another branch;
build_all red = no push (log says so). --force / --rebuild never bypass the standalone gate.
"""
import argparse
import datetime as dt
import json
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WORKFLOW = "nightly.yml"


def sh(*args, check=True, capture=True):
    r = subprocess.run(args, cwd=ROOT, capture_output=capture, text=True)
    if check and r.returncode != 0:
        raise SystemExit(f"daily-build: {' '.join(args)} failed: {(r.stderr or r.stdout or '').strip()[-2000:]}")
    return r


def log(msg):
    stamp = dt.datetime.now().astimezone().strftime("%Y-%m-%d %H:%M:%S %z")
    print(f"[{stamp}] daily-build: {msg}", flush=True)


def what():
    r = sh(sys.executable, "tools/ci/standalone_ready", "--ed", "ysf", check=False)
    return "Ys VI + Felghana" if r.returncode == 0 else f"Ys VI alone ({(r.stdout or r.stderr).strip()[:300]})"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--force", action="store_true", help="ignore the age rule")
    ap.add_argument("--rebuild", action="store_true", help="dispatch even if master == the last build's sha")
    a = ap.parse_args()
    max_age = dt.timedelta(hours=float(os.environ.get("DAILY_BUILD_MAX_AGE_H", "24")))

    ready = sh(sys.executable, "tools/ci/standalone_ready", check=False)
    if ready.returncode != 0:
        log(f"{(ready.stdout or ready.stderr).strip()}; no release (nothing done)")
        return 0
    if sh("git", "rev-parse", "--abbrev-ref", "HEAD").stdout.strip() != "master":
        log("not on master; skipped")
        return 0
    head = sh("git", "rev-parse", "master").stdout.strip()
    runs = json.loads(sh("gh", "run", "list", "--workflow", WORKFLOW, "-L", "10",
                         "--json", "createdAt,headSha,status,conclusion,databaseId").stdout or "[]")
    now = dt.datetime.now(dt.timezone.utc)
    if runs:
        r = runs[0]                                    # newest first
        created = dt.datetime.fromisoformat(r["createdAt"].replace("Z", "+00:00"))
        age = now - created
        if r["status"] != "completed":
            log(f"build {r['databaseId']} ({r['headSha'][:8]}) is {r['status']}; not due")
            return 0
        failed = r["conclusion"] != "success"
        if failed and r["headSha"] == head and not a.rebuild:
            log(f"build {r['databaseId']} of {head[:8]} FAILED ({r['conclusion']}); not retrying the same sha "
                f"(gh run view {r['databaseId']} --log-failed)")
            return 1
        if r["headSha"] == head and not a.rebuild:
            log(f"nightly already built {head[:8]} ({age.total_seconds() / 3600:.1f} h ago); not due")
            return 0
        if not failed and age < max_age and not a.force:
            log(f"last build {r['databaseId']} ({r['headSha'][:8]}) is {age.total_seconds() / 3600:.1f} h old "
                f"(< {max_age.total_seconds() / 3600:.0f} h); not due")
            return 0

    sh("git", "fetch", "-q", "origin", "master")
    if sh("git", "merge-base", "--is-ancestor", "origin/master", "master", check=False).returncode != 0:
        log("origin/master is not an ancestor of master (diverged); not pushing — needs a human")
        return 1
    ahead = int(sh("git", "rev-list", "--count", "origin/master..master").stdout.strip())
    if a.dry_run:
        log(f"would run build_all, push master ({ahead} commits ahead, {head[:8]}) and dispatch {WORKFLOW}: {what()}")
        return 0

    goes = what()
    log(f"due: build_all for {head[:8]}; to go out: {goes}")
    b = sh("nix", "develop", "--command", "bash", "tools/ci/build_all.sh", check=False)
    if b.returncode != 0:
        log(f"build_all RED (rc {b.returncode}); not pushing:\n{(b.stdout + b.stderr)[-3000:]}")
        return 1
    if sh("git", "rev-parse", "master").stdout.strip() != head:
        log("master moved during build_all; the next commit's hook takes it")
        return 0
    if ahead:
        sh("git", "push", "origin", "master:master")
        log(f"pushed master ({ahead} commits, {head[:8]})")
    sh("gh", "workflow", "run", WORKFLOW, "--ref", "master")
    log(f"dispatched {WORKFLOW} for {head[:8]}: {goes}; release: https://github.com/Francesco149/DioramaEngine/releases/tag/nightly")
    return 0


if __name__ == "__main__":
    sys.exit(main())
