#!/bin/sh
# Builds and runs the L06-F3-02 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
# The conversion runs in a forked child. Under clang-ubsan and clang-fuzz the sanitizer aborts
# that child (float-cast-overflow); the parent prints the report and exits 1.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L06-F3-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro"
