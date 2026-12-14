#!/bin/bash
cd /tmp
I="-w -I /boost/libs/safe_numbers/include -I /boost"
SRC=/boost/libs/safe_numbers/review/scratch/L08-F3/odr/part4.cpp
try() {  # name flags1 flags2
  name=$1; f1=$2; f2=$3
  g++ $f1 $I -DPART=1 -c $SRC -o p1.o && g++ $f2 $I -DPART=2 -c $SRC -o p2.o || { echo "== $name build-fail"; return; }
  echo "== $name: weak library functions in p1.o: $(nm -C p1.o | grep -c ' W .*simd')  in p2.o: $(nm -C p2.o | grep -c ' W .*simd')"
  nm -C p1.o | grep ' W .*simd' | cut -c1-150 | head -6
  for order in "1 2" "2 1"; do
    set -- $order
    g++ p$1.o p$2.o -o prog 2>&1 | head -5
    echo "-- link order p$1 p$2"; timeout 20 ./prog 2>&1 | head -6; echo "rc=${PIPESTATUS[0]}"
  done
}
W="-Wno-template-body"
for n in 4 8; do
try "control c++26 -O2 N=$n"              "-std=c++26 $W -O2 -DLANES=$n" "-std=c++26 $W -O2 -DLANES=$n"
try "std mix c++23/c++26 -O2 N=$n"        "-std=c++23 -O2 -DLANES=$n" "-std=c++26 $W -O2 -DLANES=$n"
try "ISA mix sse2/avx2 c++26 -O2 N=$n"    "-std=c++26 $W -O2 -DLANES=$n" "-std=c++26 $W -O2 -mavx2 -DLANES=$n"
try "macro mix c++26 -O2 N=$n"            "-std=c++26 $W -O2 -DLANES=$n -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND" "-std=c++26 $W -O2 -DLANES=$n"
done
