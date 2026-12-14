#!/bin/sh
# Builds and runs the L02-F1-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Step 1: the control build (bitswap on u8, u32, u64, u128 and byteswap on i32) must build and pass.
# Step 2: one build per signed type (-DSN_CALL=1..5: i8, i16, i32, i64, i128). A build that fails
#         because no bitswap_impl overload accepts the signed underlying type is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02-F1-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
rc=0
"$out/control" || rc=1
for call in 1 2 3 4 5; do
    case $call in
        1) name="bitswap(i8)" ;;
        2) name="bitswap(i16)" ;;
        3) name="bitswap(i32)" ;;
        4) name="bitswap(i64)" ;;
        *) name="bitswap(i128)" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$call" -DSN_CALL=$call > "$out/log$call" 2>&1; then
        "$out/probe$call" || rc=1
    elif grep -q "no matching function for call to 'bitswap_impl" "$out/log$call"; then
        echo "VIOLATION: $name does not compile: no matching function for call to 'bitswap_impl'"
        rc=1
    else
        cat "$out/log$call"
        exit 2
    fi
done
exit $rc
