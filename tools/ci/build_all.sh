#!/usr/bin/env bash
# tools/ci/build_all.sh — the local "does EVERYTHING build?" gate (a superset of .github/workflows/ci.yml).
# No game assets, no Windows: everything cross-compiles with mingw in the nix dev shell.
set -euo pipefail
cd "$(dirname "$0")/../.."
step() { printf '\n\033[1m== %s ==\033[0m\n' "$*"; }
dev()  { nix develop "${SHELL_ATTR:-.}" --command "$@"; }
step "port (diorama.exe)";              dev make -C src -j16
step "rhost (de-rhost.exe)";            dev bash tools/rhost/build.sh
step "asset gate";                      dev python3 tools/ci/no_proprietary_bytes.py build/diorama.exe build/diorama-debug.exe build/rhost/rhost.exe
step "host unit suite (ASan/UBSan)";    dev make -C tests run -j16
step "derived status fresh";            dev python3 tools/gen_port_ledger.py --check
printf '\n\033[32m✓ ALL BUILDS + TESTS GREEN\033[0m\n'
