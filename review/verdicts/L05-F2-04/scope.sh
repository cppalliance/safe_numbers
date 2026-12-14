#!/bin/sh
# Builds scope.cpp shapes 1 to 12 in config $1 (default gcc-O2) with the macro, without and with
# -fsanitize=address. Run from the repo root: sh review/verdicts/L05-F2-04/scope.sh [config]
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/snv-L05-F2-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
for v in 1 2 3 4 5 6 7 8 9 10 11 12; do
    line="V=$v"
    for mode in ca ca+asan; do
        case $mode in ca) fl="$ca" ;; ca+asan) fl="$ca -fsanitize=address" ;; esac
        # shellcheck disable=SC2086
        if review/harness/bin/sn-cxx "$cfg" "$dir/scope.cpp" -o "$out/m" -DV=$v $fl > "$out/m.log" 2>&1; then
            "$out/m" > /dev/null 2>&1
            line="$line | $mode: built, rc=$?"
        else
            msg=$(grep -o 'declared with attribute error: .*' "$out/m.log" | head -n 1 | sed 's/declared with attribute error: //')
            [ -n "$msg" ] || msg=$(grep -o "declared with 'error' attribute: .*" "$out/m.log" | head -n 1 | sed "s/declared with 'error' attribute: //")
            [ -n "$msg" ] || msg=$(grep -m 1 -E 'error|Undefined' "$out/m.log")
            line="$line | $mode: BUILD ERROR ($msg)"
        fi
    done
    echo "$line"
done
