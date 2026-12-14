#!/bin/sh
# Builds every MIN_CASE of min.cpp in config $1 with sn-cxx. Run from the repo root.
#   run-min.sh <config>        macro defined: each case should be rejected
#   run-min.sh <config> off    macro not defined: each case should build and throw at runtime
# Prints one line per case. Extra compiler flags can be passed in SN_MIN_FLAGS.
cfg=${1:-gcc-O2}
mode=${2:-on}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L11-F4-03.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
macro=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
[ "$mode" = off ] && macro=
# The checks are inert by contract (C.CA.SCOPE.1) without the macro and at -O0: a build is expected there.
inert=no
[ "$mode" = off ] && inert=yes
case "$cfg" in *-O0) inert=yes ;; esac

for c in 0 1 2 3 4 5 6 7 8; do
    # shellcheck disable=SC2086
    review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/min$c" $macro -DMIN_CASE="$c" ${SN_MIN_FLAGS:-} >"$out/log$c.txt" 2>&1
    rc=$?
    if [ $rc -eq 2 ]; then
        echo "$cfg macro=$mode case $c: setup problem: $(head -n 1 "$out/log$c.txt")"
    elif [ $rc -ne 0 ]; then
        if grep -q '_compile_assert_fail' "$out/log$c.txt"; then
            how="compile error"
            grep -q 'ndefined symbol\|ndefined reference' "$out/log$c.txt" && how="link error"
            echo "$cfg macro=$mode case $c: rejected, $how ($(grep -o '[a-z]*signed [a-z]* [a-z ]*[a-z]' "$out/log$c.txt" | head -n 1))"
        else
            echo "$cfg macro=$mode case $c: failed to build for another reason: $(grep -m 1 'error' "$out/log$c.txt")"
        fi
    else
        res=$("$out/min$c")
        if [ $inert = yes ]; then
            echo "$cfg macro=$mode case $c: built as expected (checks inert); ${res#*; }"
        else
            echo "$cfg macro=$mode case $c: BUILT; $res"
        fi
    fi
done
