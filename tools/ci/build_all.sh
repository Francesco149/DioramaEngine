#!/usr/bin/env bash
# tools/ci/build_all.sh — the local "does EVERYTHING build?" gate (a superset of .github/workflows/ci.yml).
# No game assets, no Windows: everything cross-compiles with mingw in the nix dev shell.
set -euo pipefail
cd "$(dirname "$0")/../.."
step() { printf '\n\033[1m== %s ==\033[0m\n' "$*"; }
dev()  { nix develop "${SHELL_ATTR:-.}" --command "$@"; }
step "port (diorama.exe)";              dev make -C src -j16
step "rhost (de-rhost.exe) + the standalone product (diorama-standalone.exe)"; dev bash tools/rhost/build.sh
step "Felghana: rhost + the standalone product (diorama-standalone-felghana.exe)"; dev env ED=ysf bash tools/rhost/build.sh
step "x87: no constant operation folded in the wrong precision"; dev python3 tools/ci/x87_fold_check.py
step "asset gate";                      dev python3 tools/ci/no_proprietary_bytes.py build/diorama.exe build/diorama-debug.exe build/rhost/rhost.exe build/rhost/diorama-standalone.exe
# the product's static proof (tools/standalone/prove_no_retail_code.py): the checks that need no game file — the retail-bytes
# and image checks need the user's exe and run where the corpus runs (rhost.py corpus --check --standalone → the gate record)
step "standalone proof (no-game part)"; dev python3 tools/standalone/prove_no_retail_code.py --no-game
# … and here, where the user's exes are: no byte of theirs in either product (without the exes: a skip)
for ed in dx9 ysf; do
    step "standalone proof with the game ($ed)"; dev python3 tools/standalone/prove_no_retail_code.py --ed $ed | grep -E '^(FAIL|skip|PROVEN|NOT PROVEN)|transcribed'
done
# src/retail_data.h's tables: the host exe's transcriptions = the bytes at their retail VAs (skips without the game exe)
step "retail tables (host transcriptions)"; dev python3 tools/standalone/check_retail_tables.py
dev python3 tools/standalone/check_retail_tables.py --ed ysf
step "host unit suite (ASan/UBSan)";    dev make -C tests run -j16
step "format parsers (synthetic, no game)"; dev python3 -m unittest discover -s tests/formats
step "derived status fresh";            dev python3 tools/gen_port_ledger.py --check
printf '\n\033[32m✓ ALL BUILDS + TESTS GREEN\033[0m\n'
