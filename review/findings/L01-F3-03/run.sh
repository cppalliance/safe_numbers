#!/bin/sh
# Builds and runs the L01-F3-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
# Under clang-fuzz (UBSan-instrumented Boost.Charconv) the signed overflow is reported (sn-matrix: UB).
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L01-F3-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro"
