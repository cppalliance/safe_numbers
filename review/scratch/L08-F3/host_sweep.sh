#!/bin/sh
# Usage: host_sweep.sh <tag> <config> <N> [extra flags...]   (run from the repo root)
tag=$1; cfg=$2; n=$3; shift 3
S=review/scratch/L08-F3
out=$S/bin/sweep-$tag-$n
log=$S/bin/sweep-$tag-$n.log
if review/harness/bin/sn-cxx "$cfg" $S/sweep.cpp -o "$out" -DSWEEP_N=$n "$@" > "$log.build" 2>&1; then
    "$out" > "$log" 2>&1
    echo "$tag N=$n rc=$? $(tail -1 "$log")"
else
    echo "$tag N=$n BUILD-ERROR $(grep -m1 error "$log.build")"
fi
