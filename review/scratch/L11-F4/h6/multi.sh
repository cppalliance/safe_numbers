#!/bin/sh
# multi.sh <op> <uses> <config> <flags...>
op=$1; uses=$2; cfg=$3; shift 3
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11h6.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h6/multi.cpp -DSN_OP="$op" -DSN_USES="$uses" -c -o "$tmp/x.o" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then echo "op $op uses $uses: diag"; else echo "op $op uses $uses: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"; fi
else
    if nm -u "$tmp/x.o" | grep -q _compile_assert_fail; then echo "op $op uses $uses: linkdiag"; else echo "op $op uses $uses: BUILDS"; fi
fi
rm -rf "$tmp"
