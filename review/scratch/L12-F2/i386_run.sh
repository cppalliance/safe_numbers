#!/bin/sh
# Builds and runs one source in a local image with several flag sets. No network, tree read-only.
# usage: i386_run.sh <image> <src> <compiler> [extra flags]
img=$1; src=$2; cxx=$3; shift 3
root=/Users/mattborland/Documents/boost
repo=$root/libs/safe_numbers
docker run --rm --pull=never --network none -v "$root":"$root":ro "$img" sh -c "
cd /tmp; uname -m; $cxx --version | head -1
for opt in '-O0' '-Og' '-O1' '-O2' '-O2 -fno-inline' '-O3'; do
  echo \"== $cxx \$opt $*\"
  $cxx -std=c++20 \$opt $* -ffp-contract=off -w -I $repo/include -I $repo/review/harness -I $root $src -o t 2> err.log || { head -5 err.log; continue; }
  ./t | tail -8
done" 2>&1 | grep -v 'WARNING: The requested'
