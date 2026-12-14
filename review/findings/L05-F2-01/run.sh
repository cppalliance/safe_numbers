#!/bin/sh
# Builds and runs the L05-F2-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Step 1 (control): the program without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT must build and
#         return 0 (every documented runtime exception is thrown and caught). Otherwise exit 2.
# Step 2: each case is built on its own with the macro defined. All operands are runtime values,
#         so every case must build and return 0. A build stopped by the compile-time check
#         (compile error, or a link error against _compile_assert_fail on Clang) is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L05-F2-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT

review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT > "$out/control.log" 2>&1 || { cat "$out/control.log"; exit 2; }
"$out/control" > "$out/control.out" 2>&1 || { echo "control (macro off) failed:"; cat "$out/control.out"; exit 2; }

rc=0
for n in 1 2 3 4 5 6; do
    case $n in
        1) what="i32 num / den inside if (den == i32{0})" ;;
        2) what="u32 num % den inside if (den == u32{0U})" ;;
        3) what="u32 x - u32{1U} inside if (x == u32{0U})" ;;
        4) what="i32 a / b inside if (a == MIN && b == i32{-1})" ;;
        5) what="u32{1U} << count inside if (count == u32{32U})" ;;
        6) what="i32 num % d after while (d != i32{0})" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/case$n" $ca -DSN_CASE=$n > "$out/case$n.log" 2>&1; then
        "$out/case$n" > "$out/case$n.out" 2>&1 || { cat "$out/case$n.out"; rc=1; }
    elif grep -q '_compile_assert_fail' "$out/case$n.log"; then
        msg=$(grep -o 'declared with attribute error: .*' "$out/case$n.log" | head -n 1)
        [ -n "$msg" ] || msg="link error: undefined $(grep -o '_compile_assert_fail_[0-9]*' "$out/case$n.log" | head -n 1)"
        echo "VIOLATION: runtime operands, build stopped by the compile-time check: $what ($msg)"
        rc=1
    else
        cat "$out/case$n.log"
        exit 2
    fi
done
exit $rc
