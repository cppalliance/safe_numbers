#!/bin/sh
# Builds and runs the validator's minimized L01-F1-01 program in config $1 (default gcc-O2).
# Run from the repo root. Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L01-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" || exit 2
"$out/min"
