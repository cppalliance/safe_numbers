#!/bin/sh
# cold.sh <ctx> <op> <uses> <config> <flags...>
ctx=$1; op=$2; uses=$3; cfg=$4; shift 4
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11cold.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h6/cold.cpp -DSN_CTX="$ctx" -DSN_OP="$op" -DSN_USES="$uses" -c -o "$tmp/x.o" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then echo "ctx $ctx op $op uses $uses: diag"; else echo "ctx $ctx op $op uses $uses: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"; fi
else
    if nm -u "$tmp/x.o" | grep -q _compile_assert_fail; then echo "ctx $ctx op $op uses $uses: linkdiag"; else echo "ctx $ctx op $op uses $uses: BUILDS"; fi
fi
rm -rf "$tmp"
