#!/bin/sh
# Builds and runs the L04-F2-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F2-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# Constant side: every case must fail to build; keep the diagnostic
n=0
while [ "$n" -le 14 ]; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/ce_$n" -DSN_CONSTANT_SIDE="$n" > "$out/case_$n.log" 2>&1; then
        echo "SETUP: constant-side case $n built, but the operation errors"
        exit 2
    fi
    n=$((n + 1))
done

# Runtime side: compares what() with the saved diagnostics
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" || exit 2
"$out/repro" "$out"
rc=$?
[ "$rc" -eq 2 ] && exit 2

# GCC with C++26 constexpr exceptions: the same comparison inside the program
case "$cfg" in
gcc-O0 | gcc-O2 | gcc-ubsan)
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro26" -std=c++26 -DSN_CXX26_SIDE || exit 2
    "$out/repro26"
    rc26=$?
    [ "$rc26" -eq 2 ] && exit 2
    [ "$rc26" -eq 1 ] && rc=1
    ;;
esac
exit "$rc"
