#!/bin/sh
# Runs the L02-F1 sweep inside a local cross-architecture image (no network, no --platform).
# Usage: docker_sweep.sh <image> <tag> [extra g++ flags]
# The Boost tree is mounted read-only; binaries and results go to review/scratch/L02-F1/docker-<tag>.
img=$1; tag=$2; shift 2
root=/Users/mattborland/Documents/boost
out=$root/libs/safe_numbers/review/scratch/L02-F1/docker-$tag
mkdir -p "$out"
docker run --rm -e SN_CXX="${SN_CXX:-g++}" -v "$root":/work:ro -v "$out":/out "$img" sh -c "
  set -e
  cd /work/libs/safe_numbers
  ${SN_CXX:-g++} -std=c++20 -O2 -w -pthread $* -I include -I review/harness -I /work review/scratch/L02-F1/sweep.cpp -o /out/sweep 2> /out/build.log || { tail -30 /out/build.log; exit 2; }
  echo built
  for ty in u i; do
    for cls in core mul div add shift; do
      if [ \$ty\$cls = ishift ]; then continue; fi
      /out/sweep \$ty \$cls 4000 11 4 2>&1 | grep -v 'values\$\|multipliers\$\|divisors\$\|pairs\$' | tail -4
    done
    /out/sweep \$ty rand 20000 5 16 2>&1 | tail -3
  done
" > "$out/result.txt" 2>&1
echo "exit=$?" >> "$out/result.txt"
