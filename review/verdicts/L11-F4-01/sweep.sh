#!/bin/sh
# Compiles every form of sweep.cpp to an object file with the macro defined and reports, per
# form, how the violation is reported. Run from the repo root.
#   $1: compiler (default /usr/bin/clang++)   $2: optimization flag (default -O2)
# Results: "compile-error <message>", "link-error (undefined _compile_assert_fail)", or
# "NOT DIAGNOSED" when the object builds and has no reference to _compile_assert_fail.
cxx=${1:-/usr/bin/clang++}
opt=${2:--O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L11-F4-01-sweep.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
flags="-std=c++20 $opt -ffp-contract=off -w -I include -I ${BOOST_ROOT:-../..} -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT"

echo "$("$cxx" --version | head -n 1) $opt"
for form in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 40 41 42 43 44 45 46 47 48 49 50 51 52; do
    # shellcheck disable=SC2086
    if "$cxx" $flags -DSW_FORM="$form" -c "$dir/sweep.cpp" -o "$out/s$form.o" >"$out/log$form.txt" 2>&1; then
        if nm -u "$out/s$form.o" | grep -q 'compile_assert_fail'; then
            res="link-error (undefined _compile_assert_fail)"
        else
            res="NOT DIAGNOSED"
        fi
    elif grep -q 'compile_assert_fail' "$out/log$form.txt"; then
        res="compile-error $(grep -o "attribute: [a-z0-9 %/()-]*\|attribute error: [a-z0-9 %/()-]*" "$out/log$form.txt" | head -n 1 | sed 's/^attribute[a-z ]*: //')"
    else
        res="OTHER BUILD FAILURE: $(grep -m 1 'error' "$out/log$form.txt" | cut -c1-160)"
    fi
    printf 'form %2s: %s\n' "$form" "$res"
done
