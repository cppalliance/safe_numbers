#!/bin/sh
# Validator grid for L05-F2-04. Run from the repo root: sh review/verdicts/L05-F2-04/min.sh [config...]
# For each config and MIN_CASE, builds min.cpp four ways and prints one line per build:
#   plain | ca (macro) | asan (-fsanitize=address) | ca+asan
# Extra flags for every build can be passed in MIN_EXTRA.
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/snv-L05-F2-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
ca=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
asan=-fsanitize=address
[ $# -ge 1 ] || set -- gcc-O2 clang-O2
for cfg in "$@"; do
    for n in ${MIN_CASES:-1 2 3 4}; do
        for mode in plain ca asan ca+asan; do
            case $mode in
                plain)   fl="" ;;
                ca)      fl="$ca" ;;
                asan)    fl="$asan" ;;
                ca+asan) fl="$ca $asan" ;;
            esac
            # shellcheck disable=SC2086
            if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/m" -DMIN_CASE=$n $fl ${MIN_EXTRA:-} > "$out/m.log" 2>&1; then
                "$out/m" > "$out/m.out" 2>&1
                echo "$cfg case$n $mode: built, run rc=$? ($(head -n 1 "$out/m.out"))"
            else
                msg=$(grep -o 'declared with attribute error: .*' "$out/m.log" | head -n 1)
                [ -n "$msg" ] || msg=$(grep -m 1 -E 'error|Undefined' "$out/m.log")
                echo "$cfg case$n $mode: BUILD FAILED ($msg)"
            fi
        done
    done
done
