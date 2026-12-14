#!/bin/sh
# Builds every CASE of min.cpp as its own TU in the configs given (default gcc-O2 clang-O2).
# Run from the repo root. Prints one line per (config, case).
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L03-F1-05.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
[ $# -ge 1 ] || set -- gcc-O2 clang-O2

for cfg in "$@"
do
    for c in 1 2 3 4 5 6 7 8 20 21 22 23 24
    do
        if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/t" "-DCASE=$c" > "$out/log" 2>&1
        then
            msg=$("$out/t")
            printf '%-12s case %-2s COMPILES rc=%s  %s\n' "$cfg" "$c" "$?" "$msg"
        else
            why=$(grep -m 1 -E 'error' "$out/log" | sed 's/^.*error: *//' | cut -c1-90)
            printf '%-12s case %-2s rejected  %s\n' "$cfg" "$c" "$why"
        fi
        rm -f "$out/t"
    done
done
