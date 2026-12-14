#!/bin/sh
# Builds the L02-F2-01 reproducer in config $1 (default gcc-O2), always with
# BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT defined. Run from the repo root.
# For each case the 64-bit twin is built first. Where the twin is rejected with the documented
# diagnostic (the checks are active for that operation in this config), the 128-bit form must be
# rejected with the same diagnostic. A 128-bit form that builds is the violation.
# Where the twin builds (for example at -O0, where the checks are inert) the case is skipped.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02-F2-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
rc=0
active=0
for n in 1 2 3 4 5 6 7 8 9 10 11 12; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/twin$n" $ca -DSN_CASE=$n -DSN_TWIN=1 > "$out/twin$n.log" 2>&1; then
        echo "case $n: the 64-bit twin builds in $cfg (check inert here): skipped"
        continue
    fi
    if ! grep -q "_compile_assert_fail" "$out/twin$n.log"; then
        cat "$out/twin$n.log"
        exit 2
    fi
    active=$((active + 1))
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/wide$n" $ca -DSN_CASE=$n -DSN_TWIN=0 > "$out/wide$n.log" 2>&1; then
        "$out/wide$n"
        rc=1
    elif grep -q "_compile_assert_fail" "$out/wide$n.log"; then
        echo "case $n: 64-bit twin and 128-bit form are both rejected"
    else
        cat "$out/wide$n.log"
        exit 2
    fi
done
echo "cases with an active 64-bit check: $active of 12"
exit $rc
