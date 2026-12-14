#!/bin/bash
# usage: run_all.sh <config> <src.cpp> "<basis list>" "<nsel list>" [extra flags]
# Builds and runs <src.cpp> for every basis and N selection in parallel. Run from the repo root.
cfg=$1; src=$2; bases=$3; nsels=$4; shift 4
extra="$*"
name=$(basename "$src" .cpp)
out=/tmp/l08f1/$cfg
mkdir -p "$out"
job() {
    cfg=$1; src=$2; b=$3; n=$4; out=$5; name=$6; shift 6
    tag=${name}_$(echo "$b" | sed 's/std:://')_n$n
    if review/harness/bin/sn-cxx "$cfg" "$src" -o "$out/$tag" -DBASIS=$b -DNSEL=$n "$@" > "$out/$tag.build" 2>&1; then
        "$out/$tag" > "$out/$tag.out" 2>&1
        echo "$cfg $tag rc=$? $(tail -1 "$out/$tag.out")"
    else
        echo "$cfg $tag BUILD-ERROR"
    fi
}
export -f job
for b in $bases; do
    for n in $nsels; do
        echo "$cfg $src $b $n $out $name${extra:+ $extra}"
    done
done | xargs -P ${JOBS:-10} -L 1 bash -c 'job "$@"' _
