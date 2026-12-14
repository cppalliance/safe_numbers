#!/bin/bash
cd /tmp
I="-w -ffp-contract=off -I /boost/libs/safe_numbers/include -I /boost"
SRC=/boost/libs/safe_numbers/review/findings/L08-F3-01/repro.cpp
try() {  # name flags1 flags2
  name=$1; f1=$2; f2=$3
  g++ $f1 $I -DPART=1 -c $SRC -o p1.o && g++ $f2 $I -DPART=2 -c $SRC -o p2.o || { echo "== $name build-fail"; return; }
  for order in "1 2" "2 1"; do
    set -- $order
    g++ $4 p$1.o p$2.o -o prog 2>&1 | head -5
    echo "== $name | link order p$1 p$2"; timeout 20 ./prog 2>&1 | head -24; echo "rc=${PIPESTATUS[0]}"
  done
}
W="-Wno-template-body"
for opt in "$@"; do
try "control c++26 $opt"              "-std=c++26 $W $opt" "-std=c++26 $W $opt"
try "std mix c++23/c++26 $opt"        "-std=c++23 $opt" "-std=c++26 $W $opt"
try "ISA mix sse2/avx2 c++26 $opt"    "-std=c++26 $W $opt" "-std=c++26 $W $opt -mavx2"
try "macro mix c++26 $opt"            "-std=c++26 $W $opt -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND" "-std=c++26 $W $opt"
done
for opt in "$@"; do
try "control: c++23/c++26, array backend forced in both, $opt"  "-std=c++23 $opt -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND" "-std=c++26 $W $opt -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND"
done
