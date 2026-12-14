#!/bin/sh
# Builds and runs the L03-F4-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# "Rejects valid code": direct static_cast between safe integer types must compile (C.CONV.SAFE2SAFE.1).
# Step 1: the control build (the route through the builtin type) must build and pass.
# Step 2: one build per required conversion (-DSN_FORM=1..8). A build that fails because no
#         conversion between the two safe types exists is the violation. A build that succeeds
#         is run, and must preserve the value or report the unrepresentable one.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L03-F4-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2
rc=0
for form in 1 2 3 4 5 6 7 8; do
    case $form in
        1) name="static_cast<u64>(u8)" ;;
        2) name="static_cast<i32>(i16)" ;;
        3) name="static_cast<u8>(u16)" ;;
        4) name="static_cast<i8>(i64)" ;;
        5) name="static_cast<u32>(i32)" ;;
        6) name="static_cast<i32>(u32)" ;;
        7) name="the example of signed_integers.adoc:175-179 (static_cast<i32>(a) + b, a an i16)" ;;
        *) name="the example of signed_integers.adoc:160-165 (static_cast<i32>(static_cast<u32>(s) & u32{0xFF}))" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$form" -DSN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/probe$form" || rc=1
    elif grep -E -q "no matching (function for call to|conversion for static_cast)" "$out/log$form" &&
         grep -q "integer_basis" "$out/log$form"; then
        echo "VIOLATION: $name does not compile: no conversion between the two safe types exists"
        rc=1
    else
        cat "$out/log$form"
        exit 2
    fi
done
exit $rc
