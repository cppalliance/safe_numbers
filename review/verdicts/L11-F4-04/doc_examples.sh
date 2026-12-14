#!/bin/sh
# Validator check: the four documented build-error examples, per config. Run from the repo root.
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L11-F4-04d.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
for cfg in "$@"; do
    for k in 1 2 3 4; do
        line=$(grep -n 'return [ui]' "$dir/doc_examples.cpp" | sed -n "${k}p" | cut -d: -f1)
        review/harness/bin/sn-cxx "$cfg" "$dir/doc_examples.cpp" -o "$out/d" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DSN_CASE=$k > "$out/log" 2>&1
        rc=$?
        first=$(grep -m 1 -E 'error:|Undefined symbols' "$out/log" | sed 's/^.*error: //' | cut -c1-150)
        if grep -v 'In file included from' "$out/log" | grep -q "doc_examples\.cpp:${line}[:,]"; then site="names user line ${line}"; else site="NO user line ${line}"; fi
        echo "$cfg case $k: rc=$rc; $site; $first"
    done
done
