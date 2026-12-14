#!/bin/sh
# Builds min.cpp in config $1 (default gcc-O2) and runs each case in its own process.
# Run from the repo root. Exit 0: contract holds; 1: violated; 2: build problem.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L06-F3-03-min.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min" || exit 2
bad=0
for c in ceil100 ctor64 ceil150 ceil200 ceil40 floor12; do
    "$out/min" "$c" 2>&1
    rc=$?
    echo "  [$cfg $c exit=$rc]"
    [ $rc -ne 0 ] && bad=1
done
exit $bad
