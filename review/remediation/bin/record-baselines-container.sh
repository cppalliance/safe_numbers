#!/bin/sh
# record-baselines-container.sh: Charconv baselines in clion/ubuntu-x64-2004/cpp-env:1.0
# (g++ 9.4, x86-64 under emulation). Needs docker.
# usage: record-baselines-container.sh [main|nowmu]   (default: both)
#   main:  iso (cxx11, cxx2a) and gnu (gnu11, gnu2a) dialects
#   nowmu: gnu dialect with -Wno-error=maybe-uninitialized, so test_float128 (a fail-build
#          on develop under -Werror at gnu) gets a real result; files end in -nowmu
set -u
BOOST=/Users/mattborland/Documents/boost
WT=/Users/mattborland/Documents/sn-remediation
RD=$BOOST/libs/safe_numbers/review/remediation
IMAGE=clion/ubuntu-x64-2004/cpp-env:1.0
WHAT=${1:-both}

record()
{
    stem=$1; std=$2; dialect=$3; shift 3
    "$RD/bin/jam-docker.sh" "$IMAGE" --lib-root "$WT/charconv-base" --boost "$BOOST" \
        --toolset gcc --cxx g++ --std "$std" --dialect "$dialect" --opt -O2 --jobs 6 \
        --timeout 900 --compile-timeout 3600 --out "$WT/_runs/$stem.txt" \
        --log-dir "$WT/_runs/$stem" "$@" > "$WT/_runs/$stem.stdout" 2>&1
    cp "$WT/_runs/$stem.txt" "$RD/baseline/$stem.txt"
    echo "$stem: $(grep '^jam-suite: pass' "$WT/_runs/$stem.stdout")"
}

if [ "$WHAT" != nowmu ]; then
    for std in 11 2a; do
        record "charconv-e869922-gcc9-cxx$std-O2" "$std" iso
        record "charconv-e869922-gcc9-gnu$std-O2" "$std" gnu
    done
fi
if [ "$WHAT" != main ]; then
    for std in 11 2a; do
        record "charconv-e869922-gcc9-gnu$std-O2-nowmu" "$std" gnu \
            --extra-flags -Wno-error=maybe-uninitialized
    done
fi
