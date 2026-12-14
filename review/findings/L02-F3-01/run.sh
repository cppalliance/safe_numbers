#!/bin/sh
# Builds and runs the L02-F3-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# The contract is that the program builds and prints the exact products. A build that fails
# because the 128-bit multiplication needs a helper the toolchain does not provide (link error
# on __muloti4, or the backend error of Clang 18 on s390x) is the violation.
# SN_REPRO_FLAGS adds compiler flags (the controls of claim.md), for example -DSN_CONTROL_U128.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem of another kind.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02-F3-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
# shellcheck disable=SC2086
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" ${SN_REPRO_FLAGS:-} > "$out/build.log" 2>&1; then
    "$out/repro"
    exit $?
fi
cat "$out/build.log"
grep -q '^sn-cxx: unavailable:' "$out/build.log" && exit 2
why=$(grep -m 1 -E '__muloti4|Unsupported library call operation' "$out/build.log")
if [ -n "$why" ]; then
    echo "VIOLATION: a program that multiplies two 128-bit safe integers does not build: $why"
    exit 1
fi
exit 2
