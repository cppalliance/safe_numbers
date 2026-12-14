#!/bin/sh
# Builds and runs min.cpp in config $1 (default gcc-O2). Run from the repo root.
# Prints one line per build: the control, then probes 1 to 8 (see min.cpp).
# Exit 0: every build compiles and returns 0; 1: some probe fails to build or returns nonzero;
# 2: the control does not build.
cfg=${1:-gcc-O2}
dir=$(dirname "$0")
out=$(mktemp -d "${TMPDIR:-/tmp}/sn-min-L02-F1-01.XXXXXX") || exit 2
trap 'rm -rf "$out"' EXIT INT TERM
if ! review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/control" > "$out/log0" 2>&1; then
    cat "$out/log0"
    exit 2
fi
rc=0
"$out/control"; r=$?
echo "$cfg control: builds, exit $r"
[ $r -eq 0 ] || rc=1
for p in 1 2 3 4 5 6 7 8; do
    if review/harness/bin/sn-cxx "$cfg" "$dir/min.cpp" -o "$out/probe$p" -DSN_PROBE=$p > "$out/log$p" 2>&1; then
        "$out/probe$p"; r=$?
        echo "$cfg probe $p: builds, exit $r"
        [ $r -eq 0 ] || rc=1
    else
        n=$(grep -c 'error' "$out/log$p")
        echo "$cfg probe $p: DOES NOT BUILD ($n error line(s)): $(grep -m 1 'error' "$out/log$p" | sed 's/^.*error: //' | cut -c1-90)"
        rc=1
    fi
done
exit $rc
