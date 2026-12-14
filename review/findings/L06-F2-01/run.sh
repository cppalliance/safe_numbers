#!/bin/sh
# Builds and runs the L06-F2-01 reproducer in config $1 (default gcc-O2). Run from the repo root.
# For each case (SN_CASE 1 to 9, see repro.cpp):
#   Step 1: the TU without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT must build and return 0
#           (cases 1 to 8: the operation throws at runtime; case 9: the shift is never executed
#           and the program computes 7). Anything else is a setup problem.
#   Step 2: the same TU with the macro defined must also build and return 0. A build that
#           fails on the compile-time check is the violation: no operand is a constant.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L06-F2-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
rc=0
for c in 1 2 3 4 5 6 7 8 9; do
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/base$c" -DSN_CASE=$c \
        -UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT > "$out/base$c.log" 2>&1 || { cat "$out/base$c.log"; exit 2; }
    "$out/base$c" || { echo "case $c: the build without the macro does not behave as expected"; exit 2; }
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/ca$c" -DSN_CASE=$c \
        -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT > "$out/ca$c.log" 2>&1; then
        "$out/ca$c" || rc=1
    elif grep -q 'shift past type width\|addition overflow\|subtraction underflow\|subtraction overflow\|multiplication overflow\|_compile_assert_fail' "$out/ca$c.log"; then
        echo "VIOLATION: case $c: runtime operands, but the build fails with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT: $(grep -o 'unsigned [a-z ]*shift past type width\|[a-z]*signed [a-z]* overflow\|unsigned [a-z]* underflow\|_compile_assert_fail[_0-9]*' "$out/ca$c.log" | sort -r | head -1)"
        rc=1
    else
        cat "$out/ca$c.log"
        exit 2
    fi
done
exit $rc
