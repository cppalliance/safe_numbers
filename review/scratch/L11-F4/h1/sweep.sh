#!/bin/sh
# sweep.sh <src> <ncases> <config> <label> <flags...>: all cases in parallel, results to results/<label>.txt
src=$1; n=$2; cfg=$3; label=$4; shift 4
dir=$(dirname "$0")
mkdir -p "$dir/results"
seq 1 "$n" | xargs -P ${SN_JOBS:-8} -I{} "$dir/one.sh" "$src" {} "$cfg" "$label" "$@" | sort -n > "$dir/results/$label.txt"
echo "$label: $(grep -c ' diag' "$dir/results/$label.txt") diag, $(grep -c ' linkdiag' "$dir/results/$label.txt") linkdiag, $(grep -c ' BUILDS' "$dir/results/$label.txt") builds, $(grep -c ' OTHER' "$dir/results/$label.txt") other"
