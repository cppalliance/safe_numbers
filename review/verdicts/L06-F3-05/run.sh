#!/bin/sh
# Validator's runner for L06-F3-05/min.cpp. Run from the repo root.
#   review/verdicts/L06-F3-05/run.sh <config>      (default gcc-O2)
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L06-F3-05.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" || exit 2

bad=0

# Premises: the public bounded operators behave as documented.
"$out/min" ops
rc=$?
echo "  [ops] status $rc"
[ $rc -eq 0 ] || { echo "setup problem: a premise failed"; exit 2; }

# Controls must pass, or nothing else means anything.
for n in 1 2 3; do
    "$out/min" $n
    rc=$?
    echo "  [case $n] status $rc"
    [ $rc -eq 0 ] || { echo "setup problem: control $n failed"; exit 2; }
done

for n in 4 5 6 7 8 9 10 11 12; do
    ( "$out/min" $n; exit $? ) 2>/dev/null
    rc=$?
    echo "  [case $n] status $rc"
    [ $rc -eq 0 ] || bad=1
done

# Constant evaluation: the control must compile; the probe must compile too (exact result 10).
if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -DCE_CONTROL -o "$out/ce_control" 2>"$out/ce_control.txt"; then
    echo "ok: constexpr div_ceil(b0{7}, b0{2}) == 4 compiles"
else
    echo "setup problem: the constant-evaluation control does not compile"
    exit 2
fi
if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -DCE_PROBE -o "$out/ce_probe" 2>"$out/ce_probe.txt"; then
    echo "ok: constexpr div_ceil(b10{100}, b10{10}) == 10 compiles"
else
    echo "VIOLATION: constexpr div_ceil(b10{100}, b10{10}) is rejected; first diagnostics:"
    grep -E 'error|note' "$out/ce_probe.txt" | grep -E 'bounded_integers.hpp|integer_utilities.hpp|min.cpp' | head -n 6 | cut -c1-230
    bad=1
fi

exit $bad
