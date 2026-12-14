#!/bin/sh
# Builds min.cpp for every CASE, library form and bare twin, in each config given.
# Prints one line per build: config, case, form, accepted or rejected, first diagnostic.
# Run from the repo root: review/verdicts/L04-F1-02/build-cases.sh gcc-O2 clang-O2 clang-fuzz

dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L04-F1-02-min.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

for cfg in "$@"; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/rt" > "$out/rt.log" 2>&1; then
        "$out/rt" > "$out/rt.out" 2>&1
        printf '%-11s runtime  rc=%s  %s\n' "$cfg" "$?" "$(head -n 1 "$out/rt.out")"
    else
        printf '%-11s runtime  build-error\n' "$cfg"
    fi
    for n in 1 2 3 4 5 6 7 8 9 10 11 12 13; do
        for form in lib bare; do
            flag=""
            [ "$form" = bare ] && flag="-DBARE"
            if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/c" -DCASE=$n $flag > "$out/c.log" 2>&1; then
                res="accepted"
                why=""
            else
                res="REJECTED"
                # GCC states the reason in the error line, Clang in a note
                why=$(grep -m 1 -E "error: overflow in constant|is not a constant expression|note: (division by zero|floating point arithmetic produces)" "$out/c.log" | sed 's/^[^ ]* //' | cut -c1-90)
                [ -n "$why" ] || why=$(grep -m 1 'error' "$out/c.log" | sed 's/^[^ ]* //' | cut -c1-90)
            fi
            printf '%-11s case %-2s %-4s %-8s %s\n' "$cfg" "$n" "$form" "$res" "$why"
        done
    done
done
