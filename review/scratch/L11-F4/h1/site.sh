#!/bin/sh
# site.sh <case> <config> <flags...>: does the diagnostic of this form name a line of the user's file?
n=$1; cfg=$2; shift 2
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11h7.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" review/scratch/L11-F4/h1/diag.cpp -DSN_CASE="$n" -c -o "$tmp/o.o" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ] && grep -q '_compile_assert_fail' "$tmp/err.txt"; then
    if grep -q "diag.cpp:[0-9]*:[0-9]*[:,]" "$tmp/err.txt" && grep "diag.cpp:[0-9]*:[0-9]*" "$tmp/err.txt" | grep -v 'In file included\|^ *from ' | grep -q .; then
        echo "$n site-named"
    else
        echo "$n NO-SITE $(grep -m1 "^In .*function\|In function" "$tmp/err.txt" | cut -c1-150)"
    fi
else
    echo "$n not-diagnosed rc=$rc"
fi
rm -rf "$tmp"
