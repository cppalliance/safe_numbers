#!/bin/sh
# Validator driver for min.cpp. Usage: min.sh <config> [extra flags]. Run from the repo root.
cfg=${1:-gcc-O2}; shift
d=review/verdicts/L05-F2-02
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L05-F2-02.XXXXXX") || exit 2
for n in 0 10 11 1 2 3 4 5 6 7 8 20 21; do
    if review/harness/bin/sn-cxx "$cfg" "$d/min.cpp" -o "$out/m$n" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DCASE=$n "$@" > "$out/m$n.log" 2>&1; then
        printf 'CASE %-2s builds     : %s\n' "$n" "$("$out/m$n" 2>&1 | head -n 1)"
    else
        msg=$(grep -m 1 -o "error: call to '[^']*' declared with attribute error: .*" "$out/m$n.log" | sed "s/call to '[^']*' declared with attribute error: //")
        [ -n "$msg" ] || msg=$(grep -m 1 -E 'error|Undefined symbols|undefined reference' "$out/m$n.log" | cut -c1-160)
        printf 'CASE %-2s build error: %s\n' "$n" "$msg"
    fi
done
rm -rf "$out"
