#!/bin/sh
# Builds and runs the L02-F3-01 reproducer in config $1 (default clang-O2). Run from the repo root.
# The contract is that the program builds and prints the exact products. A build that fails
# because the signed 128-bit multiplication needs a helper the toolchain does not provide
# (link error on __muloti4, or the backend error of Clang 18 on s390x) is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem of another kind.
cfg=${1:-clang-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02-F3-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" > "$out/build.log" 2>&1; then
    "$out/repro"
    exit $?
fi
cat "$out/build.log"
grep -q '^sn-cxx: unavailable:' "$out/build.log" && exit 2
why=$(grep -m 1 -E '__muloti4|Unsupported library call operation' "$out/build.log")
if [ -n "$why" ]; then
    echo "VIOLATION: a program that multiplies two i128 values does not build: $why"
    exit 1
fi
exit 2
