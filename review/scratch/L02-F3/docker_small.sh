#!/bin/sh
# usage: docker_small.sh <image> <tag> <src> <compiler> [flags...]   (no network, tree read-only)
img=$1; tag=$2; src=$3; cxx=$4; shift 4
root=/Users/mattborland/Documents/boost
docker run --rm --network none -v "$root":"$root":ro "$img" sh -lc "
  cd $root/libs/safe_numbers && $cxx -std=c++20 -w $* -I include -I review/harness -I $root $src -o /tmp/t 2>&1 | grep -E 'error|undefined|muloti' | head -5; if [ -x /tmp/t ]; then /tmp/t; echo \"[$tag $cxx $*] rc=\$?\"; else echo \"[$tag $cxx $*] BUILD FAILED\"; fi" 2>&1 | grep -v "WARNING: The requested"
