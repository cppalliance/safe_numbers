#!/bin/sh
# Builds min.cpp forms 0, 1, 2 in config $1 with the macro defined. Run from the repo root.
# Prints one line per form: "rejected (<message>)" or the program's output when it builds.
cfg=${1:-clang-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-L11-F4-01-min.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM

for form in 0 1 2; do
    review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min$form" \
        -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DMIN_FORM="$form" >"$out/log$form.txt" 2>&1
    rc=$?
    if [ $rc -ne 0 ]; then
        msg=$(grep -o "_compile_assert_fail[^:]*: [a-z0-9 %/()-]*\|error: call to[^:]*: [a-z0-9 %/()-]*" "$out/log$form.txt" | head -n 1)
        [ -z "$msg" ] && msg=$(grep -m 1 'error' "$out/log$form.txt")
        echo "$cfg form $form: rejected (rc=$rc) $msg"
    else
        printf '%s form %s: BUILT; ' "$cfg" "$form"
        "$out/min$form"
    fi
done
