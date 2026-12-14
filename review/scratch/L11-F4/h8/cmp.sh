#!/bin/sh
# cmp.sh <config> <src> <flags...>: instruction-level comparison of the assembly with the macro off and on.
# Labels and assembler directives are dropped and label operands are normalized, so only
# instructions and their order are compared.
cfg=$1; src=$2; shift 2
tmp=$(mktemp -d "${TMPDIR:-/tmp}/l11cmp.XXXXXX") || exit 2
norm() { grep -v '^[[:space:]]*[.;#/]' "$1" | grep -v ':[[:space:]]*$' | sed -E "s/L[A-Za-z_.]*[0-9]+/L/g"; }
review/harness/bin/sn-cxx "$cfg" "$src" -S -o "$tmp/off.s" "$@" -UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT 2>/dev/null || { echo "$cfg: build problem"; exit 2; }
review/harness/bin/sn-cxx "$cfg" "$src" -S -o "$tmp/on.s" "$@" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT 2>/dev/null || { echo "$cfg: build problem"; exit 2; }
norm "$tmp/off.s" > "$tmp/off.txt"; norm "$tmp/on.s" > "$tmp/on.txt"
echo "$cfg $*: instructions off=$(wc -l < "$tmp/off.txt" | tr -d ' ') on=$(wc -l < "$tmp/on.txt" | tr -d ' ') differing lines=$(diff "$tmp/off.txt" "$tmp/on.txt" | grep -c '^[<>]')"
[ -n "$SN_SHOW" ] && diff "$tmp/off.txt" "$tmp/on.txt" | head -n "$SN_SHOW"
rm -rf "$tmp"
