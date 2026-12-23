#!/usr/bin/env bash
# tools/ci/nightly_felghana.sh — nightly.yml's Felghana step: may Ys: The Oath in Felghana's product go into this nightly?
# Yes = its own gate record is ready (standalone_ready --ed ysf), the product builds here, the proof's game-free part and the
# asset scan pass. Any "no" leaves it out and is no failure: Ys VI's nightly never waits for this one. Always exits 0.
# Out: $GITHUB_OUTPUT ship=true|false, $GITHUB_ENV EXTRA_FILES=… (only with ship=true). Outside Actions: printed.
set -uo pipefail
cd "$(dirname "$0")/../.."
D=build/rhost-ysf; EXE=$D/diorama-standalone-felghana.exe; TXT=$D/diorama-standalone-felghana-README.txt
OUT=${GITHUB_OUTPUT:-/dev/stdout}; ENVF=${GITHUB_ENV:-/dev/stdout}
no() { echo "Felghana: NOT in this nightly — $1"; [ -z "${GITHUB_ACTIONS:-}" ] || echo "::warning title=Felghana left out::$1"; echo "ship=false" >> "$OUT"; exit 0; }
dev() { nix develop .#ci --command "$@"; }
why=$(python3 tools/ci/standalone_ready --ed ysf 2>&1) || no "${why:-standalone_ready failed}"
rm -f "$EXE" "$TXT"
dev env ED=ysf bash tools/rhost/build.sh || no "the build failed"
why=$(python3 tools/ci/standalone_ready --ed ysf --built 2>&1) || no "$why"
dev python3 tools/standalone/prove_no_retail_code.py --ed ysf --no-game || no "the static proof (no-game part) failed"
cp tools/standalone/RELEASE-README-felghana.txt "$TXT" || no "no README"
dev python3 tools/ci/no_proprietary_bytes.py "$EXE" "$TXT" || no "the asset scan failed"
echo "Felghana: in this nightly ($EXE)"
echo "EXTRA_FILES=$EXE $TXT" >> "$ENVF"
echo "ship=true" >> "$OUT"
