#!/bin/sh
# Builds review/verdicts/L10-F4-01/min.cpp in config $1 (default gcc-O2). Run from the repo root.
# Exit 0: contract holds (the floating-bound TU is rejected); 1: violated; 2: setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L10-F4-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

# Control 1 must build and return 0
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/c1" -DMIN_CONTROL=1 > "$out/log1" 2>&1 || { cat "$out/log1"; exit 2; }
"$out/c1" || { echo "control 1 returned nonzero"; exit 2; }
echo "control 1 (bounded_int<-1, 1>): builds, returns 0"

# Controls 2, 3 and 4 must be rejected by the compiler
for c in 2 3 4; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/c$c" -DMIN_CONTROL=$c > "$out/log$c" 2>&1; then
        echo "control $c compiled; setup problem"
        exit 2
    fi
    echo "control $c: rejected: $(grep -m 1 'error' "$out/log$c" | cut -c1-150)"
done

# The probe: a successful build is the violation
if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/probe" > "$out/log0" 2>&1; then
    "$out/probe"
    exit 1
fi
echo "probe rejected: $(grep -m 1 'error' "$out/log0" | cut -c1-150)"
exit 0
