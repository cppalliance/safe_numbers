#!/bin/sh
# Builds fz128_drv.cpp inside a local image with sanitizers and runs it. No network, tree mounted read-only.
# usage: docker_fz.sh <image> <tag> <seconds> <seed> [extra g++ flags...]
img=$1; tag=$2; secs=$3; seed=$4; shift 4
root=/Users/mattborland/Documents/boost
out=$root/libs/safe_numbers/review/scratch/L02-F3/docker-$tag
mkdir -p "$out"
docker run --rm --network none -v "$root":"$root":ro -v "$out":/out "$img" bash -lc "
  cd $root/libs/safe_numbers &&
  \${SN_CXX:-g++} --version | head -1 > /out/result.txt &&
  \${SN_CXX:-g++} -std=c++20 -O1 -g -w -fno-sanitize-recover=all $* -I include -I review/harness -I $root review/scratch/L02-F3/fz128_drv.cpp -o /tmp/fz >> /out/result.txt 2>&1 &&
  ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1 /tmp/fz $secs $seed >> /out/result.txt 2>&1; echo \"rc=\$?\" >> /out/result.txt" > "$out/docker.log" 2>&1
tail -5 "$out/result.txt"
