#!/bin/sh
# ex.sh <file> <config> <flags...>: compile one library example to an object; report check errors with the example's line
f=$1; cfg=$2; shift 2
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11ex.XXXXXX") || exit 2
b=$(basename "$f")
if review/harness/bin/sn-cxx "$cfg" "$f" -c -o "$tmp/o.o" "$@" 2>"$tmp/err.txt"; then
    if nm -u "$tmp/o.o" 2>/dev/null | grep -q _compile_assert_fail; then echo "$b: LINKDIAG"; else echo "$b: ok"; fi
elif grep -q _compile_assert_fail "$tmp/err.txt"; then
    echo "$b: CA $(grep -o "attribute error: .*\|.error. attribute: .*" "$tmp/err.txt" | sort | uniq -c | tr '\n' ';') at lines $(grep -o "inlined from '[^']*' at [^ ]*$b:[0-9]*" "$tmp/err.txt" | grep -o "$b:[0-9]*" | sort -u | tr '\n' ' ')"
else
    echo "$b: other $(grep -m1 error "$tmp/err.txt" | cut -c1-160)"
fi
rm -rf "$tmp"
