#!/bin/sh
# Validator's check for L10-F4-04. Run from the repo root: run-min.sh [config...]
# For each config and each MIN_MODE of min.cpp it prints the build status, the program status,
# and the number of located "error" diagnostics inside and outside include/boost/safe_numbers.
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L10-F4-04-min.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
[ $# -ge 1 ] || set -- gcc-O2 clang-O2

printf '%-12s %-5s %-6s %-4s %-9s %-10s %s\n' config mode build run lib-errs other-errs first-lib-error
for cfg in "$@"; do
    for mode in 0 1 2 3; do
        log="$out/$cfg.$mode.log"
        # -ferror-limit / -fmax-errors lifted so that the counts are complete
        case "$cfg" in
            clang*) lim="-ferror-limit=0" ;;
            *)      lim="-fmax-errors=0" ;;
        esac
        if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/p" -DMIN_MODE=$mode $lim > "$log" 2>&1; then
            build=ok
            "$out/p" > "$out/run.txt" 2>&1; rc=$?
            run="rc=$rc"
        else
            build=FAIL
            run="-"
        fi
        lib=$(grep -E -c '^include/boost/safe_numbers[^ ]*:[0-9]+:[0-9]+: error' "$log")
        other=$(grep -E '^[^ ]+:[0-9]+:[0-9]+: error' "$log" | grep -v -c '^include/boost/safe_numbers')
        first=$(grep -E -m1 '^include/boost/safe_numbers[^ ]*:[0-9]+:[0-9]+: error' "$log" | cut -c1-140)
        printf '%-12s %-5s %-6s %-4s %-9s %-10s %s\n' "$cfg" "$mode" "$build" "$run" "$lib" "$other" "$first"
        if [ "$other" != 0 ]; then
            grep -E '^[^ ]+:[0-9]+:[0-9]+: error' "$log" | grep -v '^include/boost/safe_numbers' | sed -E 's/:[0-9]+:[0-9]+: error.*//' | sort | uniq -c | sed 's/^/    other: /'
        fi
    done
done
