#!/bin/sh
# Builds the L02-F2-04 reproducer in config $1 (default gcc-O2). Run from the repo root.
# For each case:
#   1. the 128-bit form is built without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT and run: it must
#      return the guarded value with no exception (the code is valid and never fails at runtime);
#   2. the 64-bit twin is built with the macro and run: it must build;
#   3. the 128-bit form is built with the macro: a build that fails on the compile-time check
#      is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02-F2-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
on=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
off=-UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
rc=0
for n in 1 2 3 4 5; do
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/plain$n" $off -DSN_CASE=$n -DSN_TWIN=0 || exit 2
    "$out/plain$n" > "$out/plain$n.txt" || { cat "$out/plain$n.txt"; exit 2; }
    if ! review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/twin$n" $on -DSN_CASE=$n -DSN_TWIN=1 > "$out/twin$n.log" 2>&1; then
        cat "$out/twin$n.log"
        echo "case $n: the 64-bit twin does not build with the checks on"
        exit 2
    fi
    "$out/twin$n" > /dev/null || exit 2
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/wide$n" $on -DSN_CASE=$n -DSN_TWIN=0 > "$out/wide$n.log" 2>&1; then
        "$out/wide$n" || exit 2
    elif grep -q "_compile_assert_fail" "$out/wide$n.log"; then
        msg=$(grep -o "attribute error: .*\|'error' attribute: .*" "$out/wide$n.log" | head -1)
        [ -n "$msg" ] || msg="undefined _compile_assert_fail at link time"
        echo "VIOLATION: case $n: the 128-bit form runs without error when built without the checks, and the 64-bit twin builds with them, but the 128-bit form does not build with the checks on ($msg)"
        rc=1
    else
        cat "$out/wide$n.log"
        exit 2
    fi
done
exit $rc
