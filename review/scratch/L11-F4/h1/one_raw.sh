#!/bin/sh
# one_raw.sh <cxx> <case> <flags...>: compile one form of diag.cpp with a compiler outside the harness
cxx=$1; n=$2; shift 2
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11raw.XXXXXX") || exit 2
if "$cxx" -std=c++20 -w -I include -I "${BOOST_ROOT:-../..}" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_CASE="$n" -c review/scratch/L11-F4/h1/diag.cpp -o "$tmp/o.o" "$@" 2>"$tmp/err.txt"; then
    echo "$n BUILDS"
elif grep -q '_compile_assert_fail' "$tmp/err.txt"; then
    echo "$n diag"
else
    echo "$n OTHER $(grep -m1 'error' "$tmp/err.txt" | cut -c1-200)"
fi
rm -rf "$tmp"
