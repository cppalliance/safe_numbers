#!/bin/bash
cd /tmp
I="-w -I /boost/libs/safe_numbers/include -I /boost"
SRC=/boost/libs/safe_numbers/review/scratch/L08-F3/odr/part3.cpp
try() {  # name flags1 flags2
  name=$1; f1=$2; f2=$3
  g++ $f1 $I -DPART=1 -c $SRC -o p1.o && g++ $f2 $I -DPART=2 -c $SRC -o p2.o || { echo "== $name build-fail"; return; }
  for order in "1 2" "2 1"; do
    set -- $order
    g++ p$1.o p$2.o -o prog 2>&1 | head -5
    echo "== $name | link order p$1 p$2"; timeout 20 ./prog 2>&1 | head -12; echo "rc=${PIPESTATUS[0]}"
  done
}
W="-Wno-template-body"
try "control: both c++26 -O2"            "-std=c++26 $W -O2" "-std=c++26 $W -O2"
try "control: both c++26 -O0"            "-std=c++26 $W -O0" "-std=c++26 $W -O0"
try "control: both c++23 -O0"            "-std=c++23 -O0" "-std=c++23 -O0"
try "std mix c++23/c++26 -O2"            "-std=c++23 -O2" "-std=c++26 $W -O2"
try "std mix c++23/c++26 -O0"            "-std=c++23 -O0" "-std=c++26 $W -O0"
try "ISA mix sse2/avx2 c++26 -O2"        "-std=c++26 $W -O2" "-std=c++26 $W -O2 -mavx2"
try "ISA mix sse2/avx2 c++26 -O0"        "-std=c++26 $W -O0" "-std=c++26 $W -O0 -mavx2"
try "macro mix FORCE_ARRAY c++26 -O2"    "-std=c++26 $W -O2 -DBOOST_SAFE_NUMBERS_SIMD_FORCE_ARRAY_BACKEND" "-std=c++26 $W -O2"
try "ISA mix array backend c++23 -O0"    "-std=c++23 -O0" "-std=c++23 -O0 -mavx2"
