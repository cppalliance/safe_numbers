#!/bin/sh
# Builds and runs int_diff.cpp for every basis and N selection in config $1. Run from the repo root.
cfg=${1:-gcc-O2}
out=/tmp/l08f1/$cfg
mkdir -p "$out"
job() {
    cfg=$1; b=$2; n=$3; out=$4
    tag=$(echo "$b" | sed 's/std:://')_n$n
    if review/harness/bin/sn-cxx "$cfg" review/scratch/L08-F1/int_diff.cpp -o "$out/$tag" -DBASIS=$b -DNSEL=$n > "$out/$tag.build" 2>&1; then
        "$out/$tag" > "$out/$tag.out" 2>&1
        echo "$cfg $tag rc=$? $(tail -1 "$out/$tag.out")"
    else
        echo "$cfg $tag BUILD-ERROR"
    fi
}
export -f job 2>/dev/null
for b in std::uint8_t std::uint16_t std::uint32_t std::uint64_t std::int8_t std::int16_t std::int32_t std::int64_t; do
    for n in ${NSELS:-0 1 2 3}; do
        echo "$cfg $b $n $out"
    done
done | xargs -P ${JOBS:-10} -L 1 bash -c 'job "$0" "$1" "$2" "$3"'
