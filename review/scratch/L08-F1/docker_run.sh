#!/bin/bash
# usage: docker_run.sh <tag> <src.cpp> "<basis list>" "<N list>" [compiler flags...]
# Builds <src.cpp> with -DBASIS=<b> -DNONE=<n> for the std::simd backend in the local image gcc:16
# (linux/amd64, GCC 16.2.0, -std=c++26, no network, tree read-only) and runs it. Run from the repo root.
tag=$1; src=$2; bases=$3; ns=$4; shift 4
extra="$*"
R=$(cd ../.. && pwd -P)
name=$(basename "$src" .cpp)
out=/tmp/l08f1/docker-$tag
mkdir -p "$out"
job() {
    R=$1; src=$2; b=$3; n=$4; out=$5; name=$6; shift 6
    t=${name}_$(echo "$b" | sed 's/std:://')_N$n
    docker run --rm --pull=never --network none --platform linux/amd64 -v "$R":"$R":ro -w "$R/libs/safe_numbers" gcc:16 \
        sh -c "g++ -std=c++26 -O2 -w -Wno-template-body -ffp-contract=off -I include -I review/harness -I $R $src -o /tmp/t -DBASIS=$b -DNONE=$n $* > /tmp/build.log 2>&1 || { grep -m 5 'error' /tmp/build.log; echo BUILD-ERROR; exit 3; }; /tmp/t" > "$out/$t.out" 2>&1
    echo "$t rc=$? $(tail -1 "$out/$t.out")"
}
export -f job
for b in $bases; do
    for n in $ns; do
        echo "$R $src $b $n $out $name${extra:+ $extra}"
    done
done | xargs -P ${JOBS:-4} -L 1 bash -c 'job "$@"' _
