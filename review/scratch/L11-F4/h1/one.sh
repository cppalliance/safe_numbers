#!/bin/sh
# one.sh <src> <case> <config> <label> <flags...>: compile one case to an object, print "<case> <result>"
src=$1; n=$2; cfg=$3; label=$4; shift 4
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11h1.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" "$src" -DSN_CASE="$n" -c -o "$tmp/o.o" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then
        msg=$(grep -o "attribute error: .*\|'error' attribute: .*" "$tmp/err.txt" | head -1)
        echo "$n diag $msg"
    else
        echo "$n OTHER $(grep -m1 'error' "$tmp/err.txt" | cut -c1-200)"
    fi
else
    if nm -u "$tmp/o.o" 2>/dev/null | grep -q '_compile_assert_fail'; then
        echo "$n linkdiag"
    else
        echo "$n BUILDS"
    fi
fi
rm -rf "$tmp"
