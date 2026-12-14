#!/bin/sh
# Builds and runs the validator's min.cpp for L01-F1-06 in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem; 3: test precondition failed.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
src=${SN_SRC:-min.cpp}
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L01-F1-06-v.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/$src" -o "$out/min" || exit 2
"$out/min"
