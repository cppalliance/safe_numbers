#!/bin/sh
# app.sh <op> <valid> <where> <config> <flags...>
op=$1; valid=$2; where=$3; cfg=$4; shift 4
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11app.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h6/app.cpp -DSN_OP="$op" -DSN_VALID="$valid" -DSN_WHERE="$where" -c -o "$tmp/x.o" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then echo "op $op valid $valid where $where: diag"; else echo "op $op valid $valid where $where: OTHER $(grep -m1 error "$tmp/err.txt" | cut -c1-200)"; fi
else
    echo "op $op valid $valid where $where: BUILDS"
fi
rm -rf "$tmp"
