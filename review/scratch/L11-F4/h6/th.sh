#!/bin/sh
# th.sh <op> <lines> <config> <flags...>
op=$1; lines=$2; cfg=$3; shift 3
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11th.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h6/throws.cpp -DSN_OP="$op" -DSN_LINES="$lines" -o "$tmp/x" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then echo "op $op lines $lines: diag ($(grep -c 'attribute error' "$tmp/err.txt") errors)"; else echo "op $op lines $lines: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"; fi
else
    echo "op $op lines $lines: BUILDS; run: $("$tmp/x" 2>&1 | tr '\n' ' ' | cut -c1-100) rc=$?"
fi
rm -rf "$tmp"
