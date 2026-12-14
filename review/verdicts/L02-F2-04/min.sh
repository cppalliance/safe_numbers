#!/bin/sh
# Validator driver for min.cpp. Run from the repo root: sh review/verdicts/L02-F2-04/min.sh <config> [extra flags]
# Prints one line per build. Exit 1 when the i128 form fails on the compile-time check while the
# same source runs cleanly without the macro and the i64 twin builds with it; 0 when all build; 2 otherwise.
cfg=${1:-gcc-O2}
[ $# -ge 1 ] && shift
src=review/verdicts/L02-F2-04/min.cpp
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L02-F2-04.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
on=-DBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
off=-UBOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT

review/harness/bin/sn-cxx "$cfg" $src -o "$out/off" $off "$@" > "$out/off.log" 2>&1 || { cat "$out/off.log"; echo "$cfg: i128, macro off: does not build"; exit 2; }
r=$("$out/off"); rc=$?
echo "$cfg: i128, macro off: builds; rc=$rc; $r"
[ $rc -eq 0 ] || exit 2

review/harness/bin/sn-cxx "$cfg" $src -o "$out/twin" $on -DMIN_TWIN "$@" > "$out/twin.log" 2>&1 || { cat "$out/twin.log"; echo "$cfg: i64 twin, macro on: does not build"; exit 2; }
r=$("$out/twin"); rc=$?
echo "$cfg: i64 twin, macro on: builds; rc=$rc; $r"
[ $rc -eq 0 ] || exit 2

if review/harness/bin/sn-cxx "$cfg" $src -o "$out/on" $on "$@" > "$out/on.log" 2>&1; then
    r=$("$out/on"); rc=$?
    echo "$cfg: i128, macro on: builds; rc=$rc; $r"
    [ $rc -eq 0 ] || exit 2
    exit 0
elif grep -q "_compile_assert_fail" "$out/on.log"; then
    echo "$cfg: i128, macro on: BUILD ERROR: $(grep -o "attribute error: .*\|'error' attribute: .*" "$out/on.log" | head -1)"
    exit 1
else
    cat "$out/on.log"
    exit 2
fi
