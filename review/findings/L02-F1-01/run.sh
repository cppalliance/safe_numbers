#!/bin/sh
# Builds and runs the L02-F1-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Step 1: the control build (i64, u128, and the little-endian forms of i128) must build and pass.
# Step 2: one build per call on i128 (-DSN_CALL=1..6: byteswap, to_be, from_be, to_be_bytes,
#         from_be_bytes with a fixed and a dynamic extent). A build that fails on the
#         Boost.Core byteswap size assertion is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
rc=0
"$out/control" || rc=1
for call in 1 2 3 4 5 6; do
    case $call in
        1) name="byteswap(i128)" ;;
        2) name="to_be(i128)" ;;
        3) name="from_be(i128)" ;;
        4) name="to_be_bytes(i128)" ;;
        5) name="from_be_bytes<i128>(fixed extent)" ;;
        *) name="from_be_bytes<i128>(dynamic extent)" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$call" -DSN_CALL=$call > "$out/log$call" 2>&1; then
        "$out/probe$call" || rc=1
    elif grep -q 'core/bit.hpp.*static assertion failed' "$out/log$call"; then
        echo "VIOLATION: $name does not compile: boost/core/bit.hpp static assertion failed (sizeof(T) is not 1, 2, 4 or 8)"
        rc=1
    else
        cat "$out/log$call"
        exit 2
    fi
done
exit $rc
