#!/bin/sh
# Builds and runs the L02-F1-04 reproducer in config $1 (default gcc-O2). Run from the repo root.
# Step 1: the control (in-range brace constructions) must build and pass.
# Step 2: u64 {-1} and u32 {3.9} must be rejected with a narrowing diagnostic (the language rule
#         the contract relies on); anything else is a setup problem.
# Step 3: u128 {-1}, u128 {3.9}, u128 {1e40}, i128 {1e40}: a successful build is the violation, and
#         the program prints the value that was stored.
# Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L02-F1-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/control" -DSN_CASE=0 > "$out/log0" 2>&1 || { cat "$out/log0"; exit 2; }
"$out/control" || exit 2
for c in 5 6; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/twin$c" -DSN_CASE=$c > "$out/log$c" 2>&1; then
        echo "setup: the builtin-basis twin (case $c) compiled; the narrowing rule did not apply"
        exit 2
    elif ! grep -qi 'narrow' "$out/log$c"; then
        cat "$out/log$c"
        exit 2
    fi
done
rc=0
for c in 1 2 3 4; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/repro.cpp" -o "$out/case$c" -DSN_CASE=$c > "$out/log$c" 2>&1; then
        "$out/case$c" || rc=1
    elif grep -qi 'narrow' "$out/log$c"; then
        :
    else
        cat "$out/log$c"
        exit 2
    fi
done
exit $rc
