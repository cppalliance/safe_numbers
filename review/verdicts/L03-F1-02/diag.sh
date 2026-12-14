#!/bin/sh
# Prints the diagnostics and build status of diag.cpp under several flag sets. Run from the repo root.
. ./review/deps/darwin-arm64/env.sh
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-diag-L03-F1-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
INC="-I include -I $BOOST_ROOT"
try() {
    label=$1; shift
    echo "=== $label ==="
    "$@" -std=c++20 $INC "$dir/diag.cpp" -o "$out/d" > "$out/log" 2>&1
    rc=$?
    grep -E 'warning:|error:' "$out/log" | sed "s|$dir/||"
    echo "build rc=$rc"
}
try "gcc default flags" "$SN_GCC"
try "gcc -pedantic-errors" "$SN_GCC" -pedantic-errors
try "gcc -pedantic-errors -DDIAG_BUILTIN" "$SN_GCC" -pedantic-errors -DDIAG_BUILTIN
try "gcc -DDIAG_BUILTIN (default flags)" "$SN_GCC" -DDIAG_BUILTIN
try "gcc -Wno-overflow -Wall -Wextra -pedantic" "$SN_GCC" -Wno-overflow -Wall -Wextra -pedantic
try "gcc -Werror" "$SN_GCC" -Werror
try "gcc -Werror=overflow" "$SN_GCC" -Werror=overflow
try "gcc -w" "$SN_GCC" -w
try "apple clang default flags" "$SN_CLANG"
try "clang 23 default flags" "$SN_FUZZ_CLANG"
