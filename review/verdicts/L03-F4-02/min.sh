#!/bin/sh
# Validator driver for L03-F4-02: builds min.cpp once per form and per config. Run from the repo root.
#   review/verdicts/L03-F4-02/min.sh [config...]      (default: gcc-O2 clang-O2)
# Extra compiler flags can be passed in SN_EXTRA (for example SN_EXTRA=-funsigned-char).
# Prints one line per (config, form): "compiles rc=N <output>" or "rejected <first error line>".
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-val-L03-F4-02.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
[ $# -eq 0 ] && set -- gcc-O2 clang-O2
forms=${SN_FORMS:-"1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 50 51 52 53 60 61 62 63 64 65"}

for cfg in "$@"; do
    for form in $forms; do
        # shellcheck disable=SC2086
        if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/p" -DFORM=$form ${SN_EXTRA:-} > "$out/log" 2>&1; then
            res=$("$out/p" 2>&1)
            rc=$?
            printf '%-12s form %-3s compiles rc=%s %s\n' "$cfg" "$form" "$rc" "$res"
        else
            printf '%-12s form %-3s rejected %s\n' "$cfg" "$form" "$(grep -m 1 -E 'error' "$out/log" | sed 's/^.*error: *//' | cut -c1-110)"
        fi
    done
done
