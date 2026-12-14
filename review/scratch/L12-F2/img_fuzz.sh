#!/bin/sh
# Builds a harness random driver in a local image and runs it. No network, tree read-only.
# usage: img_fuzz.sh <image> <target> <seconds> <compiler> <flags...>
img=$1; target=$2; secs=$3; cxx=$4; shift 4
root=/Users/mattborland/Documents/boost
repo=$root/libs/safe_numbers
docker run --rm --pull=never --network none -v "$root":"$root":ro "$img" sh -c "
cd /tmp; echo \"image $img: \$(uname -m), \$($cxx --version | head -1), $target, flags: $*\"
$cxx -std=c++20 $* -ffp-contract=off -w -pthread -I $repo/include -I $repo/review/harness -I $root $repo/review/harness/fuzz/fuzz_$target.cpp -o t 2> err.log || { head -8 err.log; exit 2; }
./t $secs 1212 | tail -6; echo \"exit \$?\"" 2>&1 | grep -v 'WARNING: The requested'
