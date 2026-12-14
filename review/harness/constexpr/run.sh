#!/bin/sh
# Builds and runs a constexpr-kit program in config $1 (default gcc-O2). Run from the repo root.
#   sh review/harness/constexpr/run.sh [config] [source.cpp]   (default source: constexpr/example.cpp)
# Exit 0: no disagreement; 1: a disagreement (VIOLATION lines); 2: build or setup problem.
cfg=${1:-gcc-O2}
src=${2:-review/harness/constexpr/example.cpp}
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-ce.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$src" -o "$out/ce" || exit 2
"$out/ce"
