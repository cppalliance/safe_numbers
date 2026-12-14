#!/bin/sh
# usage: runcfg.sh <src.cpp> <config...> ; extra compiler flags through SN_EXTRA; program args through SN_ARGS
# Builds into /tmp/l04f3 and prints the last lines of each run. Run from the repo root.
src=$1; shift
base=$(basename "$src" .cpp)
mkdir -p /tmp/l04f3
for cfg in "$@"; do
  (
    out=/tmp/l04f3/${base}_${cfg}${SN_TAG}
    if review/harness/bin/sn-cxx "$cfg" "$src" -o "$out" $SN_EXTRA > "$out.build.log" 2>&1; then
      "$out" $SN_ARGS > "$out.run.log" 2>&1
      rc=$?
      echo "== $cfg rc=$rc: $(grep -c VIOLATION "$out.run.log") VIOLATION lines; $(grep -c 'runtime error' "$out.run.log") sanitizer lines; last: $(tail -1 "$out.run.log")"
    else
      echo "== $cfg BUILD ERROR: $(grep -m1 'error' "$out.build.log")"
    fi
  ) &
done
wait
