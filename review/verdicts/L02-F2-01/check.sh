#!/bin/sh
# Builds min.cpp for every OP in config $1, W=64 then W=128, with the macro defined.
# Prints one line per build: built, or the error-attribute message that stopped it.
# Build output goes to a fresh temp directory, which is left in place.
cfg=${1:-gcc-O2}
here=review/verdicts/L02-F2-01
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-v-L02-F2-01.XXXXXX") || exit 2
for op in 1 2 3 4 5 6; do
    for w in 64 128; do
        if review/harness/bin/sn-cxx "$cfg" "$here/min.cpp" -o "$out/m" -DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT -DOP=$op -DW=$w > "$out/log" 2>&1; then
            printf '%-12s OP=%s W=%-3s built\n' "$cfg" "$op" "$w"
        else
            msg=$(grep -m 1 -o '_compile_assert_fail_[0-9]*.*declared with.*error.*' "$out/log" | sed 's/^.*attribute[^:]*: *//' | cut -c1-80)
            [ -n "$msg" ] || msg="OTHER FAILURE: $(grep -m 1 -i 'error\|undefined' "$out/log" | cut -c1-140)"
            printf '%-12s OP=%s W=%-3s rejected: %s\n' "$cfg" "$op" "$w" "$msg"
        fi
    done
done
