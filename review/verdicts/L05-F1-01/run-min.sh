#!/bin/sh
# Builds and runs min.cpp in config $1 (default gcc-O2); further arguments go to the compiler.
# Run from the repo root. Exit 0: holds; 1: violated; 2: build problem.
cfg=${1:-gcc-O2}
[ $# -ge 1 ] && shift
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L05-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" "$@" || exit 2
"$out/min"
