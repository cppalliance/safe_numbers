#!/bin/sh
# Builds and runs the L11-F4-03 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
#
# The macro is defined here in every config. Form 0 (a constant signed multiplication overflow) is the control: when
# the config does not reject it, the checks are not active there and nothing is compared (exit 0).
# Each other form must be rejected through _compile_assert_fail (compile or link error). A form
# that builds is run and reports the violation.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L11-F4-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
macro=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT

build() {
    review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/repro$1" $macro -DSN_FORM="$1" >"$out/log$1.txt" 2>&1
}

build 0
rc=$?
[ $rc -eq 2 ] && { cat "$out/log0.txt"; exit 2; }
if [ $rc -eq 0 ]; then
    echo "control (constant signed multiplication overflow) is not diagnosed in $cfg: the checks are not active here, nothing to compare"
    exit 0
fi
if ! grep -q '_compile_assert_fail' "$out/log0.txt"; then
    echo "control failed to build for another reason:"; cat "$out/log0.txt"; exit 2
fi
echo "control: i32{INT32_MAX} * i32{2} is rejected in $cfg ($(grep -o 'signed multiplication overflow' "$out/log0.txt" | head -n 1)$(grep -q 'ndefined symbol\|ndefined reference' "$out/log0.txt" && echo ' link error'))"

status=0
for form in 1 2 3 4 5 6 7 8 9; do
    build "$form"
    rc=$?
    if [ $rc -ne 0 ]; then
        if grep -q '_compile_assert_fail' "$out/log$form.txt"; then
            echo "form $form: rejected ($(grep -o 'signed [a-z]* overflow' "$out/log$form.txt" | head -n 1))"
            continue
        fi
        echo "form $form failed to build for another reason:"; cat "$out/log$form.txt"; exit 2
    fi
    "$out/repro$form"
    [ $? -eq 1 ] && status=1
done
exit $status
