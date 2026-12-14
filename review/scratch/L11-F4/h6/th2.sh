#!/bin/sh
# th2.sh <op> <lines> <where> <config> <flags...>
op=$1; lines=$2; where=$3; cfg=$4; shift 4
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11th.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h6/throws2.cpp -DSN_OP="$op" -DSN_LINES="$lines" -DSN_WHERE="$where" -o "$tmp/x" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then echo "op $op lines $lines where $where: diag ($(grep -c "attribute error\|.error. attribute" "$tmp/err.txt") errors)"; else echo "op $op lines $lines where $where: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"; fi
else
    echo "op $op lines $lines where $where: BUILDS; run: $("$tmp/x" 2>&1 | tr '\n' ' ' | cut -c1-100)"
fi
rm -rf "$tmp"
