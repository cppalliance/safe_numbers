#!/bin/sh
# Builds and runs the validator's L06-F3-01 program (min.cpp) in config $1 (default gcc-O2).
# Run from the repo root. Exit 0: contract holds; 1: contract violated; 2: build or setup problem.
#
# Three builds of the same TU: as the config stands, and with -ftrivial-auto-var-init=zero and
# =pattern appended. The two flags change only the content of automatic variables that have no
# initializer. VIOLATION when the plain build fails one of its own checks, or when the zero and
# pattern builds print different text.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L06-F3-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/plain" || exit 2
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/zero" -ftrivial-auto-var-init=zero || exit 2
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/pattern" -ftrivial-auto-var-init=pattern || exit 2

echo "--- build: $cfg"
"$out/plain"; rc_plain=$?
echo "--- build: $cfg -ftrivial-auto-var-init=zero"
"$out/zero" > "$out/zero.txt"; rc_zero=$?
cat "$out/zero.txt"
echo "--- build: $cfg -ftrivial-auto-var-init=pattern"
"$out/pattern" > "$out/pattern.txt"; rc_pattern=$?
cat "$out/pattern.txt"

for rc in $rc_plain $rc_zero $rc_pattern; do
    [ "$rc" -eq 0 ] || [ "$rc" -eq 1 ] || exit 2
done

bad=$rc_plain
if ! cmp -s "$out/zero.txt" "$out/pattern.txt"; then
    echo "VIOLATION: the zero-fill and pattern-fill builds of the same program print different text"
    bad=1
fi
exit $bad
