#!/bin/sh
# Builds and runs the L09-F1-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Step 1: without the macro, div_ceil(10, 0) and next_multiple_of(10, 0) on the handler type must
#         build and run (the calls are valid code whose result the handler defines).
# Step 2: with -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT the control (10 / 0, 10 % 0,
#         div_ceil(10, 3) on the handler type) must build and pass.
# Step 3: with the macro, the builds with div_ceil(10, 0) (-DSN_CALL=1), next_multiple_of(10, 0)
#         (-DSN_CALL=2) and the constexpr form of div_ceil(10, 0) (-DSN_CALL=3) must succeed too.
#         A build that fails on the compile-time check is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L09-F1-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
noca=-UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
for call in 1 2 3; do
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/plain$call" $noca -DSN_CALL=$call > "$out/plain$call.log" 2>&1 || { cat "$out/plain$call.log"; exit 2; }
    printf 'without the macro: '
    "$out/plain$call" || exit 2
done
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" $ca > "$out/control.log" 2>&1 || { cat "$out/control.log"; exit 2; }
"$out/control" || exit 2
rc=0
for call in 1 2 3; do
    case $call in
        1) name="div_ceil(10, 0)" ;;
        2) name="next_multiple_of(10, 0)" ;;
        *) name="constexpr div_ceil(10, 0)" ;;
    esac
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/probe$call" $ca -DSN_CALL=$call > "$out/log$call" 2>&1; then
        printf 'with the macro: '
        "$out/probe$call" || rc=1
    elif grep -q 'div_ceil divisor is zero\|_compile_assert_fail' "$out/log$call"; then
        echo "VIOLATION: with the macro, $name on a user handler type does not build: $(grep -o 'div_ceil divisor is zero\|_compile_assert_fail[_0-9]*' "$out/log$call" | sort | head -1)"
        rc=1
    else
        cat "$out/log$call"
        exit 2
    fi
done
exit $rc
