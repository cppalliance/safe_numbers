#!/bin/sh
# one.sh <case> <op> <config> <flags...>
n=$1; op=$2; cfg=$3; shift 3
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11h6.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h6/ctx.cpp -DSN_CASE="$n" -DSN_OP="$op" -o "$tmp/x" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then
        if grep -q "attribute error\|'error' attribute" "$tmp/err.txt"; then echo "case $n op $op: diag"; else echo "case $n op $op: linkdiag"; fi
    else
        echo "case $n op $op: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"
    fi
else
    echo "case $n op $op: BUILDS"
fi
rm -rf "$tmp"
