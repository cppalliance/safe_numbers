#!/bin/sh
# Builds and runs the L09-F1-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Step 1: the control builds (div_ceil and next_multiple_of on u32, no SN_CALL) must build and pass.
# Step 2: one build per signed type (-DSN_CALL=1..8: i8, i16, i32, i64, i128, sat_i32, a signed
#         handler type, bounded_int<-100, 100>). A build that fails on the static assertion of the
#         disabled signed XOR operator is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L09-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2
rc=0
for call in 1 2 3 4 5 6 7 8; do
    case $call in
        1) name="i8" ;;
        2) name="i16" ;;
        3) name="i32" ;;
        4) name="i64" ;;
        5) name="i128" ;;
        6) name="sat_i32" ;;
        7) name="basic_i32<handler>" ;;
        *) name="bounded_int<-100, 100>" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$call" -DSN_CALL=$call > "$out/log$call" 2>&1; then
        "$out/probe$call" || rc=1
    elif grep -q "Bitwise XOR is deliberately disabled for signed safe integers" "$out/log$call"; then
        echo "VIOLATION: div_ceil and next_multiple_of do not compile for $name: static assertion 'Bitwise XOR is deliberately disabled for signed safe integers'"
        rc=1
    elif grep -q "Can not perform xor between bounded_int types" "$out/log$call"; then
        echo "VIOLATION: div_ceil and next_multiple_of do not compile for $name: static assertion 'Can not perform xor between bounded_int types'"
        rc=1
    else
        cat "$out/log$call"
        exit 2
    fi
done
exit $rc
