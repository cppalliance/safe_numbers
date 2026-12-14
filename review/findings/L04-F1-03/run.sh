#!/bin/sh
# Builds and runs the L04-F1-03 reproducer in config $1 (default gcc-O2), always with
# BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT defined. Run from the repo root.
# Step 1: the probe build must run and report no violation.
# Step 2: the same TU with -DSN_RUNTIME_FORM (constant operands in runtime code) must build and run;
#         a build that fails on the compile-time check is the violation.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F1-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
rc=0
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro" $ca || exit 2
"$out/repro" || rc=1
if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro2" $ca -DSN_RUNTIME_FORM > "$out/log2" 2>&1; then
    "$out/repro2" > /dev/null || rc=1
elif grep -q 'signed division by zero\|signed modulo by zero\|_compile_assert_fail' "$out/log2"; then
    echo "VIOLATION: wrap_i32{10} / wrap_i32{0} in runtime code does not build: $(grep -o 'signed [a-z]* by zero\|_compile_assert_fail[_0-9]*' "$out/log2" | sort -r | head -1)"
    rc=1
else
    cat "$out/log2"
    exit 2
fi
exit $rc
