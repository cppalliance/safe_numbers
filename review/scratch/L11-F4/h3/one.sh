#!/bin/sh
# one.sh <src> <case> <config> <flags...>: build and run one case; print the outcome
src=$1; n=$2; cfg=$3; shift 3
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11h3.XXXXXX") || exit 2
review/harness/bin/sn-cxx "$cfg" "$src" -DSN_CASE="$n" -o "$tmp/x" "$@" 2>"$tmp/err.txt"
rc=$?
if [ $rc -ne 0 ]; then
    if grep -q '_compile_assert_fail' "$tmp/err.txt"; then
        echo "$n CA-ERROR $(grep -o "attribute error: .*\|'error' attribute: .*\|Undefined symbols.*\|_compile_assert_fail_[0-9]*" "$tmp/err.txt" | head -1) :: $(grep -o "inlined from '[^']*' at [^ ]*paths.cpp:[0-9]*" "$tmp/err.txt" | tail -1 | grep -o 'paths.cpp:[0-9]*')"
    else
        echo "$n OTHER $(grep -m1 'error' "$tmp/err.txt" | cut -c1-240)"
    fi
else
    out=$("$tmp/x" 2>&1); rc=$?
    echo "$n builds run-rc=$rc $out"
fi
rm -rf "$tmp"
