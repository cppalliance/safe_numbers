#!/bin/sh
# Builds variants.cpp for V=1..7 in config $1 with the macro defined. One line per build.
# Build output goes to a fresh temp directory, which is left in place.
cfg=${1:-gcc-O2}
here=review/verdicts/L02-F2-01
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L02-F2-01.XXXXXX") || exit 2
for v in 1 2 3 4 5 6 7; do
    if review/harness/bin/sn-cxx "$cfg" "$here/variants.cpp" -o "$out/v" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DV=$v > "$out/log" 2>&1; then
        printf '%-12s V=%s built\n' "$cfg" "$v"
    else
        msg=$(grep -m 1 -o '_compile_assert_fail_[0-9]*.*declared with.*error.*' "$out/log" | sed 's/^.*attribute[^:]*: *//' | cut -c1-80)
        [ -n "$msg" ] || msg="OTHER FAILURE: $(grep -m 1 -i 'error\|undefined' "$out/log" | cut -c1-160)"
        printf '%-12s V=%s rejected: %s\n' "$cfg" "$v" "$msg"
    fi
done
