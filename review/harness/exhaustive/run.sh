#!/bin/sh
# Exhaustive sweeps (PLAN 6.2 item 7). Run from the repo root:
#
#   sh review/harness/exhaustive/run.sh [config...]          (default: gcc-O2 clang-O2)
#   SN_SWEEP_MODES="full throw strict" SN_SWEEP_TYPES="u8 i8 u16 i16" to narrow a run
#
# For each config: builds exhaustive/sweep.cpp, then runs
#   full    one type at a time on all cores
#   throw   the four types as parallel processes (exception unwinding does not scale past a
#           few threads in one process), SN_THREADS=4 each
#   strict  the four types as parallel single-threaded processes (fork per error input)
# Output: $SN_SWEEP_OUT/<config>/<mode>-<type>.txt and summary.txt (the lines printed here).
# SN_SWEEP_OUT defaults to a fresh temp dir. The run reported in EXHAUSTIVE.md is in
# review/harness/exhaustive/results; do not overwrite it.
# Exit 0 when every sweep reports 0 mismatches, 1 on any mismatch, 2 on a build problem.

set -u
[ -f include/boost/safe_numbers.hpp ] || { echo "exhaustive: run from the safe_numbers repo root" >&2; exit 2; }
[ $# -ge 1 ] || set -- gcc-O2 clang-O2
modes=${SN_SWEEP_MODES:-"full throw strict"}
types=${SN_SWEEP_TYPES:-"u8 i8 u16 i16"}
out=${SN_SWEEP_OUT:-$(mktemp -d "${TMPDIR:-/tmp}/sn-sweeps.XXXXXX")}
echo "results: $out"
status=0
mkdir -p "$out"
: > "$out/summary.txt"
say() { echo "$*"; echo "$*" >> "$out/summary.txt"; }
say "sweep.cpp $(git hash-object review/harness/exhaustive/sweep.cpp 2>/dev/null)  int_oracle.hpp $(git hash-object review/harness/oracle/int_oracle.hpp 2>/dev/null)"

for cfg in "$@"; do
    dir="$out/$cfg"
    mkdir -p "$dir"
    bin="${TMPDIR:-/tmp}/sn-sweep.$cfg.$$"
    if ! review/harness/bin/sn-cxx "$cfg" review/harness/exhaustive/sweep.cpp -o "$bin" > "$dir/build.log" 2>&1; then
        say "$cfg: build failed (see $dir/build.log)"
        status=2
        continue
    fi
    for mode in $modes; do
        start=$(date +%s)
        case $mode in
            full)
                for t in $types; do
                    "$bin" full "$t" > "$dir/full-$t.txt" 2>&1
                done ;;
            throw|strict)
                pids=""
                for t in $types; do
                    SN_THREADS=4 "$bin" "$mode" "$t" > "$dir/$mode-$t.txt" 2>&1 &
                    pids="$pids $!"
                done
                for p in $pids; do
                    wait "$p"
                done ;;
        esac
        say "$cfg $mode: $(( $(date +%s) - start )) s wall"
    done
    rm -f "$bin"
    for f in "$dir"/*-*.txt; do
        line=$(grep '^SWEEP ' "$f")
        if [ -z "$line" ]; then
            say "$cfg $(basename "$f" .txt): no SWEEP line (crashed?)"
            status=1
            continue
        fi
        say "$cfg $(basename "$f" .txt): ${line#SWEEP }"
        case "$line" in
            *", 0 mismatches,"*) ;;
            *) status=1; grep 'MISMATCH' "$f" | head -n 8 | tee -a "$out/summary.txt" ;;
        esac
    done
done
say "exit status $status"
exit $status
