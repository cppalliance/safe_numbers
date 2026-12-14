#!/bin/sh
# ms.sh <case> <config> <flags...>
n=$1; cfg=$2; shift 2
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11ms.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h6/main_shapes.cpp -DSN_CASE="$n" -o "$tmp/x" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then echo "case $n: diag"; else echo "case $n: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"; fi
else
    echo "case $n: BUILDS; run: $("$tmp/x" 2>&1 | tr '\n' ' ' | cut -c1-150) rc=$?"
fi
rm -rf "$tmp"
