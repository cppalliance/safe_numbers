#!/bin/sh
# Builds review/verdicts/L03-F4-01/min.cpp in config $1 (default gcc-O2). Run from the repo root.
# Prints one line for the probe TU and one line per MIN_FORM build, with the first error of a failed build.
# Exit 0: all conversions build and pass; 1: at least one is rejected or wrong; 2: setup problem.
cfg=${1:-gcc-O2}
src=review/verdicts/L03-F4-01/min.cpp
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L03-F4-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
rc=0
review/harness/bin/sn-cxx "$cfg" "$src" -o "$out/probe" > "$out/log" 2>&1 || { cat "$out/log"; exit 2; }
"$out/probe"; prc=$?
echo "$cfg probe: exit $prc"
[ $prc -eq 0 ] || rc=1
[ $prc -le 1 ] || exit 2
for form in 1 2 3 4 5 6 7 8; do
    if review/harness/bin/sn-cxx "$cfg" "$src" -o "$out/f$form" -DMIN_FORM=$form > "$out/log$form" 2>&1; then
        "$out/f$form"; frc=$?
        echo "$cfg form $form: builds, exit $frc"
        [ $frc -eq 0 ] || rc=1
    else
        nerr=$(grep -c 'error' "$out/log$form")
        echo "$cfg form $form: BUILD FAILS ($nerr error lines): $(grep -m 1 'error' "$out/log$form" | cut -c1-230)"
        rc=1
    fi
done
exit $rc
